#include "snd_int.h"

void SsUtSetReverbDepth(short l, short r); /* SsUtSetReverbDepth */

/* _SsSndSetReverbDepth? */
void _SsContExternal(short seq_no, short sep_no, u_char depth)
{
    SEQ_STRUCT *score = D_800BB870[seq_no] + sep_no;

    SsUtSetReverbDepth(depth, depth);
    score->delta_value = func_8005DB84(seq_no, sep_no);
}
