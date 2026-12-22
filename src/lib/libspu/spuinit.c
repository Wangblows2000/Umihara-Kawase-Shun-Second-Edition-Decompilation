/* libspu spuinit.c: SpuInit, SpuClearReverbWorkArea */

#include "libspu/libspu_int.h"
#include "psyq/libapi.h"

#define ZEROBUF_SIZE 0x400
extern u_char _spu_zerobuf[]; /* ZEROBUF_SIZE zeros */

void SpuInit(void)
{
    _SpuInit(0);
}

/* Clears the work area of the reverb mode rev_mode by DMA and waits for the end.
   Returns 0, or -1 if the area is in use. */
long SpuClearReverbWorkArea(u_long rev_mode)
{
    void (*volatile cb)(void) = 0;
    long mode_fix = 0;
    long trans_mode;
    long more;
    u_long size, addr, n;

    if (rev_mode >= SPU_REV_MODE_MAX || _SpuIsInAllocateArea_(_spu_rev_startaddr[rev_mode])) {
        return -1;
    }
    if (rev_mode == SPU_REV_MODE_OFF) {
        size = 0x10 << _spu_mem_mode_plus;
        addr = 0xFFF0 << _spu_mem_mode_plus;
    } else {
        size = (0x10000 - _spu_rev_startaddr[rev_mode]) << _spu_mem_mode_plus;
        addr = _spu_rev_startaddr[rev_mode] << _spu_mem_mode_plus;
    }
    trans_mode = _spu_transMode;
    if (trans_mode == SpuTransByIO) {
        _spu_transMode = SpuTransByDMA;
        mode_fix = 1;
    }
    more = 1;
    if (_spu_transferCallback) {
        cb = _spu_transferCallback;
        _spu_transferCallback = 0;
    }
    do {
        n = ZEROBUF_SIZE;
        if (size <= ZEROBUF_SIZE) {
            n = size;
            more = 0;
        }
        _spu_t(SPU_T_ADDR, addr);
        _spu_t(SPU_T_WRITE);
        _spu_t(SPU_T_START, _spu_zerobuf, n);
        WaitEvent(_spu_EVdma);
        size -= ZEROBUF_SIZE;
        addr += ZEROBUF_SIZE;
    } while (more);
    if (mode_fix) {
        _spu_transMode = trans_mode;
    }
    if (cb) {
        _spu_transferCallback = cb;
    }
    return 0;
}
