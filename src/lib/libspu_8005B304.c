#include "snd_int.h"

/* PsyQ <stdarg.h> */
typedef char *va_list;
#define __va_rounded_size(T) (((sizeof(T) + sizeof(int) - 1) / sizeof(int)) * sizeof(int))
#define va_start(AP, LAST) (AP = ((char *)&(LAST) + __va_rounded_size(LAST)))
#define va_arg(AP, T) (AP += __va_rounded_size(T), *((T *)(AP - __va_rounded_size(T))))
#define va_end(AP)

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

/* _spu_init */
extern volatile u_long *D_8007E7A8; /* DPCR */
extern long D_8007E7B4;   /* _spu_transMode */
extern long D_8007E7B8;   /* _spu_addrMode */
extern u_short D_8007E7B0; /* _spu_tsa */
extern long D_8007E7CC;   /* _spu_inTransfer */
extern void (*volatile D_8007E7D4)(void); /* _spu_IRQCallback */
extern u_short D_8007E7D8[]; /* _spu_dummy (16 bytes of zero) */
extern volatile u_short D_800BB7B8[]; /* _spu_RQ */
extern char D_800114EC[]; /* "SPU:T/O [%s]\n" */
extern char D_800114FC[]; /* "wait (reset)" */
int func_80050974(char *fmt, ...); /* printf */
void func_8005B584(u_short *addr, u_long size); /* _spu_writeByIO */

long func_8005B304(long flag)
{
    u_long i;
    long j;

    *D_8007E7A8 |= 0xB0000;
    D_8007E7B4 = 0;
    D_8007E7B8 = 0;
    D_8007E7B0 = 0;
    D_8007E798->mvolL = 0;
    D_8007E798->mvolR = 0;
    D_8007E798->spucnt = 0;
    func_8005BDDC();
    D_8007E798->mvolL = 0;
    D_8007E798->mvolR = 0;
    i = 0;
    while (D_8007E798->spustat & 0x7FF) {
        if (++i > 0xF00) {
            func_80050974(D_800114EC, D_800114FC);
            break;
        }
    }
    D_8007E7BC = 2;
    D_8007E7C0 = 3;
    D_8007E7C4 = 8;
    D_8007E7C8 = 7;
    D_8007E798->trans_type = 4;
    D_8007E798->rvolL = 0;
    D_8007E798->rvolR = 0;
    D_8007E798->key_off[0] = 0xFFFF;
    D_8007E798->key_off[1] = 0xFFFF;
    D_8007E798->rev_on[0] = 0;
    D_8007E798->rev_on[1] = 0;
    for (j = 0; j < 10; j++) {
        D_800BB7B8[j] = 0;
    }
    if (flag == 0) {
        D_8007E7B0 = 0x200;
        D_8007E798->fm[0] = 0;
        D_8007E798->fm[1] = 0;
        D_8007E798->noise[0] = 0;
        D_8007E798->noise[1] = 0;
        D_8007E798->cd_volL = 0;
        D_8007E798->cd_volR = 0;
        D_8007E798->ex_volL = 0;
        D_8007E798->ex_volR = 0;
        func_8005B584(D_8007E7D8, 0x10);
        for (j = 0; j < 24; j++) {
            D_8007E798->voice[j].volL = 0;
            D_8007E798->voice[j].volR = 0;
            D_8007E798->voice[j].pitch = 0x3FFF;
            D_8007E798->voice[j].addr = 0x200;
            D_8007E798->voice[j].adsr1 = 0;
            D_8007E798->voice[j].adsr2 = 0;
        }
        D_8007E798->key_on[0] = 0xFFFF;
        D_8007E798->key_on[1] = 0xFF;
        func_8005BDDC();
        func_8005BDDC();
        func_8005BDDC();
        func_8005BDDC();
        D_8007E798->key_off[0] = 0xFFFF;
        D_8007E798->key_off[1] = 0xFF;
        func_8005BDDC();
        func_8005BDDC();
        func_8005BDDC();
        func_8005BDDC();
    }
    D_8007E7CC = 1;
    D_8007E798->spucnt = 0xC000;
    D_8007E7D0 = 0;
    D_8007E7D4 = 0;
    return 0;
}

extern u_short D_8007E7B0; /* _spu_tsa */
extern char D_800114EC[]; /* "SPU:T/O [%s]\n" */
extern char D_8001150C[]; /* "wait (wrdy H -> L)" */
extern char D_80011520[]; /* "wait (dmaf clear/W)" */
int func_80050974(char *fmt, ...); /* printf */

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005B304", D_800114EC);

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005B304", D_800114FC);

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005B304", D_8001150C);

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005B304", D_80011520);

#ifdef NON_MATCHING
/* _spu_writeByIO */
void func_8005B584(u_short *addr, u_long size)
{
    u_short stat;
    long n, j;
    u_long i;

    stat = D_8007E798->spustat & 0x7FF;
    D_8007E798->trans_addr = D_8007E7B0;
    func_8005BDDC();
    while (size) {
        n = 0x40;
        if (size <= 0x40) {
            n = size;
        }
        for (j = 0; j < n; j += 2) {
            D_8007E798->trans_data = *addr++;
        }
        D_8007E798->spucnt = (D_8007E798->spucnt & ~0x30) | 0x10;
        func_8005BDDC();
        i = 0;
        while (D_8007E798->spustat & 0x400) {
            if (++i > 0xF00) {
                func_80050974(D_800114EC, D_8001150C);
                break;
            }
        }
        func_8005BDDC();
        func_8005BDDC();
        size -= n;
    }
    D_8007E798->spucnt &= ~0x30;
    i = 0;
    while ((D_8007E798->spustat & 0x7FF) != stat) {
        if (++i > 0xF00) {
            func_80050974(D_800114EC, D_80011520);
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B584);
#endif

/* _spu_FiDMA; 4 diffs: reorg steals i++ into the loop branch slot and emits a compensating i-- on the exit path, the original does not */
void func_8005B744(void)
{
    u_long i;

    if (!D_8007E7E8)
        func_8005BDDC();
    D_8007E798->spucnt &= ~0x30;
    i = 0;
    while (D_8007E798->spucnt & 0x30) {
        if (++i > 0xF00)
            break;
    }
    if (D_8007E7D0) {
        D_8007E7D0();
        return;
    }
    func_80055F74(0xF0000009, 0x20);
}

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

/* _spu_t; 11 diffs: the original schedules ori of chcr 0x1000201 into the final bne delay slot */
#ifdef NON_MATCHING
extern u_short D_8007E7B0; /* _spu_tsa */
extern volatile u_long D_8007E7EC;  /* _spu_transfer_addr */
extern u_long D_8007E7F0;  /* _spu_transfer_size (blocks) */
void func_8005BD8C(void);  /* _spu_FsetDelayW */

long func_8005B8A8(long mode, ...)
{
    va_list ap;
    u_long i;
    u_long size;
    u_short bits;
    u_long chcr;

    va_start(ap, mode);
    switch (mode) {
    case 2:
        size = va_arg(ap, u_long);
        D_8007E7B0 = size >> D_8007E7C0;
        D_8007E798->trans_addr = D_8007E7B0;
        break;
    case 1:
        D_8007E7E8 = 0;
        i = 0;
        while (D_8007E798->trans_addr != D_8007E7B0) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        D_8007E798->spucnt = (D_8007E798->spucnt & ~0x30) | 0x20;
        break;
    case 0:
        D_8007E7E8 = 1;
        i = 0;
        while (D_8007E798->trans_addr != D_8007E7B0) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        D_8007E798->spucnt |= 0x30;
        break;
    case 3:
        if (D_8007E7E8 == 1) {
            bits = 0x30;
        } else {
            bits = 0x20;
        }
        i = 0;
        while ((D_8007E798->spucnt & 0x30) != bits) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        if (D_8007E7E8 == 1) {
            func_8005BDB4();
        } else {
            func_8005BD8C();
        }
        D_8007E7EC = va_arg(ap, u_long);
        size = va_arg(ap, u_long);
        D_8007E7F0 = (size >> 6) + ((size & 0x3F) != 0);
        *D_8007E79C = D_8007E7EC;
        *D_8007E7A0 = (D_8007E7F0 << 16) | 0x10;
        chcr = 0x1000201;
        if (D_8007E7E8 == 1) {
            chcr = 0x1000200;
        }
        *D_8007E7A4 = chcr;
        break;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005B8A8);
#endif

extern long D_8007E7B4; /* _spu_transMode */
extern u_short D_8007E7B0; /* _spu_tsa */
long func_8005B8A8(); /* _spu_t */
void func_8005B584(u_short *addr, u_long size); /* _spu_writeByIO */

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

/* _spu_FsetRXXa; 3 diffs: maspsx puts a nop between the remu's mfhi and the
   beqz reading it (the original has none), and the original copies the
   shifted value to v1 for the -1 return */
#ifdef NON_MATCHING
long func_8005BC54(long flag, u_long addr)
{
    u_long a = addr;
    u_short v;

    if (D_8007E7BC) {
        if (a % D_8007E7C4) {
            a += D_8007E7C4;
            a &= ~D_8007E7C8;
        }
    }
    v = a >> D_8007E7C0;
    switch (flag) {
    case -1:
        return v;
    case -2:
        return a;
    default:
        ((volatile u_short *)D_8007E798)[flag] = v;
        return a;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005B304", func_8005BC54);
#endif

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

/* _spu_Fw1ts; cc1 leaves a dead volatile load of i before the loop test (3 diffs) */
void func_8005BDDC(void)
{
    volatile int i;
    volatile int x;

    x = 13;
    for (i = 0; i < 60; i += 1)
        x *= 13;
}
