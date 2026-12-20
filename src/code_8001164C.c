#include "common.h"

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short D_8007F31C;           /* current display buffer index */
short D_8007F33A;           /* display enable flag */
unsigned int D_8007F35C;    /* pad state */
short D_8007F364;           /* current OT index */

/* VSync callback: flip display/draw buffers, kick OT, sample pad */
void func_8001164C(void)
{
    if (D_8007F33A) {
        func_800536A0(&D_8007FF68[D_8007F31C]);
        D_8007F31C = !D_8007F31C;
        func_800534D4(&D_8007FEB0[D_8007F31C]);
        func_80053464(&D_8007FC30[D_8007F364]);
    }
    D_8007F35C = func_8005A250(0);
    if (D_8007F35C & 0x10) {
        D_8007F35C |= 0x40;
    }
    if (D_8007F35C & 0x20) {
        D_8007F35C |= 0x80;
    }
    D_8007F35C &= ~0x30;
    func_8003B3A4();
}

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_8001172C);

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", D_80010100);

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", D_80010110);

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", jtbl_80010120);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80011A44);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_8001367C);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013A34);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013A4C);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013A54);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013A5C);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013A64);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013A6C);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013A74);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013A7C);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013AF8);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013B04);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013B34);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013BF0);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013DA0);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80014048);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_800141B0);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_8001435C);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80014864);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80016DD0);

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", D_80010134);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80017894);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_800179FC);
