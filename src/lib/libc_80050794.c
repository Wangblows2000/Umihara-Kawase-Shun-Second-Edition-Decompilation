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
/* strcmp: only the frame differs. cc1 2.7.2 keeps a pseudo that combine left in
   a USE at a loop label (REG_DEAD distribution) in a stack slot: 16-byte frame */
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
