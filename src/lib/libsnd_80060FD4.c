#include "lib.h"

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80060FD4", func_80060FD4);

void func_80060FD4(long mode); /* _SsStart */

/* SsStart */
void func_80061204(void)
{
    func_80060FD4(1);
}

/* SsStart2 */
void func_80061224(void)
{
    func_80060FD4(0);
}

#ifdef NON_MATCHING
/* matches with -fno-rerun-cse-after-loop */
extern void (*D_8007EE14[])();

void func_80061244(void)
{
    if (D_8007EE14[0] != 0) {
        D_8007EE14[0]();
    }
    D_8007EE14[-1]();
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80060FD4", func_80061244);
#endif

extern long D_8007EE1C;
extern void (*D_8007EE10)();

void func_80061290(void)
{
    if (D_8007EE1C == 0) {
        D_8007EE1C = 1;
    } else {
        D_8007EE1C = 0;
        D_8007EE10();
    }
}
