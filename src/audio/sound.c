/* Sound: starts the sound libraries, plays the songs (libsnd sequences), the
   sound effects on two reserved SPU voices, and XA tracks from the CD. */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libsnd.h"
#include "psyq/libspu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/sound.h"
#ifdef DREAMCAST
#include "sound_dc.h"
#endif

#define VOLUME_MAX 0x7F
#define MUSIC_VOLUME 0x61
#define MUSIC_PAUSE_VOLUME 0x48
#define MUSIC_REVERB_DELAY 90 /* ticks until the reverb of a new song is switched on */
#define MUSIC_FADE_VOLUME 0x78

#define SE_SAMPLE_MAX 24
#define SE_SAMPLE_HEADER_SIZE 0x40 /* in front of each sample in the file, not loaded into the SPU memory */
#define SE_PRIORITY_MAX 0xFF

#define XA_POLL_INTERVAL 32 /* frames between two checks of the position */
#define XA_FILE_NUMBER 1

/* Defined here: reached through $gp */
int gXaEndPos;
short gMusicReverbDelay;
short kMusicFadeTimes[3];
int *gMusicData;
short gMusicBusy;
short gMusicVabId;
short gMusicSeqId;
u_long *gMusicSeqData;
short gSeSampleCount;
short gSeVoiceIndex;
short gSeVoiceIds[2];
int gSeSpuBase;
int gSoundUnused;
int gSeSpuSize;
short gSeVoicePriorities[2];
int gXaCurrentPos;
short gXaPollTimer;
int gXaStartPos;
short gMusicIndex;

/* Starts libsnd, sets the CD volume and loads all samples of the sound effects
   into the SPU memory. The file starts with a table of offsets: one for each
   sample and the end of the last one. */
void SoundInit(void) {
    CdlATV mix;
    int *offsets;
    int base;
    short i;

    gMusicData = 0;
    gMusicReverbDelay = 0;
    gMusicIndex = 0;
    gMusicBusy = 0;
    gSoundUnused = 0;
    SsInit();
#ifdef DREAMCAST
    offsets = FileLoad("\\U3SE.BIN;1", 0);
    gSeSampleCount = offsets[0] / 4 - 1;
    if (gSeSampleCount >= SE_SAMPLE_MAX + 1) {
        FatalError();
    }
    for (i = 0; i < gSeSampleCount; i++) {
        SoundEffectLoad(i, (char *)offsets + offsets[i] + SE_SAMPLE_HEADER_SIZE,
                        offsets[i + 1] - offsets[i] - SE_SAMPLE_HEADER_SIZE);
    }
#else
    mix.val0 = mix.val2 = 0x80;
    mix.val1 = mix.val3 = 0;
    CdMix(&mix);
    SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
    SsSetSerialAttr(SS_SERIAL_A, SS_REV, SS_SOFF);
    SsSetSerialVol(SS_SERIAL_A, 100, 100);
    offsets = FileLoad("\\U3SE.BIN;1", 0);
    gSeSampleCount = offsets[0] / 4 - 1;
    if (gSeSampleCount >= SE_SAMPLE_MAX + 1) {
        FatalError();
    }
    base = offsets[0];
    gSeSpuSize = offsets[gSeSampleCount] - base - gSeSampleCount * SE_SAMPLE_HEADER_SIZE + 0x40;
    gSeSpuBase = SpuMalloc(gSeSpuSize);
    if (gSeSpuBase == -1) {
        FatalError();
    }
    for (i = 0; i <= gSeSampleCount; i++) {
        gSeSampleAddrs[i] = gSeSpuBase + offsets[i] - base - i * SE_SAMPLE_HEADER_SIZE + 0x40;
    }
    for (i = 0; i < gSeSampleCount; i++) {
        if ((int)(gSeSampleAddrs[i + 1] - gSeSampleAddrs[i]) > 0) {
            SpuSetTransferStartAddr(gSeSampleAddrs[i]);
            SpuWrite((u_char *)offsets + offsets[i] + SE_SAMPLE_HEADER_SIZE, gSeSampleAddrs[i + 1] - gSeSampleAddrs[i]);
            SpuIsTransferCompleted(SPU_TRANSFER_WAIT);
        }
    }
#endif
    FileRelease(offsets);
    for (i = 0; i < SE_VOICE_COUNT; i++) {
        gSeVoicePriorities[i] = gSeVoiceIds[i] = 0;
    }
    gSeVoiceIndex = 0;
    SsSetReservedVoice(SE_FIRST_VOICE); /* the voices behind them are for the sound effects */
    SsSetTableSize(gSeqAttrTable, 1, 1);
#ifndef DREAMCAST
    SsSetTickMode(SS_NOTICK);
    SsStart();
#endif
    SsUtSetReverbType(SS_REV_TYPE_OFF);
    SsUtSetReverbFeedback(0);
    SsUtSetReverbDelay(0);
    SsUtReverbOn();
    SsSetRVol(0, 0);
    SsUtSetReverbDepth(0, 0);
}

/* targets of the tables kMusicVabNames, kMusicSeqNames and kXaFileNames */
const char kMusicVabFiles[4][20] = {
    "\\MUSIC\\UMIS_04.VB;1", "\\MUSIC\\UMIS_03.VB;1", "\\MUSIC\\UMIS_02.VB;1", "\\MUSIC\\UMIS_01.VB;1",
};
const char kMusicSeqFiles[4][20] = {
    "\\MUSIC\\UMIS_04.VQ;1", "\\MUSIC\\UMIS_03.VQ;1", "\\MUSIC\\UMIS_02.VQ;1", "\\MUSIC\\UMIS_01.VQ;1",
};
const char kXaFiles[2][12] = {"\\U3MUS.XA;1", "\\CM.XA;1"};

/* Stops the song that plays, then loads and starts another one; song < 0
   (MUSIC_NONE) only stops. The .VQ archive has two offsets in front: the VAB
   header and the sequence. */
void MusicPlay(short song) {
    int *archive;
    char *vabHeader;

    if (gMusicData != 0) {
        gMusicBusy = 1;
        SsUtReverbOff();
        SsSetRVol(0, 0);
        SsSeqStop(gMusicSeqId);
        SsSeqClose(gMusicSeqId);
        SsVabClose(gMusicVabId);
        gMusicData = 0;
        gMusicReverbDelay = 0;
        gMusicBusy = 0;
    }
    if (song < 0) {
        gMusicIndex = MUSIC_NONE;
        return;
    }
    archive = FileLoad(kMusicSeqNames[song], gMusicBuffer);
    gMusicData = archive;
    vabHeader = (char *)archive + archive[0];
    gMusicSeqData = (u_long *)((char *)archive + archive[1]);
    gMusicVabId = SoundLoadVabBody(kMusicVabNames[song], vabHeader);
    gMusicSeqId = SsSeqOpen(gMusicSeqData, gMusicVabId);
    SsUtSetReverbType(kMusicReverbTypes[song]);
    SsUtSetReverbFeedback(0);
    SsUtSetReverbDelay(0);
    if (kMusicReverbTypes[song] != SS_REV_TYPE_OFF) {
        gMusicReverbDelay = MUSIC_REVERB_DELAY;
        SsUtReverbOn();
    } else {
        gMusicReverbDelay = 0;
        SsUtReverbOff();
    }
    SsSetRVol(0, 0);
    SsUtSetReverbDepth(0, 0);
#ifndef DREAMCAST /* always at the maximum there */
    SsSetMVol(VOLUME_MAX, VOLUME_MAX);
#endif
    SsSeqSetVol(0, MUSIC_VOLUME, MUSIC_VOLUME);
    SsSeqPlay(gMusicSeqId, SSPLAY_PLAY, SSPLAY_INFINITY);
    gMusicBusy = 0;
    gMusicIndex = song;
}

/* Plays a sound effect (SE_*). Voice: the one that has the same effect, else a
   free one, else the one with the lowest priority, if that is not above the
   priority of the new effect. SE_STUN_STOP only ends SE_STUN. */
void SoundPlaySe(short id) {
    SpuVoiceAttr attr;
    short i;
    short sample;
    short lowest;
    short lowestIndex;
    short voice;

    if (gMusicBusy != 0) {
        return;
    }
    if (id == SE_STUN_STOP) {
        for (i = 0; i < SE_VOICE_COUNT; i++) {
            voice = i + SE_FIRST_VOICE;
            if (gSeVoiceIds[i] == SE_STUN) {
                SpuSetKey(SPU_OFF, 1 << voice);
            }
        }
        return;
    }
    sample = kSeTable[id].sample;
    if (sample <= 0) {
        return;
    }
    if (sample >= gSeSampleCount) {
        return;
    }
    for (i = 0; i < SE_VOICE_COUNT; i++) {
        if (gSeVoiceIds[gSeVoiceIndex] == id) {
            break;
        }
        if (++gSeVoiceIndex >= SE_VOICE_COUNT) {
            gSeVoiceIndex = 0;
        }
    }
    if (i >= SE_VOICE_COUNT) {
        for (i = 0; i < SE_VOICE_COUNT; i++) {
            if (SpuGetKeyStatus(1 << (short)(gSeVoiceIndex + SE_FIRST_VOICE)) != SPU_ON) {
                break;
            }
            if (++gSeVoiceIndex >= SE_VOICE_COUNT) {
                gSeVoiceIndex = 0;
            }
        }
        if (i >= SE_VOICE_COUNT) {
            lowest = SE_PRIORITY_MAX;
            lowestIndex = 0;
            for (i = 0; i < SE_VOICE_COUNT; i++) {
                if (gSeVoicePriorities[gSeVoiceIndex] < lowest) {
                    lowest = gSeVoicePriorities[gSeVoiceIndex];
                    lowestIndex = gSeVoiceIndex;
                }
                if (++gSeVoiceIndex >= SE_VOICE_COUNT) {
                    gSeVoiceIndex = 0;
                }
            }
            if (lowest > kSeTable[id].priority) {
                return;
            }
            gSeVoiceIndex = lowestIndex;
        }
    }
    gSeVoiceIds[gSeVoiceIndex] = id;
    gSeVoicePriorities[gSeVoiceIndex] = kSeTable[id].priority;
#ifdef DREAMCAST
    SoundEffectPlay(gSeVoiceIndex + SE_FIRST_VOICE, sample, kSeTable[id].note, kSeTable[id].volume);
#else
    attr.voice = 1 << (short)(gSeVoiceIndex + SE_FIRST_VOICE);
    attr.mask = 0; /* all fields */
    attr.volume.left = attr.volume.right = kSeTable[id].volume;
    attr.volmode.left = attr.volmode.right = SPU_VOICE_DIRECT;
    attr.volumex.left = attr.volumex.right = 0;
    attr.pitch = 0x1000;
    attr.note = kSeTable[id].note;
    attr.sample_note = 0x4000;
    attr.addr = gSeSampleAddrs[sample];
    attr.loop_addr = gSeSampleAddrs[sample];
    attr.a_mode = SPU_VOICE_LINEARIncN;
    attr.s_mode = SPU_VOICE_LINEARIncN;
    attr.r_mode = SPU_VOICE_LINEARDecN;
    attr.ar = 0;
    attr.dr = 0;
    attr.sr = 0;
    attr.rr = 8;
    attr.sl = 0xF;
    attr.adsr1 = 0;
    attr.adsr2 = 0;
    SpuSetKeyOnWithAttr(&attr);
#endif
}

#ifndef DREAMCAST /* dreamcast/src/sound/xa_stream.c */
/* Stops the CD; track >= 0: finds the file of the XA track (index of
   kXaFileNames) and starts it. */
void XaPlayTrack(short track) {
    u_char file[0x28]; /* a CdlFILE; the original has more space here */
    CdlFILTER filter;
    int pos;

    CdControlB(CdlStop, 0, 0);
    if (track >= 0) {
        filter.file = XA_FILE_NUMBER;
        filter.chan = kXaChannels[track][0];
        while (!CdSearchFile((CdlFILE *)file, kXaFileNames[track])) {
        }
        pos = CdPosToInt((CdlLOC *)file);
        gXaStartPos = pos;
        gXaCurrentPos = pos;
        gXaPollTimer = 0;
        gXaEndPos = pos + kXaLengths[track];
        while (!CdControlB(CdlSetloc, file, 0)) {
        }
        while (!CdControlB(CdlSetfilter, (u_char *)&filter, 0)) {
        }
        while (!CdRead2(CdlModeRT | CdlModeSF)) {
        }
    }
}

/* XaRestart as an inline copy for XaUpdateLoop */
static inline void XaRestartInline(void) {
    CdlLOC pos;

    CdIntToPos(gXaStartPos, &pos);
    if (CdControl(CdlReadS, (u_char *)&pos, 0) == 1) {
        gXaCurrentPos = gXaStartPos;
    }
}

/* Called in each frame of the name entry while its track plays: restarts the track
   when it has ended or after an error of the drive. The answer to CdlGetlocP, which
   gives the position, is read at the next check. */
void XaUpdateLoop(void) {
    u_char result[8];
    int state;
    int pos;

    if (gXaPollTimer >= 0) {
        if (++gXaPollTimer >= XA_POLL_INTERVAL) {
            gXaPollTimer = 0;
            state = CdSync(1, result);
            if (state == CdlDiskError
                || (state == CdlComplete && (gXaCurrentPos > gXaEndPos || gXaCurrentPos < gXaStartPos))) {
                XaRestartInline();
            } else if (state == CdlComplete) {
                if (CdLastCom() == CdlGetlocP) {
                    pos = CdPosToInt((CdlLOC *)&result[5]);
                    if (pos > 0) {
                        gXaCurrentPos = pos;
                    }
                }
                CdControlF(CdlGetlocP, 0);
            }
        }
    }
}

#endif

/* Stops both voices of the sound effects and waits until they are silent. */
void SoundStopAllSe(void) {
    short i;
    int voiceBit;

    for (i = 0; i < SE_VOICE_COUNT; i++) {
        voiceBit = 1 << (short)(i + SE_FIRST_VOICE);
        do {
            SpuSetKey(SPU_OFF, voiceBit);
        } while (SpuGetKeyStatus(voiceBit));
    }
}

/* Never called. */
void MusicResetVolume(void) {
    SsSeqSetVol(0, MUSIC_VOLUME, MUSIC_VOLUME);
}

/* isRunning: 1 = normal volume, 0 = quieter, for the pause */
void MusicSetPauseVolume(short isRunning) {
    if (isRunning) {
        SsSeqSetVol(0, MUSIC_VOLUME, MUSIC_VOLUME);
    } else {
        SsSeqSetVol(0, MUSIC_PAUSE_VOLUME, MUSIC_PAUSE_VOLUME);
    }
}

/* Called in each VSync: runs the sequencer and switches the reverb of a new song on after a delay. */
void SoundTick(void) {
    SsSeqCalledTbyT();
    if (gMusicReverbDelay != 0) {
        if (--gMusicReverbDelay == 0) {
            SsSetRVol(VOLUME_MAX, VOLUME_MAX);
            SsUtSetReverbDepth(kMusicReverbDepths[gMusicIndex], kMusicReverbDepths[gMusicIndex]);
        }
    }
}

/* Fades the song out. speed: 0 = slow to 2 = fast, index of kMusicFadeTimes. */
void MusicFadeOut(speed)
    short speed;
{
    if (speed < 0) {
        speed = 0;
    }
    if (speed >= 3) {
        speed = 2;
    }
    if (gMusicIndex >= 0) {
        SsSeqSetCrescendo(gMusicSeqId, -MUSIC_FADE_VOLUME, kMusicFadeTimes[speed]);
    }
}

#ifndef DREAMCAST
/* Switches XaUpdateLoop off. Never called. */
void XaStopLoopCheck(void) {
    gXaPollTimer = -1;
}

/* Starts the track again. Never called, see XaRestartInline. */
void XaRestart(void) {
    CdlLOC pos;

    CdIntToPos(gXaStartPos, &pos);
    if (CdControl(CdlReadS, (u_char *)&pos, 0) == 1) {
        gXaCurrentPos = gXaStartPos;
    }
}
#endif
