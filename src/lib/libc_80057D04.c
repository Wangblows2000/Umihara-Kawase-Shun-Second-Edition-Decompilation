#include "lib.h"

extern char D_800111CC[]; /* "<NULL>" */
extern void func_80051114(char c); /* putchar */
extern void func_80051210(void);   /* flush */

/* puts */
void func_80057D04(char *s)
{
    char c;

    if (s == 0)
        s = D_800111CC;
    while ((c = *s++) != 0)
        func_80051114(c);
    func_80051210();
}

INCLUDE_RODATA("asm/nonmatchings/lib/libc_80057D04", D_800111CC);
