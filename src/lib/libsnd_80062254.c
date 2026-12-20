#include "snd_int.h"

#ifdef NON_MATCHING
/* matches with -fno-rerun-cse-after-loop */
extern SpuReverbAttr D_800BC840;
void func_80062294(SpuReverbAttr *attr);

/* SsUtSetReverbDelay */
void func_80062254(short delay)
{
    D_800BC840.mask = 8;
    D_800BC840.delay = delay;
    func_80062294(&D_800BC840);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80062254", func_80062254);
#endif
