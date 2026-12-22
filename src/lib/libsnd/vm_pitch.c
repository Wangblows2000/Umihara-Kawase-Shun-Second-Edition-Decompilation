#include "libsnd/libsnd_int.h"

u_short SsPitchFromNote(short a, short b, u_char c, u_char d);

u_short note2pitch(void)
{
    u_char v = _svm_cur.unk11;

    if (v >= 0x80) {
        v = 0x7F;
    }
    return SsPitchFromNote(_svm_cur.unk2, 0, _svm_cur.unk10, v);
}

u_short note2pitch2(short a, short b)
{
    short idx = _svm_cur.prog * 16 + (char)_svm_cur.tone;

    return SsPitchFromNote(a, b, _svm_tn[idx].center, _svm_tn[idx].shift);
}

extern u_short _svm_note_table[]; /* note table */
extern u_short _svm_fine_table[]; /* fine table */

/* note2pitch2 */
u_short SsPitchFromNote(short note, short fine, u_char center, u_char shift)
{
    short calc, ns, oct, idx, f;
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
        pitch = 0x3FFF;
    } else {
        pitch += 1 << (-oct - 1);
        pitch >>= -oct;
    }
    return pitch;
}
