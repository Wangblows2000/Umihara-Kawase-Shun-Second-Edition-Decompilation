#include "snd_int.h"

/* _SsGetSeqData; 3 diffs: the original sets v0 = 0 in the slot of a beqz
   to the return, gcc here puts the read_pos store there instead */
#ifdef NON_MATCHING
long func_8005DB84(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    long n;
    u_char c;

    n = *score->read_pos;
    score->read_pos++;
    if (n == 0)
        return 0;
    if (n & 0x80) {
        n &= 0x7F;
        do {
            c = *score->read_pos;
            score->read_pos++;
            n = (n << 7) + (c & 0x7F);
        } while (c & 0x80);
    }
    score->unk88 += n * 10;
    return n * 10;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005DB84", func_8005DB84);
#endif
