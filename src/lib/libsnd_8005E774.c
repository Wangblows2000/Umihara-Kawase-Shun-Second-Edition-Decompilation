#include "snd_int.h"

/* _SsContBankChange */
void _SsContBankChange(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char *p = score->read_pos;

    score->vab_id = *p;
    score->read_pos = p + 1;
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
