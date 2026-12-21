#include "snd_int.h"

typedef void (*SsMarkCallbackProc)(short sep_no, short seq_no, short data);
extern SsMarkCallbackProc D_800BB8F0[][16]; /* _SsMarkCallback */

/* _SsContNrpn1 */
void func_8005EF44(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    if (score->unk1B == 40 && D_800BB8F0[sep_no][seq_no] != 0) {
        D_800BB8F0[sep_no][seq_no](sep_no, seq_no, data);
    }
    if (score->unk1B != 30 && score->unk1B != 20 && score->unk1B != 40) {
        score->unk1A = data;
        score->unk1C = 0;
        score->unk1F++;
    }
    score->delta_value = func_8005DB84(sep_no, seq_no);
}

#ifdef NON_MATCHING
/* _SsContNrpn2 */
void func_8005F044(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];

    switch (data) {
    case 20:
        score->unk1B = data;
        score->unk1C = 1;
        score->delta_value = func_8005DB84(sep_no, seq_no);
        score->unk08 = score->read_pos;
        break;
    case 30:
        score->unk1B = data;
        if (score->unk1D == 0) {
            score->unk15 = 0;
            score->delta_value = func_8005DB84(sep_no, seq_no);
        } else if (score->unk1D < 0x7F) {
            score->unk1D--;
            score->delta_value = func_8005DB84(sep_no, seq_no);
            if (score->unk1D != 0) {
                score->read_pos = score->unk08;
            } else {
                score->unk15 = 0;
            }
        } else {
            func_8005DB84(sep_no, seq_no);
            score->delta_value = 0;
            score->read_pos = score->unk08;
        }
        break;
    default:
        score->unk1B = data;
        score->unk1F++;
        score->delta_value = func_8005DB84(sep_no, seq_no);
        break;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005EF44", func_8005F044);
#endif
