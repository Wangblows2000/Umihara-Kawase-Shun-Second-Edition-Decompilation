#include "libsnd/libsnd_int.h"

/* _SsContRpn2 */
void _SsContRpn2(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->unk19 = data;
    score->unk1E++;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
