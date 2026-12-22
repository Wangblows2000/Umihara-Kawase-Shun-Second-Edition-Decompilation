#include "libsnd/libsnd_int.h"

/* _SsSndCrescendo */
void _SsSndSetVolData(short sep_no, short seq_no, long vol, long v_time)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    long flags = score->flags;

    if (flags & 4) {
        return;
    }
    if (flags & 0x100) {
        return;
    }
    if ((short)vol != 0) {
        score->unk48 = vol;
        score->unk9C = v_time;
        score->unkA0 = 0;
        score->unk4A = 0;
    }
}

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

extern u_char _svm_vab_used[]; /* _svm_vab_used */
extern ProgAtr *_svm_pg; /* _svm_pg */
long _SsVmVSetUp(short vab_id, short prog);

/* SsUtGetProgAtr */
short SsUtGetProgAtr(short vab_id, short prog, ProgAtr *atr)
{
    if (_svm_vab_used[vab_id] == 1) {
        _SsVmVSetUp(vab_id, prog);
        atr->tones = _svm_pg[prog].tones;
        atr->mvol = _svm_pg[prog].mvol;
        atr->prior = _svm_pg[prog].prior;
        atr->mode = _svm_pg[prog].mode;
        atr->mpan = _svm_pg[prog].mpan;
        atr->attr = _svm_pg[prog].attr;
        return 0;
    }
    return -1;
}
