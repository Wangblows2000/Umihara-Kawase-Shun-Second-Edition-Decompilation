/* libc strncmp.c: strncmp, strncpy, printf */

#include "lib.h"
#include "libc/libc_int.h"
#include "psyq/strings.h"

/* a null pointer is less than any string */
int strncmp(const char *s1, const char *s2, int n)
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

char *strncpy(char *d, const char *s, int n)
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

/* Not a stdarg function: it stores a1 .. a3 in their places on the stack, in front
   of the other arguments, so that prnt finds all in a row. */
int printf(char *fmt, int a1, int a2, int a3)
{
    int *ap;

    ap = (int *)&fmt + 1;
    ap[0] = a1;
    ap[1] = a2;
    ap[2] = a3;
    return prnt(1, (u_char *)fmt, (va_list)ap);
}
