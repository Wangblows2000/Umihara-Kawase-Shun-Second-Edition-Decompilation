#include "snd_int.h"

/* SpuSetNoiseClock */
#ifdef NON_MATCHING
long func_80065094(long n)
{
    long clock;

    clock = n >= 0 ? n : 0;
    if (clock > 0x3F)
        clock = 0x3F;
    D_8007E798->spucnt = (D_8007E798->spucnt & 0xC0FF) | ((clock & 0x3F) << 8);
    return clock;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/unk_80065094", func_80065094);
#endif
