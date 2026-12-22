#include "lib.h"

/* 32-byte sector header in the ring */
typedef struct {
    u_short status;
    short unk2;
    short unk4;
    short n;
    int unk8[6];
} StHEAD;

extern StHEAD *StRingAddr;  /* ring */
extern u_long StRingSize;   /* ring size */
extern int StRingIdx3;
extern int StEndFrame;

/* StGetNext */
/* the sector status is volatile (the CD interrupt updates it) */
int StGetNext(u_long **addr, u_long **header)
{
    volatile u_short *h = (volatile u_short *)&StRingAddr[StRingIdx3];

    if (*h == 1) {
        StRingIdx3 = 0;
        if (StEndFrame)
            *h = 0;
        h = (volatile u_short *)&StRingAddr[StRingIdx3];
    }
    if (*h != 2)
        return 1;
    *h = 4;
    *addr = (u_long *)&StRingAddr[StRingSize] + StRingIdx3 * 504;
    *header = (u_long *)h;
    return 0;
}
