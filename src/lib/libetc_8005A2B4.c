#include "lib.h"

/* libetc vsync.c: VSync, v_wait (+ ChangeClearRCnt BIOS stub) */

extern volatile u_long *D_8007D610; /* GPU_STATUS */
extern volatile u_long *D_8007D614; /* RCNT1 count */
extern volatile int D_8007D618;     /* Hcount */
extern volatile int D_8007D61C;     /* last Vcount */
extern volatile int D_8007E748;     /* Vcount */
extern char D_8001143C[];           /* "VSync: timeout\n" */

extern void func_80057D04(char *s);              /* puts */
extern int func_80051584(int val);              /* ChangeClearPad */
extern int func_8005A4C4(int rcnt, int flag);   /* ChangeClearRCnt */

void func_8005A42C(int count, int timeout);

/* VSync */
int func_8005A2B4(int mode)
{
    volatile u_long rcnt;
    u_long stat;
    int hcnt;

    stat = *D_8007D610;
    do {
        rcnt = *D_8007D614;
    } while (rcnt != *D_8007D614);
    hcnt = (rcnt - D_8007D618) & 0xffff;
    if (mode < 0)
        return D_8007E748;
    if (mode != 1) {
        func_8005A42C(mode > 0 ? D_8007D61C + (mode - 1) : D_8007D61C, mode > 0 ? mode - 1 : 0);
        stat = *D_8007D610;
        func_8005A42C(D_8007E748 + 1, 1);
        if (stat & 0x400000) {
            while (((stat ^ *D_8007D610) & 0x80000000) == 0)
                ;
        }
        D_8007D61C = D_8007E748;
        do {
            D_8007D618 = *D_8007D614;
        } while (D_8007D618 != *D_8007D614);
    }
    return hcnt;
}

/* v_wait */
void func_8005A42C(int count, int timeout)
{
    volatile int t = timeout << 15;

    while (D_8007E748 < count) {
        if (--t == -1) {
            func_80057D04(D_8001143C);
            func_80051584(0);
            func_8005A4C4(3, 0);
            return;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A2B4", D_8001143C);

INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005A2B4", func_8005A4C4);
