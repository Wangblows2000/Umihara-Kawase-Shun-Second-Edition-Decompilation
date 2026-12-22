/* libsnd sstablesize.c: SsSetTableSize: table of the sequences, s_max * t_max * SS_SEQ_TABSIZ bytes */

#include "libsnd/libsnd_int.h"

void SsSetTableSize(char *table, short s_max, short t_max)
{
    long i, j;

    _snd_seq_s_max = s_max;
    _snd_seq_t_max = t_max;
    for (i = 0; i < s_max; i++) {
        _ss_score[i] = (SEQ_STRUCT *)(table + i * t_max * sizeof(SEQ_STRUCT));
    }
    for (i = s_max; i < SND_SEQ_MAX; i++) {
        _snd_openflag |= 1 << i;
    }
    for (i = 0; i < _snd_seq_s_max; i++) {
        for (j = 0; j < _snd_seq_t_max; j++) {
            _ss_score[i][j].flags = 0;
            _ss_score[i][j].next_sep = -1;
            _ss_score[i][j].next_seq = 0;
            _ss_score[i][j].fade_vol = 0;
            _ss_score[i][j].fade_done = 0;
            _ss_score[i][j].fade_time = 0;
            _ss_score[i][j].fade_tick = 0;
            _ss_score[i][j].unused4C = 0;
            _ss_score[i][j].tempo_goal = 0;
            _ss_score[i][j].tempo_time = 0;
            _ss_score[i][j].unusedA4 = 0;
            _ss_score[i][j].tempo_step = 0;
            _ss_score[i][j].voll = 0x7F;
            _ss_score[i][j].volr = 0x7F;
            _ss_score[i][j].cur_voll = 0x7F;
            _ss_score[i][j].cur_volr = 0x7F;
        }
    }
}
