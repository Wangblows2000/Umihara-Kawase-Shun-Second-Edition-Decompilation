/* libsnd contexternal.c: control change 91 (external effect depth): reverb depth */

#include "libsnd/libsnd_int.h"

void _SsContExternal(short sep_no, short seq_no, u_char depth)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    SsUtSetReverbDepth(depth, depth);
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
