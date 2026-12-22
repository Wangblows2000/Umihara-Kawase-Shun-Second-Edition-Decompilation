#include "snd_int.h"

void SsUtReverbOff(void); /* SsUtReverbOff */
void func_800630A4(void);

/* _SsContResetAll */
void _SsContResetAll(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    int ch;

    SsUtReverbOff();
    func_800630A4();
    ch = score->channel;
    score->programs[ch] = ch;
    score->unk18 = 0;
    score->unk19 = 0;
    score->vol[score->channel] = 0x7F;
    score->panpot[score->channel] = 0x40;
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
