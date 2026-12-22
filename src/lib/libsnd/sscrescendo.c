/* libsnd sscrescendo.c: starts volume changes by vol in v_time ticks */

#include "libsnd/libsnd_int.h"

/* not called: the functions below have copies of it */
void _SsSndSetCrescendo(short sep_no, short seq_no, short vol, long v_time)
{
    _SsSndSetVolData(sep_no, seq_no, vol, v_time);
    _ss_score[sep_no][seq_no].flags |= SEQ_CRESCENDO;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_DECRESCENDO;
}

void SsSeqSetCrescendo(short seq_no, short vol, long v_time)
{
    _SsSndSetVolData(seq_no, 0, vol, v_time);
    _ss_score[seq_no]->flags |= SEQ_CRESCENDO;
    _ss_score[seq_no]->flags &= ~SEQ_DECRESCENDO;
}

void SsSepSetCrescendo(short sep_no, short seq_no, short vol, long v_time)
{
    _SsSndSetVolData(sep_no, seq_no, vol, v_time);
    _ss_score[sep_no][seq_no].flags |= SEQ_CRESCENDO;
    _ss_score[sep_no][seq_no].flags &= ~SEQ_DECRESCENDO;
}
