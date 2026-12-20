#include "snd_int.h"

extern SpuReverbAttr D_800BC840;
void func_80062294(SpuReverbAttr *attr);

/* SsUtSetReverbFeedback */
void func_80062E54(short feedback)
{
    D_800BC840.mask = 0x10;
    D_800BC840.feedback = feedback;
    func_80062294(&D_800BC840);
}
