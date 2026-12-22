/* libc memset.c: memset, strcmp */

#include "lib.h"
#include "psyq/memory.h"
#include "psyq/strings.h"

char *memset(char *s, int c, int n)
{
    char *r;

    if (s == 0 || n <= 0)
        return 0;
    r = s;
    for (; n > 0; n--)
        *s++ = c;
    return r;
}

/* a null pointer is less than any string */
int strcmp(const char *s1, const char *s2)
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
