#include "lib.h"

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

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80062E94", func_80062ED4);
