#include "snd_int.h"

void func_8005DC34(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    score->unk20 = 1;
    score->unk21 = 0;
    D_800BB870[sep_no][seq_no].flags &= ~0x100;
    D_800BB870[sep_no][seq_no].flags &= ~0x8;
    D_800BB870[sep_no][seq_no].flags &= ~0x2;
    D_800BB870[sep_no][seq_no].flags &= ~0x4;
    D_800BB870[sep_no][seq_no].flags &= ~0x200;
    score->unk14 = 1;
    score->read_pos = score->loop_pos;
    D_800BB870[sep_no][seq_no].flags |= 1;
}
