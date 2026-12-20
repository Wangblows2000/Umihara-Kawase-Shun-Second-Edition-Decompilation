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

#ifdef NON_MATCHING
/* strcmp: matches with the GCC 2.8 combine fix (zero REG_N_REFS of an i2dest
   that the new i2 no longer mentions; scratch gcc-2.7.2.3-gcc28-backports.patch).
   Stock 2.7.2 spills the dead USE pseudo: 16-byte frame */
int func_800507C4(char *s1, char *s2)
{
    int r;

    if (s1 == 0 || s2 == 0) {
        r = 0;
        if (s1 != s2)
            r = s1 ? 1 : -1;
        return r;
    }
    while (*s1 == *s2++) {
        if (*s1++ == 0)
            return 0;
    }
    return *s1 - *--s2;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libc_80050794", func_800507C4);
#endif
