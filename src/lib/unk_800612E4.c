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

extern volatile RCNT_REG *D_8007EE2C; /* _rcnt */
extern volatile u_long *D_8007EE28;   /* interrupt mask register */
extern long D_8007EE30[];             /* interrupt mask bits per counter */

/* SetRCnt */
long func_800612E4(u_long spec, u_short target, long mode)
{
    int i = spec & 0xFFFF;
    long c = 0x48;

    if (i > 2) {
        return 0;
    }
    D_8007EE2C[i].mode = 0;
    D_8007EE2C[i].target = target;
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
    D_8007EE2C[i].mode = c;
    return 1;
}

/* GetRCnt */
long func_80061380(u_long spec)
{
    int i = spec & 0xFFFF;

    if (i > 2) {
        return 0;
    }
    return D_8007EE2C[i].count;
}

/* StartRCnt */
long func_800613B8(u_long spec)
{
    int i = spec & 0xFFFF;

    D_8007EE28[1] |= D_8007EE30[i];
    return i < 3;
}

/* StopRCnt */
long func_800613E8(u_long spec)
{
    int i = spec & 0xFFFF;

    D_8007EE28[1] &= ~D_8007EE30[i];
    return 1;
}

/* ResetRCnt */
long func_8006141C(u_long spec)
{
    int i = spec & 0xFFFF;

    if (i > 2) {
        return 0;
    }
    D_8007EE2C[i].count = 0;
    return 1;
}
