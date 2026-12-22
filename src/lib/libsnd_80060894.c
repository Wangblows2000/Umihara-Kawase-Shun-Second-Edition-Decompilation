#include "lib.h"

void func_80060914(short sep_no, short seq_no, char play_mode, short l_count);

/* SsSeqPlay */
void SsSeqPlay(short seq_no, char play_mode, short l_count)
{
    func_80060914(seq_no, 0, play_mode, l_count);
}

/* SsSepPlay */
void SsSepPlay(short sep_no, short seq_no, char play_mode, short l_count)
{
    func_80060914(sep_no, seq_no, play_mode, l_count);
}
