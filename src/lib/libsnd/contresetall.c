/* libsnd contresetall.c: control change 121 (reset all controllers) */

#include "libsnd/libsnd_int.h"

void _SsContResetAll(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    int ch;

    SsUtReverbOff();
    _SsVmDamperOff();
    ch = score->channel;
    score->programs[ch] = ch;
    score->rpn1 = 0;
    score->rpn2 = 0;
    score->vol[score->channel] = 0x7F;
    score->panpot[score->channel] = 0x40;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
