/* libspu spusettransferstartaddr.c: address for the next transfer; returns it, or 0 if it is wrong */

#include "libspu/libspu_int.h"

u_long SpuSetTransferStartAddr(u_long addr)
{
    if (addr - SPU_MEM_START > SPU_MEM_SIZE - SPU_MEM_START - 8) {
        return 0;
    }
    _spu_tsa = _spu_FsetRXXa(-1, addr);
    return _spu_tsa << _spu_mem_mode_plus;
}
