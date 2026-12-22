#ifndef LIB_H
#define LIB_H

/* Common header for PsyQ library objects (src/lib/). The public headers of the
   libraries are in psyq/, the private ones next to the sources (<lib>_int.h). */

#define INCLUDE_ASM_USE_MACRO_INC 1
#include "include_asm.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

#include "psyq/types.h"

#ifndef NULL
#define NULL 0
#endif

#endif
