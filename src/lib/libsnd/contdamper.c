#include "libsnd/libsnd_int.h"

void _SsVmDamperOff(void);
void _SsVmDamperOn(void);

/* _SsContDamper */
void _SsContDamper(sep_no, seq_no, data)
short sep_no;
short seq_no;
u_char data;
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    if (data < 0x40) {
        _SsVmDamperOff();
    } else {
        _SsVmDamperOn();
    }
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
