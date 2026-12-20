#include "snd_int.h"

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80063964", func_80063964);

/* SpuInitMalloc */
long func_80063CB4(long num, char *top)
{
    if (num > 0) {
        ((SPU_MALLOC *)top)->addr = 0x40001010;
        D_8007E880 = (SPU_MALLOC *)top;
        D_8007E87C = 0;
        D_8007E878 = num;
        ((SPU_MALLOC *)top)->size = (0x10000 << D_8007E7C0) - 0x1010;
        return num;
    }
    return 0;
}
