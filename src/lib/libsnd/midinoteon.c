/* libsnd midinoteon.c: note event: key on, or key off for velocity 0 */

#include "libsnd/libsnd_int.h"

void _SsNoteOn(short sep_no, short seq_no, u_char note, u_char vel)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    u_char ch = score->channel;
    u_char pan = score->panpot[ch];
    short vol = vel;

    if (vel) {
        if (!((score->channel_mute >> ch) & 1)) {
            _SsVmKeyOn(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], note, vol, pan);
        }
    } else {
        _SsVmKeyOff(sep_no | (seq_no << 8), score->vab_id, score->programs[ch], note);
    }
}
