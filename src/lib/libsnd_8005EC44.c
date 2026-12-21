#include "snd_int.h"

void func_800662E4(short seq_sep_no, short vab_id, short prog, u_short voll, short volr);

/* _SsContPanpot; 19 diffs, scheduling only: the original computes the sep|seq<<8 argument first and the (u_char)pan stack argument last */
#ifdef NON_MATCHING
void func_8005EC44(short sep_no, short seq_no, char pan)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char ch = score->channel;

    func_800662E4(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], score->vol[ch], (u_char)pan);
    score->panpot[ch] = pan;
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005EC44", func_8005EC44);
#endif
