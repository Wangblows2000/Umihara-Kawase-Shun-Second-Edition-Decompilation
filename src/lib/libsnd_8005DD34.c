#include "snd_int.h"

void func_8005DD34(short seq_no, short sep_no)
{
    SEQ_STRUCT *score = &D_800BB870[seq_no][sep_no];

    score->unk14 = 1;
    D_800BB870[seq_no][sep_no].flags &= ~8;
}

extern long D_800BB868;  /* _snd_openflag */
extern short D_800BC0F2; /* _snd_seq_t_max */
short func_80065B04(short seq_sep_no, u_short voll, u_short volr, short flag); /* _SsVmSetSeqVol */
void func_80066164(short seq_sep_no); /* _SsVmSeqKeyOff */

/* _SsSndClose */
void func_8005DD94(short sep_no)
{
    long i;

    func_80065B04(sep_no, 0, 0, 1);
    func_80066164(sep_no);
    D_800BB868 &= ~(1 << sep_no);
    for (i = 0; i < D_800BC0F2; i++) {
        D_800BB870[sep_no][i].flags = 0;
        D_800BB870[sep_no][i].unk22 = -1;
        D_800BB870[sep_no][i].unk23 = 0;
        D_800BB870[sep_no][i].unk48 = 0;
        D_800BB870[sep_no][i].unk4A = 0;
        D_800BB870[sep_no][i].unk9C = 0;
        D_800BB870[sep_no][i].unkA0 = 0;
        D_800BB870[sep_no][i].unk4C = 0;
        D_800BB870[sep_no][i].unkAC = 0;
        D_800BB870[sep_no][i].unkA8 = 0;
        D_800BB870[sep_no][i].unkA4 = 0;
        D_800BB870[sep_no][i].unk4E = 0;
        D_800BB870[sep_no][i].voll = 0x7F;
        D_800BB870[sep_no][i].volr = 0x7F;
    }
}

void func_8005DD94(short seq_no); /* _SsSndClose */

/* SsSeqClose */
void func_8005DF10(short seq_no)
{
    func_8005DD94(seq_no);
}

/* SsSepClose */
void func_8005DF34(short sep_no)
{
    func_8005DD94(sep_no);
}
