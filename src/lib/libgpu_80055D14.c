#include "lib.h"

typedef struct { unsigned addr : 24; unsigned len : 8; u_char r0, g0, b0, code; } P_TAG;

/* SetSprt */
void func_80055D14(void *p)
{
    ((P_TAG *)p)->len = 4;
    ((P_TAG *)p)->code = 0x64;
}
