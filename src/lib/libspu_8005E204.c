#include "lib.h"

void func_8005BE44(long mode); /* _SpuInit */

/* SpuInit */
void func_8005E204(void)
{
    func_8005BE44(0);
}

extern long D_8007E9A8[]; /* _spu_rev_startaddr */
extern long D_8007E7C0;   /* _spu_mem_mode_plus */
extern long D_8007E7B4;   /* _spu_transMode */
extern void (*volatile D_8007E7D0)(void); /* _spu_transferCallback */
extern long D_8007E800;   /* _spu_EVdma */
extern u_char D_8007EA08[]; /* _spu_zerobuf */

long func_8005E454(u_long addr); /* _SpuIsInAllocateArea_ */
long func_8005B8A8();           /* _spu_t */
void func_8005E3C4(long ev);

/* SpuClearReverbWorkArea */
long func_8005E224(u_long rev_mode)
{
    void (*volatile cb)(void) = 0;
    long mode_fix = 0;
    long trans_mode;
    long more;
    u_long size, addr, n;

    if (rev_mode >= 10 || func_8005E454(D_8007E9A8[rev_mode])) {
        return -1;
    }
    if (rev_mode == 0) {
        size = 0x10 << D_8007E7C0;
        addr = 0xFFF0 << D_8007E7C0;
    } else {
        size = (0x10000 - D_8007E9A8[rev_mode]) << D_8007E7C0;
        addr = D_8007E9A8[rev_mode] << D_8007E7C0;
    }
    trans_mode = D_8007E7B4;
    if (trans_mode == 1) {
        D_8007E7B4 = 0;
        mode_fix = 1;
    }
    more = 1;
    if (D_8007E7D0) {
        cb = D_8007E7D0;
        D_8007E7D0 = 0;
    }
    do {
        n = 0x400;
        if (size <= 0x400) {
            n = size;
            more = 0;
        }
        func_8005B8A8(2, addr);
        func_8005B8A8(1);
        func_8005B8A8(3, D_8007EA08, n);
        func_8005E3C4(D_8007E800);
        size -= 0x400;
        addr += 0x400;
    } while (more);
    if (mode_fix) {
        D_8007E7B4 = trans_mode;
    }
    if (cb) {
        D_8007E7D0 = cb;
    }
    return 0;
}
