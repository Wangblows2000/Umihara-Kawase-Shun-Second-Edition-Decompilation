#include "lib.h"
#include "libcd/libcd_int.h"

int StFreeRing(u_long *base)
{
    int i, idx;
    short n;
    StHEADER *h;
    short *p;

    idx = (base - (u_long *)&StRingAddr[StRingSize]) / StSECTOR_WORDS;
    h = &StRingAddr[idx];
    n = h->nSectors;
    if (*(short *)&h->id != StLOCK)
        return 1;
    i = 0;
    if (n > 0) {
        do {
            p = (short *)(StRingAddr + (i + idx));
            *p = StFREE;
        } while (++i < n);
    }
    StRingIdx3 = i + idx;
    return 0;
}
