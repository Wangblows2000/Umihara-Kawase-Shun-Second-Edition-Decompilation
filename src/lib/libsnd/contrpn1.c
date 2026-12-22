/* libsnd contrpn1.c: control change 100 (low byte of the RPN) */

#include "libsnd/libsnd_int.h"

void _SsContRpn1(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->rpn1 = data;
    score->rpn_cnt++;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
