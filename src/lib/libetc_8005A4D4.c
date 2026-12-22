#include "lib.h"

/* libetc intr.c */

typedef struct {
    void *(*f[7])();
} INTR_IFACE;

extern INTR_IFACE *D_8007E708;      /* interrupt interface table */
extern u_short D_8007D682;          /* in-callback flag */
extern volatile u_short *D_8007E710; /* I_MASK */
extern volatile u_short *D_8007E70C; /* I_STAT */
extern volatile u_long *D_8007E714;  /* DPCR */
extern int D_8007E718;               /* spurious interrupt counter */
extern char D_80011480[];            /* "unexpected interrupt(%04x)\n" */
extern char D_8001149C[];            /* "intr timeout(%04x:%04x)\n" */

typedef struct {
    u_short initialized;
    u_short in_callback;
    void (*handlers[11])();
    u_short enabled;
    u_short saved_mask;
    int saved_pcr;
    int buf[12];
    int stack[1024];
} INTR_ENV;

extern INTR_ENV D_8007D680;          /* intrEnv */

extern int printf(char *fmt, ...);  /* printf */
extern void EnterCriticalSection(void);           /* EnterCriticalSection */
extern void ExitCriticalSection(void);           /* ExitCriticalSection */
extern int ChangeClearPad(int val);         /* ChangeClearPad */
extern int ChangeClearRCnt(int rcnt, int f); /* ChangeClearRCnt */
extern void _96_remove();               /* _96_remove */
extern int setjmp(int *buf);        /* setjmp */
extern void HookEntryInt(int *buf);       /* HookEntryInt */
extern void ResetEntryInt(void);           /* ResetEntryInt */
extern void *startIntrVSync(void);          /* startIntrVSync */
extern void *startIntrDMA(void);          /* startIntrDMA */
void trapIntr(void);
void ReturnFromException(void);
void memclr(int *p, int n);

/* ResetCallback */
int ResetCallback(void)
{
    return (int)D_8007E708->f[3]();
}

/* InterruptCallback */
void *InterruptCallback(int irq, void (*func)())
{
    return D_8007E708->f[2](irq, func);
}

/* DMACallback */
void *DMACallback(int dma, void (*func)())
{
    return D_8007E708->f[1](dma, func);
}

/* VSyncCallback */
void *VSyncCallback(void (*func)())
{
    return D_8007E708->f[5](4, func);
}

/* VSyncCallbacks */
void *VSyncCallbacks(int ch, void (*func)())
{
    return D_8007E708->f[5](ch, func);
}

/* StopCallback */
int StopCallback(void)
{
    return (int)D_8007E708->f[4]();
}

/* RestartCallback */
int RestartCallback(void)
{
    return (int)D_8007E708->f[6]();
}

/* CheckCallback */
int CheckCallback(void)
{
    return D_8007D682;
}

/* GetIntrMask */
int GetIntrMask(void)
{
    return *D_8007E710;
}

/* SetIntrMask */
int SetIntrMask(int mask)
{
    int old = *D_8007E710;
    *D_8007E710 = mask;
    return old;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", D_8001144C);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", D_80011480);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", D_8001149C);

/* startIntr */
/* startIntr. The setjmp name matters: cc1 treats that call as returning twice
   and carries no equivalences past it.
   _96_remove gets the callback table as an argument it does not take: in the
   target $a0 holds D_8007E708 at that call (without the argument the pointer
   is in $v1). That the original passed it is inferred from this. */
extern int setjmp(int *buf) __asm__("setjmp");
void *startIntr(void)
{
    if (D_8007D680.initialized != 0)
        return 0;
    *D_8007E70C = *D_8007E710 = 0;
    *D_8007E714 = 0x33333333;
    memclr((int *)&D_8007D680, sizeof(D_8007D680) / 4);
    if (setjmp(D_8007D680.buf))
        trapIntr();
    D_8007D680.buf[1] = (int)&D_8007D680.stack[1004];
    HookEntryInt(D_8007D680.buf);
    D_8007D680.initialized = 1;
    D_8007E708->f[5] = startIntrVSync();
    D_8007E708->f[1] = startIntrDMA();
    _96_remove(D_8007E708);
    ExitCriticalSection();
    return &D_8007D680;
}

/* trapIntr */
/* trapIntr: the final test reads I_STAT into a u_short first; `*I_STAT & *I_MASK`
   gets its and-operands swapped by combine (zero_extend merge) */
void trapIntr(void)
{
    int i;
    u_short mask;
    u_short stat;

    if (D_8007D680.initialized == 0) {
        printf(D_80011480, *D_8007E70C);
        ReturnFromException();
    }
    D_8007D680.in_callback = 1;
    while ((mask = D_8007D680.enabled & *D_8007E70C & *D_8007E710) != 0) {
        for (i = 0; mask && i < 11; i++, mask >>= 1) {
            if (mask & 1) {
                *D_8007E70C = ~(1 << i);
                if (D_8007D680.handlers[i])
                    D_8007D680.handlers[i]();
            }
        }
    }
    stat = *D_8007E70C;
    if (*D_8007E710 & stat) {
        if (D_8007E718++ > 0x800) {
            printf(D_8001149C, *D_8007E70C, *D_8007E710);
            D_8007E718 = 0;
            *D_8007E70C = 0;
        }
    } else {
        D_8007E718 = 0;
    }
    D_8007D682 = 0;
    ReturnFromException();
}

/* setIntr */
void *setIntr(int irq, void (*func)())
{
    void (*prev)() = D_8007D680.handlers[irq];
    int mask;

    if (func != prev && D_8007D680.initialized != 0) {
        mask = *D_8007E710;
        *D_8007E710 = 0;
        if (func) {
            D_8007D680.handlers[irq] = func;
            mask |= 1 << irq;
            D_8007D680.enabled |= 1 << irq;
        } else {
            D_8007D680.handlers[irq] = 0;
            mask &= ~(1 << irq);
            D_8007D680.enabled &= ~(1 << irq);
        }
        if (irq == 0) {
            ChangeClearPad(func == 0);
            ChangeClearRCnt(3, func == 0);
        }
        if (irq == 4)
            ChangeClearRCnt(0, func == 0);
        if (irq == 5)
            ChangeClearRCnt(1, func == 0);
        if (irq == 6)
            ChangeClearRCnt(2, func == 0);
        *D_8007E710 = mask;
    }
    return prev;
}

/* stopIntr */
/* intrEnv fields: original addresses them off one base register, this cc1 folds to absolute %hi/%lo */
void *stopIntr(void)
{
    if (D_8007D680.initialized == 0)
        return 0;
    EnterCriticalSection();
    D_8007D680.saved_mask = *D_8007E710;
    D_8007D680.saved_pcr = *D_8007E714;
    *D_8007E70C = *D_8007E710 = 0;
    *D_8007E714 &= 0x77777777;
    ResetEntryInt();
    D_8007D680.initialized = 0;
    return &D_8007D680;
}

/* restartIntr */
/* intrEnv fields: original addresses them off one base register, this cc1 folds to absolute %hi/%lo */
void *restartIntr(void)
{
    if (D_8007D680.initialized != 0)
        return 0;
    HookEntryInt(D_8007D680.buf);
    D_8007D680.initialized = 1;
    *D_8007E710 = D_8007D680.saved_mask;
    *D_8007E714 = D_8007D680.saved_pcr;
    ExitCriticalSection();
    return &D_8007D680;
}

/* memclr */
void memclr(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}

BIOS_CALL(ReturnFromException, BIOS_B0, 0x17); /* ReturnFromException */
