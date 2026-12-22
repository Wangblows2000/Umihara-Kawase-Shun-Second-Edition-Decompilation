#include "lib.h"
#include "libcd/libcd_int.h"

/* the sector status is volatile (the CD interrupt updates it) */
int StGetNext(u_long **addr, u_long **header)
{
    volatile u_short *h = (volatile u_short *)&StRingAddr[StRingIdx3];

    if (*h == StLOOPEND) {
        StRingIdx3 = 0;
        if (StEndFrame)
            *h = StFREE;
        h = (volatile u_short *)&StRingAddr[StRingIdx3];
    }
    if (*h != StCOMPLETE)
        return 1;
    *h = StLOCK;
    *addr = (u_long *)&StRingAddr[StRingSize] + StRingIdx3 * StSECTOR_WORDS;
    *header = (u_long *)h;
    return 0;
}
