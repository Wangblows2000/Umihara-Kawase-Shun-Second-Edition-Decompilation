/* libspu spuistransfercompleted.c: is the transfer done? flag SPU_TRANSFER_WAIT: waits for it */

#include "libspu/libspu_int.h"
#include "psyq/libapi.h"

long SpuIsTransferCompleted(long flag)
{
    long event;

    if (_spu_trans_mode == SpuTransByIO || _spu_inTransfer == 1) {
        return 1;
    }
    event = TestEvent(_spu_EVdma);
    if (flag == SPU_TRANSFER_WAIT) {
        if (event == 0) {
            while (TestEvent(_spu_EVdma) == 0) {
            }
        }
        event = 1;
        _spu_inTransfer = event;
    } else if (event == 1) {
        _spu_inTransfer = event;
    }
    return event;
}
