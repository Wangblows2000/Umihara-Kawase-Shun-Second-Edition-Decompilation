#include "snd_int.h"

/* SpuGetVoiceEnvelope */
void SpuGetVoiceEnvelope(int vNum, short *envx)
{
    *envx = (D_8007E798->voice + vNum)->volumex;
}
