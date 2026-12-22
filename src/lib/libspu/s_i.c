/* libspu s_i.c: _SpuInit, SpuStart */

#include "libspu/libspu_int.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"

extern long _spu_isCalled; /* 1: SpuStart has been called */

void _SpuInit(long hot)
{
    long i;

    ResetCallback();
    _spu_init(hot);
    if (hot == 0) {
        for (i = 0; i < 24; i++) {
            _spu_voice_centerNote[i] = 0xC000; /* note 192 */
        }
    }
    SpuStart();
    _spu_rev_flag = SPU_OFF;
    _spu_rev_reserve_wa = SPU_OFF;
    _spu_rev_attr.mode = SPU_REV_MODE_OFF;
    _spu_rev_attr.depth_left = 0;
    _spu_rev_attr.depth_right = 0;
    _spu_rev_attr.delay = 0;
    _spu_rev_attr.feedback = 0;
    _spu_rev_offsetaddr = _spu_rev_startaddr[0];
    _spu_FsetRXX(SPU_REG_REV_ADDR, _spu_rev_startaddr[0], 0);
    _spu_AllocBlockNum = 0;
    _spu_AllocLastNum = 0;
    _spu_memList = 0;
    _spu_trans_mode = SpuTransByDMA;
    _spu_transMode = SpuTransByDMA;
    _spu_keystat = 0;
    _spu_RQmask = 0;
    _spu_RQvoice = 0;
    _spu_env = 0;
}

/* Installs the DMA function and opens the event for the end of a transfer, once */
void SpuStart(void)
{
    if (_spu_isCalled == 0) {
        _spu_isCalled = 1;
        EnterCriticalSection();
        _SpuDataCallback(_spu_FiDMA);
        _spu_EVdma = OpenEvent(HwSPU, EvSpCOMP, EvMdNOINTR, 0);
        EnableEvent(_spu_EVdma);
        ExitCriticalSection();
    }
}
