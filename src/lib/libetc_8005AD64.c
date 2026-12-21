#include "lib.h"

/* libetc dma interrupt: startIntrDMA, trapIntrDMA, setIntrDMA, memclr */

extern void (*D_8007E75C[8])(void); /* DMA callbacks */
extern volatile u_long *D_8007E758; /* DICR */
extern volatile u_long *D_8007E77C; /* DMA channel registers (MADR) */
extern char D_800114BC[];           /* "DMA bus error: code=%08x\n" */
extern char D_800114D8[];           /* "MADR[%d]=%08x\n" */

extern int func_80050974(char *fmt, ...);            /* printf */
extern void *func_8005A504(int irq, void (*func)()); /* InterruptCallback */

void func_8005ADB0(void);
void *func_8005AF30(int ch, void (*func)(void));
void func_8005AFDC(int *p, int n);

/* startIntrDMA */
void *func_8005AD64(void)
{
    func_8005AFDC((int *)D_8007E75C, 8);
    *D_8007E758 = 0;
    func_8005A504(3, func_8005ADB0);
    return func_8005AF30;
}

/* trapIntrDMA */
void func_8005ADB0(void)
{
    int i;
    u_long mask;

    while ((mask = (*D_8007E758 >> 24) & 0x7f) != 0) {
        for (i = 0; mask && i < 7; i++, mask >>= 1) {
            if (mask & 1) {
                *D_8007E758 &= (1 << (i + 24)) | 0xffffff;
                if (D_8007E75C[i])
                    D_8007E75C[i]();
            }
        }
    }
    if ((*D_8007E758 & 0xff000000) == 0x80000000 || (*D_8007E758 & 0x8000)) {
        func_80050974(D_800114BC, *D_8007E758);
        for (i = 0; i < 7; i++)
            func_80050974(D_800114D8, i, D_8007E77C[i * 4]);
    }
}

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005AD64", D_800114BC);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005AD64", D_800114D8);

/* setIntrDMA */
#ifdef NON_MATCHING
/* setIntrDMA: only delay slots differ: the original fills the first beq and
   the j with `move v0,a3` taken from the return path (as GCC 2.8 reorg does);
   2.7.2 leaves the beq slot empty */
void *func_8005AF30(int ch, void (*func)(void))
{
    void (*old)(void) = D_8007E75C[ch];

    if (func == old)
        return old;
    if (func) {
        D_8007E75C[ch] = func;
        *D_8007E758 = (*D_8007E758 & 0xffffff) | 0x800000 | (1 << (ch + 16));
    } else {
        D_8007E75C[ch] = 0;
        *D_8007E758 = ((*D_8007E758 & 0xffffff) | 0x800000) & ~(1 << (ch + 16));
    }
    return old;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libetc_8005AD64", func_8005AF30);
#endif

/* memclr */
void func_8005AFDC(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}
