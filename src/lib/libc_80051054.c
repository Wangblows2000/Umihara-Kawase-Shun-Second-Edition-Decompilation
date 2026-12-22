#include "lib.h"

extern u_char D_8006BD39[];

char toupper(char c)
{
    if (D_8006BD39[(u_char)c] & 2)
        c -= 0x20;
    return c;
}

/* tolower */
char tolower(char c)
{
    if (D_8006BD39[(u_char)c] & 1)
        c += 0x20;
    return c;
}
