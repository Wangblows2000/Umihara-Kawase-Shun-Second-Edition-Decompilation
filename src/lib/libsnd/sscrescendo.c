#include "libsnd/libsnd_int.h"

void _SsSndSetVolData(short sep_no, short seq_no, short vol, long v_time); /* _SsSndCrescendo */

/* _SsSndSetCrescendo */
void _SsSndSetCrescendo(short sep_no, short seq_no, short vol, long v_time)
{
    _SsSndSetVolData(sep_no, seq_no, vol, v_time);
    _ss_score[sep_no][seq_no].flags |= 0x10;
    _ss_score[sep_no][seq_no].flags &= ~0x20;
}

/* SsSeqSetCrescendo */
void SsSeqSetCrescendo(short seq_no, short vol, long v_time)
{
    _SsSndSetVolData(seq_no, 0, vol, v_time);
    _ss_score[seq_no]->flags |= 0x10;
    _ss_score[seq_no]->flags &= ~0x20;
}

/* SsSepSetDecrescendo */
void SsSepSetCrescendo(short sep_no, short seq_no, short vol, long v_time)
{
    _SsSndSetVolData(sep_no, seq_no, vol, v_time);
    _ss_score[sep_no][seq_no].flags |= 0x10;
    _ss_score[sep_no][seq_no].flags &= ~0x20;
}
