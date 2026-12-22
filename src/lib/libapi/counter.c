#include "lib.h"
#include "psyq/libapi.h"

/* libapi counter.c: root counters */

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

long SetRCnt(u_long spec, u_short target, long mode)
{
    int i = spec & 0xFFFF;
    long c = 0x48;

    if (i > 2) {
        return 0;
    }
    rcnt_reg[i].mode = 0;
    rcnt_reg[i].target = target;
    if (i == 0 || i == 1) {
        if (mode & RCntMdGATE) {
            c = 0x49;
        }
        if (!(mode & RCntMdSC)) {
            c |= 0x100;
        }
    } else if (i == 2) {
        if (!(mode & RCntMdSC)) {
            c = 0x248;
        }
    }
    if (mode & RCntMdINTR) {
        c |= 0x10;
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
