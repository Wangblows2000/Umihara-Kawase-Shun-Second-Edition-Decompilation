#ifndef PSYQ_MEMORY_H
#define PSYQ_MEMORY_H

/* Memory blocks. The types are those of the library, not of ISO C: so GCC
   does not take memcpy and memset for its built-in functions, which would
   be expanded in place. src/lib/libcard/format.c needs the built-in memcpy
   and must not include this header. */

#include "psyq/types.h"

char *memcpy(char *d, char *s, int n);
char *memset(char *s, int c, int n);
void *memchr(u_char *s, int c, int n);
char *bcopy(char *s, char *d, int n);
char *bzero(char *s, int n);

#endif /* PSYQ_MEMORY_H */
