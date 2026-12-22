/* libspu spugetvoiceenvelope.c: current envelope of a voice */

#include "libspu/libspu_int.h"

void SpuGetVoiceEnvelope(int vNum, short *envx)
{
    *envx = (_spu_RXX->voice + vNum)->volumex;
}
