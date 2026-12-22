#include "lib.h"

void *DMACallback(int dma, void (*func)());

/* _SpuDataCallback */
void _SpuDataCallback(void (*func)())
{
    DMACallback(4, func);
}
