/* libspu spugetkeystatus.c: SpuGetKeyStatus, SpuSetKeyOnWithAttr, SpuWrite */

#include "libspu/libspu_int.h"

/* State of the first voice in voice_bit: SPU_ON, SPU_OFF, SPU_OFF_ENV_ON,
   SPU_ON_ENV_OFF. voice + ch, not voice[ch]: that gives other code. */
long SpuGetKeyStatus(u_long voice_bit)
{
    long ch = -1;
    long i;
    u_short vol;

    for (i = 0; i < 24; i++) {
        if (voice_bit & (1 << i)) {
            ch = i;
            break;
        }
    }
    if (ch == -1)
        return -1;
    vol = (_spu_RXX->voice + ch)->volumex;
    if (_spu_keystat & (1 << ch)) {
        if (vol)
            return SPU_ON;
        else
            return SPU_ON_ENV_OFF;
    } else {
        if (vol)
            return SPU_OFF_ENV_ON;
        else
            return SPU_OFF;
    }
}

void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr)
{
    SpuSetVoiceAttr(attr);
    SpuSetKey(SPU_ON, attr->voice);
}

/* writes to the sound memory; returns the number of bytes */
u_long SpuWrite(u_char *addr, u_long size)
{
    if (size > SPU_TRANS_MAX) {
        size = SPU_TRANS_MAX;
    }
    _spu_Fw(addr, size);
    if (_spu_transferCallback == 0) {
        _spu_inTransfer = 0;
    }
    return size;
}
