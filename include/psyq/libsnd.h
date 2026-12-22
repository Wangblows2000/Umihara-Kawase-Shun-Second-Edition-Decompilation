#ifndef PSYQ_LIBSND_H
#define PSYQ_LIBSND_H

/* libsnd: sequences (SEQ, SEP) and instrument banks (VAB). */

#include "psyq/types.h"

/* ---- VAB: header, programs, tones, waveforms (VAG) ---- */

/* VAB header, 0x20 bytes */
typedef struct {
    u_long form;       /* 0x00 "VABp" */
    long ver;          /* 0x04 version: from 5 on 128 programs, else 64 */
    long id;           /* 0x08 */
    u_long fsize;      /* 0x0C size of the file */
    u_short reserved0; /* 0x10 */
    u_short ps;        /* 0x12 number of programs */
    u_short ts;        /* 0x14 number of tones */
    u_short vs;        /* 0x16 number of waveforms */
    u_char mvol;       /* 0x18 volume */
    u_char pan;        /* 0x19 */
    u_char attr1;      /* 0x1A */
    u_char attr2;      /* 0x1B */
    u_long reserved1;  /* 0x1C */
} VabHdr;

/* program, 0x10 bytes. SsVabOpenHead... writes to the reserved words of the
   loaded file: number of used programs before this one, and in entry n the
   SPU addresses >> 3 of the waveforms 2n + 1 and 2n + 2 (two u_short). */
typedef struct {
    u_char tones;     /* 0x00 number of tones, 0 = not used */
    u_char mvol;      /* 0x01 volume */
    u_char prior;     /* 0x02 */
    u_char mode;      /* 0x03 */
    u_char mpan;      /* 0x04 */
    u_char reserved0; /* 0x05 */
    short attr;       /* 0x06 */
    u_long reserved1; /* 0x08 */
    u_long reserved2; /* 0x0C */
} ProgAtr;

/* tone, 0x20 bytes; 16 for each used program */
typedef struct VagAtr {
    u_char prior;      /* 0x00 priority of the voice */
    u_char mode;       /* 0x01 4 = reverb */
    u_char vol;        /* 0x02 */
    u_char pan;        /* 0x03 */
    u_char center;     /* 0x04 note of the waveform at 44.1 kHz ... */
    u_char shift;      /* 0x05 ... and its fine tuning */
    u_char min;        /* 0x06 lowest note */
    u_char max;        /* 0x07 highest note */
    u_char vibW;       /* 0x08 vibrato */
    u_char vibT;       /* 0x09 */
    u_char porW;       /* 0x0A portamento */
    u_char porT;       /* 0x0B */
    u_char pbmin;      /* 0x0C pitch bend range */
    u_char pbmax;      /* 0x0D */
    u_char reserved1;  /* 0x0E */
    u_char reserved2;  /* 0x0F */
    u_short adsr1;     /* 0x10 envelope, SPU format */
    u_short adsr2;     /* 0x12 */
    short prog;        /* 0x14 */
    short vag;         /* 0x16 waveform, counted from 1; 0xFF: noise */
    short reserved[4]; /* 0x18 */
} VagAtr;

/* ---- Constants ---- */

/* SsSetTickMode: calls of the sequencer per second. From 6 on the value is
   the rate itself. SS_NOTICK is a flag: the program calls SsSeqCalledTbyT. */
#define SS_TICK60 1
#define SS_TICK240 2
#define SS_TICK120 3
#define SS_TICK50 4
#define SS_TICKVSYNC 5
#define SS_NOTICK 0x1000

/* SsSetSerialAttr, SsSetSerialVol */
#define SS_SERIAL_A 0 /* CD */
#define SS_SERIAL_B 1 /* external input */
#define SS_MIX 0
#define SS_REV 1
#define SS_SOFF 0
#define SS_SON 1

/* SsSeqPlay, SsSepPlay */
#define SSPLAY_PAUSE 0
#define SSPLAY_PLAY 1
#define SSPLAY_INFINITY 0 /* l_count: repeat without end */

/* SsVabTransCompleted */
#define SS_IMEDIATE 0 /* only ask (the SDK spells it so) */
#define SS_WAIT_COMPLETED 1

/* size of the table for SsSetTableSize: bytes per sequence */
#define SS_SEQ_TABSIZ 0xB0

/* SsUtSetReverbType; negative: also clear the work area */
#define SS_REV_TYPE_OFF 0
#define SS_REV_TYPE_ROOM 1
#define SS_REV_TYPE_STUDIO_A 2
#define SS_REV_TYPE_STUDIO_B 3
#define SS_REV_TYPE_STUDIO_C 4
#define SS_REV_TYPE_HALL 5
#define SS_REV_TYPE_SPACE 6
#define SS_REV_TYPE_ECHO 7
#define SS_REV_TYPE_DELAY 8
#define SS_REV_TYPE_PIPE 9

/* ---- Functions ---- */

/* system */
void SsInit(void);
void SsSetTableSize(char *table, short s_max, short t_max);
void SsSetTickMode(long tick_mode);
void SsStart(void);
void SsStart2(void);
void SsSeqCalledTbyT(void);
char SsSetReservedVoice(char voices);
void SsSetMVol(short voll, short volr);
void SsSetRVol(short voll, short volr);
void SsSetSerialAttr(char s_num, char attr, char mode);
void SsSetSerialVol(char s_num, short voll, short volr);

/* sequences; volumes and fades 0..127 */
short SsSeqOpen(u_long *addr, short vab_id);
void SsSeqPlay(short seq_no, char play_mode, short l_count);
void SsSeqStop(short seq_no);
void SsSeqClose(short seq_no);
void SsSeqSetVol(short seq_no, short voll, short volr);
void SsSeqSetCrescendo(short seq_no, short vol, long v_time);
void SsSeqGetVol(short sep_no, short seq_no, short *voll, short *volr);
void SsSepPlay(short sep_no, short seq_no, char play_mode, short l_count);
void SsSepStop(short sep_no, short seq_no);
void SsSepClose(short sep_no);
void SsSepSetVol(short sep_no, short seq_no, short voll, short volr);
void SsSepSetCrescendo(short sep_no, short seq_no, short vol, long v_time);

/* VAB; vabid -1: any free number, sb: address in the sound memory */
short SsVabOpenHeadSticky(u_char *addr, short vabid, long sb);
short SsVabFakeHead(u_char *addr, short vabid, long sb);
short SsVabTransBodyPartly(u_char *addr, u_long bufsize, short vabid);
short SsVabTransCompleted(short immediateFlag);
void SsVabClose(short vab_id);

/* tables of an open VAB */
short SsUtGetProgAtr(short vab_id, short prog, ProgAtr *atr);
short SsUtGetVagAtr(short vab_id, short prog, short tone, VagAtr *vagatr);
short SsUtSetVagAtr(short vab_id, short prog, short tone, VagAtr *vagatr);

/* SPU pitch (0x1000 = 44.1 kHz) of a note; center, shift: as in VagAtr */
u_short SsPitchFromNote(short note, short fine, u_char center, u_char shift);

/* reverb; depth, delay and feedback 0..127 */
void SsUtReverbOn(void);
void SsUtReverbOff(void);
short SsUtSetReverbType(short type);
short SsUtGetReverbType(void);
void SsUtSetReverbDepth(short ldepth, short rdepth);
void SsUtSetReverbDelay(short delay);
void SsUtSetReverbFeedback(short feedback);

#endif /* PSYQ_LIBSND_H */
