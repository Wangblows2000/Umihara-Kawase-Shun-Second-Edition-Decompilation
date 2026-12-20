#include "lib.h"

/* bzero */
char *func_800520A4(char *s, int n)
{
    char *r;

    if (s == 0 || n <= 0)
        return 0;
    r = s;
    do {
        *s++ = 0;
    } while (--n > 0);
    return r;
}

INCLUDE_ASM("asm/nonmatchings/lib/libc_800520A4", func_800520D4);
