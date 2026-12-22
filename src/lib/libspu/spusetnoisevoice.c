/* libspu spusetnoisevoice.c: noise of voices; on_off: SPU_ON, SPU_OFF or SPU_BIT */

#include "libspu/libspu_int.h"

long SpuSetNoiseVoice(long on_off, long voice_bit)
{
    return _SpuSetAnyVoice(on_off, voice_bit, SPU_REG_NOISE, SPU_REG_NOISE + 1);
}
