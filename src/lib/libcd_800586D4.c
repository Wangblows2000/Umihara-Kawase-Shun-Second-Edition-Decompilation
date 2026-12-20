#include "lib.h"

/* libcd cdread.c */

typedef void (*CdlCB)(u_char, u_char *);

extern CdlCB D_8007D128; /* CdRead callback */
extern int D_8007D12C;   /* CdRead mode flags */

INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_800586D4);

INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_80058708);

INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_8005897C);

INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_80058A4C);

INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_80058C34);

INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_80058DD4);

INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_80058F70);

/* CdReadCallback */
CdlCB func_80059074(CdlCB func)
{
    CdlCB old = D_8007D128;
    D_8007D128 = func;
    return old;
}

/* CdReadMode? */
int func_80059088(int mode)
{
    int old = D_8007D12C;
    D_8007D12C = mode;
    return old;
}
