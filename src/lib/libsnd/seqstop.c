#include "libsnd/libsnd_int.h"

void _SsVmSeqKeyOff(short seq_sep_no); /* _SsVmSeqKeyOff */
void _SsVmDamperOff(void);

/* _SsSndStop */
void _SsSndStop(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;
    long i;

    _ss_score[sep_no][seq_no].flags &= ~1;
    _ss_score[sep_no][seq_no].flags &= ~2;
    _ss_score[sep_no][seq_no].flags &= ~8;
    _ss_score[sep_no][seq_no].flags &= ~0x400;
    _ss_score[sep_no][seq_no].flags |= 4;
    _SsVmSeqKeyOff(sep_no | (seq_no << 8));
    _SsVmDamperOff();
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
void SsSeqStop(short seq_no)
{
    _SsSndStop(seq_no, 0);
}

/* SsSepStop */
void SsSepStop(short sep_no, short seq_no)
{
    _SsSndStop(sep_no, seq_no);
}
