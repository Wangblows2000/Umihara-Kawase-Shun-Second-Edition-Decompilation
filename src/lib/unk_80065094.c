#include "snd_int.h"

/* SpuSetNoiseClock */
long func_80065094(long n)
{
    long clock;

    if (n < 0)
        clock = 0;
    else if (n > 0x3F)
        clock = 0x3F;
    else
        clock = n;
    D_8007E798->spucnt = (D_8007E798->spucnt & 0xC0FF) | ((clock & 0x3F) << 8);
    return clock;
}
