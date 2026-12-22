#include "lib.h"

/* libetc root counters (rcnt) */
typedef struct {
    u_short count;
    u_short pad0;
    u_short mode;
    u_short pad1;
    u_short target;
    u_short pad2;
    u_long pad3;
} RCNT_REG;

extern volatile RCNT_REG *rcnt_reg; /* _rcnt */
extern volatile u_long *rcnt_intr_reg;   /* interrupt mask register */
extern long rcnt_intr_mask[];             /* interrupt mask bits per counter */

/* SetRCnt */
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
        if (mode & 0x10) {
            c = 0x49;
        }
        if (!(mode & 1)) {
            c |= 0x100;
        }
    } else if (i == 2) {
        if (!(mode & 1)) {
            c = 0x248;
        }
    }
    if (mode & 0x1000) {
        c |= 0x10;
    }
    rcnt_reg[i].mode = c;
    return 1;
}

/* GetRCnt */
long GetRCnt(u_long spec)
{
    int i = spec & 0xFFFF;

    if (i > 2) {
        return 0;
    }
    return rcnt_reg[i].count;
}

/* StartRCnt */
long StartRCnt(u_long spec)
{
    int i = spec & 0xFFFF;

    rcnt_intr_reg[1] |= rcnt_intr_mask[i];
    return i < 3;
}

/* StopRCnt */
long StopRCnt(u_long spec)
{
    int i = spec & 0xFFFF;

    rcnt_intr_reg[1] &= ~rcnt_intr_mask[i];
    return 1;
}

/* ResetRCnt */
long ResetRCnt(u_long spec)
{
    int i = spec & 0xFFFF;

    if (i > 2) {
        return 0;
    }
    rcnt_reg[i].count = 0;
    return 1;
}
