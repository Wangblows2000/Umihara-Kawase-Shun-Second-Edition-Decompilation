#include "snd_int.h"

u_short func_800649F8(char a, long b, u_char c, u_char d);

#ifdef NON_MATCHING
/* matches with -fno-rerun-cse-after-loop */
u_short func_80064944(void)
{
    u_char v = D_800BC940.unk11;

    if (v >= 0x80) {
        v = 0x7F;
    }
    return func_800649F8(D_800BC940.unk2, 0, D_800BC940.unk10, v);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/unk_80064944", func_80064944);
#endif

INCLUDE_ASM("asm/nonmatchings/lib/unk_80064944", func_80064990);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80064944", func_800649F8);
