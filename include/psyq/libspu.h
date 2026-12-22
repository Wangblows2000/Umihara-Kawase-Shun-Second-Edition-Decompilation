#ifndef PSYQ_LIBSPU_H
#define PSYQ_LIBSPU_H

/* libspu: sound processor. Voices are given as a bit mask (bit 0..23);
   addresses in the sound memory are in bytes. */

#include "psyq/types.h"

#define SPU_OFF 0
#define SPU_ON 1
#define SPU_BIT 8 /* SpuSetReverbVoice, SpuSetNoiseVoice: set all voices to the mask */

typedef struct {
    short left;
    short right;
} SpuVolume;

/* ---- Voices ---- */

/* attributes of voices for SpuSetVoiceAttr, 0x40 bytes */
typedef struct {
    u_long voice;        /* 0x00 voices to change */
    u_long mask;         /* 0x04 SPU_VOICE_*: fields to use, 0 = all */
    SpuVolume volume;    /* 0x08 */
    SpuVolume volmode;   /* 0x0C SPU_VOICE_DIRECT ... */
    SpuVolume volumex;   /* 0x10 current volume (read only) */
    u_short pitch;       /* 0x14 0x1000 = 44.1 kHz */
    u_short note;        /* 0x16 instead of pitch: note << 8 | fine */
    u_short sample_note; /* 0x18 note of the waveform at 44.1 kHz */
    short envx;          /* 0x1A current envelope (read only) */
    u_long addr;         /* 0x1C start of the waveform */
    u_long loop_addr;    /* 0x20 */
    long a_mode;         /* 0x24 curve of attack ... */
    long s_mode;         /* 0x28 ... sustain ... */
    long r_mode;         /* 0x2C ... and release */
    u_short ar;          /* 0x30 attack rate */
    u_short dr;          /* 0x32 decay rate */
    u_short sr;          /* 0x34 sustain rate */
    u_short rr;          /* 0x36 release rate */
    u_short sl;          /* 0x38 sustain level */
    u_short adsr1;       /* 0x3A the same values packed, as in VagAtr */
    u_short adsr2;       /* 0x3C */
} SpuVoiceAttr;

/* SpuVoiceAttr.mask */
#define SPU_VOICE_VOLL (1 << 0)
#define SPU_VOICE_VOLR (1 << 1)
#define SPU_VOICE_VOLMODEL (1 << 2)
#define SPU_VOICE_VOLMODER (1 << 3)
#define SPU_VOICE_PITCH (1 << 4)
#define SPU_VOICE_NOTE (1 << 5)
#define SPU_VOICE_SAMPLE_NOTE (1 << 6)
#define SPU_VOICE_WDSA (1 << 7) /* addr */
#define SPU_VOICE_ADSR_AMODE (1 << 8)
#define SPU_VOICE_ADSR_SMODE (1 << 9)
#define SPU_VOICE_ADSR_RMODE (1 << 10)
#define SPU_VOICE_ADSR_AR (1 << 11)
#define SPU_VOICE_ADSR_DR (1 << 12)
#define SPU_VOICE_ADSR_SR (1 << 13)
#define SPU_VOICE_ADSR_RR (1 << 14)
#define SPU_VOICE_ADSR_SL (1 << 15)
#define SPU_VOICE_LSAX (1 << 16) /* loop_addr */
#define SPU_VOICE_ADSR_ADSR1 (1 << 17)
#define SPU_VOICE_ADSR_ADSR2 (1 << 18)

/* volume and envelope modes: fixed value or a slide; N/R: normal or
   inverted phase */
#define SPU_VOICE_DIRECT 0
#define SPU_VOICE_LINEARIncN 1
#define SPU_VOICE_LINEARIncR 2
#define SPU_VOICE_LINEARDecN 3
#define SPU_VOICE_LINEARDecR 4
#define SPU_VOICE_EXPIncN 5
#define SPU_VOICE_EXPIncR 6
#define SPU_VOICE_EXPDec 7

/* SpuGetKeyStatus, besides SPU_OFF and SPU_ON */
#define SPU_OFF_ENV_ON 2 /* key is off, the envelope has not ended */
#define SPU_ON_ENV_OFF 3 /* key is on, the envelope is 0 */

void SpuSetVoiceAttr(SpuVoiceAttr *attr);
void SpuSetKey(long on_off, u_long voice_bit);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
long SpuGetKeyStatus(u_long voice_bit);
void SpuGetVoiceEnvelope(int vNum, short *envx);

long SpuSetNoiseClock(long n);
long SpuSetNoiseVoice(long on_off, long voice_bit);
long SpuGetNoiseVoice(void);

/* ---- Common attributes ---- */

/* an external input, 0xC bytes */
typedef struct {
    SpuVolume volume;
    long reverb;       /* SPU_ON: with reverb */
    long mix;          /* SPU_ON: audible */
} SpuExtAttr;

/* 0x28 bytes */
typedef struct {
    u_long mask;         /* 0x00 SPU_COMMON_*: fields to use, 0 = all */
    SpuVolume mvol;      /* 0x04 main volume */
    SpuVolume mvolmode;  /* 0x08 */
    SpuVolume mvolx;     /* 0x0C current main volume (read only) */
    SpuExtAttr cd;       /* 0x10 CD sound */
    SpuExtAttr ext;      /* 0x1C external digital input */
} SpuCommonAttr;

/* SpuCommonAttr.mask */
#define SPU_COMMON_MVOLL (1 << 0)
#define SPU_COMMON_MVOLR (1 << 1)
#define SPU_COMMON_MVOLMODEL (1 << 2)
#define SPU_COMMON_MVOLMODER (1 << 3)
#define SPU_COMMON_CDVOLL (1 << 6)
#define SPU_COMMON_CDVOLR (1 << 7)
#define SPU_COMMON_CDREV (1 << 8)
#define SPU_COMMON_CDMIX (1 << 9)
#define SPU_COMMON_EXTVOLL (1 << 10)
#define SPU_COMMON_EXTVOLR (1 << 11)
#define SPU_COMMON_EXTREV (1 << 12)
#define SPU_COMMON_EXTMIX (1 << 13)

void SpuInit(void);
void SpuStart(void);
void SpuSetCommonAttr(SpuCommonAttr *attr);

/* ---- Reverb ---- */

/* 0x14 bytes */
typedef struct {
    u_long mask;     /* 0x00 SPU_REV_*: fields to use, 0 = all */
    long mode;       /* 0x04 SPU_REV_MODE_*, also | SPU_REV_MODE_CLEAR_WA */
    SpuVolume depth; /* 0x08 */
    long delay;      /* 0x0C 0..127, only for ECHO and DELAY */
    long feedback;   /* 0x10 0..127, only for ECHO and DELAY */
} SpuReverbAttr;

/* SpuReverbAttr.mask */
#define SPU_REV_MODE (1 << 0)
#define SPU_REV_DEPTHL (1 << 1)
#define SPU_REV_DEPTHR (1 << 2)
#define SPU_REV_DELAYTIME (1 << 3)
#define SPU_REV_FEEDBACK (1 << 4)

#define SPU_REV_MODE_OFF 0
#define SPU_REV_MODE_ROOM 1
#define SPU_REV_MODE_STUDIO_A 2
#define SPU_REV_MODE_STUDIO_B 3
#define SPU_REV_MODE_STUDIO_C 4
#define SPU_REV_MODE_HALL 5
#define SPU_REV_MODE_SPACE 6
#define SPU_REV_MODE_ECHO 7
#define SPU_REV_MODE_DELAY 8
#define SPU_REV_MODE_PIPE 9
#define SPU_REV_MODE_MAX 10
#define SPU_REV_MODE_CLEAR_WA 0x100 /* also clear the work area */

long SpuSetReverb(long on_off);
long SpuSetReverbModeParam(SpuReverbAttr *attr);
long SpuSetReverbDepth(SpuReverbAttr *attr);
long SpuSetReverbVoice(long on_off, long voice_bit);
long SpuGetReverbVoice(void);
long SpuClearReverbWorkArea(u_long rev_mode);

/* ---- Sound memory ---- */

/* SpuSetTransferMode */
#define SpuTransByDMA 0
#define SpuTransByIO 1

/* SpuIsTransferCompleted */
#define SPU_TRANSFER_PEEK 0 /* only ask */
#define SPU_TRANSFER_WAIT 1 /* wait for the end */

long SpuInitMalloc(long num, char *top);
long SpuMalloc(long size); /* address or -1 */
void SpuFree(u_long addr);

void SpuSetTransferMode(long mode);
u_long SpuSetTransferStartAddr(u_long addr);
u_long SpuWrite(u_char *addr, u_long size);
u_long SpuWritePartly(u_char *addr, u_long size);
long SpuIsTransferCompleted(long flag);

#endif /* PSYQ_LIBSPU_H */
