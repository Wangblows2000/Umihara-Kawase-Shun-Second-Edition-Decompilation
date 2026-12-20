#include "snd_int.h"

void func_80062C44(short l, short r); /* SsUtSetReverbDepth */

/* _SsSndSetReverbDepth? */
void func_8005EEB4(short seq_no, short sep_no, u_char depth)
{
    SEQ_STRUCT *score = D_800BB870[seq_no] + sep_no;

    func_80062C44(depth, depth);
    score->delta_value = func_8005DB84(seq_no, sep_no);
}
