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

short func_80061F04(short vab_id, short prog, ProgAtr *atr); /* SsUtGetProgAtr */
extern void (*D_800BB814[])(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data); /* _SsNrpnVabAttrTbl */

/* _SsContDataEntry */
#ifdef NON_MATCHING
void func_8005E7F4(short sep_no, short seq_no, u_char control)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char ch = score->channel;
    ProgAtr progAtr;
    VagAtr vagAtr;
    int i;
    u_short v;
    u_char fn;
    short tone;

    func_80061F04(score->vab_id, score->programs[ch], &progAtr);
    if (score->unk1C == 1 && score->unk15 == 0) {
        score->unk1D = control;
        score->unk1C = 0;
        score->unk15 = 1;
        score->delta_value = func_8005DB84(sep_no, seq_no);
    } else if (score->unk1E == 2) {
        if (score->unk19 == 0) {
            for (i = 0; i < progAtr.tones; i++) {
                func_80062014(score->vab_id, score->programs[ch], i, &vagAtr);
                switch (score->unk18) {
                case 0:
                    vagAtr.pbmin = vagAtr.pbmax = control & 0x7F;
                    break;
                case 1:
                    if (control > 0x40 && control < 0x80) {
                        v = control * 100 / 0x2000 * 0x2000;
                    } else {
                        v = 0;
                    }
                    vagAtr.shift |= v >> 16;
                    break;
                case 2:
                    if (control >= 0x40 && control < 0x80) {
                        v = control * 25 * 256;
                    } else {
                        v = 0;
                    }
                    vagAtr.center |= v >> 16;
                    break;
                }
                func_80062ED4(score->vab_id, score->programs[ch], i, &vagAtr);
            }
        }
        score->delta_value = func_8005DB84(sep_no, seq_no);
        score->unk1E = 0;
        return;
    } else if (score->unk1F == 2) {
        if (score->unk1B != 16) {
            D_800BB814[score->unk1A](score->vab_id, score->programs[ch], score->unk1B, vagAtr, score->unk1A, control);
        } else {
            D_800BB814[score->unk1A](score->vab_id, score->programs[ch], 0, vagAtr, score->unk1A, control);
        }
        score->delta_value = func_8005DB84(sep_no, seq_no);
        score->unk1F = 0;
        return;
    } else {
        score->delta_value = func_8005DB84(sep_no, seq_no);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005E7F4", func_8005E7F4);
#endif
