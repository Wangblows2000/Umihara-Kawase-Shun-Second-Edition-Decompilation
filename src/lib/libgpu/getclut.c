/* libgpu GetClut: name of the color table at (x, y) of the frame buffer */

#include "lib.h"
#include "psyq/libgpu.h"

u_short GetClut(int x, int y)
{
    return getClut(x, y);
}
