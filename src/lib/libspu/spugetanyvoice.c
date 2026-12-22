/* libspu spugetanyvoice.c: _SpuGetAnyVoice, SpuSetReverbVoice */

#include "libspu/libspu_int.h"

/* the bits of the 24 voices in a pair of registers */
long _SpuGetAnyVoice(long idx1, long idx2)
{
    return ((SPU_REG(idx2) & 0xFF) << 16) | SPU_REG(idx1);
}

/* on_off: SPU_ON, SPU_OFF or SPU_BIT; returns the voices with reverb */
long SpuSetReverbVoice(long on_off, long voice_bit)
{
    return _SpuSetAnyVoice(on_off, voice_bit, SPU_REG_REV_ON, SPU_REG_REV_ON + 1);
}
