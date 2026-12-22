/* libsnd contrpn2.c: control change 101 (high byte of the RPN) */

#include "libsnd/libsnd_int.h"

void _SsContRpn2(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->rpn2 = data;
    score->rpn_cnt++;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
