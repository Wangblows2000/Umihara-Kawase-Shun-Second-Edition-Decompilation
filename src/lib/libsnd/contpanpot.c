/* libsnd contpanpot.c: control change 10 (pan) */

#include "libsnd/libsnd_int.h"

void _SsContPanpot(short sep_no, short seq_no, char pan)
{
    short n = sep_no | (seq_no << 8);
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char ch = score->channel;

    _SsVmSetVol(n, score->vab_id, score->programs[ch], score->vol[ch], pan & 0xFF);
    score->panpot[ch] = pan;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
