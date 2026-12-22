#include "lib.h"

/* libetc vsync interrupt: startIntrVSync, trapIntrVSync, setIntrVSync, memclr */

extern void (*vsync_callbacks[8])(void); /* VSync callbacks */
extern int Vcount;     /* Vcount */
extern volatile u_long *vsync_RCNT1_mode; /* root counter mode register */

extern void *InterruptCallback(int irq, void (*func)()); /* InterruptCallback */

void trapIntrVSync(void);
void *setIntrVSync(int ch, void (*func)(void));
void memclr_vsync(int *p, int n);

/* startIntrVSync */
void *startIntrVSync(void)
{
    *vsync_RCNT1_mode = 0x100;
    Vcount = 0;
    memclr_vsync((int *)vsync_callbacks, 8);
    InterruptCallback(0, trapIntrVSync);
    return setIntrVSync;
}

/* trapIntrVSync */
void trapIntrVSync(void)
{
    int i;

    Vcount++;
    for (i = 0; i < 8; i++) {
        if (vsync_callbacks[i])
            vsync_callbacks[i]();
    }
}

/* setIntrVSync */
void *setIntrVSync(int ch, void (*func)(void))
{
    void (*old)(void) = vsync_callbacks[ch];

    if (func != old)
        vsync_callbacks[ch] = func;
    return old;
}

/* memclr */
void memclr_vsync(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}
