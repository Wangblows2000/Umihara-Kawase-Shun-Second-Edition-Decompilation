#ifndef LIBSPU_INT_H
#define LIBSPU_INT_H

/* Private declarations of libspu: registers and allocation of the sound memory. */

#include "lib.h"
#include "psyq/libspu.h"

/* the sound memory */
#define SPU_MEM_SIZE 0x80000
#define SPU_MEM_START 0x1010 /* first byte for waveforms: sound buffers and _spu_dummy are below */
#define SPU_TRANS_MAX (SPU_MEM_SIZE - SPU_MEM_START) /* size of the longest transfer */

/* block of the sound memory (SpuInitMalloc, SpuMalloc, SpuFree), 8 bytes */
typedef struct {
    u_long addr; /* and SPU_BLOCK_* */
    u_long size;
} SPU_MALLOC;
#define SPU_BLOCK_FREE 0x80000000
#define SPU_BLOCK_LAST 0x40000000   /* rest at the end of the list */
#define SPU_BLOCK_UNUSED 0x2FFFFFFF /* addr of an entry that is not used */
#define SPU_BLOCK_ADDR 0x0FFFFFFF   /* mask of the address */

extern long _spu_AllocBlockNum;
extern long _spu_AllocLastNum;
extern SPU_MALLOC *_spu_memList;
extern long _spu_mem_mode_plus; /* shift of the addresses for the SPU: 3 */

/* registers of a voice, 0x10 bytes */
typedef struct {
    u_short volL;     /* 0x0 */
    u_short volR;     /* 0x2 */
    u_short pitch;    /* 0x4 */
    u_short addr;     /* 0x6 */
    u_short adsr1;    /* 0x8 */
    u_short adsr2;    /* 0xA */
    u_short volumex;  /* 0xC */
    u_short loop;     /* 0xE */
} SPU_VOICE_REG;

/* registers of the SPU at 0x1F801C00, 0x200 bytes */
typedef struct {
    SPU_VOICE_REG voice[24]; /* 0x000 */
    u_short mvolL;           /* 0x180 */
    u_short mvolR;           /* 0x182 */
    u_short rvolL;           /* 0x184 */
    u_short rvolR;           /* 0x186 */
    u_short key_on[2];       /* 0x188 */
    u_short key_off[2];      /* 0x18C */
    u_short fm[2];           /* 0x190 */
    u_short noise[2];        /* 0x194 */
    u_short rev_on[2];       /* 0x198 */
    u_short chan_on[2];      /* 0x19C */
    u_short unk1A0;          /* 0x1A0 */
    u_short rev_addr;        /* 0x1A2 */
    u_short irq_addr;        /* 0x1A4 */
    u_short trans_addr;      /* 0x1A6 */
    u_short trans_data;      /* 0x1A8 */
    u_short spucnt;          /* 0x1AA */
    u_short trans_type;      /* 0x1AC */
    u_short spustat;         /* 0x1AE */
    u_short cd_volL;         /* 0x1B0 */
    u_short cd_volR;         /* 0x1B2 */
    u_short ex_volL;         /* 0x1B4 */
    u_short ex_volR;         /* 0x1B6 */
    u_short cur_volL;        /* 0x1B8 */
    u_short cur_volR;        /* 0x1BA */
    u_short unk1BC[2];       /* 0x1BC */
    u_short rev_reg[32];     /* 0x1C0 */
} SPU_RXX;

extern volatile SPU_RXX *_spu_RXX;

/* registers as index (offset / 2) */
#define SPU_REG(idx) (((volatile u_short *)_spu_RXX)[idx])
#define SPU_REG_KEY_ON 0xC4
#define SPU_REG_KEY_OFF 0xC6
#define SPU_REG_NOISE 0xCA
#define SPU_REG_REV_ON 0xCC
#define SPU_REG_REV_ADDR 0xD1

/* SPU_RXX.spucnt */
#define SPU_CNT_CD_MIX 0x1
#define SPU_CNT_EXT_MIX 0x2
#define SPU_CNT_CD_REV 0x4
#define SPU_CNT_EXT_REV 0x8
#define SPU_CNT_TRANS_MASK 0x30
#define SPU_CNT_TRANS_IO 0x10
#define SPU_CNT_TRANS_WRITE 0x20 /* DMA */
#define SPU_CNT_TRANS_READ 0x30  /* DMA */
#define SPU_CNT_REVERB 0x80
#define SPU_CNT_NOISE_CLOCK 0x3F00
#define SPU_CNT_ON 0xC000        /* on and not muted */

/* ---- State ---- */

extern long _spu_mem_mode_unitM;        /* unit of the addresses - 1: 7 */
extern u_short _spu_voice_centerNote[]; /* SpuVoiceAttr.sample_note of each voice */
extern long _spu_keystat;               /* voices that are on (SpuSetKey) */

/* Queue for the registers with a bit for each voice. Nothing sets bit 0 of
   _spu_env in this program, so it is never used. */
extern long _spu_env;                 /* bit 0: write to the queue, not to the registers */
extern volatile u_short _spu_RQ[];    /* values for the registers from 0x188 (key_on) on */
extern volatile long _spu_RQmask;     /* register pairs that changed */
extern volatile long _spu_RQvoice;    /* like _spu_keystat, for the queue */

/* ---- Reverb ---- */

/* the current settings, 0x10 bytes */
typedef struct {
    long mode;         /* 0x0 SPU_REV_MODE_* */
    short depth_left;  /* 0x4 */
    short depth_right; /* 0x6 */
    long delay;        /* 0x8 */
    long feedback;     /* 0xC */
} SPU_REV_ATTR;

/* values for the reverb registers, 0x44 bytes; _spu_rev_param has one for each mode */
typedef struct {
    u_long mask;     /* 0x00 bit n: write reg[n]; 0 = all */
    u_short reg[32]; /* 0x04 SPU_RXX.rev_reg */
} SPU_REV_PARAM;

extern SPU_REV_ATTR _spu_rev_attr;
extern long _spu_rev_flag;        /* SPU_ON: reverb is on */
extern long _spu_rev_reserve_wa;  /* SPU_ON: SpuMalloc leaves the work area free */
extern long _spu_rev_offsetaddr;  /* start of the work area, >> 3 */
extern long _spu_rev_startaddr[]; /* the same for each mode */

void _spu_setReverbAttr(SPU_REV_PARAM *param);

/* ---- Transfers ---- */

extern long _spu_trans_mode; /* argument of SpuSetTransferMode */
extern long _spu_transMode;  /* the mode in use: SpuTransByDMA or SpuTransByIO */
extern long _spu_inTransfer; /* 0 during a transfer, 1 otherwise */
extern long _spu_EVdma;      /* event at the end of a transfer ... */
extern void (*volatile _spu_transferCallback)(void); /* ... or function, if it is not 0 */
extern u_short _spu_tsa;     /* transfer address, >> 3 */

/* the argument and the result are 1 during a transfer, unlike _spu_inTransfer */
void _spu_setInTransfer(long on);
long _spu_getInTransfer(void);

/* the steps of a DMA transfer; -2 after a timeout */
long _spu_t(long mode, ...);
#define SPU_T_READ 0  /* prepare reading */
#define SPU_T_WRITE 1 /* prepare writing */
#define SPU_T_ADDR 2  /* set the address in the sound memory; one more argument */
#define SPU_T_START 3 /* start the DMA; address, size */

u_long _spu_Fw(u_char *addr, u_long size); /* write with the mode in use */
void _spu_FiDMA(void);                     /* DMA interrupt */
void _SpuDataCallback(void (*func)());

/* ---- Registers ---- */

/* register idx (offset / 2) = val; flag: val is an address in bytes */
void _spu_FsetRXX(long idx, u_long val, long flag);
/* register idx = address addr, rounded up; returns the address. idx -1: only
   returns the address >> 3, -2: only the address */
long _spu_FsetRXXa(long idx, u_long addr);
/* pairs of registers (offsets / 2) with one bit for each voice */
long _SpuSetAnyVoice(long on_off, u_long voice_bit, long idx1, long idx2);
long _SpuGetAnyVoice(long idx1, long idx2);

/* ---- Other functions ---- */

long _spu_init(long hot); /* hot != 0: does not reset the voices */
void _SpuInit(long hot);
long _SpuIsInAllocateArea_(u_long addr); /* addr >> 3 */
void _spu_gcSPU(void);                   /* joins and sorts the free blocks */
/* pitch of a note for a waveform with the note cen; the lo parts are 1/128 */
u_short _spu_note2pitch(short cen_hi, short cen_lo, short note_hi, short note_lo);

#endif /* LIBSPU_INT_H */
