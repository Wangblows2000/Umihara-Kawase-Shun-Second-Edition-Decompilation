#include "libsnd/libsnd_int.h"

void _SsVmSetSeqVol(short seq_sep_no, u_short voll, u_short volr, short mode); /* _SsVmSetSeqVol */

/* _SsSndSetVol */
void _SsSndSetVol(short sep_no, short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        _SsVmSetSeqVol(sep_no | (seq_no << 8), voll, volr, 1);
    }
}

/* SsSeqSetVol */
void SsSeqSetVol(short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = _ss_score[seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        _SsVmSetSeqVol(seq_no, voll, volr, 1);
    }
}

/* same body as _SsSndSetVol */
void SsSepSetVol(short sep_no, short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        _SsVmSetSeqVol(sep_no | (seq_no << 8), voll, volr, 1);
    }
}

void _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr); /* _SsVmGetSeqVol */

/* SsSeqGetVol */
void SsSeqGetVol(short sep_no, short seq_no, short *voll, short *volr)
{
    _SsVmGetSeqVol(sep_no | (seq_no << 8), voll, volr);
}
