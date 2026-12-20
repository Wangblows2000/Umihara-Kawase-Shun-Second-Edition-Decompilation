#include "lib.h"

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005BE44", func_8005BE44);

extern long D_8007E868;
extern long D_8007E800; /* _spu_EVdma */
void func_80051564(void); /* EnterCriticalSection */
void func_80051574(void); /* ExitCriticalSection */
long func_800503F4(u_long desc, long spec, long mode, long (*func)()); /* OpenEvent */
long func_80050414(long event); /* EnableEvent */
void func_8005BFA4(void (*func)()); /* _SpuDataCallback */
void func_8005B744(void); /* _spu_FiDMA */

/* SpuStart */
void func_8005BF2C(void)
{
    if (D_8007E868 == 0) {
        D_8007E868 = 1;
        func_80051564();
        func_8005BFA4(func_8005B744);
        D_8007E800 = func_800503F4(0xF0000009, 0x20, 0x2000, 0);
        func_80050414(D_8007E800);
        func_80051574();
    }
}
