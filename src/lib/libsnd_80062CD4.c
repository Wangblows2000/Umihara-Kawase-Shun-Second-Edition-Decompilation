#include "snd_int.h"

#ifdef NON_MATCHING
/* matches with -fno-rerun-cse-after-loop */
extern SpuReverbAttr D_800BC840;
void func_80062294(SpuReverbAttr *attr);
long func_80062D84(long on_off); /* SpuSetReverb */

/* SsUtSetReverbType */
short func_80062CD4(short type)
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
            func_80062D84(0);
        }
        func_80062294(&D_800BC840);
        return t;
    }
    return -1;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80062CD4", func_80062CD4);
#endif

extern SpuReverbAttr D_800BC840;

/* SsUtGetReverbType */
short func_80062D70(void)
{
    return D_800BC840.mode;
}
