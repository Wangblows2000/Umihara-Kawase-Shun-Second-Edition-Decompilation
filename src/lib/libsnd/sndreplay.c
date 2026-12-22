/* libsnd sndreplay.c: resuming and closing of sequences */

#include "libsnd/libsnd_int.h"

/* tick of a sequence with SEQ_REPLAY */
void _SsSndReplay(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->play_mode = 1;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_REPLAY;
}

/* Keys the voices of a SEQ or of the first sequence of a SEP off and frees its number.
   Clears the state of all its sequences. */
void _SsClose(short sep_no)
{
    long i;

    _SsVmSetSeqVol(sep_no, 0, 0, 1);
    _SsVmSeqKeyOff(sep_no);
    _snd_openflag &= ~(1 << sep_no);
    for (i = 0; i < _snd_seq_t_max; i++) {
        _ss_score[sep_no][i].flags = 0;
        _ss_score[sep_no][i].next_sep = -1;
        _ss_score[sep_no][i].next_seq = 0;
        _ss_score[sep_no][i].fade_vol = 0;
        _ss_score[sep_no][i].fade_done = 0;
        _ss_score[sep_no][i].fade_time = 0;
        _ss_score[sep_no][i].fade_tick = 0;
        _ss_score[sep_no][i].unused4C = 0;
        _ss_score[sep_no][i].tempo_goal = 0;
        _ss_score[sep_no][i].tempo_time = 0;
        _ss_score[sep_no][i].unusedA4 = 0;
        _ss_score[sep_no][i].tempo_step = 0;
        _ss_score[sep_no][i].voll = 0x7F;
        _ss_score[sep_no][i].volr = 0x7F;
    }
}

void SsSeqClose(short seq_no)
{
    _SsClose(seq_no);
}

void SsSepClose(short sep_no)
{
    _SsClose(sep_no);
}
