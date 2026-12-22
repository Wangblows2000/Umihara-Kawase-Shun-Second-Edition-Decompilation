#include "lib.h"

extern long D_8007E808; /* _spu_trans_mode */
extern long D_8007E7CC; /* _spu_inTransfer */
extern long D_8007E800; /* _spu_EVdma */
long TestEvent(long event); /* TestEvent */

/* SpuIsTransferCompleted */
long SpuIsTransferCompleted(long flag)
{
    long event;

    if (D_8007E808 == 1 || D_8007E7CC == 1) {
        return 1;
    }
    event = TestEvent(D_8007E800);
    if (flag == 1) {
        if (event == 0) {
            while (TestEvent(D_8007E800) == 0) {
            }
        }
        event = 1;
        D_8007E7CC = event;
    } else if (event == 1) {
        D_8007E7CC = event;
    }
    return event;
}
