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

extern u_char D_800BC960[]; /* _svm_vab_used */
extern ProgAtr *D_800BC924; /* _svm_pg */
long func_80066884(short vab_id, short prog);

/* SsUtGetProgAtr */
short func_80061F04(short vab_id, short prog, ProgAtr *atr)
{
    if (D_800BC960[vab_id] == 1) {
        func_80066884(vab_id, prog);
        atr->tones = D_800BC924[prog].tones;
        atr->mvol = D_800BC924[prog].mvol;
        atr->prior = D_800BC924[prog].prior;
        atr->mode = D_800BC924[prog].mode;
        atr->mpan = D_800BC924[prog].mpan;
        atr->attr = D_800BC924[prog].attr;
        return 0;
    }
    return -1;
}
