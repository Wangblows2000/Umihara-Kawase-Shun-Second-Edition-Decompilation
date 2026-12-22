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

extern int printf(char *fmt, ...);        /* printf */
extern int ResetCallback(void);                  /* ResetCallback */
extern void *DMACallback(int dma, void *func); /* DMACallback */

void MDEC_reset(int option);
void MDEC_in(u_long *adr, u_long size);
void MDEC_out(u_long *adr, u_long size);
int MDEC_in_sync(void);
int MDEC_out_sync(void);
u_long MDEC_status(void);
int func_800526F4(char *s);

/* DecDCTReset */
void DecDCTReset(int mode)
{
    if (mode == 0)
        ResetCallback();
    MDEC_reset(mode);
}

/* DecDCTGetEnv */
DECDCTENV *DecDCTGetEnv(DECDCTENV *env)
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
DECDCTENV *DecDCTPutEnv(DECDCTENV *env)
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
    MDEC_in(D_8006BDF8, 32);
    MDEC_in(D_8006BE7C, 32);
    return env;
}

/* DecDCTin */
void DecDCTin(u_long *buf, int mode)
{
    if (mode & 1)
        *buf &= ~0x08000000;
    else
        *buf |= 0x08000000;
    if (mode & 2)
        *buf |= 0x02000000;
    else
        *buf &= ~0x02000000;
    MDEC_in(buf, *(u_short *)buf);
}

/* DecDCTout */
void DecDCTout(u_long *buf, u_long size)
{
    MDEC_out(buf, size);
}

/* DecDCTinSync */
int DecDCTinSync(int mode)
{
    if (mode != 0)
        return (MDEC_status() >> 29) & 1;
    return MDEC_in_sync();
}

/* DecDCToutSync */
int DecDCToutSync(int mode)
{
    if (mode != 0)
        return (MDEC_status() >> 24) & 1;
    return MDEC_out_sync();
}

/* DecDCTinCallback */
void *DecDCTinCallback(void (*func)())
{
    return DMACallback(0, func);
}

/* DecDCToutCallback */
void *DecDCToutCallback(void (*func)())
{
    return DMACallback(1, func);
}

/* MDEC_reset */
void MDEC_reset(int option)
{
    switch (option) {
    case 0:
        *D_8006BF3C = 0x80000000;
        *D_8006BF10 = 0;
        *D_8006BF1C = 0;
        *D_8006BF3C = 0x60000000;
        MDEC_in(D_8006BDF8, 32);
        MDEC_in(D_8006BE7C, 32);
        break;
    case 1:
        *D_8006BF3C = 0x80000000;
        *D_8006BF10 = 0;
        *D_8006BF1C = 0;
        *D_8006BF1C;
        *D_8006BF3C = 0x60000000;
        break;
    default:
        printf(D_80010CCC, option);
        break;
    }
}

/* MDEC_in */
void MDEC_in(u_long *adr, u_long size)
{
    MDEC_in_sync();
    *D_8006BF40 |= 0x88;
    *D_8006BF08 = (u_long)(adr + 1);
    *D_8006BF0C = ((size >> 5) << 16) | 0x20;
    *D_8006BF38 = *adr;
    *D_8006BF10 = 0x01000201;
}

/* MDEC_out */
void MDEC_out(u_long *adr, u_long size)
{
    MDEC_out_sync();
    *D_8006BF40 |= 0x88;
    *D_8006BF1C = 0;
    *D_8006BF14 = (u_long)adr;
    *D_8006BF18 = ((size >> 5) << 16) | 0x20;
    *D_8006BF1C = 0x01000200;
}

/* MDEC_in_sync */
int MDEC_in_sync(void)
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
int MDEC_out_sync(void)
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
u_long MDEC_status(void)
{
    return *D_8006BF3C;
}

/* timeout */
int func_800526F4(char *s)
{
    printf(D_80010D08, s);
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
