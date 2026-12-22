#include "lib.h"
#include "libetc/libetc_int.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"
#include "psyq/setjmp.h"
#include "psyq/stdio.h"

/* libetc intr.c: interrupt callbacks */

extern u_short intrEnv_in_callback;   /* intrEnv.in_callback */
extern int intr_timeout_count;        /* interrupts that nobody handled */
extern volatile u_short *intr_I_MASK; /* registers */
extern volatile u_short *intr_I_STAT;
extern volatile u_long *intr_DPCR;

extern char str_unexpected_interrupt[]; /* "unexpected interrupt(%04x)\n" */
extern char str_intr_timeout[];         /* "intr timeout(%04x:%04x)\n" */

void trapIntr(void);
void memclr(int *p, int n);

int ResetCallback(void)
{
    return (int)intr_jtb->reset_callback();
}

void *InterruptCallback(int irq, void (*func)())
{
    return intr_jtb->interrupt_callback(irq, func);
}

void *DMACallback(int dma, void (*func)())
{
    return intr_jtb->dma_callback(dma, func);
}

void *VSyncCallback(void (*func)())
{
    return intr_jtb->vsync_callback(4, func);
}

void *VSyncCallbacks(int ch, void (*func)())
{
    return intr_jtb->vsync_callback(ch, func);
}

int StopCallback(void)
{
    return (int)intr_jtb->stop_callback();
}

int RestartCallback(void)
{
    return (int)intr_jtb->restart_callback();
}

int CheckCallback(void)
{
    return intrEnv_in_callback;
}

int GetIntrMask(void)
{
    return *intr_I_MASK;
}

int SetIntrMask(int mask)
{
    int old = *intr_I_MASK;
    *intr_I_MASK = mask;
    return old;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libetc/intr", D_8001144C);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc/intr", str_unexpected_interrupt);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc/intr", str_intr_timeout);

/* The setjmp name matters: cc1 treats that call as returning twice
   and carries no equivalences past it.
   _96_remove gets the callback table as an argument it does not take: in the
   target $a0 holds intr_jtb at that call (without the argument the pointer
   is in $v1). That the original passed it is inferred from this. */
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
    intr_jtb->vsync_callback = startIntrVSync();
    intr_jtb->dma_callback = startIntrDMA();
    _96_remove(intr_jtb);
    ExitCriticalSection();
    return &intrEnv;
}

/* The final test reads I_STAT into a u_short first; `*I_STAT & *I_MASK`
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

void memclr(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}

BIOS_CALL(ReturnFromException, BIOS_B0, 0x17);
