#include "lib.h"

/* libetc intr.c */

typedef struct {
    void *(*f[7])();
} INTR_IFACE;

extern INTR_IFACE *intr_jtb;      /* interrupt interface table */
extern u_short intrEnv_in_callback;          /* in-callback flag */
extern volatile u_short *intr_I_MASK; /* I_MASK */
extern volatile u_short *intr_I_STAT; /* I_STAT */
extern volatile u_long *intr_DPCR;  /* DPCR */
extern int intr_timeout_count;               /* spurious interrupt counter */
extern char str_unexpected_interrupt[];            /* "unexpected interrupt(%04x)\n" */
extern char str_intr_timeout[];            /* "intr timeout(%04x:%04x)\n" */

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

extern INTR_ENV intrEnv;          /* intrEnv */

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
    return (int)intr_jtb->f[3]();
}

/* InterruptCallback */
void *InterruptCallback(int irq, void (*func)())
{
    return intr_jtb->f[2](irq, func);
}

/* DMACallback */
void *DMACallback(int dma, void (*func)())
{
    return intr_jtb->f[1](dma, func);
}

/* VSyncCallback */
void *VSyncCallback(void (*func)())
{
    return intr_jtb->f[5](4, func);
}

/* VSyncCallbacks */
void *VSyncCallbacks(int ch, void (*func)())
{
    return intr_jtb->f[5](ch, func);
}

/* StopCallback */
int StopCallback(void)
{
    return (int)intr_jtb->f[4]();
}

/* RestartCallback */
int RestartCallback(void)
{
    return (int)intr_jtb->f[6]();
}

/* CheckCallback */
int CheckCallback(void)
{
    return intrEnv_in_callback;
}

/* GetIntrMask */
int GetIntrMask(void)
{
    return *intr_I_MASK;
}

/* SetIntrMask */
int SetIntrMask(int mask)
{
    int old = *intr_I_MASK;
    *intr_I_MASK = mask;
    return old;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", D_8001144C);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", str_unexpected_interrupt);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A4D4", str_intr_timeout);

/* startIntr */
/* startIntr. The setjmp name matters: cc1 treats that call as returning twice
   and carries no equivalences past it.
   _96_remove gets the callback table as an argument it does not take: in the
   target $a0 holds intr_jtb at that call (without the argument the pointer
   is in $v1). That the original passed it is inferred from this. */
extern int setjmp(int *buf) __asm__("setjmp");
void *startIntr(void)
{
    if (intrEnv.initialized != 0)
        return 0;
    *intr_I_STAT = *intr_I_MASK = 0;
    *intr_DPCR = 0x33333333;
    memclr((int *)&intrEnv, sizeof(intrEnv) / 4);
    if (setjmp(intrEnv.buf))
        trapIntr();
    intrEnv.buf[1] = (int)&intrEnv.stack[1004];
    HookEntryInt(intrEnv.buf);
    intrEnv.initialized = 1;
    intr_jtb->f[5] = startIntrVSync();
    intr_jtb->f[1] = startIntrDMA();
    _96_remove(intr_jtb);
    ExitCriticalSection();
    return &intrEnv;
}

/* trapIntr */
/* trapIntr: the final test reads I_STAT into a u_short first; `*I_STAT & *I_MASK`
   gets its and-operands swapped by combine (zero_extend merge) */
void trapIntr(void)
{
    int i;
    u_short mask;
    u_short stat;

    if (intrEnv.initialized == 0) {
        printf(str_unexpected_interrupt, *intr_I_STAT);
        ReturnFromException();
    }
    intrEnv.in_callback = 1;
    while ((mask = intrEnv.enabled & *intr_I_STAT & *intr_I_MASK) != 0) {
        for (i = 0; mask && i < 11; i++, mask >>= 1) {
            if (mask & 1) {
                *intr_I_STAT = ~(1 << i);
                if (intrEnv.handlers[i])
                    intrEnv.handlers[i]();
            }
        }
    }
    stat = *intr_I_STAT;
    if (*intr_I_MASK & stat) {
        if (intr_timeout_count++ > 0x800) {
            printf(str_intr_timeout, *intr_I_STAT, *intr_I_MASK);
            intr_timeout_count = 0;
            *intr_I_STAT = 0;
        }
    } else {
        intr_timeout_count = 0;
    }
    intrEnv_in_callback = 0;
    ReturnFromException();
}

/* setIntr */
void *setIntr(int irq, void (*func)())
{
    void (*prev)() = intrEnv.handlers[irq];
    int mask;

    if (func != prev && intrEnv.initialized != 0) {
        mask = *intr_I_MASK;
        *intr_I_MASK = 0;
        if (func) {
            intrEnv.handlers[irq] = func;
            mask |= 1 << irq;
            intrEnv.enabled |= 1 << irq;
        } else {
            intrEnv.handlers[irq] = 0;
            mask &= ~(1 << irq);
            intrEnv.enabled &= ~(1 << irq);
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
        *intr_I_MASK = mask;
    }
    return prev;
}

/* stopIntr */
/* intrEnv fields: original addresses them off one base register, this cc1 folds to absolute %hi/%lo */
void *stopIntr(void)
{
    if (intrEnv.initialized == 0)
        return 0;
    EnterCriticalSection();
    intrEnv.saved_mask = *intr_I_MASK;
    intrEnv.saved_pcr = *intr_DPCR;
    *intr_I_STAT = *intr_I_MASK = 0;
    *intr_DPCR &= 0x77777777;
    ResetEntryInt();
    intrEnv.initialized = 0;
    return &intrEnv;
}

/* restartIntr */
/* intrEnv fields: original addresses them off one base register, this cc1 folds to absolute %hi/%lo */
void *restartIntr(void)
{
    if (intrEnv.initialized != 0)
        return 0;
    HookEntryInt(intrEnv.buf);
    intrEnv.initialized = 1;
    *intr_I_MASK = intrEnv.saved_mask;
    *intr_DPCR = intrEnv.saved_pcr;
    ExitCriticalSection();
    return &intrEnv;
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
