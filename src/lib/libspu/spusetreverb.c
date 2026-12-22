#include "libsnd/libsnd_int.h"

extern long _spu_rev_flag;  /* _spu_rev_flag */
extern long _spu_rev_reserve_wa;  /* _spu_rev_reserve_wa */
extern long _spu_rev_offsetaddr;  /* _spu_rev_offsetaddr */
long _SpuIsInAllocateArea_(u_long addr); /* _SpuIsInAllocateArea_ */

/* SpuSetReverb */
long SpuSetReverb(long on_off)
{
    switch (on_off) {
    case 0:
        _spu_rev_flag = 0;
        _spu_RXX->spucnt &= ~0x80;
        break;
    case 1:
        if (_spu_rev_reserve_wa != on_off && _SpuIsInAllocateArea_(_spu_rev_offsetaddr)) {
            _spu_rev_flag = 0;
            _spu_RXX->spucnt &= ~0x80;
        } else {
            _spu_rev_flag = on_off;
            _spu_RXX->spucnt |= 0x80;
        }
        break;
    }
    return _spu_rev_flag;
}
