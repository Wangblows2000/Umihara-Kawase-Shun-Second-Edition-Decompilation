/* libspu spusetreverb.c: SpuSetReverb */

#include "libspu/libspu_int.h"

/* Switches the reverb. It stays off if there are allocated blocks in its work area. Returns the new state. */
long SpuSetReverb(long on_off)
{
    switch (on_off) {
    case SPU_OFF:
        _spu_rev_flag = SPU_OFF;
        _spu_RXX->spucnt &= ~SPU_CNT_REVERB;
        break;
    case SPU_ON:
        if (_spu_rev_reserve_wa != on_off && _SpuIsInAllocateArea_(_spu_rev_offsetaddr)) {
            _spu_rev_flag = SPU_OFF;
            _spu_RXX->spucnt &= ~SPU_CNT_REVERB;
        } else {
            _spu_rev_flag = on_off;
            _spu_RXX->spucnt |= SPU_CNT_REVERB;
        }
        break;
    }
    return _spu_rev_flag;
}
