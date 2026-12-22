#include "libsnd/libsnd_int.h"

void _SsVmKeyOn(short seq_sep_no, short vab_id, short prog, short note, short voll, short pan); /* _SsVmKeyOn */
void _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, short note); /* _SsVmKeyOff */

/* _SsNoteOn */
void _SsNoteOn(short sep_no, short seq_no, u_char note, u_char vollr)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char ch = score->channel;
    u_char pan = score->panpot[ch];
    short v = vollr;

    if (vollr) {
        if (!((score->channel_mute >> ch) & 1)) {
            _SsVmKeyOn(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], note, v, pan);
        }
    } else {
        _SsVmKeyOff(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], note);
    }
}
