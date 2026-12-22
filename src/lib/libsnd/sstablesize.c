#include "libsnd/libsnd_int.h"

extern short _snd_seq_s_max; /* _snd_seq_s_max */
extern short _snd_seq_t_max; /* _snd_seq_t_max */
extern long _snd_openflag;  /* _snd_openflag */

/* SsSetTableSize */
void SsSetTableSize(char *table, short s_max, short t_max)
{
    long i, j;

    _snd_seq_s_max = s_max;
    _snd_seq_t_max = t_max;
    for (i = 0; i < s_max; i++) {
        _ss_score[i] = (SEQ_STRUCT *)(table + i * t_max * sizeof(SEQ_STRUCT));
    }
    for (i = s_max; i < 32; i++) {
        _snd_openflag |= 1 << i;
    }
    for (i = 0; i < _snd_seq_s_max; i++) {
        for (j = 0; j < _snd_seq_t_max; j++) {
            _ss_score[i][j].flags = 0;
            _ss_score[i][j].unk22 = -1;
            _ss_score[i][j].unk23 = 0;
            _ss_score[i][j].unk48 = 0;
            _ss_score[i][j].unk4A = 0;
            _ss_score[i][j].unk9C = 0;
            _ss_score[i][j].unkA0 = 0;
            _ss_score[i][j].unk4C = 0;
            _ss_score[i][j].unkAC = 0;
            _ss_score[i][j].unkA8 = 0;
            _ss_score[i][j].unkA4 = 0;
            _ss_score[i][j].unk4E = 0;
            _ss_score[i][j].voll = 0x7F;
            _ss_score[i][j].volr = 0x7F;
            _ss_score[i][j].unk5C = 0x7F;
            _ss_score[i][j].unk5E = 0x7F;
        }
    }
}
