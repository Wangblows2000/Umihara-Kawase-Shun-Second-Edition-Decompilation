#include "snd_int.h"

extern long D_800BB86C; /* VBLANK rate */

/* _SsGetMetaEvent: tempo change */
void _SsGetMetaEvent(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    long tempo, hi;
    u_long t;

    hi = *score->read_pos++ << 16;
    hi |= *score->read_pos++ << 8;
    tempo = *score->read_pos++ | hi;
    score->unk94 = 60000000 / tempo;
    t = score->unk50 * score->unk94;
    if (t * 10 < D_800BB86C * 60) {
        score->unk54 = score->unk52 = (u_long)(D_800BB86C * 600) / t;
    } else {
        score->unk52 = -1;
        score->unk54 = (u_long)(score->unk50 * score->unk94 * 10) / (D_800BB86C * 60);
        if ((u_long)(score->unk50 * score->unk94 * 10) % (D_800BB86C * 60) > D_800BB86C * 30) {
            score->unk54++;
        }
    }
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
