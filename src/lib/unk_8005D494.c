#include "snd_int.h"

void func_8005D7D4(short sep_no, short seq_no);
void func_8005DC34(short sep_no, short seq_no);
void func_80066164(short seq_sep_no);

#ifdef NON_MATCHING
/* _SsSndPlay */
void func_8005D494(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = D_800BB870[sep_no] + seq_no;
    long dv;
    long t;

    if ((dv = score->delta_value - score->unk54) > 0) {
        if (score->unk52 > 0) {
            score->unk52--;
        } else if (score->unk52 == 0) {
            score->unk52 = score->unk54;
            score->delta_value--;
        } else {
            score->delta_value = dv;
        }
    } else if (score->unk54 >= score->delta_value) {
        t = score->delta_value;
        do {
            do {
                func_8005D7D4(sep_no, seq_no);
            } while (score->delta_value == 0);
            t += score->delta_value;
        } while (t < score->unk54);
        score->delta_value = t - score->unk54;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/unk_8005D494", func_8005D494);
#endif

/* _SsSndNextSep? end-of-sequence handling */
void func_8005D590(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = D_800BB870[sep_no] + seq_no;

    score->unk21++;
    if (score->unk20 == 0) {
        score->unk88 = 0;
        score->unk1C = 0;
        score->delta_value = 0;
        if (D_800BB870[sep_no][seq_no].flags & 0x400) {
            score->read_pos = score->unk0C;
        } else {
            score->read_pos = score->loop_pos;
        }
    } else if (score->unk21 < score->unk20) {
        score->unk88 = 0;
        score->unk1C = 0;
        score->delta_value = 0;
        if (D_800BB870[sep_no][seq_no].flags & 0x400) {
            score->read_pos = score->unk0C;
            score->unk08 = score->unk0C;
        } else {
            score->read_pos = score->loop_pos;
            score->unk08 = score->loop_pos;
        }
    } else {
        D_800BB870[sep_no][seq_no].flags &= ~1;
        D_800BB870[sep_no][seq_no].flags &= ~8;
        D_800BB870[sep_no][seq_no].flags &= ~2;
        D_800BB870[sep_no][seq_no].flags |= 0x200;
        D_800BB870[sep_no][seq_no].flags |= 4;
        score->unk14 = 0;
        if (D_800BB870[sep_no][seq_no].flags & 0x400) {
            score->unk08 = score->unk0C;
        } else {
            score->unk08 = score->loop_pos;
        }
        if (score->unk22 != -1) {
            score->unk14 = 0;
            func_8005DC34(score->unk22, score->unk23);
            func_80066164(sep_no | (seq_no << 8));
        }
        func_80066164(sep_no | (seq_no << 8));
        score->delta_value = score->unk54;
    }
}

INCLUDE_ASM("asm/nonmatchings/lib/unk_8005D494", func_8005D7D4);
