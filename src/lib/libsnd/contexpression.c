/* libsnd contexpression.c: control change 11 (expression): volume of the program */

#include "libsnd/libsnd_int.h"

void _SsContExpression(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char ch = score->channel;

    _SsVmSetProgVol(score->vab_id, score->programs[ch], data);
    _SsVmSetVol(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], score->vol[ch], score->panpot[ch]);
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
