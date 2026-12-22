#include "snd_int.h"

long func_800662E4(short seq_sep_no, short vab_id, short prog, u_short vol, u_short pan);

/* _SsContMainVol */
void _SsContMainVol(short sep_no, short seq_no, char vol)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char ch = score->channel;

    func_800662E4(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], (u_char)vol, score->panpot[ch]);
    score->vol[ch] = (u_char)vol;
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
