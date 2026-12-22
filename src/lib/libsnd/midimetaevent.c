#include "libsnd/libsnd_int.h"

extern long VBLANK_MINUS; /* VBLANK rate */

/* _SsGetMetaEvent: tempo change */
void _SsGetMetaEvent(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    long tempo, hi;
    u_long t;

    hi = *score->read_pos++ << 16;
    hi |= *score->read_pos++ << 8;
    tempo = *score->read_pos++ | hi;
    score->unk94 = 60000000 / tempo;
    t = score->unk50 * score->unk94;
    if (t * 10 < VBLANK_MINUS * 60) {
        score->unk54 = score->unk52 = (u_long)(VBLANK_MINUS * 600) / t;
    } else {
        score->unk52 = -1;
        score->unk54 = (u_long)(score->unk50 * score->unk94 * 10) / (VBLANK_MINUS * 60);
        if ((u_long)(score->unk50 * score->unk94 * 10) % (VBLANK_MINUS * 60) > VBLANK_MINUS * 30) {
            score->unk54++;
        }
    }
    score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
}
