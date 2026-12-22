#include "libsnd/libsnd_int.h"

extern long _spu_keystat; /* _spu_keystat */

/* SpuGetKeyStatus: `voice + ch` (not `voice[ch]`) computes ch*16 first; that also keeps the ch == -1 branch layout */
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
            return 1;
        else
            return 3;
    } else {
        if (vol)
            return 2;
        else
            return 0;
    }
}

void SpuSetVoiceAttr(void *attr); /* SpuSetVoiceAttr */
void SpuSetKey(long on_off, u_long voice_bit); /* SpuSetKey */

/* SpuSetKeyOnWithAttr */
void SpuSetKeyOnWithAttr(u_long *attr)
{
    SpuSetVoiceAttr(attr);
    SpuSetKey(1, attr[0]);
}

extern long _spu_transferCallback; /* _spu_transferCallback */
extern long _spu_inTransfer; /* _spu_inTransfer */
void _spu_Fw(u_char *addr, u_long size); /* _spu_Fw */

/* SpuWrite */
u_long SpuWrite(u_char *addr, u_long size)
{
    if (size > 0x7EFF0) {
        size = 0x7EFF0;
    }
    _spu_Fw(addr, size);
    if (_spu_transferCallback == 0) {
        _spu_inTransfer = 0;
    }
    return size;
}
