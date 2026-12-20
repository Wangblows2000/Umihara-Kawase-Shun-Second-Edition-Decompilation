#include "snd_int.h"

#ifdef NON_MATCHING
/* 1 diff: operand order of one addu */
void func_8005DD34(short seq_no, short sep_no)
{
    D_800BB870[seq_no][sep_no].unk14 = 1;
    D_800BB870[seq_no][sep_no].flags &= ~8;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005DD34", func_8005DD34);
#endif

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005DD34", func_8005DD94);

void func_8005DD94(short seq_no); /* _SsSndClose */

/* SsSeqClose */
void func_8005DF10(short seq_no)
{
    func_8005DD94(seq_no);
}

/* SsSepClose */
void func_8005DF34(short sep_no)
{
    func_8005DD94(sep_no);
}
