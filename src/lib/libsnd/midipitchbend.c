#include "libsnd/libsnd_int.h"

void _SsVmPitchBend(short seq_sep, short vab_id, short prog, short note); /* _SsVmProgramChange? */
extern void (*_SsFCALL_control2[])(short, short, u_char); /* _SsFCALL control change entries */

/* _SsSetPitchBend */
void _SsSetPitchBend(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char data;

    data = *score->read_pos;
    score->read_pos++;
    _SsVmPitchBend(sep_no | (seq_no << 8), score->vab_id, *(score->channel + score->programs), data);
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}

/* _SsSetControlChange */
void _SsSetControlChange(short sep_no, short seq_no, u_char control)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char data;

    data = *score->read_pos;
    score->read_pos++;
    switch (control) {
    case 0:
        score->vab_id = data;
        score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
        return;
    case 6:
        _SsFCALL_control2[0](sep_no, seq_no, data);
        return;
    case 7:
        _SsFCALL_control2[1](sep_no, seq_no, data);
        return;
    case 10:
        _SsFCALL_control2[2](sep_no, seq_no, data);
        return;
    case 11:
        _SsFCALL_control2[3](sep_no, seq_no, data);
        return;
    case 64:
        _SsFCALL_control2[4](sep_no, seq_no, data);
        return;
    case 91:
        _SsFCALL_control2[9](sep_no, seq_no, data);
        return;
    case 98:
        _SsFCALL_control2[5](sep_no, seq_no, data);
        return;
    case 99:
        _SsFCALL_control2[6](sep_no, seq_no, data);
        return;
    case 100:
        _SsFCALL_control2[7](sep_no, seq_no, data);
        return;
    case 101:
        _SsFCALL_control2[8](sep_no, seq_no, data);
        return;
    case 121:
        ((void (*)(short, short))_SsFCALL_control2[10])(sep_no, seq_no);
        return;
    }
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
