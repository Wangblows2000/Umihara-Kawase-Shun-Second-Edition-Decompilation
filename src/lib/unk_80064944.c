#include "snd_int.h"

typedef struct {
    char pad0[2];
    char unk2;     /* 0x02 */
    char pad3[0x10 - 0x3];
    u_char unk10;  /* 0x10 */
    u_char unk11;  /* 0x11 */
} SVM_CUR;
extern SVM_CUR D_800BC940; /* _svm_cur */

#ifdef NON_MATCHING
/* matches with -fno-rerun-cse-after-loop */
u_short func_800649F8(char a, long b, u_char c, u_char d);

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
