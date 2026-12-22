/* libsnd midiprogramchange.c: program change event */

#include "libsnd/libsnd_int.h"

void _SsSetProgramChange(short sep_no, short seq_no, u_char prog)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->programs[score->channel] = prog;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
