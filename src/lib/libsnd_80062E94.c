#include "snd_int.h"

long func_80062D84(long on_off); /* SpuSetReverb */

/* SsUtReverbOff */
void func_80062E94(void)
{
    func_80062D84(0);
}

/* SsUtReverbOn */
void func_80062EB4(void)
{
    func_80062D84(1);
}

extern u_char D_800BC960[]; /* _svm_vab_used */
long func_80066884(short vab_id, short prog);

/* SsUtSetVagAtr */
short func_80062ED4(short vabId, short progNum, short toneNum, VagAtr *vagatr)
{
    short idx;

    if (D_800BC960[vabId] == 1) {
        func_80066884(vabId, progNum);
        idx = toneNum + D_800BC940.prog * 16;
        D_800BC930[idx].prior = vagatr->prior;
        D_800BC930[idx].mode = vagatr->mode;
        D_800BC930[idx].vol = vagatr->vol;
        D_800BC930[idx].pan = vagatr->pan;
        D_800BC930[idx].center = vagatr->center;
        D_800BC930[idx].shift = vagatr->shift;
        D_800BC930[idx].max = vagatr->max;
        D_800BC930[idx].min = vagatr->min;
        D_800BC930[idx].vibW = vagatr->vibW;
        D_800BC930[idx].vibT = vagatr->vibT;
        D_800BC930[idx].porW = vagatr->porW;
        D_800BC930[idx].porT = vagatr->porT;
        D_800BC930[idx].pbmin = vagatr->pbmin;
        D_800BC930[idx].pbmax = vagatr->pbmax;
        D_800BC930[idx].adsr1 = vagatr->adsr1;
        D_800BC930[idx].adsr2 = vagatr->adsr2;
        D_800BC930[idx].prog = vagatr->prog;
        D_800BC930[idx].vag = vagatr->vag;
        return 0;
    }
    return -1;
}
