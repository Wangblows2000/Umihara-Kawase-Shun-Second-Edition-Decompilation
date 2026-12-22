/* libspu spusetkey.c: SpuSetKey */

#include "libspu/libspu_int.h"

/* Key on (SPU_ON) or key off (SPU_OFF) of voices. In the queue, [0] and [1] are
   key on, [2] and [3] key off. */
void SpuSetKey(long on_off, u_long voice_bit)
{
    u_long hi;

    voice_bit &= 0xFFFFFF;
    hi = voice_bit >> 16;
    switch (on_off) {
    case SPU_ON:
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
    case SPU_OFF:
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
