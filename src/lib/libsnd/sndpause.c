#include "libsnd/libsnd_int.h"

void _SsVmSeqKeyOff(short seq_sep_no);

void _SsSndPause(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    _SsVmSeqKeyOff(sep_no | (seq_no << 8));
    score->unk14 = 0;
    _ss_score[sep_no][seq_no].flags &= ~2;
}
