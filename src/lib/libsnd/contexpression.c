#include "libsnd/libsnd_int.h"

long _SsVmSetVol(short seq_sep_no, short vab_id, short prog, u_short vol, u_short pan);
void _SsVmSetProgVol(short vab_id, short prog, u_char data);

/* _SsContExpression */
void _SsContExpression(sep_no, seq_no, data)
short sep_no;
short seq_no;
u_char data;
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char ch = score->channel;

    _SsVmSetProgVol(score->vab_id, score->programs[ch], data);
    _SsVmSetVol(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], score->vol[ch], score->panpot[ch]);
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
