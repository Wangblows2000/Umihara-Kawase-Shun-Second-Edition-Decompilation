/* libsnd vm_pitch.c: SPU pitch of notes */

#include "libsnd/libsnd_int.h"

extern u_short _svm_note_table[]; /* pitch of the 12 notes of an octave */
extern u_short _svm_fine_table[]; /* factor for 1/128 of a note, 0x10000 = 1 */

/* for the note _svm_cur.note */
u_short note2pitch(void)
{
    u_char v = _svm_cur.shift;

    if (v >= 0x80) {
        v = 0x7F;
    }
    return SsPitchFromNote(_svm_cur.note, 0, _svm_cur.center, v);
}

/* for any note, with the tone of _svm_cur; fine in 1/128 */
u_short note2pitch2(u_short note, u_short fine)
{
    short idx = _svm_cur.prog * 16 + (char)_svm_cur.tone;

    return SsPitchFromNote(note, fine, _svm_tn[idx].center, _svm_tn[idx].shift);
}

/* Pitch of a note for a waveform with the note center + shift / 128 */
u_short SsPitchFromNote(short note, short fine, u_char center, u_char shift)
{
    short calc, ns, oct, idx, f; /* ns: distance to the center note */
    u_long pitch;

    calc = shift + fine;
    ns = note + calc / 128 - center;
    f = calc % 128;
    if (f < 0) {
        f += 128;
        ns--;
        ns += f / 128;
    }
    oct = ns / 12 - 2;
    idx = ns % 12;
    if (idx < 0) {
        idx += 12;
        oct = ns / 12 - 3;
    }
    pitch = (_svm_note_table[idx] * _svm_fine_table[f]) >> 16;
    if (oct >= 0) {
        pitch = 0x3FFF; /* the highest pitch */
    } else {
        pitch += 1 << (-oct - 1);
        pitch >>= -oct;
    }
    return pitch;
}
