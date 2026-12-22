#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/stdio.h"

/* libcd streaming: StCdInterrupt, mem2mem, dma_execute, CdIntToPos, CdPosToInt */

/* registers */
extern volatile u_char *st_CDREG0;
extern volatile u_char *st_CDREG2;
extern volatile u_char *st_CDREG3;
extern volatile u_long *st_CDROM_DELAY;
extern volatile u_long *st_COM_DELAY;
extern volatile u_long *st_DPCR;
extern volatile u_char *st_DICR;
extern volatile u_long *st_D1_CHCR; /* DMA: MDEC out */
extern volatile u_long *st_D3_CHCR; /* DMA: CD-ROM */

extern int StIntr_exit;               /* where StCdInterrupt returned the last time */
extern int StEmu_Idx;                 /* next sector at StEmu_Addr */
extern int StRingIdx2;
extern u_long *StRingBase;            /* data block of the current sector */
extern volatile u_short *StCurHeader; /* header of the current sector */

extern char str_dma_status_error[]; /* "DMA STATUS ERROR %x\n" */

#define DMA_MADR(ch) ((volatile u_long *)(0x1F801080 + (ch) * 16))
/* `<< 4`, not `* 16`: a shift is expanded into a register, so every CHCR
   read is `lw 0x1F801088(reg)` (lui/addu/lw 0x1088). `* 16` stays a MULT
   under EXPAND_SUM and the whole sum is forced into one register. */
#define DMA_CHCR(ch) (*(volatile u_long *)(0x1F801088 + ((ch) << 4)))

INCLUDE_RODATA("asm/nonmatchings/lib/libcd/stinterrupt", str_dma_status_error);

/* One CD sector of a stream: read the 32-byte sector header into the ring,
   check channel/frame/sector order, then DMA the StSECTOR_WORDS data words. If
   StEmu_Addr is set the stream comes from memory instead of the CD.
   mem2mem / dma_execute are called with one more argument than they
   take, so they were not declared here.
   `unused` is never read or written: the target frame has a halfword at
   sp+0x20, before stat and stat2, that no instruction touches. Its name and
   type are inferred. */
void StCdInterrupt(void)
{
    volatile u_short unused;
    volatile u_short stat;
    volatile u_short stat2;
    CdlLOC loc;
    u_char result[8];
    u_long i;
    u_long chcr;
    u_long *p, *q;

    if (StFinalSector == 1)
        return;
    if (StRgb24 && (*st_D1_CHCR & 0x1000000)) {
        StCdIntrFlag = 1;
        if (StEmu_Addr)
            StEmu_Idx++;
        StIntr_exit = 1;
        return;
    }
    if (CdReady(1, result) == CdlDiskError)
        return;
    stat = result[0];
    stat2 = result[1];
    if (stat & CdlStatSeekError) {
        StIntr_exit = 3;
        return;
    }
    StCurHeader = (volatile u_short *)&StRingAddr[StRingIdx1];
    if (*StCurHeader != StFREE) {
        if (StEmu_Addr)
            StEmu_Idx++;
        StIntr_exit = 4;
        return;
    }
    *st_CDREG0 = 0;
    *st_CDREG3 = 0;
    *st_CDREG0 = 0;
    *st_CDREG3 = 0x80;
    *st_CDROM_DELAY = 0x20943;
    *st_COM_DELAY = 0x1323;
    if (StMode == 0) {
        for (i = 0; i < 4; i++)
            ((u_char *)&loc)[i] = *st_CDREG2;
        for (i = 0; i < 8; i++)
            *st_CDREG2; /* drain the subheader copy */
    }
    chcr = 0x11000000;
    if (StEmu_Addr)
        mem2mem(StCurHeader, StEmu_Addr + StEmu_Idx * 0x800, 8, 0);
    else
        dma_execute(3, StCurHeader, 0, 8, chcr, 0, 0);
    while (*st_D3_CHCR & 0x1000000)
        ;
    *(CdlLOC *)&StCurHeader[14] = loc;
    *st_CDROM_DELAY = 0x20843;
    *st_COM_DELAY = 0x1325;

    if (StSTART_FLAG == 1 && StStartFrame != 0) {
        if (StStartFrame != StCurHeader[4]) {
            *StCurHeader = StFREE;
            if (StEmu_Addr)
                StEmu_Idx++;
            return;
        }
        StSTART_FLAG = 0;
    }
    if (*StCurHeader != 0x160 || ((StCurHeader[1] >> 10) & 0x1F) != StCurChannel) {
        if (StEmu_Addr)
            StEmu_Idx = 0;
        else
            *StCurHeader; /* the target has this volatile read (0x8005992C) */
        StIntr_exit = 5;
        *StCurHeader = StFREE;
        return;
    }
    if (Stsector_offset != StCurHeader[2] || (Stframe_no != 0 && Stframe_no != StCurHeader[4])) {
        Stframe_no = 0;
        Stsector_offset = 0;
        init_ring_status(StRingIdx2, StRingIdx1 - StRingIdx2);
        StRingIdx1 = StRingIdx2;
        *StCurHeader = StFREE;
        if (StEmu_Addr)
            StEmu_Idx++;
        StIntr_exit = 6;
        return;
    }
    if (StCurHeader[2] == 0) {
        Stframe_no = StCurHeader[4];
        Stsector_offset = 0;
        if (StEndFrame != 0 && Stframe_no >= StEndFrame) {
            Stframe_no = 0;
            Stsector_offset = 0;
            init_ring_status(StRingIdx2, StRingIdx1 - StRingIdx2);
            StRingIdx1 = StRingIdx2;
            *StCurHeader = StFREE;
            StSTART_FLAG = 1;
            if (StFunc2)
                StFunc2();
            if (StEmu_Addr)
                StEmu_Idx++;
            StIntr_exit = 7;
            return;
        }
        if (StRingSize - StRingIdx1 - 1 < StCurHeader[3]) {
            if (StEndFrame == 0) {
                *StCurHeader = StLOOPEND;
                StSTART_FLAG = 1;
                if (StFunc2)
                    StFunc2();
                if (StEmu_Addr)
                    StEmu_Idx++;
                StIntr_exit = 8;
                return;
            }
            if (*(short *)&StRingAddr->id != StFREE) {
                *StCurHeader = StFREE;
                if (StEmu_Addr)
                    StEmu_Idx++;
                StIntr_exit = 9;
                return;
            }
            *StCurHeader = StLOOPEND;
            StRingIdx1 = 0;
            p = (u_long *)StRingAddr;
            q = (u_long *)StCurHeader;
            for (i = 0; i < 8; i++)
                *p++ = *q++;
            StCurHeader = (volatile u_short *)StRingAddr;
        }
        StRingIdx2 = StRingIdx1;
    }
    StIntr_exit = 10;
    Stsector_offset++;
    StRingBase = (u_long *)&StRingAddr[StRingSize] + StRingIdx1 * StSECTOR_WORDS;
    chcr = 0x11000000;
    if (StRgb24) {
        *st_CDROM_DELAY = 0x20943;
        *st_COM_DELAY = 0x1323;
    } else {
        *st_CDROM_DELAY = 0x21020843;
        chcr = 0x11400100;
    }
    if (StCurHeader[3] - 1 == StCurHeader[2]) {
        StFinalSector = 1;
        if (StEmu_Addr) {
            mem2mem(StRingBase, StEmu_Addr + StEmu_Idx * 0x800 + 0x20, StSECTOR_WORDS, 1);
            StEmu_Idx++;
        } else {
            dma_execute(3, StRingBase, 0, StSECTOR_WORDS, chcr, 1, 0);
        }
        Stsector_offset = 0;
        Stframe_no = 0;
        StCurChannel = StCHANNEL;
    } else {
        if (StEmu_Addr) {
            mem2mem(StRingBase, StEmu_Addr + StEmu_Idx * 0x800 + 0x20, StSECTOR_WORDS, 0);
            StEmu_Idx++;
        } else {
            dma_execute(3, StRingBase, 0, StSECTOR_WORDS, chcr, 0, 0);
        }
    }
    *st_COM_DELAY = 0x1325;
    *StCurHeader = StBUSY;
    StRingIdx1++;
    if (StEmu_Addr && StFinalSector)
        data_ready_callback();
}

void mem2mem(u_long *d, u_long *s, u_int n)
{
    u_int i;

    i = 0;
    if (n == 0)
        return;
    do {
        *d++ = *s++;
        i++;
    } while (i < n);
}

/* Read a DMA register back into a volatile, so that the write before it has
   reached the controller. The loop notes of the do/while (0) are a scheduling
   barrier: nothing after the first readback moves above it. */
#define DMA_READBACK(r) do { dummy = (r); } while (0)

void dma_execute(int ch, u_long madr, u_long bs, u_long bc, u_long chcr, u_char irq)
{
    volatile u_long dummy;
    volatile u_long *p;
    int i;
    u_char dicr;
    u_long tmp;
    u_long bit;

    i = 0;
    while (DMA_CHCR(ch) & 0x1000000) {
        if (i == 0x10000) {
            printf(str_dma_status_error, DMA_CHCR(ch));
            break;
        }
        i++;
    }
    /* interrupt enable of the channel */
    if (irq == 1) {
        dicr = st_DICR[2];
        st_DICR[2] = dicr | (1 << ch);
    } else {
        dicr = st_DICR[2];
        st_DICR[2] = dicr & ~(1 << ch);
    }
    DMA_READBACK(*(volatile u_long *)st_DICR);
    /* channel enable, bit ch * 4 + 3 of DPCR */
    tmp = ch << 2;
    tmp += 3;
    bit = 1;
    bit <<= tmp;
    p = DMA_MADR(ch);
    tmp = *st_DPCR;
    tmp |= bit;
    *st_DPCR = tmp;
    *p++ = madr;
    *p++ = (bs << 16) | bc;
    while (!(*st_CDREG0 & 0x40))
        ;
    *p = chcr;
    DMA_READBACK(*p);
}

CdlLOC *CdIntToPos(int i, CdlLOC *p)
{
    int min, sec, sector;

    i += 150;
    sec = i / 75;
    sector = i % 75;
    min = sec / 60;
    sec = sec % 60;
    p->sector = itob(sector);
    p->second = itob(sec);
    p->minute = itob(min);
    return p;
}

int CdPosToInt(CdlLOC *p)
{
    return (btoi(p->minute) * 60 + btoi(p->second)) * 75 + btoi(p->sector) - 150;
}
