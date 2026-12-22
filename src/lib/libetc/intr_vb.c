/* libetc intr_vb.c: vertical blank interrupt */

#include "lib.h"
#include "libetc/libetc_int.h"
#include "psyq/libetc.h"

extern void (*vsync_callbacks[8])(void);  /* 4: VSyncCallback */
extern int Vcount;                        /* number of vertical blanks */
extern volatile u_long *vsync_RCNT1_mode; /* register */

void trapIntrVSync(void);
void *setIntrVSync(int ch, void (*func)(void));
void memclr_vsync(int *p, int n);

void *startIntrVSync(void)
{
    *vsync_RCNT1_mode = 0x100; /* counts horizontal blanks */
    Vcount = 0;
    memclr_vsync((int *)vsync_callbacks, 8);
    InterruptCallback(INT_VBLANK, trapIntrVSync);
    return setIntrVSync;
}

void trapIntrVSync(void)
{
    int i;

    Vcount++;
    for (i = 0; i < 8; i++) {
        if (vsync_callbacks[i])
            vsync_callbacks[i]();
    }
}

void *setIntrVSync(int ch, void (*func)(void))
{
    void (*old)(void) = vsync_callbacks[ch];

    if (func != old)
        vsync_callbacks[ch] = func;
    return old;
}

void memclr_vsync(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}
