#include "libsnd/libsnd_int.h"

long _SsVmSetVol(short seq_sep_no, short vab_id, short prog, u_short vol, u_short pan);

/* _SsContMainVol */
void _SsContMainVol(short sep_no, short seq_no, char vol)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char ch = score->channel;

    _SsVmSetVol(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], (u_char)vol, score->panpot[ch]);
    score->vol[ch] = (u_char)vol;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
