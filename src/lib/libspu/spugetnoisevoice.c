#include "lib.h"

long _SpuGetAnyVoice(long addr1, long addr2);

/* SpuGetNoiseVoice */
long SpuGetNoiseVoice(void)
{
    return _SpuGetAnyVoice(0xCA, 0xCB);
}
