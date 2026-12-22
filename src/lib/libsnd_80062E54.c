#include "snd_int.h"

extern SpuReverbAttr D_800BC840;
void SpuSetReverbModeParam(SpuReverbAttr *attr);

/* SsUtSetReverbFeedback */
void SsUtSetReverbFeedback(short feedback)
{
    D_800BC840.mask = 0x10;
    D_800BC840.feedback = feedback;
    SpuSetReverbModeParam(&D_800BC840);
}
