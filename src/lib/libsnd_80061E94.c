#include "snd_int.h"

/* _SsSndCrescendo */
void func_80061E94(short sep_no, short seq_no, long vol, long v_time)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    long flags = score->flags;

    if (flags & 4) {
        return;
    }
    if (flags & 0x100) {
        return;
    }
    if ((short)vol != 0) {
        score->unk48 = vol;
        score->unk9C = v_time;
        score->unkA0 = 0;
        score->unk4A = 0;
    }
}

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061E94", func_80061F04);
