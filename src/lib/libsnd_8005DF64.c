#include "snd_int.h"

void func_80061E94(short sep_no, short seq_no, short vol, long v_time); /* _SsSndCrescendo */

/* SsSepSetCrescendo */
void SsSepSetCrescendo(short sep_no, short seq_no, short vol, long v_time)
{
    func_80061E94(sep_no, seq_no, vol, v_time);
    D_800BB870[sep_no][seq_no].flags |= 0x10;
    D_800BB870[sep_no][seq_no].flags &= ~0x20;
}

/* SsSeqSetCrescendo */
void SsSeqSetCrescendo(short seq_no, short vol, long v_time)
{
    func_80061E94(seq_no, 0, vol, v_time);
    D_800BB870[seq_no]->flags |= 0x10;
    D_800BB870[seq_no]->flags &= ~0x20;
}

/* SsSepSetDecrescendo */
void func_8005E080(short sep_no, short seq_no, short vol, long v_time)
{
    func_80061E94(sep_no, seq_no, vol, v_time);
    D_800BB870[sep_no][seq_no].flags |= 0x10;
    D_800BB870[sep_no][seq_no].flags &= ~0x20;
}
