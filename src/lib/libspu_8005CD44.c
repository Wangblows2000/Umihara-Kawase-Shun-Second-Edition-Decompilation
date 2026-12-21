#include "lib.h"

extern u_short D_8007E888[]; /* _spu_ntable */
extern u_short D_8007E8A0[]; /* _spu_ftable */

/* _spu_note2pitch; 30 diffs: the original keeps the quotient bend / 12 as an int in a1 (no short truncation) and reuses the argument registers */
#ifdef NON_MATCHING
u_short func_8005CD44(short cen_hi, short cen_lo, short note_hi, short note_lo)
{
    short ns, octave, idx;
    u_short fine;
    u_long pitch;

    fine = note_lo + cen_lo;
    ns = note_hi + (fine >> 7) - cen_hi;
    octave = ns / 12 - 2;
    idx = ns % 12;
    fine &= 0x7F;
    if (idx < 0) {
        idx += 12;
        octave = ns / 12 - 3;
    }
    pitch = (D_8007E888[idx] * D_8007E8A0[fine]) >> 16;
    if (octave >= 0) {
        pitch = 0x3FFF;
    } else {
        pitch += 1 << (-octave - 1);
        pitch >>= -octave;
    }
    return pitch;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005CD44", func_8005CD44);
#endif

#ifdef NON_MATCHING
/* _spu_pitch2note */
long func_8005CE14(short note, short fine, u_short pitch)
{
    long i;
    long bit = 0;
    u_short n, f, q;

    if (pitch >= 0x4000) {
        pitch = 0x3FFF;
    }
    for (i = 0; i < 14; i++) {
        if ((pitch >> i) & 1) {
            bit = i;
        }
    }
    pitch = pitch << (15 - bit);
    for (i = 11; i >= 0; i--) {
        if (pitch >= D_8007E888[i]) {
            n = i;
            break;
        }
    }
    q = ((u_long)pitch << 15) / D_8007E888[n];
    for (i = 127; i >= 0; i--) {
        if (q >= D_8007E8A0[i]) {
            f = i;
            break;
        }
    }
    f = fine + (f + 1);
    n = n + (note + (bit - 12) * 12) + (f >> 7);
    return (n << 8) | (f & 0x7E);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005CD44", func_8005CE14);
#endif

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005CD44", func_8005CF44);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005CD44", func_8005D1B4);
