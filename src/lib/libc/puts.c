/* libc puts: writes a string, without a newline */

#include "lib.h"
#include "libc/libc_int.h"
#include "psyq/stdio.h"

void puts(char *s)
{
    char c;

    if (s == 0)
        s = "<NULL>";
    while ((c = *s++) != 0)
        putchar(c);
    _putchar_flush();
}
