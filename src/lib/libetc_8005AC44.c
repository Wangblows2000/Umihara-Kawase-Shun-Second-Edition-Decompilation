#include "lib.h"

/* libetc vsync interrupt: startIntrVSync, trapIntrVSync, setIntrVSync, memclr */

extern void (*D_8007E728[8])(void); /* VSync callbacks */
extern int D_8007E748;     /* Vcount */
extern volatile u_long *D_8007E74C; /* root counter mode register */

extern void *func_8005A504(int irq, void (*func)()); /* InterruptCallback */

void func_8005AC9C(void);
void *func_8005AD08(int ch, void (*func)(void));
void func_8005AD34(int *p, int n);

/* startIntrVSync */
void *func_8005AC44(void)
{
    *D_8007E74C = 0x100;
    D_8007E748 = 0;
    func_8005AD34((int *)D_8007E728, 8);
    func_8005A504(0, func_8005AC9C);
    return func_8005AD08;
}

/* trapIntrVSync */
void func_8005AC9C(void)
{
    int i;

    D_8007E748++;
    for (i = 0; i < 8; i++) {
        if (D_8007E728[i])
            D_8007E728[i]();
    }
}

/* setIntrVSync */
void *func_8005AD08(int ch, void (*func)(void))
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
