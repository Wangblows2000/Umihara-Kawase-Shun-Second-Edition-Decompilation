#include "lib.h"

/* libpress: DecDCT* and MDEC_* (libpress.c / mdec.c) */

typedef struct {
    u_long iq_y[16];
    u_long iq_c[16];
    short dct[64];
} DECDCTENV;

extern u_long mdec_iq_header[]; /* MDEC_in header for iq tables */
extern u_long mdec_iq_y[]; /* iq_y */
extern u_long mdec_iq_c[]; /* iq_c */
extern u_long mdec_dct_header[]; /* MDEC_in header for dct table */
extern u_long mdec_dct[]; /* dct */

extern volatile u_long *mdec_MDEC0; /* MDEC0 */
extern volatile u_long *mdec_MDEC1; /* MDEC1 */
extern volatile u_long *mdec_DPCR; /* DPCR */
extern volatile u_long *mdec_D0_MADR; /* D0_MADR */
extern volatile u_long *mdec_D0_BCR; /* D0_BCR */
extern volatile u_long *mdec_D0_CHCR; /* D0_CHCR */
extern volatile u_long *mdec_D1_MADR; /* D1_MADR */
extern volatile u_long *mdec_D1_BCR; /* D1_BCR */
extern volatile u_long *mdec_D1_CHCR; /* D1_CHCR */

extern char str_MDEC_rest_bad_option[]; /* "MDEC_rest:bad option(%d)\n" */
extern char str_MDEC_in_sync[]; /* "MDEC_in_sync" */
extern char str_MDEC_out_sync[]; /* "MDEC_out_sync" */
extern char str_mdec_timeout[]; /* "%s timeout:\n" */

extern int printf(char *fmt, ...);        /* printf */
extern int ResetCallback(void);                  /* ResetCallback */
extern void *DMACallback(int dma, void *func); /* DMACallback */

void MDEC_reset(int option);
void MDEC_in(u_long *adr, u_long size);
void MDEC_out(u_long *adr, u_long size);
int MDEC_in_sync(void);
int MDEC_out_sync(void);
u_long MDEC_status(void);
int timeout(char *s);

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
    s = mdec_iq_y;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = env->iq_c;
    s = mdec_iq_c;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = (u_long *)env->dct;
    s = mdec_dct;
    for (i = 31; i != -1; i--)
        *d++ = *s++;
    return env;
}

/* DecDCTPutEnv */
DECDCTENV *DecDCTPutEnv(DECDCTENV *env)
{
    u_long *d, *s;
    int i;

    d = mdec_iq_y;
    s = env->iq_y;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = mdec_iq_c;
    s = env->iq_c;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    MDEC_in(mdec_iq_header, 32);
    MDEC_in(mdec_dct_header, 32);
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
        *mdec_MDEC1 = 0x80000000;
        *mdec_D0_CHCR = 0;
        *mdec_D1_CHCR = 0;
        *mdec_MDEC1 = 0x60000000;
        MDEC_in(mdec_iq_header, 32);
        MDEC_in(mdec_dct_header, 32);
        break;
    case 1:
        *mdec_MDEC1 = 0x80000000;
        *mdec_D0_CHCR = 0;
        *mdec_D1_CHCR = 0;
        *mdec_D1_CHCR;
        *mdec_MDEC1 = 0x60000000;
        break;
    default:
        printf(str_MDEC_rest_bad_option, option);
        break;
    }
}

/* MDEC_in */
void MDEC_in(u_long *adr, u_long size)
{
    MDEC_in_sync();
    *mdec_DPCR |= 0x88;
    *mdec_D0_MADR = (u_long)(adr + 1);
    *mdec_D0_BCR = ((size >> 5) << 16) | 0x20;
    *mdec_MDEC0 = *adr;
    *mdec_D0_CHCR = 0x01000201;
}

/* MDEC_out */
void MDEC_out(u_long *adr, u_long size)
{
    MDEC_out_sync();
    *mdec_DPCR |= 0x88;
    *mdec_D1_CHCR = 0;
    *mdec_D1_MADR = (u_long)adr;
    *mdec_D1_BCR = ((size >> 5) << 16) | 0x20;
    *mdec_D1_CHCR = 0x01000200;
}

/* MDEC_in_sync */
int MDEC_in_sync(void)
{
    volatile int cnt = 0x100000;

    while (*mdec_MDEC1 & 0x20000000) {
        if (--cnt == -1) {
            timeout(str_MDEC_in_sync);
            return -1;
        }
    }
    return 0;
}

/* MDEC_out_sync */
int MDEC_out_sync(void)
{
    volatile int cnt = 0x100000;

    while (*mdec_D1_CHCR & 0x01000000) {
        if (--cnt == -1) {
            timeout(str_MDEC_out_sync);
            return -1;
        }
    }
    return 0;
}

/* MDEC_status */
u_long MDEC_status(void)
{
    return *mdec_MDEC1;
}

/* timeout */
int timeout(char *s)
{
    printf(str_mdec_timeout, s);
    *mdec_MDEC1 = 0x80000000;
    *mdec_D0_CHCR = 0;
    *mdec_D1_CHCR = 0;
    *mdec_D1_CHCR;
    *mdec_MDEC1 = 0x60000000;
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libpress/libpress", str_MDEC_rest_bad_option);

INCLUDE_RODATA("asm/nonmatchings/lib/libpress/libpress", str_MDEC_in_sync);

INCLUDE_RODATA("asm/nonmatchings/lib/libpress/libpress", str_MDEC_out_sync);

INCLUDE_RODATA("asm/nonmatchings/lib/libpress/libpress", str_mdec_timeout);
