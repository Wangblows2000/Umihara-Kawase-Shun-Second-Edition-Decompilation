#include "lib.h"

/* libetc intr.c */

typedef struct {
    void *(*f[7])();
} INTR_IFACE;

extern INTR_IFACE *D_8007E708;      /* interrupt interface table */
extern u_short D_8007D682;          /* in-callback flag */
extern volatile u_short *D_8007E710; /* I_MASK */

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

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005A668);

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005A740);

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005A910);

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005AA58);

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005AAF8);

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005AB70);

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A4D4", func_8005AB94);
