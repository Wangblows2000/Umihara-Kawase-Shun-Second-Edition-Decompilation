#include "snd_int.h"

short func_80065B04(short seq_sep_no, u_short voll, u_short volr, short flag); /* _SsVmSetSeqVol */

#ifdef NON_MATCHING
/* _SsSndSetPlay? (sep, seq, play_mode, l_count) */
void func_80060914(short sep_no, short seq_no, char play_mode, char l_count)
{
    SEQ_STRUCT *score = D_800BB870[sep_no] + seq_no;

    score->read_pos = score->loop_pos;
    score->unk08 = score->loop_pos;
    score->unk0C = score->loop_pos;
    D_800BB870[sep_no][seq_no].flags &= ~0x200;
    D_800BB870[sep_no][seq_no].flags &= ~4;
    score->unk20 = l_count;
    if (play_mode == 1) {
        D_800BB870[sep_no][seq_no].flags |= 1;
        score->unk14 = 1;
        score->unk21 = 0;
        func_80065B04(sep_no | (seq_no << 8), score->voll, score->volr, 1);
    } else if (play_mode == 0) {
        D_800BB870[sep_no][seq_no].flags |= 2;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80060914", func_80060914);
#endif
