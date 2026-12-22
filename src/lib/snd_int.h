#ifndef SND_INT_H
#define SND_INT_H

/* Shared declarations for the libspu / libsnd objects (src/lib/libspu_*,
 * libsnd_*, unk_*). PsyQ names in comments. */

#include "lib.h"

typedef struct {
    short left;
    short right;
} SpuVolume;

typedef struct {
    u_long voice;          /* 0x00 */
    u_long mask;           /* 0x04 */
    SpuVolume volume;      /* 0x08 */
    SpuVolume volmode;     /* 0x0C */
    SpuVolume volumex;     /* 0x10 */
    u_short pitch;         /* 0x14 */
    u_short note;          /* 0x16 */
    u_short sample_note;   /* 0x18 */
    short envx;            /* 0x1A */
    u_long addr;           /* 0x1C */
    u_long loop_addr;      /* 0x20 */
    long a_mode;           /* 0x24 */
    long s_mode;           /* 0x28 */
    long r_mode;           /* 0x2C */
    u_short ar;            /* 0x30 */
    u_short dr;            /* 0x32 */
    u_short sr;            /* 0x34 */
    u_short rr;            /* 0x36 */
    u_short sl;            /* 0x38 */
    u_short adsr1;         /* 0x3A */
    u_short adsr2;         /* 0x3C */
} SpuVoiceAttr;

typedef struct {
    u_long mask;
    long mode;
    SpuVolume depth;
    long delay;
    long feedback;
} SpuReverbAttr;

typedef struct VagAtr {
    u_char prior;
    u_char mode;
    u_char vol;
    u_char pan;
    u_char center;
    u_char shift;
    u_char min;
    u_char max;
    u_char vibW;
    u_char vibT;
    u_char porW;
    u_char porT;
    u_char pbmin;
    u_char pbmax;
    u_char reserved1;
    u_char reserved2;
    u_short adsr1;
    u_short adsr2;
    short prog;
    short vag;
    short reserved[4];
} VagAtr;

/* unpacked ADSR (_SsUtResolveADSR / _SsUtBuildADSR) */
typedef struct {
    short ar;      /* 0x0 */
    short dr;      /* 0x2 */
    short sl;      /* 0x4 */
    short sr;      /* 0x6 */
    short rr;      /* 0x8 */
    short ar_mode; /* 0xA */
    short sr_mode; /* 0xC */
    short rr_mode; /* 0xE */
    short sr_dir;  /* 0x10 */
} ADSR;

void _SsUtResolveADSR(u_short adsr1, u_short adsr2, ADSR *adsr);   /* _SsUtResolveADSR */
void _SsUtBuildADSR(ADSR *adsr, u_short *adsr1, u_short *adsr2); /* _SsUtBuildADSR */
short SsUtGetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatr); /* SsUtGetVagAtr */
short SsUtSetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatr); /* SsUtSetVagAtr */

/* voice manager current-note state, _svm_cur (0x800BC940) */
typedef struct {
    char unk0;          /* 0x00 tone count of the current program */
    char vab_id;        /* 0x01 */
    char unk2;          /* 0x02 note */
    char fine;          /* 0x03 */
    char vol;           /* 0x04 */
    char pan;           /* 0x05 */
    char pad6[1];
    char prog;          /* 0x07 */
    char pad8[0xA - 0x8];
    char mvol;          /* 0x0A */
    char mpan;          /* 0x0B */
    u_char tone;        /* 0x0C */
    char vag_vol;       /* 0x0D */
    char vag_pan;       /* 0x0E */
    char prior;         /* 0x0F */
    u_char unk10;       /* 0x10 center */
    u_char unk11;       /* 0x11 shift */
    char mode;          /* 0x12 */
    char pad13[1];
    short seq_sep_no;   /* 0x14 */
    short vag;          /* 0x16 */
    short voice;        /* 0x18 */
} SVM_CUR;
extern SVM_CUR _svm_cur; /* _svm_cur */

/* voice manager per-voice state, _svm_voice (0x800BC110, 0x38 bytes each) */
typedef struct {
    short unk0;         /* 0x00 */
    short unk2;         /* 0x02 */
    short unk4;         /* 0x04 */
    short unk6;         /* 0x06 */
    short vol;          /* 0x08 */
    u_char pan;         /* 0x0A */
    char padB[1];
    short channel;      /* 0x0C */
    short note;         /* 0x0E */
    short seq_sep_no;   /* 0x10 */
    short prog;         /* 0x12 */
    short pg;           /* 0x14 index into _svm_pg */
    short tone;         /* 0x16 */
    short vab_id;       /* 0x18 */
    short prior;        /* 0x1A */
    char pad1C[1];
    char unk1D;         /* 0x1D */
    short unk1E;        /* 0x1E */
    short unk20;        /* 0x20 */
    short unk22;        /* 0x22 */
    short unk24;        /* 0x24 */
    short unk26;        /* 0x26 */
    short unk28;        /* 0x28 */
    short unk2A;        /* 0x2A */
    short unk2C;        /* 0x2C */
    short unk2E;        /* 0x2E */
    short unk30;        /* 0x30 */
    short unk32;        /* 0x32 */
    short unk34;        /* 0x34 */
    short unk36;        /* 0x36 */

} SVM_VOICE;
extern SVM_VOICE _svm_voice[]; /* _svm_voice */

extern VagAtr *_svm_tn; /* _svm_tn */

/* SPU memory allocation list (SpuInitMalloc / SpuMalloc / SpuFree) */
typedef struct {
    u_long addr;
    u_long size;
} SPU_MALLOC;
extern long _spu_AllocBlockNum;        /* _spu_AllocBlockNum */
extern long _spu_AllocLastNum;        /* _spu_AllocLastNum */
extern SPU_MALLOC *_spu_memList; /* _spu_memList */
extern long _spu_mem_mode_plus;        /* _spu_mem_mode_plus */

/* SPU hardware registers (0x1F801C00), reached through _spu_RXX */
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

extern volatile SPU_RXX *_spu_RXX; /* _spu_RXX */

/* libsnd sequence state, _ss_score[sep][seq] (0xB0 bytes) */
typedef struct {
    u_char *read_pos;    /* 0x00 */
    u_char *loop_pos;    /* 0x04 */
    u_char *unk08;       /* 0x08 */
    u_char *unk0C;       /* 0x0C */
    long unk10;          /* 0x10 */
    u_char unk14;        /* 0x14 */
    u_char unk15;        /* 0x15 */
    u_char unk16;        /* 0x16 */
    u_char channel;      /* 0x17 */
    u_char unk18;        /* 0x18 */
    u_char unk19;        /* 0x19 */
    u_char unk1A;        /* 0x1A */
    u_char unk1B;        /* 0x1B */
    u_char unk1C;        /* 0x1C */
    u_char unk1D;        /* 0x1D */
    u_char unk1E;        /* 0x1E */
    u_char unk1F;        /* 0x1F */
    char unk20;          /* 0x20 loop count */
    char unk21;          /* 0x21 loops played */
    char unk22;          /* 0x22 next sep */
    char unk23;          /* 0x23 next seq */
    u_char unk24;        /* 0x24 */
    u_char unk25;        /* 0x25 */
    char vab_id;         /* 0x26 */
    u_char panpot[16];   /* 0x27 */
    u_char programs[16]; /* 0x37 */
    char pad47[0x48 - 0x47];
    short unk48;         /* 0x48 */
    short unk4A;         /* 0x4A */
    short unk4C;         /* 0x4C */
    short unk4E;         /* 0x4E */
    short unk50;         /* 0x50 resolution */
    short unk52;         /* 0x52 */
    short unk54;         /* 0x54 */
    short unk56;         /* 0x56 */
    short voll;          /* 0x58 */
    short volr;          /* 0x5A */
    short unk5C;         /* 0x5C */
    short unk5E;         /* 0x5E */
    u_short vol[16];     /* 0x60 */
    short channel_mute;  /* 0x80 */
    char pad82[0x84 - 0x82];
    long unk84;          /* 0x84 */
    long unk88;          /* 0x88 total delta time */
    long unk8C;          /* 0x8C */
    long delta_value;    /* 0x90 */
    long unk94;          /* 0x94 */
    long flags;          /* 0x98 */
    long unk9C;          /* 0x9C */
    long unkA0;          /* 0xA0 */
    long unkA4;          /* 0xA4 */
    long unkA8;          /* 0xA8 */
    long unkAC;          /* 0xAC */
} SEQ_STRUCT;

extern SEQ_STRUCT *_ss_score[]; /* _ss_score */

long _SsReadDeltaValue(short sep_no, short seq_no); /* _SsGetSeqData */

#endif
