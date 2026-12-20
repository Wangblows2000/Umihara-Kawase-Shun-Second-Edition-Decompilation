#include "lib.h"

long func_800635C4(long on_off, long voice_bit, long addr1, long addr2);

/* SpuSetNoiseVoice */
long func_80063594(long on_off, long voice_bit)
{
    return func_800635C4(on_off, voice_bit, 0xCA, 0xCB);
}
