#include "lib.h"

/* GetClut */
u_short func_80055BB4(int x, int y)
{
    return (y << 6) | ((x >> 4) & 0x3f);
}
