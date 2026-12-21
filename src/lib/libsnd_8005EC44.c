#include "snd_int.h"

void func_800662E4(short seq_sep_no, short vab_id, short prog, u_short voll, short volr);

/* _SsContPanpot */
void func_8005EC44(short sep_no, short seq_no, char pan)
{
    short n = sep_no | (seq_no << 8);
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char ch = score->channel;

    func_800662E4(n, score->vab_id, score->programs[ch], score->vol[ch], pan & 0xFF);
    score->panpot[ch] = pan;
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
