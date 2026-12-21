#include "snd_int.h"

/* _SpuSetAnyVoice; far: the original reloads _spu_env and recomputes the register addresses in every case */
#ifdef NON_MATCHING
extern long D_8007E864;    /* _spu_env */
extern u_short D_800BB630[]; /* _spu_RXX shadow */
extern long D_8007E830;    /* _spu_keystat? dirty word bits */

long func_800635C4(long on_off, long bits, long addr1, long addr2)
{
    volatile u_short *rxx;
    u_long vbits;

    rxx = D_800BB630;
    if (!(D_8007E864 & 1)) {
        rxx = (volatile u_short *)D_8007E798;
    }
    vbits = ((rxx[addr2] & 0xFF) << 16) | rxx[addr1];
    switch (on_off) {
    case 1:
        if (D_8007E864 & 1) {
            D_800BB630[addr1] |= bits;
            D_800BB630[addr2] |= (bits >> 16) & 0xFF;
            D_8007E830 |= 1 << ((addr1 - 0xC6) >> 1);
        } else {
            ((volatile u_short *)D_8007E798)[addr1] |= bits;
            ((volatile u_short *)D_8007E798)[addr2] |= (bits >> 16) & 0xFF;
        }
        vbits |= bits & 0xFFFFFF;
        break;
    case 0:
        if (D_8007E864 & 1) {
            D_800BB630[addr1] &= ~bits;
            D_800BB630[addr2] &= ~((bits >> 16) & 0xFF);
            D_8007E830 |= 1 << ((addr1 - 0xC6) >> 1);
        } else {
            ((volatile u_short *)D_8007E798)[addr1] &= ~bits;
            ((volatile u_short *)D_8007E798)[addr2] &= ~((bits >> 16) & 0xFF);
        }
        vbits &= ~(bits & 0xFFFFFF);
        break;
    case 8:
        if (D_8007E864 & 1) {
            D_800BB630[addr1] = bits;
            D_800BB630[addr2] = (bits >> 16) & 0xFF;
            D_8007E830 |= 1 << ((addr1 - 0xC6) >> 1);
        } else {
            ((volatile u_short *)D_8007E798)[addr1] = bits;
            ((volatile u_short *)D_8007E798)[addr2] = (bits >> 16) & 0xFF;
        }
        vbits = bits & 0xFFFFFF;
        break;
    }
    return vbits & 0xFFFFFF;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_800635C4", func_800635C4);
#endif
