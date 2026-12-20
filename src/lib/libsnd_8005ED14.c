#include "snd_int.h"

void func_800662E4(short seq_sep_no, short vab_id, short prog, u_short voll, short volr);
void func_80065984(short vab_id, short prog, u_char data);

/* _SsContExpression */
void func_8005ED14(sep_no, seq_no, data)
short sep_no;
short seq_no;
u_char data;
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char ch = score->channel;

    func_80065984(score->vab_id, score->programs[ch], data);
    func_800662E4(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], score->vol[ch], score->panpot[ch]);
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
