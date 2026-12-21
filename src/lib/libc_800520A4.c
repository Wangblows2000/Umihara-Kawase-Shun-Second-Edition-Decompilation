#include "lib.h"

/* bzero */
char *func_800520A4(char *s, int n)
{
    char *r;

    if (s == 0 || n <= 0)
        return 0;
    r = s;
    do {
        *s++ = 0;
    } while (--n > 0);
    return r;
}

BIOS_CALL(func_800520D4, BIOS_B0, 0x4F); /* _card_read */
