/* libc bcopy: copies n bytes from s to d; returns s */

#include "lib.h"
#include "psyq/memory.h"

char *bcopy(char *s, char *d, int n)
{
    char *r;

    if (s == 0)
        return 0;
    r = s;
    while (n > 0) {
        *d++ = *s++;
        n--;
    }
    return r;
}
