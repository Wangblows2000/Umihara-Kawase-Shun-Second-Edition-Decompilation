#include "libsnd/libsnd_int.h"

void SsUtReverbOff(void); /* SsUtReverbOff */
void _SsVmDamperOff(void);

/* _SsContResetAll */
void _SsContResetAll(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    int ch;

    SsUtReverbOff();
    _SsVmDamperOff();
    ch = score->channel;
    score->programs[ch] = ch;
    score->unk18 = 0;
    score->unk19 = 0;
    score->vol[score->channel] = 0x7F;
    score->panpot[score->channel] = 0x40;
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
