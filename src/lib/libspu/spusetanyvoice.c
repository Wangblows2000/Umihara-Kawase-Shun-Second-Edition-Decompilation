#include "libsnd/libsnd_int.h"

extern long _spu_env;               /* _spu_env */
extern volatile u_short _spu_RQ[]; /* _spu_RQ: shadow of SPU regs 0xC4.. */
extern volatile long _spu_RQmask;      /* _spu_RQmask */

/* _SpuSetAnyVoice (ps2sdk libspu2 s_sav.c). The RQ shadow is indexed
   `addr - 0xC4`, which folds to base _spu_RQ-0x188 (= 0x800BB630) — the
   same `sll/addu/lhu` tail as the RXX arm, so jump2 cross-jumps the two
   prologue arms down to just the base load. The vbits expression puts the
   addr2 operand first so its volatile load comes first. */
long _SpuSetAnyVoice(long on_off, u_long bits, long addr1, long addr2)
{
    u_long vbits;

    if (_spu_env & 1) {
        vbits = ((_spu_RQ[addr2 - 0xC4] & 0xFF) << 16) | _spu_RQ[addr1 - 0xC4];
    } else {
        vbits = ((((volatile u_short *)_spu_RXX)[addr2] & 0xFF) << 16)
                | ((volatile u_short *)_spu_RXX)[addr1];
    }
    switch (on_off) {
    case 1:
        if (_spu_env & 1) {
            _spu_RQ[addr1 - 0xC4] |= bits;
            _spu_RQ[addr2 - 0xC4] |= (bits >> 16) & 0xFF;
            _spu_RQmask |= 1 << ((addr1 - 0xC6) >> 1);
        } else {
            ((volatile u_short *)_spu_RXX)[addr1] |= bits;
            ((volatile u_short *)_spu_RXX)[addr2] |= (bits >> 16) & 0xFF;
        }
        vbits |= bits & 0xFFFFFF;
        break;
    case 0:
        if (_spu_env & 1) {
            _spu_RQ[addr1 - 0xC4] &= ~bits;
            _spu_RQ[addr2 - 0xC4] &= ~((bits >> 16) & 0xFF);
            _spu_RQmask |= 1 << ((addr1 - 0xC6) >> 1);
        } else {
            ((volatile u_short *)_spu_RXX)[addr1] &= ~bits;
            ((volatile u_short *)_spu_RXX)[addr2] &= ~((bits >> 16) & 0xFF);
        }
        vbits &= ~(bits & 0xFFFFFF);
        break;
    case 8:
        if (_spu_env & 1) {
            _spu_RQ[addr1 - 0xC4] = bits;
            _spu_RQ[addr2 - 0xC4] = (bits >> 16) & 0xFF;
            _spu_RQmask |= 1 << ((addr1 - 0xC6) >> 1);
        } else {
            ((volatile u_short *)_spu_RXX)[addr1] = bits;
            ((volatile u_short *)_spu_RXX)[addr2] = (bits >> 16) & 0xFF;
        }
        vbits = bits & 0xFFFFFF;
        break;
    }
    return vbits & 0xFFFFFF;
}
