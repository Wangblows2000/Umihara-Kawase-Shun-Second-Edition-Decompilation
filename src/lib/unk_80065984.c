#include "snd_int.h"

typedef struct {
    u_char tones;
    u_char mvol;
    u_char prior;
    u_char mode;
    u_char mpan;
    u_char reserved0;
    short attr;
    u_long reserved1;
    u_long reserved2;
} ProgAtr;

extern ProgAtr *D_800BC924; /* _svm_pg */
extern short D_800BC954;
long func_80066884(short vab_id, short prog);

short func_80065984(short vab_id, short prog, u_char mvol)
{
    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    D_800BC924[prog].mvol = mvol;
    return D_800BC924[prog].mvol;
}

long func_80066884(short vab_id, short prog);

short func_800659F4(short vab_id, short prog)
{
    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    return D_800BC924[prog].mvol;
}

short func_80065A44(short vab_id, short prog, u_char mpan)
{
    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    D_800BC924[prog].mpan = mpan;
    return D_800BC924[prog].mpan;
}

short func_80065AB4(short vab_id, short prog)
{
    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    return D_800BC924[prog].mpan;
}

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80065B04);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80066070);

/* _SsVmGetSeqLVol */
short func_800660D4(short seq_sep_no)
{
    SEQ_STRUCT *score = D_800BB870[seq_sep_no & 0xFF];

    D_800BC940.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    return score->voll;
}

/* _SsVmGetSeqRVol */
short func_8006611C(short seq_sep_no)
{
    SEQ_STRUCT *score = D_800BB870[seq_sep_no & 0xFF];

    D_800BC940.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    return score->volr;
}

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80066164);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80066214);
