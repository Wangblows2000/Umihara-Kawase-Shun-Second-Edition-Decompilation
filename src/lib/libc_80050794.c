#include "lib.h"

/* memset */
char *func_80050794(char *s, int c, int n)
{
    char *r;

    if (s == 0 || n <= 0)
        return 0;
    r = s;
    for (; n > 0; n--)
        *s++ = c;
    return r;
}

INCLUDE_ASM("asm/nonmatchings/lib/libc_80050794", func_800507C4);
