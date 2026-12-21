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

extern int func_80050974(char *fmt, ...); /* printf */

#define DMA_MADR(ch) ((volatile u_long *)(0x1F801080 + (ch) * 16))
/* `<< 4`, not `* 16`: a shift is expanded into a register, so every CHCR
   read is `lw 0x1F801088(reg)` (lui/addu/lw 0x1088). `* 16` stays a MULT
   under EXPAND_SUM and the whole sum is forced into one register. */
#define DMA_CHCR(ch) (*(volatile u_long *)(0x1F801088 + ((ch) << 4)))

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80059584", D_8001141C);

/* StCdInterrupt2 */
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80059584", func_80059584);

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
#ifdef NON_MATCHING
void func_80059ECC(int ch, u_long madr, u_long bs, u_long bc, u_long chcr, u_char irq)
{
    volatile u_long dummy;
    volatile u_long *p;
    int i;

    i = 0;
    while (DMA_CHCR(ch) & 0x1000000) {
        if (i == 0x10000) {
            func_80050974(D_8001141C, DMA_CHCR(ch));
            break;
        }
        i++;
    }
    if (irq == 1)
        D_8007D5D4[2] |= 1 << ch;
    else
        D_8007D5D4[2] &= ~(1 << ch);
    dummy = *(volatile u_long *)D_8007D5D4;
    *D_8007D5D0 |= 1 << (ch * 4 + 3);
    p = DMA_MADR(ch);
    *p++ = madr;
    *p++ = (bs << 16) | bc;
    while (!(*D_8007D5B8 & 0x40))
        ;
    *p = chcr;
    dummy = *p;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80059584", func_80059ECC);
#endif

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
