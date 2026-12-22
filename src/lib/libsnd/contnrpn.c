/* libsnd contnrpn.c: control changes 98 and 99 (NRPN) */

#include "libsnd/libsnd_int.h"

/* low byte: number of the attribute, or the data of a mark */
void _SsContNrpn1(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    if (score->nrpn2 == NRPN_MARK && _SsMarkCallback[sep_no][seq_no] != 0) {
        _SsMarkCallback[sep_no][seq_no](sep_no, seq_no, data);
    }
    if (score->nrpn2 != NRPN_LOOP_END && score->nrpn2 != NRPN_LOOP_START && score->nrpn2 != NRPN_MARK) {
        score->nrpn1 = data;
        score->loop_count_wait = 0;
        score->nrpn_cnt++;
    }
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}

/* high byte: number of the tone or NRPN_* */
void _SsContNrpn2(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    switch (data) {
    case NRPN_LOOP_START:
        score->nrpn2 = data;
        score->loop_count_wait = 1;
        score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
        score->loop_pos = score->read_pos;
        break;
    case NRPN_LOOP_END:
        score->nrpn2 = data;
        if (score->loop_count == 0) {
            score->loop_active = 0;
            score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
        } else if (score->loop_count < 0x7F) {
            score->loop_count--;
            score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
            if (score->loop_count != 0) {
                score->read_pos = score->loop_pos;
            } else {
                score->loop_active = 0;
            }
        } else { /* endless */
            _SsReadDeltaValue(sep_no, seq_no);
            score->delta_value = 0;
            score->read_pos = score->loop_pos;
        }
        break;
    default:
        score->nrpn2 = data;
        score->nrpn_cnt++;
        score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
        break;
    }
}
