/* libsnd ssutgetvagatr.c: copies the attributes of a tone; returns 0, or -1 if the VAB is not open */

#include "libsnd/libsnd_int.h"

short SsUtGetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatr)
{
    short idx;

    if (_svm_vab_used[vabId] == 1) {
        _SsVmVSetUp(vabId, progNum);
        idx = toneNum + _svm_cur.prog * 16;
        vagatr->prior = _svm_tn[idx].prior;
        vagatr->mode = _svm_tn[idx].mode;
        vagatr->vol = _svm_tn[idx].vol;
        vagatr->pan = _svm_tn[idx].pan;
        vagatr->center = _svm_tn[idx].center;
        vagatr->shift = _svm_tn[idx].shift;
        vagatr->max = _svm_tn[idx].max;
        vagatr->min = _svm_tn[idx].min;
        vagatr->vibW = _svm_tn[idx].vibW;
        vagatr->vibT = _svm_tn[idx].vibT;
        vagatr->porW = _svm_tn[idx].porW;
        vagatr->porT = _svm_tn[idx].porT;
        vagatr->pbmin = _svm_tn[idx].pbmin;
        vagatr->pbmax = _svm_tn[idx].pbmax;
        vagatr->adsr1 = _svm_tn[idx].adsr1;
        vagatr->adsr2 = _svm_tn[idx].adsr2;
        vagatr->prog = _svm_tn[idx].prog;
        vagatr->vag = _svm_tn[idx].vag;
        return 0;
    }
    return -1;
}
