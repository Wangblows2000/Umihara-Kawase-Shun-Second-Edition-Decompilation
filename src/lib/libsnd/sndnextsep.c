#include "libsnd/libsnd_int.h"

void _SsSndNextSep(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->unk20 = 1;
    score->unk21 = 0;
    _ss_score[sep_no][seq_no].flags &= ~0x100;
    _ss_score[sep_no][seq_no].flags &= ~0x8;
    _ss_score[sep_no][seq_no].flags &= ~0x2;
    _ss_score[sep_no][seq_no].flags &= ~0x4;
    _ss_score[sep_no][seq_no].flags &= ~0x200;
    score->unk14 = 1;
    score->read_pos = score->loop_pos;
    _ss_score[sep_no][seq_no].flags |= 1;
}
