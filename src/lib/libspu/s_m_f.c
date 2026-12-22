#include "libsnd/libsnd_int.h"

void _spu_gcSPU(void); /* _spu_gcSPU */

/* _spu_gcSPU */
void _spu_gcSPU(void)
{
    long i, j;
    u_long addr, size;

    i = 0;
    while (i <= _spu_AllocLastNum) {
        if (_spu_memList[i].addr & 0x80000000) {
            j = i + 1;
            while (1) {
                if (_spu_memList[j].addr != 0x2FFFFFFF) {
                    break;
                }
                j++;
            }
            if ((_spu_memList[j].addr & 0x80000000)
                && (_spu_memList[j].addr & 0x0FFFFFFF) == (_spu_memList[i].addr & 0x0FFFFFFF) + _spu_memList[i].size) {
                _spu_memList[j].addr = 0x2FFFFFFF;
                _spu_memList[i].size += _spu_memList[j].size;
                continue;
            }
        }
        i++;
    }
    for (i = 0; i <= _spu_AllocLastNum; i++) {
        if (_spu_memList[i].size == 0) {
            _spu_memList[i].addr = 0x2FFFFFFF;
        }
    }
    for (i = 0; i <= _spu_AllocLastNum; i++) {
        if (_spu_memList[i].addr & 0x40000000) {
            break;
        }
        for (j = i + 1; j <= _spu_AllocLastNum; j++) {
            if (_spu_memList[j].addr & 0x40000000) {
                break;
            }
            if ((_spu_memList[j].addr & 0x0FFFFFFF) < (_spu_memList[i].addr & 0x0FFFFFFF)) {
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
        if (_spu_memList[i].addr & 0x40000000) {
            break;
        }
        if (_spu_memList[i].addr == 0x2FFFFFFF) {
            _spu_memList[i].addr = _spu_memList[_spu_AllocLastNum].addr;
            _spu_memList[i].size = _spu_memList[_spu_AllocLastNum].size;
            _spu_AllocLastNum = i;
            break;
        }
    }
    for (i = _spu_AllocLastNum - 1; i >= 0; i--) {
        if (!(_spu_memList[i].addr & 0x80000000)) {
            break;
        }
        _spu_memList[i].addr = (_spu_memList[i].addr & 0x0FFFFFFF) | 0x40000000;
        _spu_memList[i].size += _spu_memList[_spu_AllocLastNum].size;
        _spu_AllocLastNum = i;
    }
}

/* SpuFree; 1 diff: maspsx puts the load-delay nop of the memList (symbol) load after the loop label, ASPSX puts it before */
void SpuFree(u_long addr)
{
    long i = 0;

    if (_spu_AllocBlockNum > 0) {
        do {
            if (_spu_memList[i].addr & 0x40000000)
                goto end;
            if (_spu_memList[i].addr == addr) {
                _spu_memList[i].addr = addr | 0x80000000;
                goto end;
            }
            i++;
        } while (i < _spu_AllocBlockNum);
    }
end:
    _spu_gcSPU();
}


