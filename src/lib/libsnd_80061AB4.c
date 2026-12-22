#include "snd_int.h"

void func_80065B04(short seq_sep_no, u_short voll, u_short volr, short mode); /* _SsVmSetSeqVol */

/* SsSepSetVol */
void SsSepSetVol(short sep_no, short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        func_80065B04(sep_no | (seq_no << 8), voll, volr, 1);
    }
}

/* SsSeqSetVol */
void SsSeqSetVol(short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = D_800BB870[seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        func_80065B04(seq_no, voll, volr, 1);
    }
}

/* same body as SsSepSetVol */
void func_80061BAC(short sep_no, short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        func_80065B04(sep_no | (seq_no << 8), voll, volr, 1);
    }
}

void _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr); /* _SsVmGetSeqVol */

/* SsSepGetVol */
void SsSepGetVol(short sep_no, short seq_no, short *voll, short *volr)
{
    _SsVmGetSeqVol(sep_no | (seq_no << 8), voll, volr);
}
