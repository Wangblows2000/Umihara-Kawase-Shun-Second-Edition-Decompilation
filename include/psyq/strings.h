#ifndef PSYQ_STRINGS_H
#define PSYQ_STRINGS_H

/* Strings. strcpy has the type of GCC's built-in function, which copies
   constant strings in place (src/lib/libcd/iso9660.c). A null pointer is
   allowed everywhere. */

char *strcpy(char *d, const char *s);
char *strncpy(char *d, const char *s, int n);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, int n);
int strlen(const char *s);

/* one character, ctype.c */
char toupper(char c);
char tolower(char c);

#endif /* PSYQ_STRINGS_H */
