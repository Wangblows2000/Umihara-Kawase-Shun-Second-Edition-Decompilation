#include "libsnd/libsnd_int.h"

/* B(0x0A) BIOS stub (WaitEvent?), 16 bytes; splat had merged it with the
   next function */
HANDWRITTEN_ASM(WaitEvent);

/* _SpuIsInAllocateArea */
long _SpuIsInAllocateArea(u_long addr)
{
    long i;
    u_long a;

    if (_spu_memList == 0) {
        return 0;
    }
    i = 0;
    while (1) {
        if (_spu_memList[i].addr & 0x80000000) {
            i++;
            continue;
        }
        if (_spu_memList[i].addr & 0x40000000) {
            break;
        }
        a = _spu_memList[i].addr & 0xFFFFFFF;
        if (a >= addr) {
            return 1;
        }
        if (addr < a + _spu_memList[i].size) {
            return 1;
        }
        i++;
    }
    return 0;
}

/* _SpuIsInAllocateArea_irq */
long _SpuIsInAllocateArea_(u_long addr)
{
    long i;
    u_long a;

    addr <<= _spu_mem_mode_plus;
    if (_spu_memList == 0) {
        return 0;
    }
    i = 0;
    while (1) {
        if (_spu_memList[i].addr & 0x80000000) {
            i++;
            continue;
        }
        if (_spu_memList[i].addr & 0x40000000) {
            break;
        }
        a = _spu_memList[i].addr & 0xFFFFFFF;
        if (a >= addr) {
            return 1;
        }
        if (addr < a + _spu_memList[i].size) {
            return 1;
        }
        i++;
    }
    return 0;
}
