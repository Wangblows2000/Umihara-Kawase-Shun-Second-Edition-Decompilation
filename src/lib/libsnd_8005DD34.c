#include "snd_int.h"

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005DD34", func_8005DD34);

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
