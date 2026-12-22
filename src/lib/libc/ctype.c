/* libc ctype.c: toupper, tolower */

#include "lib.h"
#include "libc/libc_int.h"
#include "psyq/strings.h"

char toupper(char c)
{
    if (_ctype_tab1[(u_char)c] & _L)
        c -= 0x20;
    return c;
}

char tolower(char c)
{
    if (_ctype_tab1[(u_char)c] & _U)
        c += 0x20;
    return c;
}
