/* libspu s_dcb.c: function at the end of a DMA transfer to or from the SPU */

#include "libspu/libspu_int.h"
#include "psyq/libetc.h"

void _SpuDataCallback(void (*func)())
{
    DMACallback(DMA_SPU, func);
}
