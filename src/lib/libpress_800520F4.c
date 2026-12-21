#include "lib.h"

/* libpress: DecDCT* and MDEC_* (libpress.c / mdec.c) */

typedef struct {
    u_long iq_y[16];
    u_long iq_c[16];
    short dct[64];
} DECDCTENV;

extern u_long D_8006BDF8[]; /* MDEC_in header for iq tables */
extern u_long D_8006BDFC[]; /* iq_y */
extern u_long D_8006BE3C[]; /* iq_c */
extern u_long D_8006BE7C[]; /* MDEC_in header for dct table */
extern u_long D_8006BE80[]; /* dct */

extern volatile u_long *D_8006BF38; /* MDEC0 */
extern volatile u_long *D_8006BF3C; /* MDEC1 */
extern volatile u_long *D_8006BF40; /* DPCR */
extern volatile u_long *D_8006BF08; /* D0_MADR */
extern volatile u_long *D_8006BF0C; /* D0_BCR */
extern volatile u_long *D_8006BF10; /* D0_CHCR */
extern volatile u_long *D_8006BF14; /* D1_MADR */
extern volatile u_long *D_8006BF18; /* D1_BCR */
extern volatile u_long *D_8006BF1C; /* D1_CHCR */

extern char D_80010CCC[]; /* "MDEC_rest:bad option(%d)\n" */
extern char D_80010CE8[]; /* "MDEC_in_sync" */
extern char D_80010CF8[]; /* "MDEC_out_sync" */
extern char D_80010D08[]; /* "%s timeout:\n" */

extern int func_80050974(char *fmt, ...);        /* printf */
extern int func_8005A4D4(void);                  /* ResetCallback */
extern void *func_8005A534(int dma, void *func); /* DMACallback */

void func_800523A8(int option);
void func_80052498(u_long *adr, u_long size);
void func_80052528(u_long *adr, u_long size);
int func_800525B4(void);
int func_80052648(void);
u_long func_800526DC(void);
int func_800526F4(char *s);

/* DecDCTReset */
void func_800520F4(int mode)
{
    if (mode == 0)
        func_8005A4D4();
    func_800523A8(mode);
}

/* DecDCTGetEnv */
DECDCTENV *func_80052128(DECDCTENV *env)
{
    u_long *d, *s;
    int i;

    d = env->iq_y;
    s = D_8006BDFC;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = env->iq_c;
    s = D_8006BE3C;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = (u_long *)env->dct;
    s = D_8006BE80;
    for (i = 31; i != -1; i--)
        *d++ = *s++;
    return env;
}

/* DecDCTPutEnv */
DECDCTENV *func_800521B4(DECDCTENV *env)
{
    u_long *d, *s;
    int i;

    d = D_8006BDFC;
    s = env->iq_y;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = D_8006BE3C;
    s = env->iq_c;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    func_80052498(D_8006BDF8, 32);
    func_80052498(D_8006BE7C, 32);
    return env;
}

/* DecDCTin */
void func_8005224C(u_long *buf, int mode)
{
    if (mode & 1)
        *buf &= ~0x08000000;
    else
        *buf |= 0x08000000;
    if (mode & 2)
        *buf |= 0x02000000;
    else
        *buf &= ~0x02000000;
    func_80052498(buf, *(u_short *)buf);
}

/* DecDCTout */
void func_800522C8(u_long *buf, u_long size)
{
    func_80052528(buf, size);
}

/* DecDCTinSync */
int func_800522E8(int mode)
{
    if (mode != 0)
        return (func_800526DC() >> 29) & 1;
    return func_800525B4();
}

/* DecDCToutSync */
int func_80052324(int mode)
{
    if (mode != 0)
        return (func_800526DC() >> 24) & 1;
    return func_80052648();
}

/* DecDCTinCallback */
void *func_80052360(void (*func)())
{
    return func_8005A534(0, func);
}

/* DecDCToutCallback */
void *func_80052384(void (*func)())
{
    return func_8005A534(1, func);
}

/* MDEC_reset */
void func_800523A8(int option)
{
    switch (option) {
    case 0:
        *D_8006BF3C = 0x80000000;
        *D_8006BF10 = 0;
        *D_8006BF1C = 0;
        *D_8006BF3C = 0x60000000;
        func_80052498(D_8006BDF8, 32);
        func_80052498(D_8006BE7C, 32);
        break;
    case 1:
        *D_8006BF3C = 0x80000000;
        *D_8006BF10 = 0;
        *D_8006BF1C = 0;
        *D_8006BF1C;
        *D_8006BF3C = 0x60000000;
        break;
    default:
        func_80050974(D_80010CCC, option);
        break;
    }
}

/* MDEC_in */
void func_80052498(u_long *adr, u_long size)
{
    func_800525B4();
    *D_8006BF40 |= 0x88;
    *D_8006BF08 = (u_long)(adr + 1);
    *D_8006BF0C = ((size >> 5) << 16) | 0x20;
    *D_8006BF38 = *adr;
    *D_8006BF10 = 0x01000201;
}

/* MDEC_out */
void func_80052528(u_long *adr, u_long size)
{
    func_80052648();
    *D_8006BF40 |= 0x88;
    *D_8006BF1C = 0;
    *D_8006BF14 = (u_long)adr;
    *D_8006BF18 = ((size >> 5) << 16) | 0x20;
    *D_8006BF1C = 0x01000200;
}

/* MDEC_in_sync */
int func_800525B4(void)
{
    volatile int cnt = 0x100000;

    while (*D_8006BF3C & 0x20000000) {
        if (--cnt == -1) {
            func_800526F4(D_80010CE8);
            return -1;
        }
    }
    return 0;
}

/* MDEC_out_sync */
int func_80052648(void)
{
    volatile int cnt = 0x100000;

    while (*D_8006BF1C & 0x01000000) {
        if (--cnt == -1) {
            func_800526F4(D_80010CF8);
            return -1;
        }
    }
    return 0;
}

/* MDEC_status */
u_long func_800526DC(void)
{
    return *D_8006BF3C;
}

/* timeout */
int func_800526F4(char *s)
{
    func_80050974(D_80010D08, s);
    *D_8006BF3C = 0x80000000;
    *D_8006BF10 = 0;
    *D_8006BF1C = 0;
    *D_8006BF1C;
    *D_8006BF3C = 0x60000000;
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libpress_800520F4", D_80010CCC);

INCLUDE_RODATA("asm/nonmatchings/lib/libpress_800520F4", D_80010CE8);

INCLUDE_RODATA("asm/nonmatchings/lib/libpress_800520F4", D_80010CF8);

INCLUDE_RODATA("asm/nonmatchings/lib/libpress_800520F4", D_80010D08);
