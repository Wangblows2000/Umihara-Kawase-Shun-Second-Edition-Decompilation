#ifndef PSYQ_LIBPRESS_H
#define PSYQ_LIBPRESS_H

/* libpress: decoding of movie pictures with the MDEC. */

#include "psyq/types.h"

/* decoding environment, 0x100 bytes */
typedef struct {
    u_char iq_y[64]; /* 0x00 quantization table, brightness */
    u_char iq_c[64]; /* 0x40 quantization table, color */
    short dct[64];   /* 0x80 coefficients of the transformation */
} DECDCTENV;

void DecDCTReset(int mode); /* 0: all, 1: only stop the decoding */
DECDCTENV *DecDCTGetEnv(DECDCTENV *env);
DECDCTENV *DecDCTPutEnv(DECDCTENV *env);

/* bitstream -> run-level data, in software; bs 0: continue. Returns 1 if the limit
   of DecDCTvlcSize (words for one call, 0: none) has stopped it, 0 at the end */
int DecDCTvlc(u_long *bs, u_long *buf);
int DecDCTvlcSize(int size);

/* run-level data -> picture. mode bit 0: 24-bit pixels, bit 1: set the
   transparency bit of 16-bit pixels; size in words */
void DecDCTin(u_long *buf, int mode);
void DecDCTout(u_long *buf, u_long size);
int DecDCTinSync(int mode);
int DecDCToutSync(int mode);
void *DecDCTinCallback(void (*func)());
void *DecDCToutCallback(void (*func)());

#endif /* PSYQ_LIBPRESS_H */
