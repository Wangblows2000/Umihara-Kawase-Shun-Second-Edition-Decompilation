/* libspu s_m_f.c: SpuFree */

#include "libspu/libspu_int.h"

/* Joins free blocks that touch, removes empty entries, sorts the list, and gives
   free blocks at its end back to the rest */
void _spu_gcSPU(void)
{
    long i, j;
    u_long addr, size;

    i = 0;
    while (i <= _spu_AllocLastNum) {
        if (_spu_memList[i].addr & SPU_BLOCK_FREE) {
            j = i + 1;
            while (1) {
                if (_spu_memList[j].addr != SPU_BLOCK_UNUSED) {
                    break;
                }
                j++;
            }
            if ((_spu_memList[j].addr & SPU_BLOCK_FREE)
                && (_spu_memList[j].addr & SPU_BLOCK_ADDR)
                       == (_spu_memList[i].addr & SPU_BLOCK_ADDR) + _spu_memList[i].size) {
                _spu_memList[j].addr = SPU_BLOCK_UNUSED;
                _spu_memList[i].size += _spu_memList[j].size;
                continue;
            }
        }
        i++;
    }
    for (i = 0; i <= _spu_AllocLastNum; i++) {
        if (_spu_memList[i].size == 0) {
            _spu_memList[i].addr = SPU_BLOCK_UNUSED;
        }
    }
    for (i = 0; i <= _spu_AllocLastNum; i++) {
        if (_spu_memList[i].addr & SPU_BLOCK_LAST) {
            break;
        }
        for (j = i + 1; j <= _spu_AllocLastNum; j++) {
            if (_spu_memList[j].addr & SPU_BLOCK_LAST) {
                break;
            }
            if ((_spu_memList[j].addr & SPU_BLOCK_ADDR) < (_spu_memList[i].addr & SPU_BLOCK_ADDR)) {
                addr = _spu_memList[i].addr;
                size = _spu_memList[i].size;
                _spu_memList[i].addr = _spu_memList[j].addr;
                _spu_memList[i].size = _spu_memList[j].size;
                _spu_memList[j].addr = addr;
                _spu_memList[j].size = size;
            }
        }
    }
    for (i = 0; i <= _spu_AllocLastNum; i++) {
        if (_spu_memList[i].addr & SPU_BLOCK_LAST) {
            break;
        }
        if (_spu_memList[i].addr == SPU_BLOCK_UNUSED) {
            _spu_memList[i].addr = _spu_memList[_spu_AllocLastNum].addr;
            _spu_memList[i].size = _spu_memList[_spu_AllocLastNum].size;
            _spu_AllocLastNum = i;
            break;
        }
    }
    for (i = _spu_AllocLastNum - 1; i >= 0; i--) {
        if (!(_spu_memList[i].addr & SPU_BLOCK_FREE)) {
            break;
        }
        _spu_memList[i].addr = (_spu_memList[i].addr & SPU_BLOCK_ADDR) | SPU_BLOCK_LAST;
        _spu_memList[i].size += _spu_memList[_spu_AllocLastNum].size;
        _spu_AllocLastNum = i;
    }
}

void SpuFree(u_long addr)
{
    long i = 0;

    if (_spu_AllocBlockNum > 0) {
        do {
            if (_spu_memList[i].addr & SPU_BLOCK_LAST)
                goto end;
            if (_spu_memList[i].addr == addr) {
                _spu_memList[i].addr = addr | SPU_BLOCK_FREE;
                goto end;
            }
            i++;
        } while (i < _spu_AllocBlockNum);
    }
end:
    _spu_gcSPU();
}
