/* libsnd sndsetvoldata.c: _SsSndSetVolData, SsUtGetProgAtr */

#include "libsnd/libsnd_int.h"

/* Volume change by vol in v_time ticks, unless the sequence is stopped */
void _SsSndSetVolData(short sep_no, short seq_no, long vol, long v_time)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    long flags = score->flags;

    if (flags & SEQ_STOP) {
        return;
    }
    if (flags & SEQ_UNK100) {
        return;
    }
    if ((short)vol != 0) {
        score->fade_vol = vol;
        score->fade_time = v_time;
        score->fade_tick = 0;
        score->fade_done = 0;
    }
}

/* copies the attributes of a program; returns 0, or -1 if the VAB is not open */
short SsUtGetProgAtr(short vab_id, short prog, ProgAtr *atr)
{
    if (_svm_vab_used[vab_id] == 1) {
        _SsVmVSetUp(vab_id, prog);
        atr->tones = _svm_pg[prog].tones;
        atr->mvol = _svm_pg[prog].mvol;
        atr->prior = _svm_pg[prog].prior;
        atr->mode = _svm_pg[prog].mode;
        atr->mpan = _svm_pg[prog].mpan;
        atr->attr = _svm_pg[prog].attr;
        return 0;
    }
    return -1;
}
