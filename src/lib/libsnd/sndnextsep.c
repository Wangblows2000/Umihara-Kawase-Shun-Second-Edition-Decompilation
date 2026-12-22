/* libsnd sndnextsep.c: starts the sequence that follows a finished one */

#include "libsnd/libsnd_int.h"

void _SsSndNextSep(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->l_count = 1;
    score->played = 0;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_UNK100;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_REPLAY;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_PAUSE;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_STOP;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_FINISHED;
    score->play_mode = 1;
    score->read_pos = score->start_pos;
    _ss_score[sep_no][seq_no].flags |= SEQ_PLAY;
}
