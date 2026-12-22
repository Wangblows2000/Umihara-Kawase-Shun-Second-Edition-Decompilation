/* libsnd midimetaevent.c: tempo event: computes the ticks from the new tempo */

#include "libsnd/libsnd_int.h"

void _SsGetMetaEvent(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    long tempo, hi;
    u_long t;

    hi = *score->read_pos++ << 16;
    hi |= *score->read_pos++ << 8;
    tempo = *score->read_pos++ | hi;
    score->tempo = 60000000 / tempo; /* from microseconds per quarter note */
    t = score->resolution * score->tempo;
    if (t * 10 < VBLANK_MINUS * 60) {
        score->tick_num = score->tick_wait = (u_long)(VBLANK_MINUS * 600) / t;
    } else {
        score->tick_wait = -1;
        score->tick_num = (u_long)(score->resolution * score->tempo * 10) / (VBLANK_MINUS * 60);
        if ((u_long)(score->resolution * score->tempo * 10) % (VBLANK_MINUS * 60) > VBLANK_MINUS * 30) {
            score->tick_num++;
        }
    }
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
