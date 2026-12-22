/* libgpu SetDrawMode: packet that sets drawing mode, texture page and texture window tw (0: none) */

#include "lib.h"
#include "psyq/libgpu.h"

void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw)
{
    setlen(p, 2);
    p->code[0] = 0xe1000000 | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9ff);
    p->code[1] = tw ? 0xe2000000 | ((u_char)tw->y >> 3 << 15) | ((u_char)tw->x >> 3 << 10)
                      | ((~(tw->h - 1) & 0xff) >> 3 << 5) | ((~(tw->w - 1) & 0xff) >> 3)
                    : 0;
}
