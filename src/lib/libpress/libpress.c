/* libpress libpress.c: decoding of pictures with the MDEC */

#include "lib.h"
#include "psyq/libetc.h"
#include "psyq/libpress.h"
#include "psyq/stdio.h"

/* packets for MDEC_in with the tables */
extern u_long mdec_iq_header[];
extern u_long mdec_iq_y[];
extern u_long mdec_iq_c[];
extern u_long mdec_dct_header[];
extern u_long mdec_dct[];

/* registers */
extern volatile u_long *mdec_MDEC0;
extern volatile u_long *mdec_MDEC1;
extern volatile u_long *mdec_DPCR;
extern volatile u_long *mdec_D0_MADR; /* DMA: MDEC in */
extern volatile u_long *mdec_D0_BCR;
extern volatile u_long *mdec_D0_CHCR;
extern volatile u_long *mdec_D1_MADR; /* DMA: MDEC out */
extern volatile u_long *mdec_D1_BCR;
extern volatile u_long *mdec_D1_CHCR;

/* MDEC1, writing */
#define MDEC_RESET 0x80000000
#define MDEC_ENABLE_DMA 0x60000000
/* MDEC1, reading */
#define MDEC_BUSY 0x20000000
/* command "decode" */
#define MDEC_16BIT 0x08000000    /* else 24 bits */
#define MDEC_MASK_BIT 0x02000000 /* bit 15 of the 16-bit pixels */

void MDEC_reset(int option);
void MDEC_in(u_long *adr, u_long size);
void MDEC_out(u_long *adr, u_long size);
int MDEC_in_sync(void);
int MDEC_out_sync(void);
u_long MDEC_status(void);
int timeout(char *s);

/* mode 0: also ResetCallback, and sends the tables; 1: only stops the decoding */
void DecDCTReset(int mode)
{
    if (mode == 0)
        ResetCallback();
    MDEC_reset(mode);
}

/* copies the tables in use */
DECDCTENV *DecDCTGetEnv(DECDCTENV *env)
{
    u_long *d, *s;
    int i;

    d = (u_long *)env->iq_y;
    s = mdec_iq_y;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = (u_long *)env->iq_c;
    s = mdec_iq_c;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = (u_long *)env->dct;
    s = mdec_dct;
    for (i = 31; i != -1; i--)
        *d++ = *s++;
    return env;
}

/* Sets the tables. env->dct is not used: the standard table is sent. */
DECDCTENV *DecDCTPutEnv(DECDCTENV *env)
{
    u_long *d, *s;
    int i;

    d = mdec_iq_y;
    s = (u_long *)env->iq_y;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    d = mdec_iq_c;
    s = (u_long *)env->iq_c;
    for (i = 15; i != -1; i--)
        *d++ = *s++;
    MDEC_in(mdec_iq_header, 32);
    MDEC_in(mdec_dct_header, 32);
    return env;
}

/* Sends run-level codes; the first word of buf is the command with the size. mode
   bit 0: 24-bit pixels, bit 1: value of the mask bit. */
void DecDCTin(u_long *buf, int mode)
{
    if (mode & 1)
        *buf &= ~MDEC_16BIT;
    else
        *buf |= MDEC_16BIT;
    if (mode & 2)
        *buf |= MDEC_MASK_BIT;
    else
        *buf &= ~MDEC_MASK_BIT;
    MDEC_in(buf, *(u_short *)buf);
}

/* size in words */
void DecDCTout(u_long *buf, u_long size)
{
    MDEC_out(buf, size);
}

/* mode 0 waits for the end, else 1 = still running */
int DecDCTinSync(int mode)
{
    if (mode != 0)
        return (MDEC_status() >> 29) & 1; /* MDEC_BUSY */
    return MDEC_in_sync();
}

/* The same for the output. The library asks for bit 24 of the MDEC status here; it is
   DMA_BUSY of the channel that has this number. */
int DecDCToutSync(int mode)
{
    if (mode != 0)
        return (MDEC_status() >> 24) & 1;
    return MDEC_out_sync();
}

void *DecDCTinCallback(void (*func)())
{
    return DMACallback(DMA_MDEC_IN, func);
}

void *DecDCToutCallback(void (*func)())
{
    return DMACallback(DMA_MDEC_OUT, func);
}

/* see DecDCTReset */
void MDEC_reset(int option)
{
    switch (option) {
    case 0:
        *mdec_MDEC1 = MDEC_RESET;
        *mdec_D0_CHCR = 0;
        *mdec_D1_CHCR = 0;
        *mdec_MDEC1 = MDEC_ENABLE_DMA;
        MDEC_in(mdec_iq_header, 32);
        MDEC_in(mdec_dct_header, 32);
        break;
    case 1:
        *mdec_MDEC1 = MDEC_RESET;
        *mdec_D0_CHCR = 0;
        *mdec_D1_CHCR = 0;
        *mdec_D1_CHCR;
        *mdec_MDEC1 = MDEC_ENABLE_DMA;
        break;
    default:
        printf("MDEC_rest:bad option(%d)\n", option);
        break;
    }
}

/* *adr is the command, size words follow */
void MDEC_in(u_long *adr, u_long size)
{
    MDEC_in_sync();
    *mdec_DPCR |= 0x88; /* enable both channels */
    *mdec_D0_MADR = (u_long)(adr + 1);
    *mdec_D0_BCR = ((size >> 5) << 16) | 0x20;
    *mdec_MDEC0 = *adr;
    *mdec_D0_CHCR = DMA_BUSY | 0x201;
}

void MDEC_out(u_long *adr, u_long size)
{
    MDEC_out_sync();
    *mdec_DPCR |= 0x88; /* enable both channels */
    *mdec_D1_CHCR = 0;
    *mdec_D1_MADR = (u_long)adr;
    *mdec_D1_BCR = ((size >> 5) << 16) | 0x20;
    *mdec_D1_CHCR = DMA_BUSY | 0x200;
}

/* 0, or -1 after a timeout */
int MDEC_in_sync(void)
{
    volatile int cnt = 0x100000;

    while (*mdec_MDEC1 & MDEC_BUSY) {
        if (--cnt == -1) {
            timeout("MDEC_in_sync");
            return -1;
        }
    }
    return 0;
}

int MDEC_out_sync(void)
{
    volatile int cnt = 0x100000;

    while (*mdec_D1_CHCR & DMA_BUSY) {
        if (--cnt == -1) {
            timeout("MDEC_out_sync");
            return -1;
        }
    }
    return 0;
}

u_long MDEC_status(void)
{
    return *mdec_MDEC1;
}

/* message and reset */
int timeout(char *s)
{
    printf("%s timeout:\n", s);
    *mdec_MDEC1 = MDEC_RESET;
    *mdec_D0_CHCR = 0;
    *mdec_D1_CHCR = 0;
    *mdec_D1_CHCR;
    *mdec_MDEC1 = MDEC_ENABLE_DMA;
    return 0;
}
