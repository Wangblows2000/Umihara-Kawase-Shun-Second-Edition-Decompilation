#include "libsnd/libsnd_int.h"

void SsUtSetReverbDepth(short l, short r); /* SsUtSetReverbDepth */

/* _SsSndSetReverbDepth? */
void _SsContExternal(short seq_no, short sep_no, u_char depth)
{
    SEQ_STRUCT *score = _ss_score[seq_no] + sep_no;

    SsUtSetReverbDepth(depth, depth);
    score->delta_value = _SsReadDeltaValue(seq_no, sep_no);
}
