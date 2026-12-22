#include "lib.h"

extern u_char _ctype_tab1[];

char toupper(char c)
{
    if (_ctype_tab1[(u_char)c] & 2)
        c -= 0x20;
    return c;
}

/* tolower */
char tolower(char c)
{
    if (_ctype_tab1[(u_char)c] & 1)
        c += 0x20;
    return c;
}
