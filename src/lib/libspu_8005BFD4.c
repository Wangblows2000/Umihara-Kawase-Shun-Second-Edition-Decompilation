#include "snd_int.h"

void func_8005BFD4(void); /* _spu_gcSPU */

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005BFD4", func_8005BFD4);

/* SpuFree; 1 diff: maspsx puts the load-delay nop of the memList (symbol) load after the loop label, ASPSX puts it before */
#ifdef NON_MATCHING
void func_8005C2D4(u_long addr)
{
    long i = 0;

    if (D_8007E878 > 0) {
        do {
            if (D_8007E880[i].addr & 0x40000000)
                goto end;
            if (D_8007E880[i].addr == addr) {
                D_8007E880[i].addr = addr | 0x80000000;
                goto end;
            }
            i++;
        } while (i < D_8007E878);
    }
end:
    func_8005BFD4();
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005BFD4", func_8005C2D4);
#endif


