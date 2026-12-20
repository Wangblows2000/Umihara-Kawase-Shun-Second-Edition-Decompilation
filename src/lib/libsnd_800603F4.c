#include "snd_int.h"

void func_80063D54(short seq_sep_no, short vab_id, short prog, short note, short voll, short pan); /* _SsVmKeyOn */
void func_80064270(short seq_sep_no, short vab_id, short prog, short note); /* _SsVmKeyOff */

/* _SsNoteOn */
void func_800603F4(short sep_no, short seq_no, u_char note, u_char vollr)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    u_char ch = score->channel;
    u_char pan = score->panpot[ch];
    short v = vollr;

    if (vollr) {
        if (!((score->channel_mute >> ch) & 1)) {
            func_80063D54(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], note, v, pan);
        }
    } else {
        func_80064270(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], note);
    }
}
