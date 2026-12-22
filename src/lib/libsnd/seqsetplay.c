#include "libsnd/libsnd_int.h"

short _SsVmSetSeqVol(short seq_sep_no, u_short voll, u_short volr, short flag); /* _SsVmSetSeqVol */

/* _SsSndSetPlay? (sep, seq, play_mode, l_count) */
void _SsSeqSetPlay(short sep_no, short seq_no, char play_mode, char l_count)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;

    score->read_pos = score->loop_pos;
    score->unk08 = score->loop_pos;
    score->unk0C = score->loop_pos;
    _ss_score[sep_no][seq_no].flags &= ~0x200;
    _ss_score[sep_no][seq_no].flags &= ~4;
    score->unk20 = l_count;
    if (play_mode == 1) {
        _ss_score[sep_no][seq_no].flags |= 1;
        score->unk14 = 1;
        score->unk21 = 0;
        _SsVmSetSeqVol(sep_no | (seq_no << 8), score->voll, score->volr, 1);
    } else if (play_mode == 0) {
        _ss_score[sep_no][seq_no].flags |= 2;
    }
}
