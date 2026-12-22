#include "snd_int.h"

extern SpuReverbAttr D_800BC840;
void SpuSetReverbModeParam(SpuReverbAttr *attr);
long SpuSetReverb(long on_off); /* SpuSetReverb */

/* SsUtSetReverbType */
short SsUtSetReverbType(short type)
{
    int flag;
    short t;

    flag = 0;
    t = type;
    if (type < 0) {
        flag = 1;
        t = -type;
    }
    if ((u_short)t < 10) {
        D_800BC840.mask = 1;
        if (flag) {
            D_800BC840.mode = (short)(t | 0x100);
        } else {
            D_800BC840.mode = t;
        }
        if (t == 0) {
            SpuSetReverb(0);
        }
        SpuSetReverbModeParam(&D_800BC840);
        return t;
    }
    return -1;
}

extern SpuReverbAttr D_800BC840;

/* SsUtGetReverbType */
short SsUtGetReverbType(void)
{
    return D_800BC840.mode;
}
