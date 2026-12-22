#include "lib.h"

extern char str_NULL[]; /* "<NULL>" */
extern void putchar(char c); /* putchar */
extern void _putchar_flush(void);   /* flush */

/* puts */
void puts(char *s)
{
    char c;

    if (s == 0)
        s = str_NULL;
    while ((c = *s++) != 0)
        putchar(c);
    _putchar_flush();
}

INCLUDE_RODATA("asm/nonmatchings/lib/libc_80057D04", str_NULL);
