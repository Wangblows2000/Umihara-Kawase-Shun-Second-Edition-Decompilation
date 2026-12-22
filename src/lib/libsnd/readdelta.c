/* libsnd readdelta.c: delta times of a sequence */

#include "libsnd/libsnd_int.h"

/* Reads a delta time (7 bits in each byte) and returns it * 10 */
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
    score->total_delta += n * 10;
    return n * 10;
}
