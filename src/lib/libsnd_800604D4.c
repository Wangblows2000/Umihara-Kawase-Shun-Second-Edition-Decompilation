#include "snd_int.h"

/* _SsSetProgramChange */
void _SsSetProgramChange(short sep_no, short seq_no, u_char prog)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    score->programs[score->channel] = prog;
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
