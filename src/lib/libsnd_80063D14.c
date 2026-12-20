#include "lib.h"

extern long D_8007E7CC; /* _spu_inTransfer */

/* _spu_setInTransfer */
void func_80063D14(long mode)
{
    if (mode == 1) {
        D_8007E7CC = 0;
    } else {
        D_8007E7CC = 1;
    }
}

extern long D_8007E7CC; /* _spu_inTransfer */

/* _spu_getInTransfer */
long func_80063D3C(void)
{
    return D_8007E7CC != 1;
}

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80063D14", func_80063D54);

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80063D14", func_80064270);

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80063D14", func_800643D0);

void func_80064270(short seq_sep_no, short vab_id, short prog, u_short note); /* _SsVmKeyOff */

/* SsVoKeyOff */
void func_800644BC(short vab_id, short prog, u_short note)
{
    func_80064270(0x21, vab_id, prog, note);
}

void func_800644F0(void)
{
}
