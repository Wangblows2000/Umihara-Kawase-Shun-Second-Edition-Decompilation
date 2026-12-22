#include "libsnd/libsnd_int.h"

extern long _spu_trans_mode; /* _spu_trans_mode */
extern long _spu_transMode; /* _spu_transMode */
extern u_short _spu_tsa; /* _spu_tsa */
extern long _spu_transferCallback; /* _spu_transferCallback */
extern long _spu_inTransfer; /* _spu_inTransfer */
void _spu_Fw(u_char *addr, u_long size); /* _spu_Fw */
long _spu_FsetRXXa(long mode, long addr); /* _spu_FsetRXXa */

/* SpuSetTransferMode */
void SpuSetTransferMode(long mode)
{
    long m;

    switch (mode) {
    case 0:
        m = 0;
        break;
    case 1:
        m = 1;
        break;
    default:
        m = 0;
        break;
    }
    _spu_trans_mode = mode;
    _spu_transMode = m;
}

/* SpuWritePartly */
u_long SpuWritePartly(u_char *addr, u_long size)
{
    long tsa;

    if (size > 0x7EFF0) {
        size = 0x7EFF0;
    }
    tsa = _spu_tsa << _spu_mem_mode_plus;
    _spu_Fw(addr, size);
    _spu_tsa = _spu_FsetRXXa(-1, tsa + size);
    if (_spu_transferCallback == 0) {
        _spu_inTransfer = 0;
    }
    return size;
}
