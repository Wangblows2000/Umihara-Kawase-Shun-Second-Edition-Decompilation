/* libsnd sndplay.c: tick of a sequence that is played */

#include "libsnd/libsnd_int.h"

void _SsSndPlay(short sep_no, short seq_no)
{
    _SsSeqPlay(sep_no, seq_no);
}
