#include "libsnd/libsnd_int.h"

extern long _spu_keystat;      /* _spu_keystat */
extern volatile long _spu_RQvoice;      /* _spu_RQvoice */
extern volatile long _spu_RQmask;      /* _spu_RQmask */
extern long _spu_env;      /* _spu_env */
extern volatile u_short _spu_RQ[]; /* _spu_RQ */

/* SpuSetKey */
void SpuSetKey(long on_off, u_long voice_bit)
{
    u_long hi;

    voice_bit &= 0xFFFFFF;
    hi = voice_bit >> 16;
    switch (on_off) {
    case 1:
        if (_spu_env & 1) {
            _spu_RQ[0] = voice_bit;
            _spu_RQ[1] = hi;
            _spu_RQmask |= 1;
            _spu_RQvoice |= voice_bit;
            if (_spu_RQ[2] & voice_bit) {
                _spu_RQ[2] &= ~voice_bit;
            }
            if (_spu_RQ[3] & hi) {
                _spu_RQ[3] &= ~hi;
            }
        } else {
            _spu_RXX->key_on[0] = voice_bit;
            _spu_RXX->key_on[1] = hi;
            _spu_keystat |= voice_bit;
        }
        break;
    case 0:
        if (_spu_env & 1) {
            _spu_RQ[2] = voice_bit;
            _spu_RQ[3] = hi;
            _spu_RQmask |= 1;
            _spu_RQvoice &= ~voice_bit;
            if (_spu_RQ[0] & voice_bit) {
                _spu_RQ[0] &= ~voice_bit;
            }
            if (_spu_RQ[1] & hi) {
                _spu_RQ[1] &= ~hi;
            }
        } else {
            _spu_RXX->key_off[0] = voice_bit;
            _spu_RXX->key_off[1] = hi;
            _spu_keystat &= ~voice_bit;
        }
        break;
    }
}
