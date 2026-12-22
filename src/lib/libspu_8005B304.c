#include "snd_int.h"

/* PsyQ <stdarg.h> */
typedef char *va_list;
#define __va_rounded_size(T) (((sizeof(T) + sizeof(int) - 1) / sizeof(int)) * sizeof(int))
#define va_start(AP, LAST) (AP = ((char *)&(LAST) + __va_rounded_size(LAST)))
#define va_arg(AP, T) (AP += __va_rounded_size(T), *((T *)(AP - __va_rounded_size(T))))
#define va_end(AP)

extern long _spu_mem_mode_plus; /* _spu_mem_mode_plus */
extern long _spu_mem_mode; /* _spu_mem_mode */
extern long _spu_mem_mode_unit; /* _spu_mem_mode_unit */
extern long _spu_mem_mode_unitM; /* _spu_mem_mode_unitM */
extern volatile u_long *_spu_madr; /* DMA madr */
extern volatile u_long *_spu_bcr; /* DMA bcr */
extern volatile u_long *_spu_chcr; /* DMA chcr */
extern long _spu_dma_mode; /* _spu_dma_mode */
extern void (*volatile _spu_transferCallback)(void); /* _spu_transferCallback */
void _spu_Fw1ts(void); /* _spu_Fw1ts */
void _spu_FsetDelayR(void); /* _spu_FsetDelayR */
void DeliverEvent(u_long ev, u_long spec); /* DeliverEvent */

/* _spu_init */
extern volatile u_long *_spu_pcr; /* DPCR */
extern long _spu_transMode;   /* _spu_transMode */
extern long _spu_addrMode;   /* _spu_addrMode */
extern u_short _spu_tsa; /* _spu_tsa */
extern long _spu_inTransfer;   /* _spu_inTransfer */
extern void (*volatile _spu_IRQCallback)(void); /* _spu_IRQCallback */
extern u_char _spu_dummy[]; /* _spu_dummy (16 bytes of zero) */
extern volatile u_short _spu_RQ[]; /* _spu_RQ */
extern char str_spu_timeout[]; /* "SPU:T/O [%s]\n" */
extern char str_spu_wait_reset[]; /* "wait (reset)" */
int printf(char *fmt, ...); /* printf */
void _spu_writeByIO(u_char *addr, u_long size); /* _spu_writeByIO */

long _spu_init(long flag)
{
    u_long i;
    long j;

    *_spu_pcr |= 0xB0000;
    _spu_transMode = 0;
    _spu_addrMode = 0;
    _spu_tsa = 0;
    _spu_RXX->mvolL = 0;
    _spu_RXX->mvolR = 0;
    _spu_RXX->spucnt = 0;
    _spu_Fw1ts();
    _spu_RXX->mvolL = 0;
    _spu_RXX->mvolR = 0;
    i = 0;
    while (_spu_RXX->spustat & 0x7FF) {
        if (++i > 0xF00) {
            printf(str_spu_timeout, str_spu_wait_reset);
            break;
        }
    }
    _spu_mem_mode = 2;
    _spu_mem_mode_plus = 3;
    _spu_mem_mode_unit = 8;
    _spu_mem_mode_unitM = 7;
    _spu_RXX->trans_type = 4;
    _spu_RXX->rvolL = 0;
    _spu_RXX->rvolR = 0;
    _spu_RXX->key_off[0] = 0xFFFF;
    _spu_RXX->key_off[1] = 0xFFFF;
    _spu_RXX->rev_on[0] = 0;
    _spu_RXX->rev_on[1] = 0;
    for (j = 0; j < 10; j++) {
        _spu_RQ[j] = 0;
    }
    if (flag == 0) {
        _spu_tsa = 0x200;
        _spu_RXX->fm[0] = 0;
        _spu_RXX->fm[1] = 0;
        _spu_RXX->noise[0] = 0;
        _spu_RXX->noise[1] = 0;
        _spu_RXX->cd_volL = 0;
        _spu_RXX->cd_volR = 0;
        _spu_RXX->ex_volL = 0;
        _spu_RXX->ex_volR = 0;
        _spu_writeByIO(_spu_dummy, 0x10);
        for (j = 0; j < 24; j++) {
            _spu_RXX->voice[j].volL = 0;
            _spu_RXX->voice[j].volR = 0;
            _spu_RXX->voice[j].pitch = 0x3FFF;
            _spu_RXX->voice[j].addr = 0x200;
            _spu_RXX->voice[j].adsr1 = 0;
            _spu_RXX->voice[j].adsr2 = 0;
        }
        _spu_RXX->key_on[0] = 0xFFFF;
        _spu_RXX->key_on[1] = 0xFF;
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_RXX->key_off[0] = 0xFFFF;
        _spu_RXX->key_off[1] = 0xFF;
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
    }
    _spu_inTransfer = 1;
    _spu_RXX->spucnt = 0xC000;
    _spu_transferCallback = 0;
    _spu_IRQCallback = 0;
    return 0;
}

extern u_short _spu_tsa; /* _spu_tsa */
extern char str_spu_timeout[]; /* "SPU:T/O [%s]\n" */
extern char str_spu_wait_wrdy[]; /* "wait (wrdy H -> L)" */
extern char str_spu_wait_dmaf[]; /* "wait (dmaf clear/W)" */
int printf(char *fmt, ...); /* printf */

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005B304", str_spu_timeout);

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005B304", str_spu_wait_reset);

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005B304", str_spu_wait_wrdy);

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005B304", str_spu_wait_dmaf);

/* _spu_writeByIO */
void _spu_writeByIO(u_char *addr, u_long size)
{
    u_short *p = (u_short *)addr;
    u_short stat;
    u_short cnt;
    long n, j;
    u_long i;

    stat = _spu_RXX->spustat & 0x7FF;
    _spu_RXX->trans_addr = _spu_tsa;
    _spu_Fw1ts();
    while (size) {
        n = 0x40;
        if (size <= 0x40) {
            n = size;
        }
        for (j = 0; j < n; j += 2) {
            _spu_RXX->trans_data = *p++;
        }
        cnt = _spu_RXX->spucnt;
        _spu_RXX->spucnt = (cnt & ~0x30) | 0x10;
        _spu_Fw1ts();
        i = 0;
        while (_spu_RXX->spustat & 0x400) {
            if (++i > 0xF00) {
                printf(str_spu_timeout, str_spu_wait_wrdy);
                break;
            }
        }
        _spu_Fw1ts();
        _spu_Fw1ts();
        size -= n;
    }
    cnt = _spu_RXX->spucnt;
    _spu_RXX->spucnt = cnt & ~0x30;
    i = 0;
    while ((_spu_RXX->spustat & 0x7FF) != stat) {
        if (++i > 0xF00) {
            printf(str_spu_timeout, str_spu_wait_dmaf);
            break;
        }
    }
}

/* _spu_FiDMA; 4 diffs: reorg steals i++ into the loop branch slot and emits a compensating i-- on the exit path, the original does not */
void _spu_FiDMA(void)
{
    u_long i;

    if (!_spu_dma_mode)
        _spu_Fw1ts();
    _spu_RXX->spucnt &= ~0x30;
    i = 0;
    while (_spu_RXX->spucnt & 0x30) {
        if (++i > 0xF00)
            break;
    }
    if (_spu_transferCallback) {
        _spu_transferCallback();
        return;
    }
    DeliverEvent(0xF0000009, 0x20);
}

/* _spu_FwriteByDMA? (read) */
void _spu_Fr_(u_long addr, long trans_addr, long size)
{
    _spu_RXX->trans_addr = trans_addr;
    _spu_Fw1ts();
    _spu_RXX->spucnt |= 0x30;
    _spu_Fw1ts();
    _spu_FsetDelayR();
    *_spu_madr = addr;
    *_spu_bcr = (size << 16) | 0x10;
    _spu_dma_mode = 1;
    *_spu_chcr = 0x1000200;
}

/* _spu_t */
extern u_short _spu_tsa; /* _spu_tsa */
extern u_long _spu_dma_addr;  /* _spu_transfer_addr */
extern u_long _spu_dma_blocks;  /* _spu_transfer_size (blocks) */
void _spu_FsetDelayW(void);  /* _spu_FsetDelayW */

long _spu_t(long mode, ...)
{
    va_list ap;
    u_long i;
    u_long arg;
    u_short bits;
    u_long chcr;

    va_start(ap, mode);
    switch (mode) {
    case 2:
        arg = va_arg(ap, u_long);
        _spu_tsa = arg >> _spu_mem_mode_plus;
        _spu_RXX->trans_addr = _spu_tsa;
        break;
    case 1:
        _spu_dma_mode = 0;
        i = 0;
        while (_spu_RXX->trans_addr != _spu_tsa) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        _spu_RXX->spucnt = (_spu_RXX->spucnt & ~0x30) | 0x20;
        break;
    case 0:
        _spu_dma_mode = 1;
        i = 0;
        while (_spu_RXX->trans_addr != _spu_tsa) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        _spu_RXX->spucnt |= 0x30;
        break;
    case 3:
        if (_spu_dma_mode == 1) {
            bits = 0x30;
        } else {
            bits = 0x20;
        }
        i = 0;
        while ((_spu_RXX->spucnt & 0x30) != bits) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        if (_spu_dma_mode == 1) {
            _spu_FsetDelayR();
        } else {
            _spu_FsetDelayW();
        }
        arg = va_arg(ap, u_long);
        _spu_dma_addr = arg;
        arg = va_arg(ap, u_long);
        _spu_dma_blocks = (arg >> 6) + ((arg & 0x3F) != 0);
        *_spu_madr = _spu_dma_addr;
        *_spu_bcr = (_spu_dma_blocks << 16) | 0x10;
        chcr = 0x1000201;
        if (_spu_dma_mode == 1) {
            chcr = 0x1000200;
        }
        *_spu_chcr = chcr;
        break;
    }
    return 0;
}

extern long _spu_transMode; /* _spu_transMode */
extern u_short _spu_tsa; /* _spu_tsa */
void _spu_writeByIO(u_char *addr, u_long size); /* _spu_writeByIO */

/* _spu_Fw */
u_long _spu_Fw(u_char *addr, u_long size)
{
    if (_spu_transMode == 0) {
        _spu_t(2, _spu_tsa << _spu_mem_mode_plus);
        _spu_t(1);
        _spu_t(3, addr, size);
    } else {
        _spu_writeByIO(addr, size);
    }
    return size;
}

extern u_short _spu_tsa; /* _spu_tsa */

/* _spu_Fw */
long _spu_Fr(u_char *addr, long size)
{
    _spu_t(2, _spu_tsa << _spu_mem_mode_plus);
    _spu_t(0);
    _spu_t(3, addr, size);
    return size;
}

/* _spu_FsetRXX */
void _spu_FsetRXX(long idx, u_long val, long flag)
{
    if (!flag) {
        ((volatile u_short *)_spu_RXX)[idx] = val;
    } else {
        ((volatile u_short *)_spu_RXX)[idx] = val >> _spu_mem_mode_plus;
    }
}

/* _spu_FsetRXXa; 3 diffs: maspsx puts a nop between the remu's mfhi and the
   beqz reading it (the original has none), and the original copies the
   shifted value to v1 for the -1 return */
long _spu_FsetRXXa(long flag, u_long addr)
{
    u_long a = addr;
    u_short v;

    if (_spu_mem_mode) {
        if (a % _spu_mem_mode_unit) {
            a += _spu_mem_mode_unit;
            a &= ~_spu_mem_mode_unitM;
        }
    }
    v = a >> _spu_mem_mode_plus;
    switch (flag) {
    case -1:
        return v;
    case -2:
        return a;
    default:
        ((volatile u_short *)_spu_RXX)[flag] = v;
        return a;
    }
}

/* _spu_FgetRXXa */
long _spu_FgetRXXa(long idx, long flag)
{
    u_short v = ((volatile u_short *)_spu_RXX)[idx];

    if (flag == -1) {
        return v;
    }
    return v << _spu_mem_mode_plus;
}

extern volatile u_long *_spu_pcr;

/* _spu_FsetPCR */
void _spu_FsetPCR(long flag)
{
    *_spu_pcr &= 0xFFF8FFFF;
    if (flag) {
        *_spu_pcr |= 0x30000;
    } else {
        *_spu_pcr |= 0x50000;
    }
}

extern volatile u_long *_spu_delay;

/* _spu_FsetDelayW */
void _spu_FsetDelayW(void)
{
    *_spu_delay = (*_spu_delay & 0xF0FFFFFF) | 0x20000000;
}

/* _spu_FsetDelayR */
void _spu_FsetDelayR(void)
{
    *_spu_delay = (*_spu_delay & 0xF0FFFFFF) | 0x22000000;
}

/* _spu_Fw1ts; cc1 leaves a dead volatile load of i before the loop test (3 diffs) */
void _spu_Fw1ts(void)
{
    volatile int i;
    volatile int x;

    x = 13;
    for (i = 0; i < 60; i += 1)
        x *= 13;
}
