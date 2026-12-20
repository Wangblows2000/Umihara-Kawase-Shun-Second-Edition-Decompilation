#include "lib.h"

typedef struct { unsigned addr : 24; unsigned len : 8; u_char r0, g0, b0, code; } P_TAG;

/* SetSprt16 */
void func_80055CF4(void *p)
{
    ((P_TAG *)p)->len = 3;
    ((P_TAG *)p)->code = 0x7c;
}
