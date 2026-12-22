/* libcd streaming: StCdInterrupt, mem2mem, dma_execute, CdIntToPos, CdPosToInt */

#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/stdio.h"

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

#define DMA_MADR(ch) ((volatile u_long *)(0x1F801080 + (ch) * 16))
/* a shift, not * 16: that gives other code */
#define DMA_CHCR(ch) (*(volatile u_long *)(0x1F801088 + ((ch) << 4)))

/* Takes one sector of the stream: reads its header into the ring, checks channel,
   frame and order, then starts the DMA of the StSECTOR_WORDS data words. With
   StEmu_Addr the sectors come from memory instead of the CD. StIntr_exit tells
   where the function has returned.
   mem2mem and dma_execute get one more argument than they take, so they have no
   prototype here. `unused` stands for a halfword in the frame of the original
   that no instruction touches. */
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
    if (StRgb24 && (*st_D1_CHCR & DMA_BUSY)) {
        StCdIntrFlag = 1;
        if (StEmu_Addr)
            StEmu_Idx++;
        StIntr_exit = 1; /* the MDEC is still busy with the last picture */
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
    chcr = CD_DMA_START;
    if (StEmu_Addr)
        mem2mem(StCurHeader, StEmu_Addr + StEmu_Idx * 2048, 8, 0);
    else
        dma_execute(DMA_CDROM, StCurHeader, 0, 8, chcr, 0, 0);
    while (*st_D3_CHCR & DMA_BUSY)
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
    if (*StCurHeader != StSECTOR_ID || ((StCurHeader[1] >> 10) & 0x1F) != StCurChannel) {
        if (StEmu_Addr)
            StEmu_Idx = 0;
        else
            *StCurHeader; /* only a read of the volatile header */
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
    chcr = CD_DMA_START;
    if (StRgb24) {
        *st_CDROM_DELAY = 0x20943;
        *st_COM_DELAY = 0x1323;
    } else {
        *st_CDROM_DELAY = 0x21020843;
        chcr = CD_DMA_START_SHARED;
    }
    if (StCurHeader[3] - 1 == StCurHeader[2]) {
        StFinalSector = 1;
        if (StEmu_Addr) {
            mem2mem(StRingBase, StEmu_Addr + StEmu_Idx * 2048 + sizeof(StHEADER), StSECTOR_WORDS, 1);
            StEmu_Idx++;
        } else {
            dma_execute(DMA_CDROM, StRingBase, 0, StSECTOR_WORDS, chcr, 1, 0);
        }
        Stsector_offset = 0;
        Stframe_no = 0;
        StCurChannel = StCHANNEL;
    } else {
        if (StEmu_Addr) {
            mem2mem(StRingBase, StEmu_Addr + StEmu_Idx * 2048 + sizeof(StHEADER), StSECTOR_WORDS, 0);
            StEmu_Idx++;
        } else {
            dma_execute(DMA_CDROM, StRingBase, 0, StSECTOR_WORDS, chcr, 0, 0);
        }
    }
    *st_COM_DELAY = 0x1325;
    *StCurHeader = StBUSY;
    StRingIdx1++;
    if (StEmu_Addr && StFinalSector)
        data_ready_callback();
}

/* copies n words */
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

/* Reads a DMA register back, so that the write before it has reached the
   controller. The loop keeps the reads in this order in the code. */
#define DMA_READBACK(r) do { dummy = (r); } while (0)

/* Starts DMA channel ch: bs blocks of bc words at madr. irq 1: interrupt at the end. */
void dma_execute(int ch, u_long madr, u_long bs, u_long bc, u_long chcr, u_char irq)
{
    volatile u_long dummy;
    volatile u_long *p;
    int i;
    u_char dicr;
    u_long tmp;
    u_long bit;

    i = 0;
    while (DMA_CHCR(ch) & DMA_BUSY) {
        if (i == 0x10000) {
            printf("DMA STATUS ERROR %x\n", DMA_CHCR(ch));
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

/* sector number -> position; position 00:02:00 is sector 0 */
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

/* position -> sector number */
int CdPosToInt(CdlLOC *p)
{
    return (btoi(p->minute) * 60 + btoi(p->second)) * 75 + btoi(p->sector) - 150;
}
