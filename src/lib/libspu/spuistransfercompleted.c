#include "lib.h"

extern long _spu_trans_mode; /* _spu_trans_mode */
extern long _spu_inTransfer; /* _spu_inTransfer */
extern long _spu_EVdma; /* _spu_EVdma */
long TestEvent(long event); /* TestEvent */

/* SpuIsTransferCompleted */
long SpuIsTransferCompleted(long flag)
{
    long event;

    if (_spu_trans_mode == 1 || _spu_inTransfer == 1) {
        return 1;
    }
    event = TestEvent(_spu_EVdma);
    if (flag == 1) {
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
