#include "snd_int.h"

extern SpuReverbAttr D_800BC840;
long func_80062294(SpuReverbAttr *attr); /* SpuSetReverbModeParam */

INCLUDE_ASM("asm/nonmatchings/lib/libspu_80062774", func_80062774);

#ifdef NON_MATCHING
/* matches with -fno-rerun-cse-after-loop */
/* SsUtSetReverbDepth */
void func_80062C44(short ldepth, short rdepth)
{
    D_800BC840.mask = 6;
    D_800BC840.depth.left = ldepth * 0x7FFF / 127;
    D_800BC840.depth.right = rdepth * 0x7FFF / 127;
    func_80062294(&D_800BC840);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_80062774", func_80062C44);
#endif
