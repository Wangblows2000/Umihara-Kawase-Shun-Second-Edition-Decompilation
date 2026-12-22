/* Registers of the AICA, and access to them from the SH-4. Only for files with KallistiOS headers. */
#ifndef DC_AICA_REGS_H
#define DC_AICA_REGS_H

#include <stdint.h>
#include <dc/g2bus.h>

#define AICA_REG_BASE 0xA0700000

/* channel registers, 0x80 bytes for each of the 64 channels */
#define AICA_CHANNEL_SIZE 0x80
#define AICA_PLAY 0x00     /* key on, format, loop, address bits 16-22 */
#define AICA_ADDRESS 0x04  /* address bits 0-15 */
#define AICA_LOOP 0x08     /* first sample of the loop */
#define AICA_END 0x0C      /* sample behind the last one */
#define AICA_EG_ATTACK 0x10
#define AICA_EG_RELEASE 0x14
#define AICA_PITCH 0x18
#define AICA_LFO 0x1C
#define AICA_DSP_SEND 0x20
#define AICA_DIRECT_SEND 0x24
#define AICA_LEVEL 0x28
#define AICA_FILTER 0x2C   /* 5 cutoff values, then two registers with rates */

/* AICA_PLAY */
#define AICA_KEY_EXECUTE 0x8000 /* takes over the key bits of all channels */
#define AICA_KEY_ON 0x4000
#define AICA_LOOP_ON 0x0200
#define AICA_PCM16 0x0000

/* AICA_EG_ATTACK, AICA_EG_RELEASE: rates 0 (never) to 31 */
#define AICA_EG_RATES(attack, decay1, decay2) ((decay2) << 11 | (decay1) << 6 | (attack))
#define AICA_EG_FIXED 0x3C00 /* rates do not depend on the pitch; no first decay */

/* AICA_LEVEL */
#define AICA_FILTER_FLAT 0x04 /* no resonance */
#define AICA_FILTER_OFF 0x20

/* effect returns: registers of the 16 outputs of the DSP */
#define AICA_DSP_RETURN 0x2000
#define AICA_RING_BUFFER 0x2804 /* place and size of the memory of the DSP */
#define AICA_DSP_COEF 0x3000
#define AICA_DSP_ADDRESS 0x3200
#define AICA_DSP_PROGRAM 0x3400

/* Between g2_lock() and g2_unlock(). The FIFO of the bus holds 8 words. */
static inline void AicaWrite(uint32_t reg, uint32_t value) {
    static int count;

    if ((count++ & 7) == 0) {
        g2_fifo_wait();
    }
    g2_write_32_raw(AICA_REG_BASE + reg, value);
}

#endif /* DC_AICA_REGS_H */
