#include "lib.h"

/* bcopy */
char *func_80050754(char *s, char *d, int n)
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
