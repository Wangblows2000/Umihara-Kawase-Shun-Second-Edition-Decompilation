#include "lib.h"

extern volatile u_short D_8007E7B0; /* _spu_tsa */
extern long D_8007E7C0;    /* _spu_mem_mode_plus */
long _spu_FsetRXXa(long mode, long addr); /* _spu_FsetRXXa */

/* SpuSetTransferStartAddr */
u_long SpuSetTransferStartAddr(u_long addr)
{
    if (addr - 0x1010 > 0x7EFE8) {
        return 0;
    }
    D_8007E7B0 = _spu_FsetRXXa(-1, addr);
    return D_8007E7B0 << D_8007E7C0;
}
