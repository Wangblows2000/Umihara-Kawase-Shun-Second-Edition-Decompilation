#ifndef LIBSND_INT_H
#define LIBSND_INT_H

/* Private declarations of libsnd: sequences and voice manager */

#include "lib.h"
#include "psyq/libsnd.h"
#include "psyq/libspu.h"
#include "libspu/libspu_int.h"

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
    char tones;          /* 0x00 number of tones of the current program */
    char vab_id;         /* 0x01 */
    char note;           /* 0x02 current note */
    char fine;           /* 0x03 */
    char vol;            /* 0x04 */
    char pan;            /* 0x05 */
    char fake_prog;      /* 0x06 program number as given by the caller */
    char prog;           /* 0x07 index of the program among the used programs */
    char pad8[0xA - 0x8];
    char mvol;           /* 0x0A */
    char mpan;           /* 0x0B */
    u_char tone;         /* 0x0C */
    char vag_vol;        /* 0x0D */
    char vag_pan;        /* 0x0E */
    char prior;          /* 0x0F */
    u_char center;       /* 0x10 center note of the tone */
    u_char shift;        /* 0x11 fine tuning of the center note */
    char mode;           /* 0x12 */
    char pad13[1];
    short seq_sep_no;    /* 0x14 */
    short vag;           /* 0x16 */
    short voice;         /* 0x18 */
} SVM_CUR;
extern SVM_CUR _svm_cur;

/* voice manager: state of a voice, 0x38 bytes */
typedef struct {
    short vag;           /* 0x00 VAG number of the voice, 0xFF for noise, 0 when free */
    short age;           /* 0x02 ticks or allocations since the key on; the oldest voice is reused */
    short pitch;         /* 0x04 SPU pitch */
    short envx;          /* 0x06 envelope value read at the last flush */
    short vol;           /* 0x08 volume from velocity and channel */
    u_char pan;          /* 0x0A */
    char padB[1];
    short channel;       /* 0x0C */
    short note;          /* 0x0E note */
    short seq_sep_no;    /* 0x10 */
    short prog;          /* 0x12 index of the program among the used programs */
    short fake_prog;     /* 0x14 program number as given by the caller, index into _svm_pg */
    short tone;          /* 0x16 */
    short vab_id;        /* 0x18 */
    short prior;         /* 0x1A */
    char pad1C[1];
    char keystat;        /* 0x1D 0 free, 1 playing a tone, 2 playing noise */
    short auto_vol;      /* 0x1E the automatic volume function is called for this voice */
    short unk20;         /* 0x20 */
    short unk22;         /* 0x22 */
    short unk24;         /* 0x24 */
    short unk26;         /* 0x26 */
    short unk28;         /* 0x28 */
    short auto_pan;      /* 0x2A the automatic pan function is called for this voice */
    short unk2C;         /* 0x2C */
    short unk2E;         /* 0x2E */
    short unk30;         /* 0x30 */
    short unk32;         /* 0x32 */
    short unk34;         /* 0x34 */
    short note_vol;      /* 0x36 volume given to _SsVmKeyOn */
} SVM_VOICE;
extern SVM_VOICE _svm_voice[];

extern VagAtr *_svm_tn; /* tones of the open VAB, 16 for each used program */

/* ---- Sequences ---- */

/* state of a sequence, _ss_score[sep][seq], 0xB0 bytes */
typedef struct {
    u_char *read_pos;    /* 0x00 next byte to read */
    u_char *start_pos;   /* 0x04 start of the event data */
    u_char *loop_pos;    /* 0x08 position to go back to at the end of an NRPN loop */
    u_char *range_start; /* 0x0C first byte of a range playback */
    long range_end;      /* 0x10 end of a range playback */
    u_char play_mode;    /* 0x14 set by the play functions: 1 play now, 0 paused */
    u_char loop_active;  /* 0x15 1 inside an NRPN loop */
    u_char run_status;   /* 0x16 last status byte (MIDI running status) */
    u_char channel;      /* 0x17 MIDI channel of the current event */
    u_char rpn1;         /* 0x18 control change 100 */
    u_char rpn2;         /* 0x19 control change 101 */
    u_char nrpn1;        /* 0x1A control change 98: attribute number */
    u_char nrpn2;        /* 0x1B control change 99: tone number or NRPN_* */
    u_char loop_count_wait; /* 0x1C 1: the next data entry is a loop count */
    u_char loop_count;   /* 0x1D repeats left of the NRPN loop, 127 endless */
    u_char rpn_cnt;      /* 0x1E number of RPN bytes received */
    u_char nrpn_cnt;     /* 0x1F number of NRPN bytes received */
    char l_count;        /* 0x20 how often the sequence is played, 0 endless */
    char played;         /* 0x21 how often it was played */
    char next_sep;       /* 0x22 SEP to start afterwards, 0xFF none */
    char next_seq;       /* 0x23 sequence in next_sep */
    u_char rhythm_num;   /* 0x24 time signature, numerator */
    u_char rhythm_den;   /* 0x25 time signature, denominator */
    char vab_id;         /* 0x26 */
    u_char panpot[16];   /* 0x27 */
    u_char programs[16]; /* 0x37 */
    char pad47[0x48 - 0x47];
    short fade_vol;      /* 0x48 volume change of a fade */
    short fade_done;     /* 0x4A volume change applied so far */
    short unused4C;      /* 0x4C only cleared */
    short tempo_step;    /* 0x4E > 0: the tempo changes by 1 every n ticks, else by -n
                             at every tick; nothing sets it */
    short resolution;    /* 0x50 ticks of a quarter note */
    short tick_wait;     /* 0x52 calls until the next step for slow tempos, -1: a step
                             at every call */
    short tick_num;      /* 0x54 delta time played in one call, or calls for one step if
                             tick_wait is not -1 */
    short tick_num0;     /* 0x56 value of 0x54 for the first tempo */
    short voll;          /* 0x58 left volume */
    short volr;          /* 0x5A right volume */
    short cur_voll;      /* 0x5C copy of voll changed by a fade */
    short cur_volr;      /* 0x5E copy of volr changed by a fade */
    u_short vol[16];     /* 0x60 */
    short channel_mute;  /* 0x80 */
    char pad82[0x84 - 0x82];
    long delta0;         /* 0x84 first delta time, for the replay */
    long total_delta;    /* 0x88 sum of the delta times */
    long tempo0;         /* 0x8C first tempo */
    long delta_value;    /* 0x90 */
    long tempo;          /* 0x94 tempo in beats per minute */
    long flags;          /* 0x98 */
    long fade_time;      /* 0x9C length of a fade in ticks */
    long fade_tick;      /* 0xA0 ticks since the start of a fade */
    long unusedA4;       /* 0xA4 only cleared */
    long tempo_time;     /* 0xA8 ticks left of a tempo change */
    long tempo_goal;     /* 0xAC tempo at the end of a tempo change */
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

#define SND_SEQ_MAX 32 /* number of SEQs and SEPs that can be open */
extern SEQ_STRUCT *_ss_score[];

long _SsReadDeltaValue(short sep_no, short seq_no);

/* status bytes of MIDI events */
#define MIDI_NOTE_ON 0x90
#define MIDI_CONTROL 0xB0
#define MIDI_PROGRAM 0xC0
#define MIDI_PITCH_BEND 0xE0
#define MIDI_SYSTEM 0xF0
#define MIDI_META 0xFF
#define MIDI_META_END 0x2F /* type of the meta event at the end of a track */

/* SEQ_STRUCT.nrpn2, besides tone numbers */
#define NRPN_ALL_TONES 16 /* but _SsContDataEntry changes only tone 0 */
#define NRPN_LOOP_START 20
#define NRPN_LOOP_END 30
#define NRPN_MARK 40

/* number of a sequence for the voice manager: sep_no | seq_no << 8 */
#define SVM_SEQ_SE 0x21 /* note without a sequence */

#define VAG_NOISE 0xFF  /* VagAtr.vag, SVM_CUR.vag, SVM_VOICE.vag: noise */
#define VAG_MODE_REVERB 4 /* VagAtr.mode, SVM_CUR.mode; 0: normal */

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

/* called at a mark (NRPN_MARK) */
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
void _SsNoteOn(short sep_no, short seq_no, u_char note, u_char vel);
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

#define SVM_VAB_MAX 16 /* number of VABs that can be open */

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
   in SPU_VOICE_REG */
extern u_short _svm_sreg_buf[];
extern u_char _svm_sreg_dirty[]; /* SVM_DIRTY_*: what has changed */
#define SVM_DIRTY_VOLL 0x1
#define SVM_DIRTY_VOLR 0x2
#define SVM_DIRTY_PITCH 0x4
#define SVM_DIRTY_ADDR 0x8
#define SVM_DIRTY_ADSR1 0x10
#define SVM_DIRTY_ADSR2 0x20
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

#endif /* LIBSND_INT_H */
