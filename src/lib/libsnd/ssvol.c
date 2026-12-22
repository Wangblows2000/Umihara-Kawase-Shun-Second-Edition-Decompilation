/* libsnd ssvol.c: volume of sequences */

#include "libsnd/libsnd_int.h"

/* not called: SsSepSetVol has the same code */
void _SsSndSetVol(short sep_no, short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    if (score->flags != SEQ_PLAY) {
        score->voll = voll;
        score->volr = volr;
    } else {
        _SsVmSetSeqVol(sep_no | (seq_no << 8), voll, volr, 1);
    }
}

void SsSeqSetVol(short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = _ss_score[seq_no];

    if (score->flags != SEQ_PLAY) {
        score->voll = voll;
        score->volr = volr;
    } else {
        _SsVmSetSeqVol(seq_no, voll, volr, 1);
    }
}

void SsSepSetVol(short sep_no, short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    if (score->flags != SEQ_PLAY) {
        score->voll = voll;
        score->volr = volr;
    } else {
        _SsVmSetSeqVol(sep_no | (seq_no << 8), voll, volr, 1);
    }
}

void SsSeqGetVol(short sep_no, short seq_no, short *voll, short *volr)
{
    _SsVmGetSeqVol(sep_no | (seq_no << 8), voll, volr);
}
