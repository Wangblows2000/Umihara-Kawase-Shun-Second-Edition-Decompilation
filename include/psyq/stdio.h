#ifndef PSYQ_STDIO_H
#define PSYQ_STDIO_H

/* Text output of the C library. */

/* The definition of printf (src/lib/libc/strncmp.c) is no stdarg function,
   that file cannot include this header. */
int printf(char *fmt, ...);
void puts(char *s);
void putchar(char c);

#endif /* PSYQ_STDIO_H */
