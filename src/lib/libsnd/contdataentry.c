/* libsnd contdataentry.c: control change 6 (data entry) */

#include "libsnd/libsnd_int.h"

/* The count of a loop, or the value for the RPN or NRPN that was selected before */
void _SsContDataEntry(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char ch = score->channel;
    ProgAtr progAtr;
    VagAtr vagAtr;
    int i;
    int below_center; /* makes no difference: the branches are the same */

    SsUtGetProgAtr(score->vab_id, score->programs[ch], &progAtr);
    if (score->loop_count_wait == 1 && score->loop_active == 0) {
        score->loop_count = data;
        score->loop_count_wait = 0;
        score->loop_active = 1;
        score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
        return;
    }
    if (score->rpn_cnt == 2) {
        if (score->rpn2 == 0) {
            for (i = 0; i < progAtr.tones; i++) {
                SsUtGetVagAtr(score->vab_id, score->programs[ch], i, &vagAtr);
                below_center = 0;
                if (data < 64)
                    below_center = 1;
                switch (score->rpn1) {
                case 0: /* pitch bend range */
                    vagAtr.pbmax = data & 0x7F;
                    vagAtr.pbmin = data & 0x7F;
                    break;
                case 1: /* fine tuning */
                {
                    u_short fine;

                    if (data >= 65 && data <= 127) {
                        if (below_center) {
                            fine = ((data * 100) / 8192) << 13;
                        } else {
                            fine = ((data * 100) / 8192) << 13;
                        }
                    } else {
                        fine = 0;
                    }
                    vagAtr.shift += fine;
                    break;
                }
                case 2: /* coarse tuning */
                {
                    u_short coarse;

                    if (data >= 64 && data <= 127) {
                        if (below_center) {
                            coarse = data * 6400;
                        } else {
                            coarse = data * 6400;
                        }
                    } else {
                        coarse = 0;
                    }
                    vagAtr.center += coarse;
                    break;
                }
                }
                SsUtSetVagAtr(score->vab_id, score->programs[ch], i, &vagAtr);
            }
        }
        score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
        score->rpn_cnt = 0;
        return;
    }
    if (score->nrpn_cnt == 2) {
        if (score->nrpn2 == NRPN_ALL_TONES) { /* only tone 0 is changed */
            _SsFCALL.ccentry[score->nrpn1](score->vab_id, score->programs[ch], 0, vagAtr, score->nrpn1, data);
        } else {
            _SsFCALL.ccentry[score->nrpn1](score->vab_id, score->programs[ch], score->nrpn2, vagAtr, score->nrpn1,
                                           data);
        }
        score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
        score->nrpn_cnt = 0;
        return;
    }
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
