/* libsnd contmainvol.c: control change 7 (main volume) */

#include "libsnd/libsnd_int.h"

void _SsContMainVol(short sep_no, short seq_no, char vol)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char ch = score->channel;

    _SsVmSetVol(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], (u_char)vol, score->panpot[ch]);
    score->vol[ch] = (u_char)vol;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
