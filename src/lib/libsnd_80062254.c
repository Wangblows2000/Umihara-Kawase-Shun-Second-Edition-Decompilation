#include "snd_int.h"

extern SpuReverbAttr D_800BC840;
void SpuSetReverbModeParam(SpuReverbAttr *attr);

/* SsUtSetReverbDelay */
void SsUtSetReverbDelay(short delay)
{
    D_800BC840.mask = 8;
    D_800BC840.delay = delay;
    SpuSetReverbModeParam(&D_800BC840);
}
