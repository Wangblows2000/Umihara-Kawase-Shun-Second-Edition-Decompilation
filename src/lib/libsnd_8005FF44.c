#include "snd_int.h"

void func_800658A0(short seq_sep, short vab_id, short prog, short note); /* _SsVmProgramChange? */
extern void (*D_800BB7E8[])(short, short, u_char); /* _SsFCALL control change entries */

/* _SsSetPitchBend */
void func_8005FF44(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char data;

    data = *score->read_pos;
    score->read_pos++;
    func_800658A0(sep_no | (seq_no << 8), score->vab_id, *(score->channel + score->programs), data);
    score->delta_value = func_8005DB84(sep_no, seq_no);
}

/* _SsSetControlChange; 15 diffs: reorg fills fewer slots in the compare tree (sra a0 and li 0xA stay out of the slots) */
#ifdef NON_MATCHING
void func_8005FFF4(short sep_no, short seq_no, u_char control)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char data;

    data = *score->read_pos;
    score->read_pos++;
    switch (control) {
    case 0:
        score->vab_id = data;
        score->delta_value = func_8005DB84(sep_no, seq_no);
        return;
    case 6:
        D_800BB7E8[0](sep_no, seq_no, data);
        return;
    case 7:
        D_800BB7E8[1](sep_no, seq_no, data);
        return;
    case 10:
        D_800BB7E8[2](sep_no, seq_no, data);
        return;
    case 11:
        D_800BB7E8[3](sep_no, seq_no, data);
        return;
    case 64:
        D_800BB7E8[4](sep_no, seq_no, data);
        return;
    case 91:
        D_800BB7E8[9](sep_no, seq_no, data);
        return;
    case 98:
        D_800BB7E8[5](sep_no, seq_no, data);
        return;
    case 99:
        D_800BB7E8[6](sep_no, seq_no, data);
        return;
    case 100:
        D_800BB7E8[7](sep_no, seq_no, data);
        return;
    case 101:
        D_800BB7E8[8](sep_no, seq_no, data);
        return;
    case 121:
        ((void (*)(short, short))D_800BB7E8[10])(sep_no, seq_no);
        return;
    }
    score->delta_value = func_8005DB84(sep_no, seq_no);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005FF44", func_8005FFF4);
#endif
