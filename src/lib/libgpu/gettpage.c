#include "lib.h"
#include "psyq/libgpu.h"

u_short GetTPage(int tp, int abr, int x, int y)
{
    return getTPage(tp, abr, x, y);
}
