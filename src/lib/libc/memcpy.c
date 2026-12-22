/* libc memcpy: copies n bytes; returns d */

#include "lib.h"
#include "psyq/memory.h"

char *memcpy(char *d, char *s, int n)
{
    char *r;

    if (d == 0)
        return 0;
    r = d;
    while (n > 0) {
        *d++ = *s++;
        n--;
    }
    return r;
}
