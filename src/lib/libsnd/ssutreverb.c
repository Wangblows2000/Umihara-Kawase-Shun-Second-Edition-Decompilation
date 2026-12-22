#include "libsnd/libsnd_int.h"

long SpuSetReverb(long on_off); /* SpuSetReverb */

/* SsUtReverbOff */
void SsUtReverbOff(void)
{
    SpuSetReverb(0);
}

/* SsUtReverbOn */
void SsUtReverbOn(void)
{
    SpuSetReverb(1);
}

extern u_char _svm_vab_used[]; /* _svm_vab_used */
long _SsVmVSetUp(short vab_id, short prog);

/* SsUtSetVagAtr */
short SsUtSetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatr)
{
    short idx;

    if (_svm_vab_used[vabId] == 1) {
        _SsVmVSetUp(vabId, progNum);
        idx = toneNum + _svm_cur.prog * 16;
        _svm_tn[idx].prior = vagatr->prior;
        _svm_tn[idx].mode = vagatr->mode;
        _svm_tn[idx].vol = vagatr->vol;
        _svm_tn[idx].pan = vagatr->pan;
        _svm_tn[idx].center = vagatr->center;
        _svm_tn[idx].shift = vagatr->shift;
        _svm_tn[idx].max = vagatr->max;
        _svm_tn[idx].min = vagatr->min;
        _svm_tn[idx].vibW = vagatr->vibW;
        _svm_tn[idx].vibT = vagatr->vibT;
        _svm_tn[idx].porW = vagatr->porW;
        _svm_tn[idx].porT = vagatr->porT;
        _svm_tn[idx].pbmin = vagatr->pbmin;
        _svm_tn[idx].pbmax = vagatr->pbmax;
        _svm_tn[idx].adsr1 = vagatr->adsr1;
        _svm_tn[idx].adsr2 = vagatr->adsr2;
        _svm_tn[idx].prog = vagatr->prog;
        _svm_tn[idx].vag = vagatr->vag;
        return 0;
    }
    return -1;
}
