/* libgpu SetShadeTex: tge 1: textures keep their colors (no shading) */

#include "lib.h"
#include "psyq/libgpu.h"

void SetShadeTex(void *p, int tge)
{
    setShadeTex(p, tge);
}
