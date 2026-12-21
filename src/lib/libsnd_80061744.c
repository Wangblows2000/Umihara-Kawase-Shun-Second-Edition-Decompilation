#include "snd_int.h"

extern short D_800BC0F0; /* _snd_seq_s_max */
extern short D_800BC0F2; /* _snd_seq_t_max */
extern long D_800BB868;  /* _snd_openflag */

#ifdef NON_MATCHING
/* SsSetTableSize: 4 insns, the store of s_max is scheduled after its sign
   extension (target: before). decomp-permuter: `i = s_max; D_800BC0F0 = i;`
   (i reused as a temp) matches exactly; no natural form found yet. */
void func_80061744(char *table, short s_max, short t_max)
{
    long i, j;

    D_800BC0F0 = s_max;
    D_800BC0F2 = t_max;
    for (i = 0; i < s_max; i++) {
        D_800BB870[i] = (SEQ_STRUCT *)(table + i * t_max * sizeof(SEQ_STRUCT));
    }
    for (i = s_max; i < 32; i++) {
        D_800BB868 |= 1 << i;
    }
    for (i = 0; i < D_800BC0F0; i++) {
        for (j = 0; j < D_800BC0F2; j++) {
            D_800BB870[i][j].flags = 0;
            D_800BB870[i][j].unk22 = -1;
            D_800BB870[i][j].unk23 = 0;
            D_800BB870[i][j].unk48 = 0;
            D_800BB870[i][j].unk4A = 0;
            D_800BB870[i][j].unk9C = 0;
            D_800BB870[i][j].unkA0 = 0;
            D_800BB870[i][j].unk4C = 0;
            D_800BB870[i][j].unkAC = 0;
            D_800BB870[i][j].unkA8 = 0;
            D_800BB870[i][j].unkA4 = 0;
            D_800BB870[i][j].unk4E = 0;
            D_800BB870[i][j].voll = 0x7F;
            D_800BB870[i][j].volr = 0x7F;
            D_800BB870[i][j].unk5C = 0x7F;
            D_800BB870[i][j].unk5E = 0x7F;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80061744", func_80061744);
#endif
