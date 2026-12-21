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

extern int func_80050974(char *fmt, ...);  /* printf */
extern void func_80051564(void);           /* EnterCriticalSection */
extern void func_80051574(void);           /* ExitCriticalSection */
extern int func_80051584(int val);         /* ChangeClearPad */
extern int func_8005A4C4(int rcnt, int f); /* ChangeClearRCnt */
extern void func_800503DC(void);           /* _96_remove */
extern int func_8005ABC4(int *buf);        /* setjmp */
extern void func_8005ABB4(int *buf);       /* HookEntryInt */
extern void func_8005ABA4(void);           /* ResetEntryInt */
extern void *func_8005AC44(void);          /* startIntrVSync */
extern void *func_8005AD64(void);          /* startIntrDMA */
void func_8005A740(void);
void func_8005AB94(void);
void func_8005AB70(int *p, int n);

/* ResetCallback */
int func_8005A4D4(void)
{
    return (int)D_8007E708->f[3]();
}

/* InterruptCallback */
void *func_8005A504(int irq, void (*func)())
{
    return D_8007E708->f[2](irq, func);
}

/* DMACallback */
void *func_8005A534(int dma, void (*func)())
{
    return D_8007E708->f[1](dma, func);
}

/* VSyncCallback */
void *func_8005A564(void (*func)())
{
    return D_8007E708->f[5](4, func);
}

/* VSyncCallbacks */
void *func_8005A598(int ch, void (*func)())
{
    return D_8007E708->f[5](ch, func);
}

/* StopCallback */
int func_8005A5C8(void)
{
    return (int)D_8007E708->f[4]();
}

/* RestartCallback */
int func_8005A5F8(void)
{
    return (int)D_8007E708->f[6]();
}

/* CheckCallback */
int func_8005A628(void)
{
    return D_8007D682;
}

/* GetIntrMask */
int func_8005A638(void)
{
    return *D_8007E710;
}

/* SetIntrMask */
int func_8005A650(int mask)
{
    int old = *D_8007E710;
    *D_8007E710 = mask;
    return old;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", D_8001144C);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", D_80011480);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", D_8001149C);

/* startIntr */
#ifdef NON_MATCHING
/* startIntr: with the call named setjmp (returns_twice: cse does not carry
   equivalences past it) only the reg of the 2nd D_8007E708 load differs
   (target a0, here v1). It matches exactly if the pointer is also passed to
   _96_remove (`((void (*)())func_800503DC)(D_8007E708)`): local-alloc then
   prefers a0. Not used: _96_remove takes no arguments. */
extern int setjmp(int *buf) __asm__("func_8005ABC4");
void *func_8005A668(void)
{
    if (D_8007D680.initialized != 0)
        return 0;
    *D_8007E70C = *D_8007E710 = 0;
    *D_8007E714 = 0x33333333;
    func_8005AB70((int *)&D_8007D680, sizeof(D_8007D680) / 4);
    if (setjmp(D_8007D680.buf))
        func_8005A740();
    D_8007D680.buf[1] = (int)&D_8007D680.stack[1004];
    func_8005ABB4(D_8007D680.buf);
    D_8007D680.initialized = 1;
    D_8007E708->f[5] = func_8005AC44();
    D_8007E708->f[1] = func_8005AD64();
    func_800503DC();
    func_80051574();
    return &D_8007D680;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005A668);
#endif

/* trapIntr */
/* trapIntr: the final test reads I_STAT into a u_short first; `*I_STAT & *I_MASK`
   gets its and-operands swapped by combine (zero_extend merge) */
void func_8005A740(void)
{
    int i;
    u_short mask;
    u_short stat;

    if (D_8007D680.initialized == 0) {
        func_80050974(D_80011480, *D_8007E70C);
        func_8005AB94();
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
            func_80050974(D_8001149C, *D_8007E70C, *D_8007E710);
            D_8007E718 = 0;
            *D_8007E70C = 0;
        }
    } else {
        D_8007E718 = 0;
    }
    D_8007D682 = 0;
    func_8005AB94();
}

/* setIntr */
void *func_8005A910(int irq, void (*func)())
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
            func_80051584(func == 0);
            func_8005A4C4(3, func == 0);
        }
        if (irq == 4)
            func_8005A4C4(0, func == 0);
        if (irq == 5)
            func_8005A4C4(1, func == 0);
        if (irq == 6)
            func_8005A4C4(2, func == 0);
        *D_8007E710 = mask;
    }
    return prev;
}

/* stopIntr */
/* intrEnv fields: original addresses them off one base register, this cc1 folds to absolute %hi/%lo */
void *func_8005AA58(void)
{
    if (D_8007D680.initialized == 0)
        return 0;
    func_80051564();
    D_8007D680.saved_mask = *D_8007E710;
    D_8007D680.saved_pcr = *D_8007E714;
    *D_8007E70C = *D_8007E710 = 0;
    *D_8007E714 &= 0x77777777;
    func_8005ABA4();
    D_8007D680.initialized = 0;
    return &D_8007D680;
}

/* restartIntr */
/* intrEnv fields: original addresses them off one base register, this cc1 folds to absolute %hi/%lo */
void *func_8005AAF8(void)
{
    if (D_8007D680.initialized != 0)
        return 0;
    func_8005ABB4(D_8007D680.buf);
    D_8007D680.initialized = 1;
    *D_8007E710 = D_8007D680.saved_mask;
    *D_8007E714 = D_8007D680.saved_pcr;
    func_80051574();
    return &D_8007D680;
}

/* memclr */
void func_8005AB70(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005AB94);
