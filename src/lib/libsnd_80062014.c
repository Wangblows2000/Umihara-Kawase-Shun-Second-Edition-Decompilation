#include "snd_int.h"

extern u_char D_800BC960[]; /* _svm_vab_used */
long func_80066884(short vab_id, short prog);

/* SsUtGetVagAtr */
short func_80062014(short vabId, short progNum, short toneNum, VagAtr *vagatr)
{
    short idx;

    if (D_800BC960[vabId] == 1) {
        func_80066884(vabId, progNum);
        idx = toneNum + D_800BC940.prog * 16;
        vagatr->prior = D_800BC930[idx].prior;
        vagatr->mode = D_800BC930[idx].mode;
        vagatr->vol = D_800BC930[idx].vol;
        vagatr->pan = D_800BC930[idx].pan;
        vagatr->center = D_800BC930[idx].center;
        vagatr->shift = D_800BC930[idx].shift;
        vagatr->max = D_800BC930[idx].max;
        vagatr->min = D_800BC930[idx].min;
        vagatr->vibW = D_800BC930[idx].vibW;
        vagatr->vibT = D_800BC930[idx].vibT;
        vagatr->porW = D_800BC930[idx].porW;
        vagatr->porT = D_800BC930[idx].porT;
        vagatr->pbmin = D_800BC930[idx].pbmin;
        vagatr->pbmax = D_800BC930[idx].pbmax;
        vagatr->adsr1 = D_800BC930[idx].adsr1;
        vagatr->adsr2 = D_800BC930[idx].adsr2;
        vagatr->prog = D_800BC930[idx].prog;
        vagatr->vag = D_800BC930[idx].vag;
        return 0;
    }
    return -1;
}
