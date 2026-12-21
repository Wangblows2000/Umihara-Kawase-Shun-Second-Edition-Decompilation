#include "snd_int.h"

/* SpuMalloc; 35 diffs: register choice and reloads of _spu_memList[block] in the split paths */
#ifdef NON_MATCHING
extern long D_8007E810; /* _spu_rev_reserve_wa */
extern long D_8007E814; /* _spu_rev_offsetaddr */
extern long D_8007E7C0; /* _spu_mem_mode_plus */
extern long D_8007E7C8; /* _spu_mem_mode_unitM */
void func_8005BFD4(void); /* _spu_gcSPU */

long func_8005B034(long size)
{
    long i;
    long block;
    long n;
    u_long rev_size;
    u_long tmp_addr, tmp_size;

    i = 0;
    block = -1;
    if (D_8007E810 == 0) {
        rev_size = 0;
    } else {
        rev_size = (0x10000 - D_8007E814) << D_8007E7C0;
    }
    if (size & ~D_8007E7C8) {
        size += D_8007E7C8;
    }
    size >>= D_8007E7C0;
    size <<= D_8007E7C0;
    if (D_8007E880[0].addr & 0x40000000) {
        block = 0;
    } else {
        func_8005BFD4();
        for (; i < D_8007E878; i++) {
            if ((D_8007E880[i].addr & 0x40000000)
                || ((D_8007E880[i].addr & 0x80000000) && D_8007E880[i].size >= (u_long)size)) {
                block = i;
                break;
            }
        }
    }
    if (block == -1) {
        return -1;
    }
    if (D_8007E880[block].addr & 0x40000000) {
        if (block >= D_8007E878) {
            return -1;
        }
        if (D_8007E880[block].size - rev_size < (u_long)size) {
            return -1;
        }
        n = block + 1;
        D_8007E880[n].addr = ((D_8007E880[block].addr & 0x0FFFFFFF) + size) | 0x40000000;
        D_8007E880[n].size = D_8007E880[block].size - size;
        D_8007E87C = n;
        D_8007E880[block].size = size;
        D_8007E880[block].addr &= 0x0FFFFFFF;
        func_8005BFD4();
        return D_8007E880[block].addr;
    }
    if ((u_long)size < D_8007E880[block].size) {
        if (D_8007E87C < D_8007E878) {
            i = D_8007E87C;
            tmp_addr = D_8007E880[i].addr;
            tmp_size = D_8007E880[i].size;
            D_8007E880[i].addr = (D_8007E880[block].addr + size) | 0x80000000;
            D_8007E880[i].size = D_8007E880[block].size - size;
            D_8007E87C = i + 1;
            D_8007E880[i + 1].addr = tmp_addr;
            D_8007E880[i + 1].size = tmp_size;
        }
    }
    D_8007E880[block].size = size;
    D_8007E880[block].addr &= 0x0FFFFFFF;
    func_8005BFD4();
    return D_8007E880[block].addr;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B034", func_8005B034);
#endif
