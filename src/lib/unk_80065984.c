#include "snd_int.h"

typedef struct {
    u_char tones;
    u_char mvol;
    u_char prior;
    u_char mode;
    u_char mpan;
    u_char reserved0;
    short attr;
    u_long reserved1;
    u_long reserved2;
} ProgAtr;

extern ProgAtr *D_800BC924; /* _svm_pg */
extern short D_800BC954;
long func_80066884(short vab_id, short prog);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80065984);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_800659F4);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80065A44);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80065AB4);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80065B04);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80066070);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_800660D4);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_8006611C);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80066164);

INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80066214);
