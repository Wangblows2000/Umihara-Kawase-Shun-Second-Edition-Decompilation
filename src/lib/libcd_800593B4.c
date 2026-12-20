#include "lib.h"

/* 32-byte sector header in the ring */
typedef struct {
    short status;
    short unk2;
    short unk4;
    short n;
    int unk8[6];
} StHEAD;

extern StHEAD *D_800B9338;  /* ring */
extern u_long D_800B933C;   /* ring size */
extern int D_800B9324;

/* StFreeRing */
int func_800593B4(u_long *base)
{
    int i, idx;
    short n;
    StHEAD *h;
    short *p;

    idx = (base - (u_long *)&D_800B9338[D_800B933C]) / 504;
    h = &D_800B9338[idx];
    n = h->n;
    if (h->status != 4)
        return 1;
    i = 0;
    if (n > 0) {
        do {
            p = (short *)(D_800B9338 + (i + idx));
            *p = 0;
        } while (++i < n);
    }
    D_800B9324 = i + idx;
    return 0;
}
