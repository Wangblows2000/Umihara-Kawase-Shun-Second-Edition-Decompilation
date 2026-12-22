/* libgpu AddPrims: links the packets p0 .. p1 into the ordering table entry ot */

#include "lib.h"
#include "psyq/libgpu.h"

void AddPrims(void *ot, void *p0, void *p1)
{
    addPrims(ot, p0, p1);
}
