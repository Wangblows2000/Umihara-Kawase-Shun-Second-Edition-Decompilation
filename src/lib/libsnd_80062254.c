#include "snd_int.h"

extern SpuReverbAttr D_800BC840;
void func_80062294(SpuReverbAttr *attr);

/* SsUtSetReverbDelay */
void func_80062254(short delay)
{
    D_800BC840.mask = 8;
    D_800BC840.delay = delay;
    func_80062294(&D_800BC840);
}
