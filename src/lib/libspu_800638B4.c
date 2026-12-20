#include "snd_int.h"

/* _SpuGetAnyVoice */
long func_800638B4(long word_idx1, long word_idx2)
{
    return ((((volatile u_short *)D_8007E798)[word_idx2] & 0xFF) << 16) | ((volatile u_short *)D_8007E798)[word_idx1];
}

long func_800635C4(long on_off, long voice_bit, long addr1, long addr2);

/* SpuSetReverbVoice */
long func_800638E4(long on_off, long voice_bit)
{
    return func_800635C4(on_off, voice_bit, 0xCC, 0xCD);
}
