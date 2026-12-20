#include "lib.h"

/* strncmp */
int func_80050884(char *s1, char *s2, int n)
{
    int r;

    if (s1 == 0 || s2 == 0) {
        r = 0;
        if (s1 != s2)
            r = s1 ? 1 : -1;
        return r;
    }
    while (--n >= 0) {
        if (*s1 != *s2++)
            break;
        if (*s1++ == 0)
            return 0;
    }
    return n < 0 ? 0 : *s1 - *--s2;
}

#ifdef NON_MATCHING
/* strncpy: matches with the GCC 2.8 combine REG_N_REFS fix (scratch
   gcc-2.7.2.3-gcc28-backports.patch); stock 2.7.2 spills a dead USE pseudo */
char *func_80050904(char *d, char *s, int n)
{
    char *r;
    int i;

    if (d == 0 || s == 0)
        return 0;
    r = d;
    for (i = 0; i < n; i++) {
        if ((*d++ = *s++) == 0) {
            for (i++; i < n; i++)
                *d++ = 0;
            return r;
        }
    }
    return r;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libc_80050884", func_80050904);
#endif

typedef char *va_list;

extern int func_800509B4(int, char *, va_list); /* prnt */

#ifdef NON_MATCHING
/* printf: the original stores a0-a3 in the body (a2/a3 through a base
   register sp+0x1C) and reloads fmt from 0x18(sp); 2.7.2's varargs prologue
   stores them before the frame is allocated */
int func_80050974(char *fmt, ...)
{
    va_list ap;

    ap = (va_list)&fmt + sizeof(fmt);
    return func_800509B4(1, fmt, ap);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libc_80050884", func_80050974);
#endif
