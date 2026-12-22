/* libsnd seqstop.c: SsSeqStop, SsSepStop */

#include "libsnd/libsnd_int.h"

/* Stops a sequence, keys its voices off and goes back to its start */
void _SsSndStop(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;
    long i;

    _ss_score[sep_no][seq_no].flags &= ~SEQ_PLAY;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_PAUSE;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_REPLAY;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_RANGE;
    _ss_score[sep_no][seq_no].flags |= SEQ_STOP;
    _SsVmSeqKeyOff(sep_no | (seq_no << 8));
    _SsVmDamperOff();
    score->play_mode = 0;
    score->total_delta = 0;
    score->loop_count_wait = 0;
    score->rpn1 = 0;
    score->rpn2 = 0;
    score->rpn_cnt = 0;
    score->nrpn1 = 0;
    score->nrpn2 = 0;
    score->nrpn_cnt = 0;
    score->channel = 0;
    score->played = 0;
    score->loop_count_wait = 0;
    score->loop_count = 0;
    score->loop_active = 0;
    score->run_status = 0;
    score->delta_value = score->delta0;
    score->tempo = score->tempo0;
    score->tick_num = score->tick_num0;
    score->read_pos = score->start_pos;
    score->loop_pos = score->start_pos;
    for (i = 0; i < 16; i++) {
        score->programs[i] = i;
        score->panpot[i] = 64;
        score->vol[i] = 127;
    }
    score->cur_voll = 0x7F;
    score->cur_volr = 0x7F;
}

void SsSeqStop(short seq_no)
{
    _SsSndStop(seq_no, 0);
}

void SsSepStop(short sep_no, short seq_no)
{
    _SsSndStop(sep_no, seq_no);
}
