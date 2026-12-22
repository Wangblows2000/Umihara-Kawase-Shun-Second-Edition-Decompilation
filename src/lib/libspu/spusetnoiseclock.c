#include "libsnd/libsnd_int.h"

/* SpuSetNoiseClock */
long SpuSetNoiseClock(long n)
{
    long clock;

    if (n < 0)
        clock = 0;
    else if (n > 0x3F)
        clock = 0x3F;
    else
        clock = n;
    _spu_RXX->spucnt = (_spu_RXX->spucnt & 0xC0FF) | ((clock & 0x3F) << 8);
    return clock;
}
