/* libsnd seqsetplay.c: common part of SsSeqPlay and SsSepPlay */

#include "libsnd/libsnd_int.h"

void _SsSeqSetPlay(short sep_no, short seq_no, char play_mode, short l_count)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;

    score->read_pos = score->start_pos;
    score->loop_pos = score->start_pos;
    score->range_start = score->start_pos;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_FINISHED;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_STOP;
    score->l_count = l_count;
    if (play_mode == SSPLAY_PLAY) {
        _ss_score[sep_no][seq_no].flags |= SEQ_PLAY;
        score->play_mode = 1;
        score->played = 0;
        _SsVmSetSeqVol(sep_no | (seq_no << 8), score->voll, score->volr, 1);
    } else if (play_mode == SSPLAY_PAUSE) {
        _ss_score[sep_no][seq_no].flags |= SEQ_PAUSE;
    }
}
