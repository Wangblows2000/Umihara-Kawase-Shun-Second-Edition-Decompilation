/* libspu isinallocatearea.c: is there an allocated block of sound memory at or behind an address? */

#include "libspu/libspu_int.h"
#include "psyq/libapi.h"

/* BIOS function of libapi; it stands here because its code is between that of libspu */
HANDWRITTEN_ASM(WaitEvent);

/* addr in bytes; not used in this program */
long _SpuIsInAllocateArea(u_long addr)
{
    long i;
    u_long a;

    if (_spu_memList == 0) {
        return 0;
    }
    i = 0;
    while (1) {
        if (_spu_memList[i].addr & SPU_BLOCK_FREE) {
            i++;
            continue;
        }
        if (_spu_memList[i].addr & SPU_BLOCK_LAST) {
            break;
        }
        a = _spu_memList[i].addr & SPU_BLOCK_ADDR;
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

/* addr >> 3, as the start of the reverb work area */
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
        if (_spu_memList[i].addr & SPU_BLOCK_FREE) {
            i++;
            continue;
        }
        if (_spu_memList[i].addr & SPU_BLOCK_LAST) {
            break;
        }
        a = _spu_memList[i].addr & SPU_BLOCK_ADDR;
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
