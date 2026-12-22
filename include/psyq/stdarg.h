#ifndef PSYQ_STDARG_H
#define PSYQ_STDARG_H

/* Arguments of a function with `...`: they are all on the stack, each one
   takes a multiple of 4 bytes. */

typedef char *va_list;

#define __va_rounded_size(TYPE) \
    (((sizeof(TYPE) + sizeof(int) - 1) / sizeof(int)) * sizeof(int))
#define va_start(AP, LAST) (AP = ((char *)&(LAST) + __va_rounded_size(LAST)))
#define va_arg(AP, TYPE) \
    (AP += __va_rounded_size(TYPE), *((TYPE *)(AP - __va_rounded_size(TYPE))))
#define va_end(AP)

#endif /* PSYQ_STDARG_H */
