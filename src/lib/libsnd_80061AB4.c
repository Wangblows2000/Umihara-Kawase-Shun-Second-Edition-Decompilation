#include "snd_int.h"

void func_80065B04(short seq_sep_no, u_short voll, u_short volr, short mode); /* _SsVmSetSeqVol */

/* SsSepSetVol; 6 diffs: the original copies voll/volr to t1/t2 (same issue as SsSeqSetVol) */
#ifdef NON_MATCHING
void func_80061AB4(short sep_no, short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        func_80065B04(sep_no | (seq_no << 8), voll, volr, 1);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061AB4", func_80061AB4);
#endif

#ifdef NON_MATCHING
/* SsSeqSetVol; the original copies voll/volr to t1/t0 on entry (7 diffs) */
void func_80061B44(short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = D_800BB870[seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        func_80065B04(seq_no, voll, volr, 1);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061AB4", func_80061B44);
#endif

/* same body as SsSepSetVol; 6 diffs (t1/t2 copies) */
#ifdef NON_MATCHING
void func_80061BAC(short sep_no, short seq_no, short voll, short volr)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    if (score->flags != 1) {
        score->voll = voll;
        score->volr = volr;
    } else {
        func_80065B04(sep_no | (seq_no << 8), voll, volr, 1);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061AB4", func_80061BAC);
#endif

void func_80066070(short seq_sep_no, short *voll, short *volr); /* _SsVmGetSeqVol */

/* SsSepGetVol */
void func_80061C3C(short sep_no, short seq_no, short *voll, short *volr)
{
    func_80066070(sep_no | (seq_no << 8), voll, volr);
}
