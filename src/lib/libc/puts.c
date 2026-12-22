#include "lib.h"
#include "libc/libc_int.h"
#include "psyq/stdio.h"

extern char str_NULL[]; /* "<NULL>" */

void puts(char *s)
{
    char c;

    if (s == 0)
        s = str_NULL;
    while ((c = *s++) != 0)
        putchar(c);
    _putchar_flush();
}

INCLUDE_RODATA("asm/nonmatchings/lib/libc/puts", str_NULL);
