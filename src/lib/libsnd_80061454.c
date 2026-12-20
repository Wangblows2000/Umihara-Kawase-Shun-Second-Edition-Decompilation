#include "lib.h"

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061454", func_80061454);

void func_80061454(short sep_no, short seq_no); /* _SsSndStop */

/* SsSeqStop */
void func_800615D4(short seq_no)
{
    func_80061454(seq_no, 0);
}

/* SsSepStop */
void func_800615FC(short sep_no, short seq_no)
{
    func_80061454(sep_no, seq_no);
}
