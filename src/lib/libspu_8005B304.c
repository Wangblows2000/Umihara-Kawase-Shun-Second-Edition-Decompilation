#include "snd_int.h"

extern long D_8007E7C0; /* _spu_mem_mode_plus */

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B304);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B584);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B744);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B800);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B8A8);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005BB28);

extern u_short D_8007E7B0; /* _spu_tsa */
long func_8005B8A8(); /* _spu_t */

/* _spu_write */
long func_8005BBAC(u_char *addr, long size)
{
    func_8005B8A8(2, D_8007E7B0 << D_8007E7C0);
    func_8005B8A8(0);
    func_8005B8A8(3, addr, size);
    return size;
}

/* _spu_FsetRXX */
void func_8005BC10(long idx, u_long val, long flag)
{
    if (!flag) {
        ((volatile u_short *)D_8007E798)[idx] = val;
    } else {
        ((volatile u_short *)D_8007E798)[idx] = val >> D_8007E7C0;
    }
}

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005BC54);

/* _spu_FgetRXXa */
long func_8005BCF8(long idx, long flag)
{
    u_short v = ((volatile u_short *)D_8007E798)[idx];

    if (flag == -1) {
        return v;
    }
    return v << D_8007E7C0;
}

extern volatile u_long *D_8007E7A8;

/* _spu_FsetPCR */
void func_8005BD34(long flag)
{
    *D_8007E7A8 &= 0xFFF8FFFF;
    if (flag) {
        *D_8007E7A8 |= 0x30000;
    } else {
        *D_8007E7A8 |= 0x50000;
    }
}

extern volatile u_long *D_8007E7AC;

/* _spu_FsetDelayW */
void func_8005BD8C(void)
{
    *D_8007E7AC = (*D_8007E7AC & 0xF0FFFFFF) | 0x20000000;
}

/* _spu_FsetDelayR */
void func_8005BDB4(void)
{
    *D_8007E7AC = (*D_8007E7AC & 0xF0FFFFFF) | 0x22000000;
}

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005BDDC);
