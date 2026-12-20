#include "snd_int.h"

/* SpuGetVoiceEnvelope */
void func_80063944(int vNum, short *envx)
{
    *envx = (D_8007E798->voice + vNum)->volumex;
}
