#include "lib.h"

/* memchr */
void *memchr(u_char *s, int c, int n)
{
    if (s == 0 || n <= 0)
        return 0;
    while (--n >= 0) {
        if (*s++ == (u_char)c)
            return s - 1;
    }
    return 0;
}

extern char _ctype_tab1[];   /* _ctype_ + 1 */
extern int putchar_col;      /* output column */
extern int putchar_cnt;      /* buffered byte count */
extern char putchar_buf[];   /* output buffer */
extern int write(int fd, char *buf, int n); /* write */

/* putchar */
void putchar(char c)
{
    switch (c) {
    case '\n':
        putchar('\r');
        putchar_col = 0;
        break;
    case '\t':
        do {
            putchar(' ');
        } while (putchar_col & 7);
        return;
    default:
        if (_ctype_tab1[(u_char)c] & 0x97)
            putchar_col++;
        break;
    }
    if (putchar_cnt >= 0x20) {
        write(1, putchar_buf, putchar_cnt);
        putchar_cnt = 0;
    }
    {
        int *p = &putchar_cnt;
        int n = *p;
        putchar_buf[n] = c;
        *p = n + 1;
    }
}

/* flush */
void _putchar_flush(void)
{
    if (putchar_cnt > 0) {
        write(1, putchar_buf, putchar_cnt);
        putchar_cnt = 0;
    }
}

void _putchar_nobuf(char c)
{
    switch (c) {
    case '\n':
        putchar('\r');
        putchar_col = 0;
        break;
    case '\t':
        do {
            putchar(' ');
        } while (putchar_col & 7);
        goto flush;
    default:
        if (_ctype_tab1[(u_char)c] & 0x97)
            putchar_col++;
        break;
    }
    if (putchar_cnt >= 0x20) {
        write(1, putchar_buf, putchar_cnt);
        putchar_cnt = 0;
    }
    {
        int n = putchar_cnt;
        putchar_buf[n] = c;
        putchar_cnt = n + 1;
    }
flush:
    if (putchar_cnt > 0) {
        write(1, putchar_buf, putchar_cnt);
        putchar_cnt = 0;
    }
}

/* strlen: the original enters the loop with `j test; nop` after
   `beqz s, ret0` (v0 = 0 in the slot); 2.7.2 lays the null test out differently */
int strlen(char *s)
{
    int n;

    n = 0;
    if (s == 0)
        return 0;
    while (*s++)
        n++;
    return n;
}
