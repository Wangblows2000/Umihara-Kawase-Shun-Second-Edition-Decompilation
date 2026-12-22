/* libc strcpy: copies a string; returns d */

#include "lib.h"
#include "psyq/strings.h"

char *strcpy(char *d, const char *s)
{
    char *r;

    if (d == 0 || s == 0)
        return 0;
    r = d;
    while ((*d++ = *s++) != 0)
        ;
    return r;
}
