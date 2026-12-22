/* libgpu AddPrim: links packet p into the ordering table entry ot */

#include "lib.h"
#include "psyq/libgpu.h"

void AddPrim(void *ot, void *p)
{
    addPrim(ot, p);
}
