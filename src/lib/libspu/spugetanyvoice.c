#include "libsnd/libsnd_int.h"

/* _SpuGetAnyVoice */
long _SpuGetAnyVoice(long word_idx1, long word_idx2)
{
    return ((((volatile u_short *)_spu_RXX)[word_idx2] & 0xFF) << 16) | ((volatile u_short *)_spu_RXX)[word_idx1];
}

long _SpuSetAnyVoice(long on_off, long voice_bit, long addr1, long addr2);

/* SpuSetReverbVoice */
long SpuSetReverbVoice(long on_off, long voice_bit)
{
    return _SpuSetAnyVoice(on_off, voice_bit, 0xCC, 0xCD);
}
