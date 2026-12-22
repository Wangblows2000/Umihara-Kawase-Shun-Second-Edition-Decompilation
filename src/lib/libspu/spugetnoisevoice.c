/* libspu spugetnoisevoice.c: voices with noise */

#include "libspu/libspu_int.h"

long SpuGetNoiseVoice(void)
{
    return _SpuGetAnyVoice(SPU_REG_NOISE, SPU_REG_NOISE + 1);
}
