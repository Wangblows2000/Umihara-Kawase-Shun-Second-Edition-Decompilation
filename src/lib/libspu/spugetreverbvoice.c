/* libspu spugetreverbvoice.c: voices with reverb */

#include "libspu/libspu_int.h"

long SpuGetReverbVoice(void)
{
    return _SpuGetAnyVoice(SPU_REG_REV_ON, SPU_REG_REV_ON + 1);
}
