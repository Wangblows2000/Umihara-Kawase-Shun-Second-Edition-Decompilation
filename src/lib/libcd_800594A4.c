#include "lib.h"

/* 32-byte sector header in the ring */
typedef struct {
    u_short status;
    short unk2;
    short unk4;
    short n;
    int unk8[6];
} StHEAD;

extern StHEAD *D_800B9338;  /* ring */
extern u_long D_800B933C;   /* ring size */
extern int D_800B9324;
extern int D_800B932C;

/* StGetNext */
#ifdef NON_MATCHING
/* 1 insn: the original's not-taken branch of the first test goes back to
   the status reload; cse follow-jumps here skips it */
int func_800594A4(u_long **addr, u_long **header)
{
    u_short *h = (u_short *)&D_800B9338[D_800B9324];

    if (*h == 1) {
        D_800B9324 = 0;
        if (D_800B932C)
            *h = 0;
        h = (u_short *)&D_800B9338[D_800B9324];
    }
    if (*h != 2)
        return 1;
    *h = 4;
    *addr = (u_long *)&D_800B9338[D_800B933C] + D_800B9324 * 504;
    *header = (u_long *)h;
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_800594A4", func_800594A4);
#endif
