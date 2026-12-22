#include "lib.h"

/* libetc dma interrupt: startIntrDMA, trapIntrDMA, setIntrDMA, memclr */

extern void (*dma_callbacks[8])(void); /* DMA callbacks */
extern volatile u_long *dma_DICR; /* DICR */
extern volatile u_long *dma_MADR; /* DMA channel registers (MADR) */
extern char str_dma_bus_error[];           /* "DMA bus error: code=%08x\n" */
extern char str_dma_madr[];           /* "MADR[%d]=%08x\n" */

extern int printf(char *fmt, ...);            /* printf */
extern void *InterruptCallback(int irq, void (*func)()); /* InterruptCallback */

void trapIntrDMA(void);
void *setIntrDMA(int ch, void (*func)(void));
void memclr_dma(int *p, int n);

/* startIntrDMA */
void *startIntrDMA(void)
{
    memclr_dma((int *)dma_callbacks, 8);
    *dma_DICR = 0;
    InterruptCallback(3, trapIntrDMA);
    return setIntrDMA;
}

/* trapIntrDMA */
void trapIntrDMA(void)
{
    int i;
    u_long mask;

    while ((mask = (*dma_DICR >> 24) & 0x7f) != 0) {
        for (i = 0; mask && i < 7; i++, mask >>= 1) {
            if (mask & 1) {
                *dma_DICR &= (1 << (i + 24)) | 0xffffff;
                if (dma_callbacks[i])
                    dma_callbacks[i]();
            }
        }
    }
    if ((*dma_DICR & 0xff000000) == 0x80000000 || (*dma_DICR & 0x8000)) {
        printf(str_dma_bus_error, *dma_DICR);
        for (i = 0; i < 7; i++)
            printf(str_dma_madr, i, dma_MADR[i * 4]);
    }
}

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005AD64", str_dma_bus_error);

INCLUDE_RODATA("asm/nonmatchings/lib/libetc_8005AD64", str_dma_madr);

/* setIntrDMA */
/* setIntrDMA: only delay slots differ: the original fills the first beq and
   the j with `move v0,a3` taken from the return path (as GCC 2.8 reorg does);
   2.7.2 leaves the beq slot empty */
void *setIntrDMA(int ch, void (*func)(void))
{
    void (*old)(void) = dma_callbacks[ch];

    if (func == old)
        return old;
    if (func) {
        dma_callbacks[ch] = func;
        *dma_DICR = (*dma_DICR & 0xffffff) | 0x800000 | (1 << (ch + 16));
    } else {
        dma_callbacks[ch] = 0;
        *dma_DICR = ((*dma_DICR & 0xffffff) | 0x800000) & ~(1 << (ch + 16));
    }
    return old;
}

/* memclr */
void memclr_dma(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}
