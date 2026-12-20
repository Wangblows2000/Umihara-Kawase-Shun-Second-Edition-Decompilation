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

extern void (*D_8007EE10[2])(); /* [0] tick function, [1] optional hook */
extern long D_8007EE1C;

void func_80061244(void)
{
    if (D_8007EE10[1] != NULL) {
        D_8007EE10[1]();
    }
    D_8007EE10[0]();
}

void func_80061290(void)
{
    if (D_8007EE1C == 0) {
        D_8007EE1C = 1;
    } else {
        D_8007EE1C = 0;
        D_8007EE10[0]();
    }
}
