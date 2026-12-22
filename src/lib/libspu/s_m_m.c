#include "libsnd/libsnd_int.h"

/* SpuMalloc: take the first free block that fits; the rest of it becomes a new free block */
extern long _spu_rev_reserve_wa; /* _spu_rev_reserve_wa */
extern long _spu_rev_offsetaddr; /* _spu_rev_offsetaddr */
extern long _spu_mem_mode_plus; /* _spu_mem_mode_plus */
extern long _spu_mem_mode_unitM; /* _spu_mem_mode_unitM */
void _spu_gcSPU(void); /* _spu_gcSPU */

long SpuMalloc(long size)
{
    long i;
    long block;
    u_long rev_size;
    u_long tmp_addr, tmp_size;
    u_long new_addr, new_size;

    i = 0;
    block = -1;
    if (_spu_rev_reserve_wa == 0) {
        rev_size = 0;
    } else {
        rev_size = (0x10000 - _spu_rev_offsetaddr) << _spu_mem_mode_plus;
    }
    if (size & ~_spu_mem_mode_unitM) {
        size += _spu_mem_mode_unitM;
    }
    size >>= _spu_mem_mode_plus;
    size <<= _spu_mem_mode_plus;
    if (_spu_memList[0].addr & 0x40000000) {
        block = 0;
    } else {
        _spu_gcSPU();
        for (; i < _spu_AllocBlockNum; i++) {
            if ((_spu_memList[i].addr & 0x40000000)
                || ((_spu_memList[i].addr & 0x80000000) && _spu_memList[i].size >= (u_long)size)) {
                block = i;
                break;
            }
        }
    }
    if (block == -1) {
        return -1;
    }
    if (_spu_memList[block].addr & 0x40000000) {
        if (block >= _spu_AllocBlockNum) {
            return -1;
        }
        if (_spu_memList[block].size - rev_size < (u_long)size) {
            return -1;
        }
        _spu_AllocLastNum = block + 1;
        _spu_memList[_spu_AllocLastNum].addr = ((_spu_memList[block].addr & 0x0FFFFFFF) + size) | 0x40000000;
        _spu_memList[_spu_AllocLastNum].size = _spu_memList[block].size - size;
        _spu_memList[block].size = size;
        _spu_memList[block].addr &= 0x0FFFFFFF;
        _spu_gcSPU();
        return _spu_memList[block].addr;
    }
    if ((u_long)size < _spu_memList[block].size) {
        if (_spu_AllocLastNum < _spu_AllocBlockNum) {
            new_addr = _spu_memList[block].addr + size;
            new_size = _spu_memList[block].size - size;
            tmp_addr = _spu_memList[_spu_AllocLastNum].addr;
            tmp_size = _spu_memList[_spu_AllocLastNum].size;
            _spu_memList[_spu_AllocLastNum].addr = new_addr | 0x80000000;
            _spu_memList[_spu_AllocLastNum].size = new_size;
            _spu_memList[_spu_AllocLastNum + 1].addr = tmp_addr;
            _spu_memList[_spu_AllocLastNum + 1].size = tmp_size;
            _spu_AllocLastNum++;
        }
    }
    _spu_memList[block].size = size;
    _spu_memList[block].addr &= 0x0FFFFFFF;
    _spu_gcSPU();
    return _spu_memList[block].addr;
}
