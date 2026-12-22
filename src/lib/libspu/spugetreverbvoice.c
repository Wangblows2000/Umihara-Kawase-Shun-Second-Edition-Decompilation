#include "lib.h"

long _SpuGetAnyVoice(long addr1, long addr2);

/* SpuGetReverbVoice */
long SpuGetReverbVoice(void)
{
    return _SpuGetAnyVoice(0xCC, 0xCD);
}
