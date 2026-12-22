#ifndef LIBC_INT_H
#define LIBC_INT_H

/* Private declarations of libc: character classes, output buffer, prnt. */

#include "psyq/types.h"
#include "psyq/stdarg.h"

/* class of each character, index 0..255 (the table of the library starts one
   entry earlier, for the index -1) */
extern u_char _ctype_tab1[];

#define _U 0x01 /* upper case */
#define _L 0x02 /* lower case */
#define _N 0x04 /* digit */
#define _S 0x08 /* white space */
#define _P 0x10 /* punctuation, and the blank */
#define _C 0x20 /* control character */
#define _X 0x40 /* A-F, a-f */
#define _B 0x80 /* blank in other libraries; no ASCII character has it here */

/* writes the characters that putchar has collected */
void _putchar_flush(void);

/* formatted output with putchar; fd is not used */
int prnt(int fd, u_char *fmt, va_list ap);

#endif /* LIBC_INT_H */
