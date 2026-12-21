#include "snd_int.h"

u_short func_800649F8(short a, short b, u_char c, u_char d);

u_short func_80064944(void)
{
    u_char v = D_800BC940.unk11;

    if (v >= 0x80) {
        v = 0x7F;
    }
    return func_800649F8(D_800BC940.unk2, 0, D_800BC940.unk10, v);
}

u_short func_80064990(short a, short b)
{
    short idx = D_800BC940.prog * 16 + (char)D_800BC940.tone;

    return func_800649F8(a, b, D_800BC930[idx].center, D_800BC930[idx].shift);
}

extern u_short D_8007F0F8[]; /* note table */
extern u_short D_8007F110[]; /* fine table */

/* note2pitch2 */
u_short func_800649F8(short note, short fine, u_char center, u_char shift)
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
    pitch = (D_8007F0F8[idx] * D_8007F110[f]) >> 16;
    if (oct >= 0) {
        pitch = 0x3FFF;
    } else {
        pitch += 1 << (-oct - 1);
        pitch >>= -oct;
    }
    return pitch;
}
