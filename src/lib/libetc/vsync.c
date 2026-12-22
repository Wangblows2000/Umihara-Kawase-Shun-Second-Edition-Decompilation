/* libetc vsync.c: VSync, and ChangeClearRCnt of libapi */

#include "lib.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"
#include "psyq/stdio.h"

extern volatile u_long *vsync_GPU_STATUS; /* registers */
extern volatile u_long *vsync_RCNT1;
extern volatile int Hcount;      /* horizontal blanks ... */
extern volatile int Vcount_last; /* ... and vertical blanks at the last VSync that waited */
extern volatile int Vcount;      /* vertical blanks */

void v_wait(int count, int timeout);

/* mode 0: waits for the next vertical blank, n > 1: until n blanks after the last
   VSync, 1: does not wait. Returns the horizontal blanks since the last call
   that waited. mode < 0: only returns the number of vertical blanks. */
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
        if (stat & 0x400000) { /* interlace: wait for the other field */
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

/* waits until Vcount is count; timeout in vertical blanks */
void v_wait(int count, int timeout)
{
    volatile int t = timeout << 15;

    while (Vcount < count) {
        if (--t == -1) {
            puts("VSync: timeout\n");
            ChangeClearPad(0);
            ChangeClearRCnt(3, 0);
            return;
        }
    }
}

/* flag 1: the kernel clears the interrupt of the counter itself */
BIOS_CALL(ChangeClearRCnt, BIOS_C0, 0x0A);
