#include "libsnd/libsnd_int.h"

/* _SsGetSeqData; 3 diffs: the original sets v0 = 0 in the slot of a beqz
   to the return, gcc here puts the read_pos store there instead */
long _SsReadDeltaValue(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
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
