/* libsnd contbankchange.c: bank select: the VAB of the sequence */

#include "libsnd/libsnd_int.h"

void _SsContBankChange(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char *p = score->read_pos;

    score->vab_id = *p;
    score->read_pos = p + 1;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
