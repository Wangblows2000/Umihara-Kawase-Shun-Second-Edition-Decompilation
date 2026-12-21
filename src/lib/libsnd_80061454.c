#include "snd_int.h"

void func_80066164(short seq_sep_no); /* _SsVmSeqKeyOff */
void func_800630A4(void);

/* _SsSndStop */
void func_80061454(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = D_800BB870[sep_no] + seq_no;
    long i;

    D_800BB870[sep_no][seq_no].flags &= ~1;
    D_800BB870[sep_no][seq_no].flags &= ~2;
    D_800BB870[sep_no][seq_no].flags &= ~8;
    D_800BB870[sep_no][seq_no].flags &= ~0x400;
    D_800BB870[sep_no][seq_no].flags |= 4;
    func_80066164(sep_no | (seq_no << 8));
    func_800630A4();
    score->unk14 = 0;
    score->unk88 = 0;
    score->unk1C = 0;
    score->unk18 = 0;
    score->unk19 = 0;
    score->unk1E = 0;
    score->unk1A = 0;
    score->unk1B = 0;
    score->unk1F = 0;
    score->channel = 0;
    score->unk21 = 0;
    score->unk1C = 0;
    score->unk1D = 0;
    score->unk15 = 0;
    score->unk16 = 0;
    score->delta_value = score->unk84;
    score->unk94 = score->unk8C;
    score->unk54 = score->unk56;
    score->read_pos = score->loop_pos;
    score->unk08 = score->loop_pos;
    for (i = 0; i < 16; i++) {
        score->programs[i] = i;
        score->panpot[i] = 64;
        score->vol[i] = 127;
    }
    score->unk5C = 0x7F;
    score->unk5E = 0x7F;
}

/* SsSeqStop */
void func_800615D4(short seq_no)
{
    func_80061454(seq_no, 0);
}

/* SsSepStop */
void func_800615FC(short sep_no, short seq_no)
{
    func_80061454(sep_no, seq_no);
}
