#include "lib.h"

/* memchr */
void *func_800510C4(u_char *s, int c, int n)
{
    if (s == 0 || n <= 0)
        return 0;
    while (--n >= 0) {
        if (*s++ == (u_char)c)
            return s - 1;
    }
    return 0;
}

extern char D_8006BD39[];   /* _ctype_ + 1 */
extern int D_8006BDC8;      /* output column */
extern int D_8006BDCC;      /* buffered byte count */
extern char D_800B7678[];   /* output buffer */
extern int func_80050454(int fd, char *buf, int n); /* write */

/* putchar */
void func_80051114(char c)
{
    switch (c) {
    case '\n':
        func_80051114('\r');
        D_8006BDC8 = 0;
        break;
    case '\t':
        do {
            func_80051114(' ');
        } while (D_8006BDC8 & 7);
        return;
    default:
        if (D_8006BD39[(u_char)c] & 0x97)
            D_8006BDC8++;
        break;
    }
    if (D_8006BDCC >= 0x20) {
        func_80050454(1, D_800B7678, D_8006BDCC);
        D_8006BDCC = 0;
    }
    {
        int *p = &D_8006BDCC;
        int n = *p;
        D_800B7678[n] = c;
        *p = n + 1;
    }
}

/* flush */
void func_80051210(void)
{
    if (D_8006BDCC > 0) {
        func_80050454(1, D_800B7678, D_8006BDCC);
        D_8006BDCC = 0;
    }
}

void func_8005124C(char c)
{
    switch (c) {
    case '\n':
        func_80051114('\r');
        D_8006BDC8 = 0;
        break;
    case '\t':
        do {
            func_80051114(' ');
        } while (D_8006BDC8 & 7);
        goto flush;
    default:
        if (D_8006BD39[(u_char)c] & 0x97)
            D_8006BDC8++;
        break;
    }
    if (D_8006BDCC >= 0x20) {
        func_80050454(1, D_800B7678, D_8006BDCC);
        D_8006BDCC = 0;
    }
    {
        int n = D_8006BDCC;
        D_800B7678[n] = c;
        D_8006BDCC = n + 1;
    }
flush:
    if (D_8006BDCC > 0) {
        func_80050454(1, D_800B7678, D_8006BDCC);
        D_8006BDCC = 0;
    }
}

#ifdef NON_MATCHING
/* strlen: the original enters the loop with `j test; nop` after
   `beqz s, ret0` (v0 = 0 in the slot); 2.7.2 lays the null test out differently */
int func_80051374(char *s)
{
    int n;

    n = 0;
    if (s != 0) {
        while (*s++)
            n++;
    }
    return n;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libc_800510C4", func_80051374);
#endif
