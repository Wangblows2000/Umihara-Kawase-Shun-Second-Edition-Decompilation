#include "libsnd/libsnd_int.h"

void _SsSndReplay(short seq_no, short sep_no)
{
    SEQ_STRUCT *score = &_ss_score[seq_no][sep_no];

    score->unk14 = 1;
    _ss_score[seq_no][sep_no].flags &= ~8;
}

extern long _snd_openflag;  /* _snd_openflag */
extern short _snd_seq_t_max; /* _snd_seq_t_max */
short _SsVmSetSeqVol(short seq_sep_no, u_short voll, u_short volr, short flag); /* _SsVmSetSeqVol */
void _SsVmSeqKeyOff(short seq_sep_no); /* _SsVmSeqKeyOff */

/* _SsSndClose */
void _SsClose(short sep_no)
{
    long i;

    _SsVmSetSeqVol(sep_no, 0, 0, 1);
    _SsVmSeqKeyOff(sep_no);
    _snd_openflag &= ~(1 << sep_no);
    for (i = 0; i < _snd_seq_t_max; i++) {
        _ss_score[sep_no][i].flags = 0;
        _ss_score[sep_no][i].unk22 = -1;
        _ss_score[sep_no][i].unk23 = 0;
        _ss_score[sep_no][i].unk48 = 0;
        _ss_score[sep_no][i].unk4A = 0;
        _ss_score[sep_no][i].unk9C = 0;
        _ss_score[sep_no][i].unkA0 = 0;
        _ss_score[sep_no][i].unk4C = 0;
        _ss_score[sep_no][i].unkAC = 0;
        _ss_score[sep_no][i].unkA8 = 0;
        _ss_score[sep_no][i].unkA4 = 0;
        _ss_score[sep_no][i].unk4E = 0;
        _ss_score[sep_no][i].voll = 0x7F;
        _ss_score[sep_no][i].volr = 0x7F;
    }
}

void _SsClose(short seq_no); /* _SsSndClose */

/* SsSeqClose */
void SsSeqClose(short seq_no)
{
    _SsClose(seq_no);
}

/* SsSepClose */
void SsSepClose(short sep_no)
{
    _SsClose(sep_no);
}
