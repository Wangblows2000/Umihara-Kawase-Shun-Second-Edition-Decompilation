#include "snd_int.h"

void func_80065B04(short seq_sep_no, u_short voll, u_short volr, short mode); /* _SsVmSetSeqVol */

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061AB4", func_80061AB4);

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061AB4", func_80061B44);

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061AB4", func_80061BAC);

void func_80066070(short seq_sep_no, short *voll, short *volr); /* _SsVmGetSeqVol */

/* SsSepGetVol */
void func_80061C3C(short sep_no, short seq_no, short *voll, short *volr)
{
    func_80066070(sep_no | (seq_no << 8), voll, volr);
}
