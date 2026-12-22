/* libspu spusettransfermode.c: SpuSetTransferMode, SpuWritePartly */

#include "libspu/libspu_int.h"

void SpuSetTransferMode(long mode)
{
    long m;

    switch (mode) {
    case SpuTransByDMA:
        m = SpuTransByDMA;
        break;
    case SpuTransByIO:
        m = SpuTransByIO;
        break;
    default:
        m = SpuTransByDMA;
        break;
    }
    _spu_trans_mode = mode;
    _spu_transMode = m;
}

/* as SpuWrite, but the next call goes on behind this part */
u_long SpuWritePartly(u_char *addr, u_long size)
{
    long tsa;

    if (size > SPU_TRANS_MAX) {
        size = SPU_TRANS_MAX;
    }
    tsa = _spu_tsa << _spu_mem_mode_plus;
    _spu_Fw(addr, size);
    _spu_tsa = _spu_FsetRXXa(-1, tsa + size);
    if (_spu_transferCallback == 0) {
        _spu_inTransfer = 0;
    }
    return size;
}
