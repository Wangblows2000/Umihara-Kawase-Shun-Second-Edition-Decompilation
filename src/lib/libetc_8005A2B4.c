#include "lib.h"

/* libetc vsync.c: VSync, v_wait (+ ChangeClearRCnt BIOS stub) */

extern volatile u_long *vsync_GPU_STATUS; /* GPU_STATUS */
extern volatile u_long *vsync_RCNT1; /* RCNT1 count */
extern volatile int Hcount;     /* Hcount */
extern volatile int Vcount_last;     /* last Vcount */
extern volatile int Vcount;     /* Vcount */
extern char str_VSync_timeout[];           /* "VSync: timeout\n" */

extern void puts(char *s);              /* puts */
extern int ChangeClearPad(int val);              /* ChangeClearPad */
extern int ChangeClearRCnt(int rcnt, int flag);   /* ChangeClearRCnt */

void v_wait(int count, int timeout);

/* VSync */
int VSync(int mode)
{
    volatile u_long rcnt;
    u_long stat;
    int hcnt;

    stat = *vsync_GPU_STATUS;
    do {
        rcnt = *vsync_RCNT1;
    } while (rcnt != *vsync_RCNT1);
    hcnt = (rcnt - Hcount) & 0xffff;
    if (mode < 0)
        return Vcount;
    if (mode != 1) {
        v_wait(mode > 0 ? Vcount_last + (mode - 1) : Vcount_last, mode > 0 ? mode - 1 : 0);
        stat = *vsync_GPU_STATUS;
        v_wait(Vcount + 1, 1);
        if (stat & 0x400000) {
            while (((stat ^ *vsync_GPU_STATUS) & 0x80000000) == 0)
                ;
        }
        Vcount_last = Vcount;
        do {
            Hcount = *vsync_RCNT1;
        } while (Hcount != *vsync_RCNT1);
    }
    return hcnt;
}

/* v_wait */
void v_wait(int count, int timeout)
{
    volatile int t = timeout << 15;

    while (Vcount < count) {
        if (--t == -1) {
            puts(str_VSync_timeout);
            ChangeClearPad(0);
            ChangeClearRCnt(3, 0);
            return;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005A2B4", str_VSync_timeout);

BIOS_CALL(ChangeClearRCnt, BIOS_C0, 0x0A); /* ChangeClearRCnt */
