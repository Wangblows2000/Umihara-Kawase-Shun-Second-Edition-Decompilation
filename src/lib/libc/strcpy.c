#include "lib.h"

/* strcpy */
char *strcpy(char *d, char *s)
{
    char *r;

    if (d == 0 || s == 0)
        return 0;
    r = d;
    while ((*d++ = *s++) != 0)
        ;
    return r;
}
