#include "snd_int.h"

void func_80066164(short seq_sep_no);

void func_8005D3C4(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    func_80066164(sep_no | (seq_no << 8));
    score->unk14 = 0;
    D_800BB870[sep_no][seq_no].flags &= ~2;
}
