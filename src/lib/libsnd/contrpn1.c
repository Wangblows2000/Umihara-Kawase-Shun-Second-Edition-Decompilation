#include "libsnd/libsnd_int.h"

/* _SsContRpn1 */
void _SsContRpn1(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->unk18 = data;
    score->unk1E++;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
