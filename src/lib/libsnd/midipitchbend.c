/* libsnd midipitchbend.c: pitch bend and control change events */

#include "libsnd/libsnd_int.h"

/* _SsFCALL.control[2] and following: the code has this address, not that of _SsFCALL */
#ifdef DREAMCAST
#define _SsFCALL_control2 (&_SsFCALL.control[2])
#else
extern void (*_SsFCALL_control2[])();
#endif

void _SsSetPitchBend(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char data;

    data = *score->read_pos;
    score->read_pos++;
    _SsVmPitchBend(sep_no | (seq_no << 8), score->vab_id, *(score->channel + score->programs), data);
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}

void _SsSetControlChange(short sep_no, short seq_no, u_char control)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char data;

    data = *score->read_pos;
    score->read_pos++;
    switch (control) {
    case 0: /* bank select */
        score->vab_id = data;
        score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
        return;
    case 6: /* data entry */
        _SsFCALL_control2[0](sep_no, seq_no, data);
        return;
    case 7: /* main volume */
        _SsFCALL_control2[1](sep_no, seq_no, data);
        return;
    case 10: /* pan */
        _SsFCALL_control2[2](sep_no, seq_no, data);
        return;
    case 11: /* expression */
        _SsFCALL_control2[3](sep_no, seq_no, data);
        return;
    case 64: /* damper pedal */
        _SsFCALL_control2[4](sep_no, seq_no, data);
        return;
    case 91: /* external effect depth */
        _SsFCALL_control2[9](sep_no, seq_no, data);
        return;
    case 98: /* NRPN, low byte */
        _SsFCALL_control2[5](sep_no, seq_no, data);
        return;
    case 99: /* NRPN, high byte */
        _SsFCALL_control2[6](sep_no, seq_no, data);
        return;
    case 100: /* RPN, low byte */
        _SsFCALL_control2[7](sep_no, seq_no, data);
        return;
    case 101: /* RPN, high byte */
        _SsFCALL_control2[8](sep_no, seq_no, data);
        return;
    case 121: /* reset all controllers */
        _SsFCALL_control2[10](sep_no, seq_no);
        return;
    }
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
