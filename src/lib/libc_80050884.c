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

typedef char *va_list;

extern int func_800509B4(int, char *, va_list); /* prnt */

/* printf: not a stdarg function (func_8005B8A8 shows the cc1 varargs prologue,
   which stores a0-a3 before the frame is allocated). The arguments are put in
   their home slots by hand, next to the stacked ones, so prnt can walk them.
   Matches with the 2.8.1 single_set fix in function.c fixup_var_refs_1
   (gcc-2.7.2.3-fixup-singleset.patch); without it fmt is copied through a
   temporary (addu v1,a0,zero) instead of being reloaded from 0x18(sp). */
int func_80050974(char *fmt, int a1, int a2, int a3)
{
    int *ap;

    ap = (int *)&fmt + 1;
    ap[0] = a1;
    ap[1] = a2;
    ap[2] = a3;
    return func_800509B4(1, fmt, (va_list)ap);
}
