#include "snd_int.h"

/* _SsSndTempo (tempo fade); the t0/t1/a2 allocation of row ptr, seq offset
   and sep copy needs the global-prune cc1 patch (docs/LIBS.md) */
extern long D_800BB86C; /* _snd_seq_tick_env tick rate */

void func_80061C74(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    score->unkA8--;
    if (score->unkA8 < 0) {
        D_800BB870[sep_no][seq_no].flags &= ~0x40;
        D_800BB870[sep_no][seq_no].flags &= ~0x80;
        return;
    }
    if (score->unk4E > 0) {
        if (score->unkA8 % score->unk4E != 0) {
            return;
        }
        {
            u_long t;
            if ((u_long)score->unk94 > (u_long)score->unkAC) {
                t = score->unk94 - 1;
            } else if ((u_long)score->unk94 < (u_long)score->unkAC) {
                t = score->unk94 + 1;
            } else {
                goto calc;
            }
            score->unk94 = t;
        }
    } else {
        if ((u_long)score->unk94 > (u_long)score->unkAC) {
            score->unk94 += score->unk4E;
            if ((u_long)score->unk94 < (u_long)score->unkAC) {
                score->unk94 = score->unkAC;
            }
        } else if ((u_long)score->unk94 < (u_long)score->unkAC) {
            score->unk94 -= score->unk4E;
            if ((u_long)score->unk94 > (u_long)score->unkAC) {
                score->unk94 = score->unkAC;
            }
        }
    }
calc:
    score->unk54 = (u_long)(score->unk50 * score->unk94 * 10) / (D_800BB86C * 60);
    if (score->unk54 <= 0) {
        score->unk54 = 1;
    }
    if (score->unkA8 == 0 || score->unk94 == score->unkAC) {
        D_800BB870[sep_no][seq_no].flags &= ~0x40;
        D_800BB870[sep_no][seq_no].flags &= ~0x80;
    }
}
