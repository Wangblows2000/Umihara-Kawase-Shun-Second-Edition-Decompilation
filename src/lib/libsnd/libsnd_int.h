#ifndef LIBSND_INT_H
#define LIBSND_INT_H

/* Private declarations of libsnd: sequences and voice manager. The libspu
   sources include it too. Where a comment starts with a name and a colon, that
   is the name the field should get when the sources are converted. */

#include "lib.h"
#include "libspu/libspu_int.h"

/* The sources have their own copies of some types of psyq/libspu.h and
   psyq/libsnd.h, so these headers are not included here. A converted source
   includes them before this header, which then leaves out its copies. */
#ifndef PSYQ_LIBSPU_H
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
#endif /* PSYQ_LIBSPU_H */

#ifndef PSYQ_LIBSND_H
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

short SsUtGetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatr);
short SsUtSetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatr);
#endif /* PSYQ_LIBSND_H */

/* ---- Voice manager ---- */

/* ADSR values of a tone (adsr1, adsr2) unpacked, 0x12 bytes */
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

void _SsUtResolveADSR(u_short adsr1, u_short adsr2, ADSR *adsr);
void _SsUtBuildADSR(ADSR *adsr, u_short *adsr1, u_short *adsr2);

/* voice manager: the note being started, 0x1A bytes */
typedef struct {
    char unk0;           /* 0x00 tones: number of tones of the current program */
    char vab_id;         /* 0x01 */
    char unk2;           /* 0x02 note: current note */
    char fine;           /* 0x03 */
    char vol;            /* 0x04 */
    char pan;            /* 0x05 */
    char pad6[1];        /* 0x06 fake_prog: program number as given by the caller */
    char prog;           /* 0x07 index of the program among the used programs */
    char pad8[0xA - 0x8];
    char mvol;           /* 0x0A */
    char mpan;           /* 0x0B */
    u_char tone;         /* 0x0C */
    char vag_vol;        /* 0x0D */
    char vag_pan;        /* 0x0E */
    char prior;          /* 0x0F */
    u_char unk10;        /* 0x10 center: center note of the tone */
    u_char unk11;        /* 0x11 shift: fine tuning of the center note */
    char mode;           /* 0x12 */
    char pad13[1];
    short seq_sep_no;    /* 0x14 */
    short vag;           /* 0x16 */
    short voice;         /* 0x18 */
} SVM_CUR;
extern SVM_CUR _svm_cur;

/* voice manager: state of a voice, 0x38 bytes */
typedef struct {
    short unk0;          /* 0x00 vag: VAG number of the voice, 0xFF for noise, 0 when free */
    short unk2;          /* 0x02 age: ticks or allocations since the key on; the oldest voice is reused */
    short unk4;          /* 0x04 pitch: SPU pitch */
    short unk6;          /* 0x06 envx: envelope value read at the last flush */
    short vol;           /* 0x08 volume from velocity and channel */
    u_char pan;          /* 0x0A */
    char padB[1];
    short channel;       /* 0x0C */
    short note;          /* 0x0E note */
    short seq_sep_no;    /* 0x10 */
    short prog;          /* 0x12 index of the program among the used programs */
    short pg;            /* 0x14 fake_prog: program number as given by the caller, index into _svm_pg */
    short tone;          /* 0x16 */
    short vab_id;        /* 0x18 */
    short prior;         /* 0x1A */
    char pad1C[1];
    char unk1D;          /* 0x1D keystat: 0 free, 1 playing a tone, 2 playing noise */
    short unk1E;         /* 0x1E auto_vol: the automatic volume function is called for this voice */
    short unk20;         /* 0x20 */
    short unk22;         /* 0x22 */
    short unk24;         /* 0x24 */
    short unk26;         /* 0x26 */
    short unk28;         /* 0x28 */
    short unk2A;         /* 0x2A auto_pan: the automatic pan function is called for this voice */
    short unk2C;         /* 0x2C */
    short unk2E;         /* 0x2E */
    short unk30;         /* 0x30 */
    short unk32;         /* 0x32 */
    short unk34;         /* 0x34 */
    short unk36;         /* 0x36 note_vol: volume given to _SsVmKeyOn */
} SVM_VOICE;
extern SVM_VOICE _svm_voice[];

extern VagAtr *_svm_tn; /* tones of the open VAB, 16 for each used program */

/* ---- Sequences ---- */

/* state of a sequence, _ss_score[sep][seq], 0xB0 bytes */
typedef struct {
    u_char *read_pos;    /* 0x00 next byte to read */
    u_char *loop_pos;    /* 0x04 start_pos: start of the event data */
    u_char *unk08;       /* 0x08 loop_pos: position to go back to at the end of an NRPN loop */
    u_char *unk0C;       /* 0x0C range_start: first byte of a range playback */
    long unk10;          /* 0x10 range_end: end of a range playback */
    u_char unk14;        /* 0x14 play_mode: set by the play functions: 1 play now, 0 paused */
    u_char unk15;        /* 0x15 loop_active: 1 inside an NRPN loop */
    u_char unk16;        /* 0x16 run_status: last status byte (MIDI running status) */
    u_char channel;      /* 0x17 MIDI channel of the current event */
    u_char unk18;        /* 0x18 rpn1: control change 100 */
    u_char unk19;        /* 0x19 rpn2: control change 101 */
    u_char unk1A;        /* 0x1A nrpn1: control change 98: attribute number */
    u_char unk1B;        /* 0x1B nrpn2: control change 99: tone number (16: all), 20 loop start, 30
                             loop end, 40 mark */
    u_char unk1C;        /* 0x1C loop_count_wait: 1: the next data entry is a loop count */
    u_char unk1D;        /* 0x1D loop_count: repeats left of the NRPN loop, 127 endless */
    u_char unk1E;        /* 0x1E rpn_cnt: number of RPN bytes received */
    u_char unk1F;        /* 0x1F nrpn_cnt: number of NRPN bytes received */
    char unk20;          /* 0x20 l_count: how often the sequence is played, 0 endless */
    char unk21;          /* 0x21 played: how often it was played */
    char unk22;          /* 0x22 next_sep: SEP to start afterwards, 0xFF none */
    char unk23;          /* 0x23 next_seq: sequence in next_sep */
    u_char unk24;        /* 0x24 rhythm_num: time signature, numerator */
    u_char unk25;        /* 0x25 rhythm_den: time signature, denominator */
    char vab_id;         /* 0x26 */
    u_char panpot[16];   /* 0x27 */
    u_char programs[16]; /* 0x37 */
    char pad47[0x48 - 0x47];
    short unk48;         /* 0x48 fade_vol: volume change of a fade */
    short unk4A;         /* 0x4A fade_done: volume change applied so far */
    short unk4C;         /* 0x4C unused4C: only cleared */
    short unk4E;         /* 0x4E tempo_step: > 0: the tempo changes by 1 every n ticks, else by -n
                             at every tick; nothing sets it */
    short unk50;         /* 0x50 resolution: ticks of a quarter note */
    short unk52;         /* 0x52 tick_wait: calls until the next step for slow tempos, -1: a step
                             at every call */
    short unk54;         /* 0x54 tick_num: delta time played in one call, or calls for one step if
                             tick_wait is not -1 */
    short unk56;         /* 0x56 tick_num0: value of 0x54 for the first tempo */
    short voll;          /* 0x58 left volume */
    short volr;          /* 0x5A right volume */
    short unk5C;         /* 0x5C cur_voll: copy of voll changed by a fade */
    short unk5E;         /* 0x5E cur_volr: copy of volr changed by a fade */
    u_short vol[16];     /* 0x60 */
    short channel_mute;  /* 0x80 */
    char pad82[0x84 - 0x82];
    long unk84;          /* 0x84 delta0: first delta time, for the replay */
    long unk88;          /* 0x88 total_delta: sum of the delta times */
    long unk8C;          /* 0x8C tempo0: first tempo */
    long delta_value;    /* 0x90 */
    long unk94;          /* 0x94 tempo: tempo in beats per minute */
    long flags;          /* 0x98 */
    long unk9C;          /* 0x9C fade_time: length of a fade in ticks */
    long unkA0;          /* 0xA0 fade_tick: ticks since the start of a fade */
    long unkA4;          /* 0xA4 unusedA4: only cleared */
    long unkA8;          /* 0xA8 tempo_time: ticks left of a tempo change */
    long unkAC;          /* 0xAC tempo_goal: tempo at the end of a tempo change */
} SEQ_STRUCT;

/* SEQ_STRUCT.flags. Only PLAY, PAUSE, STOP, CRESCENDO and FINISHED are set in
   this program, the others are only tested or cleared. */
#define SEQ_PLAY 0x1          /* is played */
#define SEQ_PAUSE 0x2         /* _SsSndPause at the next tick */
#define SEQ_STOP 0x4          /* _SsSndStop at the next tick */
#define SEQ_REPLAY 0x8        /* _SsSndReplay at the next tick */
#define SEQ_CRESCENDO 0x10    /* volume fade is running */
#define SEQ_DECRESCENDO 0x20  /* the same */
#define SEQ_ACCELERANDO 0x40  /* tempo change is running */
#define SEQ_RITARDANDO 0x80   /* the same */
#define SEQ_UNK100 0x100      /* no new volume fade */
#define SEQ_FINISHED 0x200    /* the last repeat has ended */
#define SEQ_RANGE 0x400       /* play only range_start .. range_end */

extern SEQ_STRUCT *_ss_score[];

long _SsReadDeltaValue(short sep_no, short seq_no);

/* The rest is for converted sources, which include psyq/libspu.h and
   psyq/libsnd.h before this header. The others have their own copies, some
   with other types.

   Some definitions still have other parameters or results than their callers
   use. The prototypes here are those of the callers; the definitions compile
   to the same code with them and have to be changed: _SsSeqSetPlay,
   _SsVmVSetUp, _SsVmAlloc, _SsVmKeyOnNow, _SsVmKeyOffNow, _SsVmPitchBend,
   _SsVmSetSeqVol, note2pitch2, and (K&R style) _SsContExpression,
   _SsContDamper, _SsSetNrpnVabAttr12. */
#if defined(PSYQ_LIBSPU_H) && defined(PSYQ_LIBSND_H)

/* number of a sequence for the voice manager: sep_no | seq_no << 8 */
#define SVM_SEQ_SE 0x21 /* note without a sequence */

#define VAG_NOISE 0xFF  /* VagAtr.vag, SVM_CUR.vag, SVM_VOICE.unk0: noise */

/* ---- Sequencer ---- */

extern long _snd_openflag;   /* bit n: sequence n is open */
extern long _snd_ev_flag;    /* 1 while SsSeqCalledTbyT runs */
extern short _snd_seq_s_max; /* SsSetTableSize */
extern short _snd_seq_t_max;
extern long VBLANK_MINUS;    /* ticks per second */

/* the tick, 0x14 bytes */
typedef struct {
    long tick_mode;     /* 0x00 SsSetTickMode */
    long manual_tick;   /* 0x04 1: SS_NOTICK */
    void (*tick_cb)();  /* 0x08 function of the tick */
    void (*vsync_cb)(); /* 0x0C old handler of the vertical blank */
    char vsync_tick;    /* 0x10 1: called through VSyncCallback */
    char half_rate;     /* 0x11 1: tick at every second interrupt */
    char intr_no;       /* 0x12 interrupt: 0 vertical blank, 6 root counter 2, 127 none */
} SndSeqTickEnv;
extern SndSeqTickEnv _snd_seq_tick_env;

/* functions for the events of a sequence, 0x94 bytes */
typedef struct {
    void (*noteon)();        /* 0x00 */
    void (*programchange)(); /* 0x04 */
    void (*pitchbend)();     /* 0x08 */
    void (*metaevent)();     /* 0x0C */
    void (*control[13])();   /* 0x10 control changes */
    void (*ccentry[20])();   /* 0x44 _SsSetNrpnVabAttr0 .. 19 */
} SsFCALL;
extern SsFCALL _SsFCALL;

/* called at a mark (NRPN 40) */
typedef void (*SsMarkCallbackProc)(short sep_no, short seq_no, short data);
extern SsMarkCallbackProc _SsMarkCallback[][16];

short _SsInitSoundSeq(short seq_no, short vab_id, u_char *addr);
void _SsSeqSetPlay(short sep_no, short seq_no, char play_mode, short l_count);
void _SsSeqPlay(short sep_no, short seq_no); /* one tick */
void _SsSndSetVolData(short sep_no, short seq_no, long vol, long v_time); /* starts a volume fade */
void _SsSndPlay(short sep_no, short seq_no);
void _SsSndPause(short sep_no, short seq_no);
void _SsSndReplay(short sep_no, short seq_no);
void _SsSndStop(short sep_no, short seq_no);
void _SsSndTempo(short sep_no, short seq_no);
void _SsSndNextSep(short sep_no, short seq_no);

/* events */
void _SsNoteOn(short sep_no, short seq_no, u_char note, u_char vollr);
void _SsSetProgramChange(short sep_no, short seq_no, u_char prog);
void _SsSetPitchBend(short sep_no, short seq_no);
void _SsGetMetaEvent(short sep_no, short seq_no); /* tempo */
void _SsSetControlChange(short sep_no, short seq_no, u_char control);
void _SsContBankChange(short sep_no, short seq_no);
void _SsContDataEntry(short sep_no, short seq_no, u_char data);
void _SsContMainVol(short sep_no, short seq_no, char vol);
void _SsContPanpot(short sep_no, short seq_no, char pan);
void _SsContExpression(short sep_no, short seq_no, u_char data);
void _SsContDamper(short sep_no, short seq_no, u_char data);
void _SsContNrpn1(short sep_no, short seq_no, u_char data);
void _SsContNrpn2(short sep_no, short seq_no, u_char data);
void _SsContRpn1(short sep_no, short seq_no, u_char data);
void _SsContRpn2(short sep_no, short seq_no, u_char data);
void _SsContExternal(short sep_no, short seq_no, u_char depth); /* reverb depth */
void _SsContResetAll(short sep_no, short seq_no);

/* NRPN data entry: changes one value of a tone */
void _SsSetNrpnVabAttr0(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data);
void _SsSetNrpnVabAttr1(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data);
void _SsSetNrpnVabAttr2(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data);
void _SsSetNrpnVabAttr3(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data);
void _SsSetNrpnVabAttr4(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr5(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr6(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr7(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr8(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr9(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr10(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr11(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr12(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data);
void _SsSetNrpnVabAttr13(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data);
void _SsSetNrpnVabAttr14(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data);
void _SsSetNrpnVabAttr15(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr16(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr17(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr18(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);
void _SsSetNrpnVabAttr19(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data);

/* ---- Voice manager ---- */

/* ProgAtr as _SsVabOpenHeadWithMode fills it, 0x10 bytes; see ProgAtr */
typedef struct {
    u_char tones;        /* 0x0 */
    u_char pad1[7];
    long index;          /* 0x8 number of used programs before this one */
    u_short vag_addr[2]; /* 0xC SPU addresses, >> 3 */
} SVM_PROG;

/* tables of each VAB number */
extern u_char _svm_vab_used[];        /* 0 free, 2 header is open, 1 waveforms are loaded too */
extern VabHdr *_svm_vab_vh[];
extern ProgAtr *_svm_vab_pg[];
extern VagAtr *_svm_vab_tn[];
extern u_long _svm_vab_start[];       /* address of the waveforms in the sound memory */
extern u_long _svm_vab_total[];       /* and their size */
extern u_short _svm_vab_count;        /* number of open VABs */
extern u_long _svm_vab_not_send_size; /* rest for SsVabTransBodyPartly */
extern short kMaxPrograms;            /* programs in the VAB opened last: 64 or 128 */

/* tables of the VAB in use (_SsVmVSetUp), besides _svm_tn */
extern VabHdr *_svm_vh;
extern ProgAtr *_svm_pg;

extern char spuVmMaxVoice;      /* number of voices to use */
extern u_int _snd_vmask;        /* voices that must not be used */
extern short _svm_stereo_mono;  /* 1: mono */
extern short _svm_damper;       /* added to the release rate of new notes */
extern char _svm_auto_kof_mode; /* 0: _SsVmFlush frees voices that are silent for 15 ticks */
extern long _svm_envx_hist[];   /* voices with envelope 0, for the last 16 ticks */
extern SpuReverbAttr _svm_rattr;

/* registers of the voices, written by _SsVmFlush: 8 u_short for each voice as
   in SPU_VOICE_REG; dirty bits: 1, 2 volume, 4 pitch, 8 addr, 0x10 adsr */
extern u_short _svm_sreg_buf[];
extern u_char _svm_sreg_dirty[];
/* bits of the voices 0-15 and 16-23: key on, key off, reverb, noise */
extern u_short _svm_okon1, _svm_okon2;
extern u_short _svm_okof1, _svm_okof2;
extern u_short _svm_orev1, _svm_orev2;
extern u_short _svm_onos1, _svm_onos2;

void _SsVmInit(char voices);
void _SsVmFlush(void);
long _SsVmVSetUp(short vab_id, short prog); /* selects the VAB and program, 0 or -1 */
u_char _SsVmAlloc(long unused); /* free voice, or spuVmMaxVoice */
void _SsVmDoAllocate(void);
u_char _SsVmSelectToneAndVag(u_char *tones, u_char *vags);
long _SsVmKeyOn(short seq_sep_no, short vab_id, short prog, u_short note, u_short vol, u_short pan);
long _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, u_short note);
void _SsVmKeyOnNow(u_char vag_count, u_short pitch);
void _SsVmKeyOffNow(long unused); /* for _svm_cur.voice */
void _SsVmSeqKeyOff(short seq_sep_no);
long _SsVmPitchBend(short seq_sep_no, short vab_id, short prog, u_short pitch);
long _SsVmSetVol(short seq_sep_no, short vab_id, short prog, u_short vol, u_short pan);
short _SsVmSetProgVol(short vab_id, short prog, u_char mvol);
short _SsVmSetSeqVol(short seq_sep_no, u_short voll, u_short volr, short unused);
short _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr);
void _SsVmDamperOn(void);
void _SsVmDamperOff(void);
void vmNoiseOn(u_char voice);
void vmNoiseOff(u_char voice);
u_short note2pitch(void); /* pitch of _svm_cur */
u_short note2pitch2(u_short note, u_short fine);

#endif /* PSYQ_LIBSPU_H && PSYQ_LIBSND_H */

#endif /* LIBSND_INT_H */
