/* libspu spusetnoiseclock.c: clock of the noise generator, 0-63 */

#include "libspu/libspu_int.h"

long SpuSetNoiseClock(long n)
{
    long clock;

    if (n < 0)
        clock = 0;
    else if (n > 0x3F)
        clock = 0x3F;
    else
        clock = n;
    _spu_RXX->spucnt = (_spu_RXX->spucnt & ~SPU_CNT_NOISE_CLOCK) | ((clock & 0x3F) << 8);
    return clock;
}
