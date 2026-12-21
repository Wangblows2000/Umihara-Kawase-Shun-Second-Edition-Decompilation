#include "snd_int.h"

extern long D_8007E80C;  /* _spu_rev_flag */
extern long D_8007E810;  /* _spu_rev_reserve_wa */
extern long D_8007E814;  /* _spu_rev_offsetaddr */
long func_8005E454(u_long addr); /* _SpuIsInAllocateArea_ */

/* SpuSetReverb */
long func_80062D84(long on_off)
{
    switch (on_off) {
    case 0:
        D_8007E80C = 0;
        D_8007E798->spucnt &= ~0x80;
        break;
    case 1:
        if (D_8007E810 != on_off && func_8005E454(D_8007E814)) {
            D_8007E80C = 0;
            D_8007E798->spucnt &= ~0x80;
        } else {
            D_8007E80C = on_off;
            D_8007E798->spucnt |= 0x80;
        }
        break;
    }
    return D_8007E80C;
}
