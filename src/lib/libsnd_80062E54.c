#include "snd_int.h"

#ifdef NON_MATCHING
/* matches with -fno-rerun-cse-after-loop */
extern SpuReverbAttr D_800BC840;
void func_80062294(SpuReverbAttr *attr);

/* SsUtSetReverbFeedback */
void func_80062E54(short feedback)
{
    D_800BC840.mask = 0x10;
    D_800BC840.feedback = feedback;
    func_80062294(&D_800BC840);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80062E54", func_80062E54);
#endif
