/* libspu spusetanyvoice.c: _SpuSetAnyVoice */

#include "libspu/libspu_int.h"

/* Changes the bits of the 24 voices in a pair of registers, or in the queue;
   on_off: SPU_ON, SPU_OFF or SPU_BIT. Returns the new bits. */
long _SpuSetAnyVoice(long on_off, u_long bits, long idx1, long idx2)
{
    u_long vbits;

    if (_spu_env & 1) {
        vbits = ((_spu_RQ[idx2 - SPU_REG_KEY_ON] & 0xFF) << 16) | _spu_RQ[idx1 - SPU_REG_KEY_ON];
    } else {
        vbits = ((SPU_REG(idx2) & 0xFF) << 16) | SPU_REG(idx1);
    }
    switch (on_off) {
    case SPU_ON:
        if (_spu_env & 1) {
            _spu_RQ[idx1 - SPU_REG_KEY_ON] |= bits;
            _spu_RQ[idx2 - SPU_REG_KEY_ON] |= (bits >> 16) & 0xFF;
            _spu_RQmask |= 1 << ((idx1 - SPU_REG_KEY_OFF) >> 1);
        } else {
            SPU_REG(idx1) |= bits;
            SPU_REG(idx2) |= (bits >> 16) & 0xFF;
        }
        vbits |= bits & 0xFFFFFF;
        break;
    case SPU_OFF:
        if (_spu_env & 1) {
            _spu_RQ[idx1 - SPU_REG_KEY_ON] &= ~bits;
            _spu_RQ[idx2 - SPU_REG_KEY_ON] &= ~((bits >> 16) & 0xFF);
            _spu_RQmask |= 1 << ((idx1 - SPU_REG_KEY_OFF) >> 1);
        } else {
            SPU_REG(idx1) &= ~bits;
            SPU_REG(idx2) &= ~((bits >> 16) & 0xFF);
        }
        vbits &= ~(bits & 0xFFFFFF);
        break;
    case SPU_BIT:
        if (_spu_env & 1) {
            _spu_RQ[idx1 - SPU_REG_KEY_ON] = bits;
            _spu_RQ[idx2 - SPU_REG_KEY_ON] = (bits >> 16) & 0xFF;
            _spu_RQmask |= 1 << ((idx1 - SPU_REG_KEY_OFF) >> 1);
        } else {
            SPU_REG(idx1) = bits;
            SPU_REG(idx2) = (bits >> 16) & 0xFF;
        }
        vbits = bits & 0xFFFFFF;
        break;
    }
    return vbits & 0xFFFFFF;
}
