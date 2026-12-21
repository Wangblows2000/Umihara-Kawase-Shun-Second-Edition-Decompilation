#include "snd_int.h"

extern u_short D_800BC838;
extern u_short D_800BC83A;
extern u_short D_800BC100;
extern u_short D_800BC102;

/* _SsVmKeyOffNow? clears the current voice and marks it in the key-off masks */
void func_80065124(void)
{
    u_short v = D_800BC940.voice;
    u_short lo, hi;

    if (v < 16) {
        lo = 1 << v;
        hi = 0;
    } else {
        lo = 0;
        hi = 1 << (v - 16);
    }
    D_800BC110[v].unk1D = 0;
    D_800BC110[v].unk4 = 0;
    D_800BC110[v].unk0 = 0;
    D_800BC838 |= lo;
    D_800BC83A |= hi;
    D_800BC100 &= ~D_800BC838;
    D_800BC102 &= ~D_800BC83A;
}

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065124", func_800651E4);
