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

/* strcmp: matches with the GCC 2.8 combine fix (zero REG_N_REFS of an i2dest
   that the new i2 no longer mentions; scratch gcc-2.7.2.3-gcc28-backports.patch).
   Stock 2.7.2 spills the dead USE pseudo: 16-byte frame */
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
