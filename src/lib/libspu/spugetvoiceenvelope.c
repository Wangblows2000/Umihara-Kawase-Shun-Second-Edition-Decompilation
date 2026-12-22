#include "libsnd/libsnd_int.h"

/* SpuGetVoiceEnvelope */
void SpuGetVoiceEnvelope(int vNum, short *envx)
{
    *envx = (_spu_RXX->voice + vNum)->volumex;
}
