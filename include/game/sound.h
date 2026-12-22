/* Music (libsnd sequences), sound effects and XA tracks: src/audio/sound.c. */
#ifndef GAME_SOUND_H
#define GAME_SOUND_H

#include "psyq/types.h"

void SoundInit(void);
void SoundTick(void);

/* ---- Music ---- */

void MusicPlay(short song);
/* (short speed); no parameters here because callers pass int values: */
#ifdef DREAMCAST /* the SH-4 code needs the conversion in the caller */
void MusicFadeOut(short speed);
#else
void MusicFadeOut();
#endif
void MusicResetVolume(void);
void MusicSetPauseVolume(short isRunning); /* 0 = paused: quieter */

#define MUSIC_NONE (-1)
#define MUSIC_BUFFER_SIZE 0x8000

extern short gMusicIndex; /* song that plays, MUSIC_NONE */
extern short gMusicVabId;
extern short gMusicSeqId;
extern int *gMusicData;     /* loaded .VQ archive, 0 = none */
extern u_long *gMusicSeqData; /* sequence in it */
extern short gMusicBusy;    /* set while the song is closed: no sound effects */
extern short gMusicReverbDelay; /* frames until the reverb is switched on */
extern char gMusicBuffer[]; /* [MUSIC_BUFFER_SIZE] .VQ archive */
extern char gSeqAttrTable[]; /* work area of SsSetTableSize for one sequence */

extern char *kMusicVabNames[];    /* [4] \MUSIC\UMIS_01.VB ... */
extern char *kMusicSeqNames[];    /* [4] \MUSIC\UMIS_01.VQ ... */
extern short kMusicReverbTypes[]; /* [4] SS_REV_TYPE_* */
extern short kMusicReverbDepths[]; /* [4] */
extern short kMusicFadeTimes[3];  /* ticks: 360, 240, 120 */

/* ---- Sound effects ---- */

void SoundPlaySe(short id);
void SoundStopAllSe(void);

#define SE_CAST 0x04
#define SE_HOOK_WALL 0x05
#define SE_HOOK_OBJECT 0x06
#define SE_LINE_BREAK 0x07
#define SE_PLAYER_DEATH 0x08
#define SE_PLAYER_CRUSHED 0x0B
#define SE_STUN 0x0C      /* sounds until SE_STUN_STOP */
#define SE_STUN_STOP 0x0D /* only stops SE_STUN */
#define SE_DOOR_OPEN 0x0E
#define SE_DOOR_CLOSE 0x0F
#define SE_CATCH 0x10
#define SE_TIME_COUNTDOWN 0x11 /* each of the last 10 seconds */
#define SE_TIME_WARNING 0x12   /* 30 and 20 seconds left */
#define SE_EXTRA_LIFE 0x13
#define SE_CONFIRM 0x14
#define SE_CURSOR 0x15
#define SE_PAUSE 0x16
#define SE_SPLASH_SMALL 0x17 /* splashes: 0x16 + ObjectDef.splashKind (1-3) */
#define SE_SPLASH_MEDIUM 0x18
#define SE_SPLASH_LARGE 0x19
#define SE_SHOOT 0x1A        /* fish that spits */
#define SE_BUCKET_THROW 0x1B /* buckets, legged barrel */
#define SE_PUFF 0x1C         /* an object appears */
#define SE_EGG_SPIT 0x1D
#define SE_FROG_CROAK 0x1E
#define SE_TADPOLE_LAND 0x1F
#define SE_SQUID_SWIM 0x20
#define SE_PUFFER_LAUNCH 0x21
#define SE_PUFFER_BOUNCE 0x22

/* sound effect, 8 bytes. Instances: kSeTable[35] */
typedef struct {
    short sample;   /* 0x0 index of gSeSampleAddrs, 0 = no sound */
    short priority; /* 0x2 the higher one gets the voice */
    short note;     /* 0x4 SpuVoiceAttr.note */
    short volume;   /* 0x6 left and right */
} SeEntry;

#define SE_VOICE_COUNT 2
#define SE_FIRST_VOICE 22 /* SPU voice */

extern SeEntry kSeTable[];
extern u_long gSeSampleAddrs[]; /* [24] place of each sample in the SPU memory */
extern short gSeSampleCount;
extern int gSeSpuBase, gSeSpuSize; /* SPU memory of the samples */
extern short gSeVoiceIndex;    /* voice tried first, 0 or 1 */
extern short gSeVoiceIds[2];   /* last effect of each voice */
extern short gSeVoicePriorities[2];
extern int gSoundUnused;       /* only set to 0 */

/* ---- XA tracks from the CD ---- */

void XaPlayTrack(short track);
#define XA_NONE (-1) /* only stops */
#define XA_GAME_OVER 0
#define XA_RANKING 4 /* name entry of the ranking */
void XaUpdateLoop(void);
void XaStopLoopCheck(void);
void XaRestart(void);

extern int gXaStartPos, gXaEndPos; /* sectors of the track */
extern int gXaCurrentPos;    /* last known sector */
extern short gXaPollTimer;   /* frame counter of the position check, -1 = off */
extern char *kXaFileNames[]; /* [5] CM.XA (tracks 0-3), U3MUS.XA (track 4) */
extern u_char kXaChannels[][2]; /* [5] [0] = channel, [1] = 0, not used */
extern int kXaLengths[];     /* [5] in sectors */

#endif /* GAME_SOUND_H */
