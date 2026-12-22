#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libsnd.h"
#include "psyq/libspu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/sound.h"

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

INCLUDE_RODATA("asm/nonmatchings/audio/sound", kSeFileName);

void SoundInit(void)
{
    unsigned char mix[4];
    int *p;
    int base;
    short i;

    gMusicData = 0;
    gMusicReverbDelay = 0;
    gMusicIndex = 0;
    gMusicBusy = 0;
    gSoundUnused = 0;
    SsInit();
    mix[0] = mix[2] = 0x80;
    mix[1] = mix[3] = 0;
    CdMix(mix);
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialAttr(0, 1, 0);
    SsSetSerialVol(0, 0x64, 0x64);
    p = FileLoad(kSeFileName, 0);
    gSeSampleCount = p[0] / 4 - 1;
    if (gSeSampleCount >= 25) {
        FatalError();
    }
    base = p[0];
    gSeSpuSize = p[gSeSampleCount] - base - gSeSampleCount * 64 + 0x40;
    gSeSpuBase = SpuMalloc(gSeSpuSize);
    if (gSeSpuBase == -1) {
        FatalError();
    }
    for (i = 0; i <= gSeSampleCount; i++) {
        gSeSampleAddrs[i] = gSeSpuBase + p[i] - base - i * 64 + 0x40;
    }
    for (i = 0; i < gSeSampleCount; i++) {
        if ((int)(gSeSampleAddrs[i + 1] - gSeSampleAddrs[i]) > 0) {
            SpuSetTransferStartAddr(gSeSampleAddrs[i]);
            SpuWrite((char *)p + p[i] + 0x40, gSeSampleAddrs[i + 1] - gSeSampleAddrs[i]);
            SpuIsTransferCompleted(1);
        }
    }
    FileRelease(p);
    for (i = 0; i < 2; i++) {
        gSeVoicePriorities[i] = gSeVoiceIds[i] = 0;
    }
    gSeVoiceIndex = 0;
    SsSetReservedVoice(0x16);
    SsSetTableSize(gSeqAttrTable, 1, 1);
    SsSetTickMode(0x1000);
    SsStart();
    SsUtSetReverbType(0);
    SsUtSetReverbFeedback(0);
    SsUtSetReverbDelay(0);
    SsUtReverbOn();
    SsSetRVol(0, 0);
    SsUtSetReverbDepth(0, 0);
}

void MusicPlay(short n)
{
    int *p;
    char *q;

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
    if (n < 0) {
        gMusicIndex = -1;
        return;
    }
    p = FileLoad(((int)kMusicSeqNames[n]), gMusicBuffer);
    gMusicData = p;
    q = (char *)p + p[0];
    gMusicSeqData = (char *)p + p[1];
    gMusicVabId = SoundLoadVabBody(((int)kMusicVabNames[n]), q);
    gMusicSeqId = SsSeqOpen(gMusicSeqData, gMusicVabId);
    SsUtSetReverbType(kMusicReverbTypes[n]);
    SsUtSetReverbFeedback(0);
    SsUtSetReverbDelay(0);
    if (kMusicReverbTypes[n] != 0) {
        gMusicReverbDelay = 0x5A;
        SsUtReverbOn();
    } else {
        gMusicReverbDelay = 0;
        SsUtReverbOff();
    }
    SsSetRVol(0, 0);
    SsUtSetReverbDepth(0, 0);
    SsSetMVol(0x7F, 0x7F);
    SsSeqSetVol(0, 0x61, 0x61);
    SsSeqPlay(gMusicSeqId, 1, 0);
    gMusicBusy = 0;
    gMusicIndex = n;
}

void SoundPlaySe(short id)
{
    SpuVoiceAttr attr;
    short i;
    short bank;
    short best;
    short bi;
    short v;

    if (gMusicBusy != 0) {
        return;
    }
    if (id == 13) {
        for (i = 0; i < 2; i++) {
            v = i + 0x16;
            if (gSeVoiceIds[i] == 12) {
                SpuSetKey(0, 1 << v);
            }
        }
        return;
    }
    bank = kSeTable[id].sample;
    if (bank <= 0) {
        return;
    }
    if (bank >= gSeSampleCount) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (gSeVoiceIds[gSeVoiceIndex] == id) {
            break;
        }
        if (++gSeVoiceIndex >= 2) {
            gSeVoiceIndex = 0;
        }
    }
    if (i >= 2) {
        for (i = 0; i < 2; i++) {
            if (SpuGetKeyStatus(1 << (short)(gSeVoiceIndex + 0x16)) != 1) {
                break;
            }
            if (++gSeVoiceIndex >= 2) {
                gSeVoiceIndex = 0;
            }
        }
        if (i >= 2) {
            best = 0xFF;
            bi = 0;
            for (i = 0; i < 2; i++) {
                if (gSeVoicePriorities[gSeVoiceIndex] < best) {
                    best = gSeVoicePriorities[gSeVoiceIndex];
                    bi = gSeVoiceIndex;
                }
                if (++gSeVoiceIndex >= 2) {
                    gSeVoiceIndex = 0;
                }
            }
            if (best > kSeTable[id].priority) {
                return;
            }
            gSeVoiceIndex = bi;
        }
    }
    gSeVoiceIds[gSeVoiceIndex] = id;
    gSeVoicePriorities[gSeVoiceIndex] = kSeTable[id].priority;
    attr.voice = 1 << (short)(gSeVoiceIndex + 0x16);
    attr.mask = 0;
    attr.volume.left = attr.volume.right = kSeTable[id].volume;
    attr.volmode.left = attr.volmode.right = 0;
    attr.volumex.left = attr.volumex.right = 0;
    attr.pitch = 0x1000;
    attr.note = kSeTable[id].note;
    attr.sample_note = 0x4000;
    attr.addr = gSeSampleAddrs[bank];
    attr.loop_addr = gSeSampleAddrs[bank];
    attr.a_mode = 1;
    attr.s_mode = 1;
    attr.r_mode = 3;
    attr.ar = 0;
    attr.dr = 0;
    attr.sr = 0;
    attr.rr = 8;
    attr.sl = 0xF;
    attr.adsr1 = 0;
    attr.adsr2 = 0;
    SpuSetKeyOnWithAttr(&attr);
}

void XaPlayTrack(short n)
{
    unsigned char file[0x28];
    unsigned char param[8];
    int pos;

    CdControlB(8, 0, 0);
    if (n >= 0) {
        param[0] = 1;
        param[1] = kXaChannels[n][0];
        while (!CdSearchFile(file, kXaFileNames[n])) {
        }
        pos = CdPosToInt(file);
        gXaStartPos = pos;
        gXaCurrentPos = pos;
        gXaPollTimer = 0;
        gXaEndPos = pos + kXaLengths[n];
        while (!CdControlB(2, file, 0)) {
        }
        while (!CdControlB(0xD, param, 0)) {
        }
        while (!CdRead2(0x48)) {
        }
    }
}

/* inlined copy of XaRestart (separate scope keeps &buf from being CSEd) */
static inline void XaRestartInline(void)
{
    char buf[8];

    CdIntToPos(gXaStartPos, buf);
    if (CdControl(0x1B, buf, 0) == 1) {
        gXaCurrentPos = gXaStartPos;
    }
}

void XaUpdateLoop(void)
{
    unsigned char res[8];
    int v;
    int pos;

    if (gXaPollTimer >= 0) {
        if (++gXaPollTimer >= 0x20) {
            gXaPollTimer = 0;
            v = CdSync(1, res);
            if (v == 5 || (v == 2 && (gXaCurrentPos > gXaEndPos || gXaCurrentPos < gXaStartPos))) {
                XaRestartInline();
            } else if (v == 2) {
                if (CdLastCom() == 0x11) {
                    pos = CdPosToInt(&res[5]);
                    if (pos > 0) {
                        gXaCurrentPos = pos;
                    }
                }
                CdControlF(0x11, 0);
            }
        }
    }
}

void SoundStopAllSe(void)
{
    short i;
    int m;

    for (i = 0; i < 2; i++) {
        m = 1 << (short)(i + 0x16);
        do {
            SpuSetKey(0, m);
        } while (SpuGetKeyStatus(m));
    }
}

void MusicResetVolume(void)
{
    SsSeqSetVol(0, 0x61, 0x61);
}

void MusicSetPauseVolume(short a)
{
    if (a) {
        SsSeqSetVol(0, 0x61, 0x61);
    } else {
        SsSeqSetVol(0, 0x48, 0x48);
    }
}

void SoundTick(void)
{
    SsSeqCalledTbyT();
    if (gMusicReverbDelay != 0) {
        if (--gMusicReverbDelay == 0) {
            SsSetRVol(0x7F, 0x7F);
            SsUtSetReverbDepth(kMusicReverbDepths[gMusicIndex], kMusicReverbDepths[gMusicIndex]);
        }
    }
}

void MusicFadeOut(a)
    short a;
{
    if (a < 0) {
        a = 0;
    }
    if (a >= 3) {
        a = 2;
    }
    if (gMusicIndex >= 0) {
        SsSeqSetCrescendo(gMusicSeqId, -0x78, kMusicFadeTimes[a]);
    }
}

void XaStopLoopCheck(void)
{
    gXaPollTimer = -1;
}

void XaRestart(void)
{
    char buf[8];

    CdIntToPos(gXaStartPos, buf);
    if (CdControl(0x1B, buf, 0) == 1) {
        gXaCurrentPos = gXaStartPos;
    }
}
