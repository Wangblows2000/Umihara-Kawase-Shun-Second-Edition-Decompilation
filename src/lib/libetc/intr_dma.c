/* libetc intr_dma.c: DMA interrupts */

#include "lib.h"
#include "libetc/libetc_int.h"
#include "psyq/libetc.h"
#include "psyq/stdio.h"

extern void (*dma_callbacks[8])(void); /* by channel */
extern volatile u_long *dma_DICR;      /* registers */
extern volatile u_long *dma_MADR;      /* channel 0, 4 words for each channel */

void trapIntrDMA(void);
void *setIntrDMA(int ch, void (*func)(void));
void memclr_dma(int *p, int n);

void *startIntrDMA(void)
{
    memclr_dma((int *)dma_callbacks, 8);
    *dma_DICR = 0;
    InterruptCallback(INT_DMA, trapIntrDMA);
    return setIntrDMA;
}

/* DMA interrupt: calls the functions of the channels that have ended */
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
        printf("DMA bus error: code=%08x\n", *dma_DICR);
        for (i = 0; i < 7; i++)
            printf("MADR[%d]=%08x\n", i, dma_MADR[i * 4]);
    }
}

/* sets the function of a channel, 0 switches its interrupt off; returns the old one */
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

void memclr_dma(int *p, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}
