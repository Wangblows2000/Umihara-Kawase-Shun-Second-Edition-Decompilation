#include "snd_int.h"

/* _SsContRpn2 */
void func_8005F1F4(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    score->unk19 = data;
    score->unk1E++;
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
