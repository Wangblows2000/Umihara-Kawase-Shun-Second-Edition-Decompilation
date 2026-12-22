#include "lib.h"

/* libetc vsync interrupt: startIntrVSync, trapIntrVSync, setIntrVSync, memclr */

extern void (*D_8007E728[8])(void); /* VSync callbacks */
extern int D_8007E748;     /* Vcount */
extern volatile u_long *D_8007E74C; /* root counter mode register */

extern void *InterruptCallback(int irq, void (*func)()); /* InterruptCallback */

void trapIntrVSync(void);
void *setIntrVSync(int ch, void (*func)(void));
void func_8005AD34(int *p, int n);

/* startIntrVSync */
void *startIntrVSync(void)
{
    *D_8007E74C = 0x100;
    D_8007E748 = 0;
    func_8005AD34((int *)D_8007E728, 8);
    InterruptCallback(0, trapIntrVSync);
    return setIntrVSync;
}

/* trapIntrVSync */
void trapIntrVSync(void)
{
    int i;

    D_8007E748++;
    for (i = 0; i < 8; i++) {
        if (D_8007E728[i])
            D_8007E728[i]();
    }
}

/* setIntrVSync */
void *setIntrVSync(int ch, void (*func)(void))
{
    void (*old)(void) = D_8007E728[ch];

    if (func != old)
        D_8007E728[ch] = func;
    return old;
}

/* memclr */
void func_8005AD34(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}
