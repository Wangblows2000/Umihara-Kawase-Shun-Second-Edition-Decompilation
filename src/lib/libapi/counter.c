/* libapi counter.c: root counters. spec is RCntCNT*, its low half is the number of the counter;
   3 is the vertical blank. */

#include "lib.h"
#include "psyq/libapi.h"

/* registers of a counter, 0x10 bytes */
typedef struct {
    u_short count;  /* 0x0 */
    u_short pad0;
    u_short mode;   /* 0x4 */
    u_short pad1;
    u_short target; /* 0x8 */
    u_short pad2;
    u_long pad3;
} RCNT_REG;

extern volatile RCNT_REG *rcnt_reg;
extern volatile u_long *rcnt_intr_reg; /* [0] I_STAT, [1] I_MASK */
extern long rcnt_intr_mask[];          /* interrupt bits by counter */

/* RCNT_REG.mode */
#define RCNT_GATE 0x1
#define RCNT_TARGET 0x48   /* starts again at the target, interrupt every time */
#define RCNT_INTR 0x10     /* interrupt at the target */
#define RCNT_SRC 0x100     /* counters 0, 1: pixels, horizontal blanks */
#define RCNT_DIV8 0x200    /* counter 2: system clock / 8 */

/* mode: RCntMd*. Returns 1, or 0 for a wrong counter. */
long SetRCnt(u_long spec, u_short target, long mode)
{
    int i = spec & 0xFFFF;
    long c = RCNT_TARGET;

    if (i > 2) {
        return 0;
    }
    rcnt_reg[i].mode = 0;
    rcnt_reg[i].target = target;
    if (i == 0 || i == 1) {
        if (mode & RCntMdGATE) {
            c = RCNT_TARGET | RCNT_GATE;
        }
        if (!(mode & RCntMdSC)) {
            c |= RCNT_SRC;
        }
    } else if (i == 2) {
        if (!(mode & RCntMdSC)) {
            c = RCNT_TARGET | RCNT_DIV8;
        }
    }
    if (mode & RCntMdINTR) {
        c |= RCNT_INTR;
    }
    rcnt_reg[i].mode = c;
    return 1;
}

long GetRCnt(u_long spec)
{
    int i = spec & 0xFFFF;

    if (i > 2) {
        return 0;
    }
    return rcnt_reg[i].count;
}

/* allows the interrupts of the counter */
long StartRCnt(u_long spec)
{
    int i = spec & 0xFFFF;

    rcnt_intr_reg[1] |= rcnt_intr_mask[i];
    return i < 3;
}

long StopRCnt(u_long spec)
{
    int i = spec & 0xFFFF;

    rcnt_intr_reg[1] &= ~rcnt_intr_mask[i];
    return 1;
}

long ResetRCnt(u_long spec)
{
    int i = spec & 0xFFFF;

    if (i > 2) {
        return 0;
    }
    rcnt_reg[i].count = 0;
    return 1;
}
