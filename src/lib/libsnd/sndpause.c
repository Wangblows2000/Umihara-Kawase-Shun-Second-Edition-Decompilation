/* libsnd sndpause.c: tick of a sequence with SEQ_PAUSE: keys its voices off */

#include "libsnd/libsnd_int.h"

void _SsSndPause(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    _SsVmSeqKeyOff(sep_no | (seq_no << 8));
    score->play_mode = 0;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_PAUSE;
}
