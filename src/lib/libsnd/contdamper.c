/* libsnd contdamper.c: control change 64 (damper pedal) */

#include "libsnd/libsnd_int.h"

void _SsContDamper(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    if (data < 0x40) {
        _SsVmDamperOff();
    } else {
        _SsVmDamperOn();
    }
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
