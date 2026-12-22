#include "lib.h"

void _SpuInit(long mode); /* _SpuInit */

/* SpuInit */
void SpuInit(void)
{
    _SpuInit(0);
}

extern long _spu_rev_startaddr[]; /* _spu_rev_startaddr */
extern long _spu_mem_mode_plus;   /* _spu_mem_mode_plus */
extern long _spu_transMode;   /* _spu_transMode */
extern void (*volatile _spu_transferCallback)(void); /* _spu_transferCallback */
extern long _spu_EVdma;   /* _spu_EVdma */
extern u_char _spu_zerobuf[]; /* _spu_zerobuf */

long _SpuIsInAllocateArea_(u_long addr); /* _SpuIsInAllocateArea_ */
long _spu_t();           /* _spu_t */
void WaitEvent(long ev);

/* SpuClearReverbWorkArea */
long SpuClearReverbWorkArea(u_long rev_mode)
{
    void (*volatile cb)(void) = 0;
    long mode_fix = 0;
    long trans_mode;
    long more;
    u_long size, addr, n;

    if (rev_mode >= 10 || _SpuIsInAllocateArea_(_spu_rev_startaddr[rev_mode])) {
        return -1;
    }
    if (rev_mode == 0) {
        size = 0x10 << _spu_mem_mode_plus;
        addr = 0xFFF0 << _spu_mem_mode_plus;
    } else {
        size = (0x10000 - _spu_rev_startaddr[rev_mode]) << _spu_mem_mode_plus;
        addr = _spu_rev_startaddr[rev_mode] << _spu_mem_mode_plus;
    }
    trans_mode = _spu_transMode;
    if (trans_mode == 1) {
        _spu_transMode = 0;
        mode_fix = 1;
    }
    more = 1;
    if (_spu_transferCallback) {
        cb = _spu_transferCallback;
        _spu_transferCallback = 0;
    }
    do {
        n = 0x400;
        if (size <= 0x400) {
            n = size;
            more = 0;
        }
        _spu_t(2, addr);
        _spu_t(1);
        _spu_t(3, _spu_zerobuf, n);
        WaitEvent(_spu_EVdma);
        size -= 0x400;
        addr += 0x400;
    } while (more);
    if (mode_fix) {
        _spu_transMode = trans_mode;
    }
    if (cb) {
        _spu_transferCallback = cb;
    }
    return 0;
}
