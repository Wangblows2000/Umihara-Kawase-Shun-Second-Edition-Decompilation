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

extern volatile u_char *D_8007D5B8; /* CD reg0 */
extern volatile u_long *D_8007D5D0; /* DPCR */
extern volatile u_char *D_8007D5D4; /* DICR */
extern char D_8001141C[];           /* "DMA STATUS ERROR %x\n" */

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

extern volatile u_char *D_8007D5C0; /* CD reg2 */
extern volatile u_char *D_8007D5C4; /* CD reg3 */
extern volatile u_long *D_8007D5C8; /* CDROM_DELAY */
extern volatile u_long *D_8007D5CC; /* COM_DELAY */
extern volatile u_long *D_8007D5D8; /* DMA1 CHCR (MDEC out) */
extern volatile u_long *D_8007D5E8; /* DMA3 CHCR (CD) */
extern int D_8007D600;              /* last exit of StCdInterrupt2 */

extern u_long D_800B92F8;    /* current frame */
extern short D_800B92FC;     /* next sector in the frame */
extern int D_800B9300;       /* 24-bit mode */
extern int D_800B9304;       /* sector missed while MDEC out DMA was busy */
extern int D_800B9308;       /* next channel */
extern u_long D_800B930C;    /* start frame */
extern int D_800B9310;       /* channel */
extern int D_800B9314;       /* final sector of the frame is in */
extern int D_800B9318;       /* sector index in the memory stream */
extern int D_800B931C;       /* ring write index */
extern int D_800B9320;       /* ring index of the frame being read */
extern u_char *D_800B9328;   /* memory stream (replaces the CD) */
extern u_long D_800B932C;    /* end frame */
extern u_long D_800B9330;    /* waiting for the start frame */
extern u_long *D_800B9334;   /* sector data in the ring */
extern StHEAD *D_800B9338;   /* ring */
extern u_long D_800B933C;    /* ring size */
extern int D_800B9370;       /* stream mode */
extern void (*D_800BB78C)(void); /* StSetStream func2 */
extern volatile u_short *D_800BB790; /* current sector header, as halfwords */

extern int func_800560E8(int mode, u_char *result);  /* CdReady */
extern void func_80059234(void);                     /* data_ready_callback */
extern void func_80059464(int start, u_long n);      /* init_ring_status */

extern int func_80050974(char *fmt, ...); /* printf */

#define DMA_MADR(ch) ((volatile u_long *)(0x1F801080 + (ch) * 16))
/* `<< 4`, not `* 16`: a shift is expanded into a register, so every CHCR
   read is `lw 0x1F801088(reg)` (lui/addu/lw 0x1088). `* 16` stays a MULT
   under EXPAND_SUM and the whole sum is forced into one register. */
#define DMA_CHCR(ch) (*(volatile u_long *)(0x1F801088 + ((ch) << 4)))

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80059584", D_8001141C);

/* StCdInterrupt2 */
#ifdef NON_MATCHING
/* One CD sector of a stream: read the 32-byte sector header into the ring,
   check channel/frame/sector order, then DMA the 504 data words. If
   D_800B9328 is set the stream comes from memory instead of the CD.
   func_80059EA0 / func_80059ECC are called with one more argument than they
   take, so they were not declared here.
   Left (nmdiff), both understood:
   - 12 insns at `loc` copy: the target loads 0x20843 and D_8007D5C8 before the
     lwl/swl block move. 2.7.2 expand_block_move builds bare BLK MEMs without
     MEM_IN_STRUCT_P, so sched1 keeps the load after the move. 2.8.1 uses
     change_address (orig_dest/orig_src, ...). With that port in a private
     2.7.2 cc1 these insns match.
   - 3 insns: stat/stat2 live at sp+0x22/0x24, here 0x20/0x22. sp+0x20 is
     never accessed in the target: an unused volatile u_short declared first
     (or a u_short[3]) would explain it. Not added here: no evidence of what
     it was. */
void func_80059584(void)
{
    volatile u_short stat;
    volatile u_short stat2;
    CdlLOC loc;
    u_char result[8];
    u_long i;
    u_long chcr;
    u_long *p, *q;

    if (D_800B9314 == 1)
        return;
    if (D_800B9300 && (*D_8007D5D8 & 0x1000000)) {
        D_800B9304 = 1;
        if (D_800B9328)
            D_800B9318++;
        D_8007D600 = 1;
        return;
    }
    if (func_800560E8(1, result) == 5)
        return;
    stat = result[0];
    stat2 = result[1];
    if (stat & 4) { /* seek error */
        D_8007D600 = 3;
        return;
    }
    D_800BB790 = (volatile u_short *)&D_800B9338[D_800B931C];
    if (*D_800BB790 != 0) {
        if (D_800B9328)
            D_800B9318++;
        D_8007D600 = 4;
        return;
    }
    *D_8007D5B8 = 0;
    *D_8007D5C4 = 0;
    *D_8007D5B8 = 0;
    *D_8007D5C4 = 0x80;
    *D_8007D5C8 = 0x20943;
    *D_8007D5CC = 0x1323;
    if (D_800B9370 == 0) {
        for (i = 0; i < 4; i++)
            ((u_char *)&loc)[i] = *D_8007D5C0;
        for (i = 0; i < 8; i++)
            *D_8007D5C0; /* drain the subheader copy */
    }
    chcr = 0x11000000;
    if (D_800B9328)
        func_80059EA0(D_800BB790, D_800B9328 + D_800B9318 * 0x800, 8, 0);
    else
        func_80059ECC(3, D_800BB790, 0, 8, chcr, 0, 0);
    while (*D_8007D5E8 & 0x1000000)
        ;
    *(CdlLOC *)&D_800BB790[14] = loc;
    *D_8007D5C8 = 0x20843;
    *D_8007D5CC = 0x1325;

    if (D_800B9330 == 1 && D_800B930C != 0) {
        if (D_800B930C != D_800BB790[4]) {
            *D_800BB790 = 0;
            if (D_800B9328)
                D_800B9318++;
            return;
        }
        D_800B9330 = 0;
    }
    if (*D_800BB790 != 0x160 || ((D_800BB790[1] >> 10) & 0x1F) != D_800B9310) {
        if (D_800B9328)
            D_800B9318 = 0;
        else
            *D_800BB790; /* the target has this volatile read (0x8005992C) */
        D_8007D600 = 5;
        *D_800BB790 = 0;
        return;
    }
    if (D_800B92FC != D_800BB790[2] || (D_800B92F8 != 0 && D_800B92F8 != D_800BB790[4])) {
        D_800B92F8 = 0;
        D_800B92FC = 0;
        func_80059464(D_800B9320, D_800B931C - D_800B9320);
        D_800B931C = D_800B9320;
        *D_800BB790 = 0;
        if (D_800B9328)
            D_800B9318++;
        D_8007D600 = 6;
        return;
    }
    if (D_800BB790[2] == 0) {
        D_800B92F8 = D_800BB790[4];
        D_800B92FC = 0;
        if (D_800B932C != 0 && D_800B92F8 >= D_800B932C) {
            D_800B92F8 = 0;
            D_800B92FC = 0;
            func_80059464(D_800B9320, D_800B931C - D_800B9320);
            D_800B931C = D_800B9320;
            *D_800BB790 = 0;
            D_800B9330 = 1;
            if (D_800BB78C)
                D_800BB78C();
            if (D_800B9328)
                D_800B9318++;
            D_8007D600 = 7;
            return;
        }
        if (D_800B933C - D_800B931C - 1 < D_800BB790[3]) {
            if (D_800B932C == 0) {
                *D_800BB790 = 1;
                D_800B9330 = 1;
                if (D_800BB78C)
                    D_800BB78C();
                if (D_800B9328)
                    D_800B9318++;
                D_8007D600 = 8;
                return;
            }
            if (D_800B9338->status != 0) {
                *D_800BB790 = 0;
                if (D_800B9328)
                    D_800B9318++;
                D_8007D600 = 9;
                return;
            }
            *D_800BB790 = 1;
            D_800B931C = 0;
            p = (u_long *)D_800B9338;
            q = (u_long *)D_800BB790;
            for (i = 0; i < 8; i++)
                *p++ = *q++;
            D_800BB790 = (volatile u_short *)D_800B9338;
        }
        D_800B9320 = D_800B931C;
    }
    D_8007D600 = 10;
    D_800B92FC++;
    D_800B9334 = (u_long *)&D_800B9338[D_800B933C] + D_800B931C * 504;
    chcr = 0x11000000;
    if (D_800B9300) {
        *D_8007D5C8 = 0x20943;
        *D_8007D5CC = 0x1323;
    } else {
        *D_8007D5C8 = 0x21020843;
        chcr = 0x11400100;
    }
    if (D_800BB790[3] - 1 == D_800BB790[2]) {
        D_800B9314 = 1;
        if (D_800B9328) {
            func_80059EA0(D_800B9334, D_800B9328 + D_800B9318 * 0x800 + 0x20, 504, 1);
            D_800B9318++;
        } else {
            func_80059ECC(3, D_800B9334, 0, 504, chcr, 1, 0);
        }
        D_800B92FC = 0;
        D_800B92F8 = 0;
        D_800B9310 = D_800B9308;
    } else {
        if (D_800B9328) {
            func_80059EA0(D_800B9334, D_800B9328 + D_800B9318 * 0x800 + 0x20, 504, 0);
            D_800B9318++;
        } else {
            func_80059ECC(3, D_800B9334, 0, 504, chcr, 0, 0);
        }
    }
    *D_8007D5CC = 0x1325;
    *D_800BB790 = 3;
    D_800B931C++;
    if (D_800B9328 && D_800B9314)
        func_80059234();
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80059584", func_80059584);
#endif

/* _memcpy_w */
void func_80059EA0(u_long *d, u_long *s, u_int n)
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

void func_80059ECC(int ch, u_long madr, u_long bs, u_long bc, u_long chcr, u_char irq)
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
            func_80050974(D_8001141C, DMA_CHCR(ch));
            break;
        }
        i++;
    }
    /* interrupt enable of the channel */
    if (irq == 1) {
        dicr = D_8007D5D4[2];
        D_8007D5D4[2] = dicr | (1 << ch);
    } else {
        dicr = D_8007D5D4[2];
        D_8007D5D4[2] = dicr & ~(1 << ch);
    }
    DMA_READBACK(*(volatile u_long *)D_8007D5D4);
    /* channel enable, bit ch * 4 + 3 of DPCR */
    tmp = ch << 2;
    tmp += 3;
    bit = 1;
    bit <<= tmp;
    p = DMA_MADR(ch);
    tmp = *D_8007D5D0;
    tmp |= bit;
    *D_8007D5D0 = tmp;
    *p++ = madr;
    *p++ = (bs << 16) | bc;
    while (!(*D_8007D5B8 & 0x40))
        ;
    *p = chcr;
    DMA_READBACK(*p);
}

/* CdIntToPos */
CdlLOC *func_8005A074(int i, CdlLOC *p)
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
int func_8005A178(CdlLOC *p)
{
    return (DECODE_BCD(p->minute) * 60 + DECODE_BCD(p->second)) * 75 + DECODE_BCD(p->sector) - 150;
}
