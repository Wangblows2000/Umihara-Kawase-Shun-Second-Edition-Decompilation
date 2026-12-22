/* libspu spu.c: reset of the SPU, transfers to and from the sound memory, access to registers */

#include "libspu/libspu_int.h"
#include "psyq/libapi.h"
#include "psyq/stdarg.h"
#include "psyq/stdio.h"

extern long _spu_mem_mode;             /* 2; SPU_RXX.trans_type is this << 1 */
extern long _spu_mem_mode_unit;        /* unit of the addresses: 8 */
extern volatile u_long *_spu_madr;     /* registers of the DMA channel */
extern volatile u_long *_spu_bcr;
extern volatile u_long *_spu_chcr;
extern volatile u_long *_spu_pcr;      /* DMA control: enable and priority of the channels */
extern volatile u_long *_spu_delay;    /* bus timing for the SPU */
extern long _spu_dma_mode;             /* 1 reading, 0 writing */
extern u_long _spu_dma_addr;           /* last transfer: address and number of blocks */
extern u_long _spu_dma_blocks;
extern long _spu_addrMode;             /* only cleared */
extern void (*volatile _spu_IRQCallback)(void);
extern u_char _spu_dummy[];            /* waveform for voices that are off, 16 bytes */

/* loops until a wait for the SPU ends */
#define SPU_TIMEOUT 0xF00

/* values for *_spu_chcr */
#define SPU_DMA_READ (DMA_BUSY | 0x200)
#define SPU_DMA_WRITE (DMA_BUSY | 0x201)

void _spu_Fw1ts(void);
void _spu_FsetDelayR(void);
void _spu_FsetDelayW(void);
void _spu_writeByIO(u_char *addr, u_long size);

/* Resets the registers; hot = 0: also loads _spu_dummy and sets all voices to it */
long _spu_init(long hot)
{
    u_long i;
    long j;

    *_spu_pcr |= 0xB0000; /* enable the channel, priority 3 */
    _spu_transMode = SpuTransByDMA;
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
        if (++i > SPU_TIMEOUT) {
            printf("SPU:T/O [%s]\n", "wait (reset)");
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
    if (hot == 0) {
        _spu_tsa = 0x1000 >> 3;
        _spu_RXX->fm[0] = 0;
        _spu_RXX->fm[1] = 0;
        _spu_RXX->noise[0] = 0;
        _spu_RXX->noise[1] = 0;
        _spu_RXX->cd_volL = 0;
        _spu_RXX->cd_volR = 0;
        _spu_RXX->ex_volL = 0;
        _spu_RXX->ex_volR = 0;
        _spu_writeByIO(_spu_dummy, 16);
        for (j = 0; j < 24; j++) {
            _spu_RXX->voice[j].volL = 0;
            _spu_RXX->voice[j].volR = 0;
            _spu_RXX->voice[j].pitch = 0x3FFF;
            _spu_RXX->voice[j].addr = 0x1000 >> 3;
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
    _spu_RXX->spucnt = SPU_CNT_ON;
    _spu_transferCallback = 0;
    _spu_IRQCallback = 0;
    return 0;
}

/* Writes size bytes to the sound memory with the CPU, 64 at a time */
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
        _spu_RXX->spucnt = (cnt & ~SPU_CNT_TRANS_MASK) | SPU_CNT_TRANS_IO;
        _spu_Fw1ts();
        i = 0;
        while (_spu_RXX->spustat & 0x400) {
            if (++i > SPU_TIMEOUT) {
                printf("SPU:T/O [%s]\n", "wait (wrdy H -> L)");
                break;
            }
        }
        _spu_Fw1ts();
        _spu_Fw1ts();
        size -= n;
    }
    cnt = _spu_RXX->spucnt;
    _spu_RXX->spucnt = cnt & ~SPU_CNT_TRANS_MASK;
    i = 0;
    while ((_spu_RXX->spustat & 0x7FF) != stat) {
        if (++i > SPU_TIMEOUT) {
            printf("SPU:T/O [%s]\n", "wait (dmaf clear/W)");
            break;
        }
    }
}

/* DMA interrupt: ends the transfer and calls the function or sends the event */
void _spu_FiDMA(void)
{
    u_long i;

    if (!_spu_dma_mode)
        _spu_Fw1ts();
    _spu_RXX->spucnt &= ~SPU_CNT_TRANS_MASK;
    i = 0;
    while (_spu_RXX->spucnt & SPU_CNT_TRANS_MASK) {
        if (++i > SPU_TIMEOUT)
            break;
    }
    if (_spu_transferCallback) {
        _spu_transferCallback();
        return;
    }
    DeliverEvent(HwSPU, EvSpCOMP);
}

/* Reads size blocks of 64 bytes; not used in this program */
void _spu_Fr_(u_long addr, long trans_addr, long size)
{
    _spu_RXX->trans_addr = trans_addr;
    _spu_Fw1ts();
    _spu_RXX->spucnt |= SPU_CNT_TRANS_READ;
    _spu_Fw1ts();
    _spu_FsetDelayR();
    *_spu_madr = addr;
    *_spu_bcr = (size << 16) | 0x10;
    _spu_dma_mode = 1;
    *_spu_chcr = SPU_DMA_READ;
}

/* One step of a DMA transfer; see libspu_int.h */
long _spu_t(long mode, ...)
{
    va_list ap;
    u_long i;
    u_long arg;
    u_short bits;
    u_long chcr;

    va_start(ap, mode);
    switch (mode) {
    case SPU_T_ADDR:
        arg = va_arg(ap, u_long);
        _spu_tsa = arg >> _spu_mem_mode_plus;
        _spu_RXX->trans_addr = _spu_tsa;
        break;
    case SPU_T_WRITE:
        _spu_dma_mode = 0;
        i = 0;
        while (_spu_RXX->trans_addr != _spu_tsa) {
            if (++i > SPU_TIMEOUT) {
                return -2;
            }
        }
        _spu_RXX->spucnt = (_spu_RXX->spucnt & ~SPU_CNT_TRANS_MASK) | SPU_CNT_TRANS_WRITE;
        break;
    case SPU_T_READ:
        _spu_dma_mode = 1;
        i = 0;
        while (_spu_RXX->trans_addr != _spu_tsa) {
            if (++i > SPU_TIMEOUT) {
                return -2;
            }
        }
        _spu_RXX->spucnt |= SPU_CNT_TRANS_READ;
        break;
    case SPU_T_START:
        if (_spu_dma_mode == 1) {
            bits = SPU_CNT_TRANS_READ;
        } else {
            bits = SPU_CNT_TRANS_WRITE;
        }
        i = 0;
        while ((_spu_RXX->spucnt & SPU_CNT_TRANS_MASK) != bits) {
            if (++i > SPU_TIMEOUT) {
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
        chcr = SPU_DMA_WRITE;
        if (_spu_dma_mode == 1) {
            chcr = SPU_DMA_READ;
        }
        *_spu_chcr = chcr;
        break;
    }
    return 0;
}

/* Writes size bytes to the address of the last SpuSetTransferStartAddr */
u_long _spu_Fw(u_char *addr, u_long size)
{
    if (_spu_transMode == SpuTransByDMA) {
        _spu_t(SPU_T_ADDR, _spu_tsa << _spu_mem_mode_plus);
        _spu_t(SPU_T_WRITE);
        _spu_t(SPU_T_START, addr, size);
    } else {
        _spu_writeByIO(addr, size);
    }
    return size;
}

/* Reads from there; not used in this program */
long _spu_Fr(u_char *addr, long size)
{
    _spu_t(SPU_T_ADDR, _spu_tsa << _spu_mem_mode_plus);
    _spu_t(SPU_T_READ);
    _spu_t(SPU_T_START, addr, size);
    return size;
}

void _spu_FsetRXX(long idx, u_long val, long flag)
{
    if (!flag) {
        SPU_REG(idx) = val;
    } else {
        SPU_REG(idx) = val >> _spu_mem_mode_plus;
    }
}

long _spu_FsetRXXa(long idx, u_long addr)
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
    switch (idx) {
    case -1:
        return v;
    case -2:
        return a;
    default:
        SPU_REG(idx) = v;
        return a;
    }
}

/* Address in register idx; flag -1: not converted to bytes. Not used in this program. */
long _spu_FgetRXXa(long idx, long flag)
{
    u_short v = SPU_REG(idx);

    if (flag == -1) {
        return v;
    }
    return v << _spu_mem_mode_plus;
}

/* Priority of the DMA channel of the SPU: 3 or 5; not used in this program */
void _spu_FsetPCR(long flag)
{
    *_spu_pcr &= 0xFFF8FFFF;
    if (flag) {
        *_spu_pcr |= 0x30000;
    } else {
        *_spu_pcr |= 0x50000;
    }
}

void _spu_FsetDelayW(void)
{
    *_spu_delay = (*_spu_delay & 0xF0FFFFFF) | 0x20000000;
}

void _spu_FsetDelayR(void)
{
    *_spu_delay = (*_spu_delay & 0xF0FFFFFF) | 0x22000000;
}

/* Waits a short time */
void _spu_Fw1ts(void)
{
    volatile int i;
    volatile int x;

    x = 13;
    for (i = 0; i < 60; i += 1)
        x *= 13;
}
