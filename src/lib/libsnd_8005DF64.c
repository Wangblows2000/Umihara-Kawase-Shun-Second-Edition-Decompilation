#include "snd_int.h"

void func_80061E94(short sep_no, short seq_no, short vol, long v_time); /* _SsSndCrescendo */

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005DF64", func_8005DF64);

/* SsSeqSetCrescendo */
void func_8005E004(short seq_no, short vol, long v_time)
{
    func_80061E94(seq_no, 0, vol, v_time);
    D_800BB870[seq_no]->flags |= 0x10;
    D_800BB870[seq_no]->flags &= ~0x20;
}

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005DF64", func_8005E080);
