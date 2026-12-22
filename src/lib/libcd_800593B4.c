#include "lib.h"

/* 32-byte sector header in the ring */
typedef struct {
    short status;
    short unk2;
    short unk4;
    short n;
    int unk8[6];
} StHEAD;

extern StHEAD *StRingAddr;  /* ring */
extern u_long StRingSize;   /* ring size */
extern int StRingIdx3;

/* StFreeRing */
int StFreeRing(u_long *base)
{
    int i, idx;
    short n;
    StHEAD *h;
    short *p;

    idx = (base - (u_long *)&StRingAddr[StRingSize]) / 504;
    h = &StRingAddr[idx];
    n = h->n;
    if (h->status != 4)
        return 1;
    i = 0;
    if (n > 0) {
        do {
            p = (short *)(StRingAddr + (i + idx));
            *p = 0;
        } while (++i < n);
    }
    StRingIdx3 = i + idx;
    return 0;
}
