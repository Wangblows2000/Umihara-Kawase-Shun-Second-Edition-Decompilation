#include "snd_int.h"

void func_800630A4(void);
void func_800630B4(void);

/* _SsContDamper */
void func_8005EE04(sep_no, seq_no, data)
short sep_no;
short seq_no;
u_char data;
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    if (data < 0x40) {
        func_800630A4();
    } else {
        func_800630B4();
    }
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
