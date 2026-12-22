/* libetc intr.c: interrupt callbacks */

#include "lib.h"
#include "libetc/libetc_int.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"
#include "psyq/setjmp.h"
#include "psyq/stdio.h"

extern u_short intrEnv_in_callback;   /* intrEnv.in_callback */
extern int intr_timeout_count;        /* interrupts that nobody handled */
extern volatile u_short *intr_I_MASK; /* registers */
extern volatile u_short *intr_I_STAT;
extern volatile u_long *intr_DPCR;

#define VSYNC_CB_USER 4 /* channel of VSyncCallback */

void trapIntr(void);
void memclr(int *p, int n);

/* The public functions; what they do is in the functions of intr_jtb below, in intr_dma.c and intr_vb.c. */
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
    return intr_jtb->vsync_callback(VSYNC_CB_USER, func);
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

/* INTR_IFACE.rcsid points to it */
const char INTR_rcsid[] = "$Id: intr.c,v 1.75 1997/02/07 09:00:36 makoto Exp $";

/* Installs trapIntr at the exit of the exception handler of the kernel; returns 0
   if it was done before. The code after setjmp depends on this name: the compiler
   knows that the function returns twice. _96_remove takes no argument, but the
   code has intr_jtb in the argument register. */
void *startIntr(void)
{
    if (intrEnv.initialized != 0)
        return 0;
    *intr_I_STAT = *intr_I_MASK = 0;
    *intr_DPCR = 0x33333333; /* all DMA channels off, priority 3 */
    memclr((int *)&intrEnv, sizeof(intrEnv) / 4);
    if (setjmp(intrEnv.buf))
        trapIntr();
    intrEnv.buf[1] = (int)&intrEnv.stack[1004]; /* sp */
    HookEntryInt(intrEnv.buf);
    intrEnv.initialized = 1;
    intr_jtb->vsync_callback = startIntrVSync();
    intr_jtb->dma_callback = startIntrDMA();
    _96_remove(intr_jtb);
    ExitCriticalSection();
    return &intrEnv;
}

/* Exception exit: runs the handlers of all interrupts that wait */
void trapIntr(void)
{
    int i;
    u_short mask;
    u_short stat;

    if (intrEnv.initialized == 0) {
        printf("unexpected interrupt(%04x)\n", *intr_I_STAT);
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
            printf("intr timeout(%04x:%04x)\n", *intr_I_STAT, *intr_I_MASK);
            intr_timeout_count = 0;
            *intr_I_STAT = 0;
        }
    } else {
        intr_timeout_count = 0;
    }
    intrEnv_in_callback = 0;
    ReturnFromException();
}

/* Sets the handler of an interrupt, 0 switches it off; returns the old one. For
   the vertical blank and the root counters the kernel is told not to clear the
   interrupt itself. */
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
        if (irq == INT_VBLANK) {
            ChangeClearPad(func == 0);
            ChangeClearRCnt(3, func == 0);
        }
        if (irq == INT_RCNT0)
            ChangeClearRCnt(0, func == 0);
        if (irq == INT_RCNT1)
            ChangeClearRCnt(1, func == 0);
        if (irq == INT_RCNT2)
            ChangeClearRCnt(2, func == 0);
        *intr_I_MASK = mask;
    }
    return prev;
}

void *stopIntr(void)
{
    if (intrEnv.initialized == 0)
        return 0;
    EnterCriticalSection();
    intrEnv.saved_mask = *intr_I_MASK;
    intrEnv.saved_pcr = *intr_DPCR;
    *intr_I_STAT = *intr_I_MASK = 0;
    *intr_DPCR &= 0x77777777; /* all channels off */
    ResetEntryInt();
    intrEnv.initialized = 0;
    return &intrEnv;
}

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
