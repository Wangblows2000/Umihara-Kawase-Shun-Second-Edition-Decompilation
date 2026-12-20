#include "snd_int.h"

extern long D_8007E7C0; /* _spu_mem_mode_plus */
extern long D_8007E7BC; /* _spu_mem_mode */
extern long D_8007E7C4; /* _spu_mem_mode_unit */
extern long D_8007E7C8; /* _spu_mem_mode_unitM */
extern volatile u_long *D_8007E79C; /* DMA madr */
extern volatile u_long *D_8007E7A0; /* DMA bcr */
extern volatile u_long *D_8007E7A4; /* DMA chcr */
extern long D_8007E7E8; /* _spu_dma_mode */
extern void (*volatile D_8007E7D0)(void); /* _spu_transferCallback */
void func_8005BDDC(void); /* _spu_Fw1ts */
void func_8005BDB4(void); /* _spu_FsetDelayR */
void func_80055F74(u_long ev, u_long spec); /* DeliverEvent */

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B304);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B584);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B744);

/* _spu_FwriteByDMA? (read) */
void func_8005B800(u_long addr, long trans_addr, long size)
{
    D_8007E798->trans_addr = trans_addr;
    func_8005BDDC();
    D_8007E798->spucnt |= 0x30;
    func_8005BDDC();
    func_8005BDB4();
    *D_8007E79C = addr;
    *D_8007E7A0 = (size << 16) | 0x10;
    D_8007E7E8 = 1;
    *D_8007E7A4 = 0x1000200;
}

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B8A8);

extern long D_8007E7B4; /* _spu_transMode */
extern u_short D_8007E7B0; /* _spu_tsa */
long func_8005B8A8(); /* _spu_t */
void func_8005B584(u_char *addr, u_long size); /* _spu_writeByIO */

/* _spu_write */
u_long func_8005BB28(u_char *addr, u_long size)
{
    if (D_8007E7B4 == 0) {
        func_8005B8A8(2, D_8007E7B0 << D_8007E7C0);
        func_8005B8A8(1);
        func_8005B8A8(3, addr, size);
    } else {
        func_8005B584(addr, size);
    }
    return size;
}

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

#ifdef NON_MATCHING
/* _spu_Fw1ts; cc1 leaves a dead volatile load of i before the loop test (3 diffs) */
void func_8005BDDC(void)
{
    volatile int i;
    volatile int x;

    x = 13;
    for (i = 0; i < 60; i++)
        x *= 13;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005BDDC);
#endif
