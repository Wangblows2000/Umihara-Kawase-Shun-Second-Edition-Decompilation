#include "lib.h"

/* libcd streaming: StCdInterrupt2, _memcpy_w, st_dma_check, CdIntToPos, CdPosToInt */

typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} CdlLOC;

#define ENCODE_BCD(n) ((((n) / 10) << 4) + ((n) % 10))
#define DECODE_BCD(n) ((((n) >> 4) * 10) + ((n) & 0xF))

extern volatile u_char *st_CDREG0; /* CD reg0 */
extern volatile u_long *st_DPCR; /* DPCR */
extern volatile u_char *st_DICR; /* DICR */
extern char str_dma_status_error[];           /* "DMA STATUS ERROR %x\n" */

/* 32-byte sector header in the ring */
typedef struct {
    short status;
    short type;
    short secCount;
    short nSectors;
    u_long frame;
    u_long unkC[4];
    CdlLOC loc;
} StHEAD;

extern volatile u_char *st_CDREG2; /* CD reg2 */
extern volatile u_char *st_CDREG3; /* CD reg3 */
extern volatile u_long *st_CDROM_DELAY; /* CDROM_DELAY */
extern volatile u_long *st_COM_DELAY; /* COM_DELAY */
extern volatile u_long *st_D1_CHCR; /* DMA1 CHCR (MDEC out) */
extern volatile u_long *st_D3_CHCR; /* DMA3 CHCR (CD) */
extern int StIntr_exit;              /* last exit of StCdInterrupt2 */

extern u_long Stframe_no;    /* current frame */
extern short Stsector_offset;     /* next sector in the frame */
extern int StRgb24;       /* 24-bit mode */
extern int StCdIntrFlag;       /* sector missed while MDEC out DMA was busy */
extern int StCHANNEL;       /* next channel */
extern u_long StStartFrame;    /* start frame */
extern int StCurChannel;       /* channel */
extern int StFinalSector;       /* final sector of the frame is in */
extern int StEmu_Idx;       /* sector index in the memory stream */
extern int StRingIdx1;       /* ring write index */
extern int StRingIdx2;       /* ring index of the frame being read */
extern u_char *StEmu_Addr;   /* memory stream (replaces the CD) */
extern u_long StEndFrame;    /* end frame */
extern u_long StSTART_FLAG;    /* waiting for the start frame */
extern u_long *StRingBase;   /* sector data in the ring */
extern StHEAD *StRingAddr;   /* ring */
extern u_long StRingSize;    /* ring size */
extern int StMode;       /* stream mode */
extern void (*StFunc2)(void); /* StSetStream func2 */
extern volatile u_short *StCurHeader; /* current sector header, as halfwords */

extern int CdReady(int mode, u_char *result);  /* CdReady */
extern void data_ready_callback(void);                     /* data_ready_callback */
extern void init_ring_status(int start, u_long n);      /* init_ring_status */

extern int printf(char *fmt, ...); /* printf */

#define DMA_MADR(ch) ((volatile u_long *)(0x1F801080 + (ch) * 16))
/* `<< 4`, not `* 16`: a shift is expanded into a register, so every CHCR
   read is `lw 0x1F801088(reg)` (lui/addu/lw 0x1088). `* 16` stays a MULT
   under EXPAND_SUM and the whole sum is forced into one register. */
#define DMA_CHCR(ch) (*(volatile u_long *)(0x1F801088 + ((ch) << 4)))

INCLUDE_RODATA("asm/nonmatchings/lib/libcd/stinterrupt", str_dma_status_error);

/* StCdInterrupt2 */
/* One CD sector of a stream: read the 32-byte sector header into the ring,
   check channel/frame/sector order, then DMA the 504 data words. If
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
    if (CdReady(1, result) == 5)
        return;
    stat = result[0];
    stat2 = result[1];
    if (stat & 4) { /* seek error */
        StIntr_exit = 3;
        return;
    }
    StCurHeader = (volatile u_short *)&StRingAddr[StRingIdx1];
    if (*StCurHeader != 0) {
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
            *StCurHeader = 0;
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
        *StCurHeader = 0;
        return;
    }
    if (Stsector_offset != StCurHeader[2] || (Stframe_no != 0 && Stframe_no != StCurHeader[4])) {
        Stframe_no = 0;
        Stsector_offset = 0;
        init_ring_status(StRingIdx2, StRingIdx1 - StRingIdx2);
        StRingIdx1 = StRingIdx2;
        *StCurHeader = 0;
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
            *StCurHeader = 0;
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
                *StCurHeader = 1;
                StSTART_FLAG = 1;
                if (StFunc2)
                    StFunc2();
                if (StEmu_Addr)
                    StEmu_Idx++;
                StIntr_exit = 8;
                return;
            }
            if (StRingAddr->status != 0) {
                *StCurHeader = 0;
                if (StEmu_Addr)
                    StEmu_Idx++;
                StIntr_exit = 9;
                return;
            }
            *StCurHeader = 1;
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
    StRingBase = (u_long *)&StRingAddr[StRingSize] + StRingIdx1 * 504;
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
            mem2mem(StRingBase, StEmu_Addr + StEmu_Idx * 0x800 + 0x20, 504, 1);
            StEmu_Idx++;
        } else {
            dma_execute(3, StRingBase, 0, 504, chcr, 1, 0);
        }
        Stsector_offset = 0;
        Stframe_no = 0;
        StCurChannel = StCHANNEL;
    } else {
        if (StEmu_Addr) {
            mem2mem(StRingBase, StEmu_Addr + StEmu_Idx * 0x800 + 0x20, 504, 0);
            StEmu_Idx++;
        } else {
            dma_execute(3, StRingBase, 0, 504, chcr, 0, 0);
        }
    }
    *st_COM_DELAY = 0x1325;
    *StCurHeader = 3;
    StRingIdx1++;
    if (StEmu_Addr && StFinalSector)
        data_ready_callback();
}

/* _memcpy_w */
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

/* st_dma_check */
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

/* CdIntToPos */
CdlLOC *CdIntToPos(int i, CdlLOC *p)
{
    int min, sec, sector;

    i += 150;
    sec = i / 75;
    sector = i % 75;
    min = sec / 60;
    sec = sec % 60;
    p->sector = ENCODE_BCD(sector);
    p->second = ENCODE_BCD(sec);
    p->minute = ENCODE_BCD(min);
    return p;
}

/* CdPosToInt */
int CdPosToInt(CdlLOC *p)
{
    return (DECODE_BCD(p->minute) * 60 + DECODE_BCD(p->second)) * 75 + DECODE_BCD(p->sector) - 150;
}
