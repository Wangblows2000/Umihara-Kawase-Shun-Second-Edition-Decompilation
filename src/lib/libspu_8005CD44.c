#include "lib.h"

extern u_short D_8007E888[]; /* _spu_ntable */
extern u_short D_8007E8A0[]; /* _spu_ftable */

/* _spu_note2pitch; 30 diffs: the original keeps the quotient bend / 12 as an int in a1 (no short truncation) and reuses the argument registers */
#ifdef NON_MATCHING
u_short func_8005CD44(short cen_hi, short cen_lo, short note_hi, short note_lo)
{
    short bend, octave, idx;
    u_short fine;
    long oct;
    u_long pitch;

    fine = note_lo + cen_lo;
    bend = note_hi + (fine >> 7) - cen_hi;
    oct = bend / 12;
    octave = oct - 2;
    bend = bend % 12;
    fine &= 0x7F;
    idx = bend;
    if (bend < 0) {
        idx = bend + 12;
        octave = oct - 3;
    }
    pitch = (D_8007E888[idx] * D_8007E8A0[fine]) >> 16;
    if (octave >= 0)
        pitch = 0x3FFF;
    else
        pitch = (pitch + (1 << (-octave - 1))) >> -octave;
    return pitch;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005CD44", func_8005CD44);
#endif

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005CD44", func_8005CE14);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005CD44", func_8005CF44);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005CD44", func_8005D1B4);
