#include "lib.h"

long _SpuSetAnyVoice(long on_off, long voice_bit, long addr1, long addr2);

/* SpuSetNoiseVoice */
long SpuSetNoiseVoice(long on_off, long voice_bit)
{
    return _SpuSetAnyVoice(on_off, voice_bit, 0xCA, 0xCB);
}
