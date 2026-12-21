#include "snd_int.h"

/* B(0x0A) BIOS stub (WaitEvent?), 16 bytes; splat had merged it with the
   next function */
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005E3C4", func_8005E3C4);

/* _SpuIsInAllocateArea */
long func_8005E3D4(u_long addr)
{
    long i;
    u_long a;

    if (D_8007E880 == 0) {
        return 0;
    }
    i = 0;
    while (1) {
        if (D_8007E880[i].addr & 0x80000000) {
            i++;
            continue;
        }
        if (D_8007E880[i].addr & 0x40000000) {
            break;
        }
        a = D_8007E880[i].addr & 0xFFFFFFF;
        if (a >= addr) {
            return 1;
        }
        if (addr < a + D_8007E880[i].size) {
            return 1;
        }
        i++;
    }
    return 0;
}

/* _SpuIsInAllocateArea_irq */
long func_8005E454(u_long addr)
{
    long i;
    u_long a;

    addr <<= D_8007E7C0;
    if (D_8007E880 == 0) {
        return 0;
    }
    i = 0;
    while (1) {
        if (D_8007E880[i].addr & 0x80000000) {
            i++;
            continue;
        }
        if (D_8007E880[i].addr & 0x40000000) {
            break;
        }
        a = D_8007E880[i].addr & 0xFFFFFFF;
        if (a >= addr) {
            return 1;
        }
        if (addr < a + D_8007E880[i].size) {
            return 1;
        }
        i++;
    }
    return 0;
}
