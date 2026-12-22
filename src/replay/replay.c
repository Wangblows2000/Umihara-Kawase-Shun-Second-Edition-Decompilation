#include "common.h"
#include "game/replay.h"
#include "game/stage.h"

short gReplayInfo;
short gReplayInfoLength;
short gReplayInfoResult;
short gReplayInfoBlocks;

extern ReplayHeader gReplayLoadBuffer[];

unsigned short *gReplayData;
unsigned short gReplayRepeatCount;
unsigned short gReplayFirst;
unsigned short gReplayPos;
short gReplayRecordIndex;
short gReplayState;

/* PsyQ movie sample DECENV (MDEC streaming decode environment) */

/* Inline copies of ReplayGetCount / ReplayRingAt (the originals are inlined
 * into earlier functions of this TU, so they must be visible before use). */
static inline short ReplayGetCountInline(void) {
    unsigned short i = gReplayFirst;
    int n = 0;

    for (;;) {
        if (gReplayRing[i] == 0xFFFF) {
            if (!(gReplayRing[i + 3] & 0x8000)) {
                n++;
            }
            return n;
        }
        i = gReplayRing[i];
        n++;
    }
}

static inline unsigned short *ReplayRingAtInline(short x) {
    int t;

    while ((unsigned short)x >= 0x1000) {
        t = x;
        if (t >= 0) {
            x = t - ((t >> 12) << 12);
        } else {
            x += 0x1000;
        }
    }
    return &gReplayRing[x];
}

void ReplayDropOldest(void) {
    if (*ReplayRingAtInline(gReplayFirst) != 0xFFFF) {
        gReplayFirst = *ReplayRingAtInline(gReplayFirst);
    }
}

void ReplayBegin(short id) {
    short d;

    if (id >= 0) {
        switch (id & 0xFF00) {
        case 0:
            gReplayData = (unsigned short *)kDemoReplays[id & 0xFF];
            gReplayPos = 2;
            gReplayRepeatCount = 0;
            break;
        case 0x2000:
            gReplayData = (unsigned short *)gReplayLoadBuffer;
            gReplayPos = 2;
            gReplayRepeatCount = 0;
            break;
        case 0x3000:
            gReplayData = (unsigned short *)kLessonReplays[id & 0xFF];
            gReplayPos = 2;
            gReplayRepeatCount = 0;
            break;
        }
        return;
    }
    gReplayData = gReplayRing;
    if ((unsigned short)gReplayState & 0x8000) {
        gReplayRing[0] = 0xFFFF;
        gReplayRing[1] = 4;
        gReplayFirst = 0;
        gReplayRecordIndex = 0;
        gReplayPos = 0;
        gReplayState = 0;
        gReplayRing[2] = 0;
        gReplayRing[3] = 0x8000;
    }
    for (;;) {
        gReplayRecordIndex = ReplayAddRecord();
        d = gReplayRecordIndex - gReplayFirst;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        ReplayDropOldest();
    }
    gReplayState &= 0xBFFF;
    *ReplayRingAtInline(gReplayRecordIndex) = 0xFFFF;
    *ReplayRingAtInline(gReplayRecordIndex + 1) = 6;
    *ReplayRingAtInline(gReplayRecordIndex + 2) = gStageIndex;
    *ReplayRingAtInline(gReplayRecordIndex + 3) = gStageRunFlags & 1;
    gReplayRepeatCount = 0;
    gReplayPos = gReplayRecordIndex + 4;
    *ReplayRingAtInline(gReplayPos) = 0xFFFF;
    *ReplayRingAtInline(gReplayPos + 1) = 0xFFFF;
}

void ReplayAddSeparator(void) {
    short d;

    if ((unsigned short)gReplayState & 0x8000) {
        gReplayRing[0] = 0xFFFF;
        gReplayRing[1] = 4;
        gReplayFirst = 0;
        gReplayRecordIndex = 0;
        gReplayPos = 0;
        gReplayState = 0;
        gReplayRing[2] = 0;
        gReplayRing[3] = 0x8000;
    }
    for (;;) {
        gReplayRecordIndex = ReplayAddRecord();
        d = gReplayRecordIndex - gReplayFirst;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        ReplayDropOldest();
    }
    *ReplayRingAtInline(gReplayRecordIndex) = 0xFFFF;
    *ReplayRingAtInline(gReplayRecordIndex + 1) = 4;
    *ReplayRingAtInline(gReplayRecordIndex + 2) = 0;
    *ReplayRingAtInline(gReplayRecordIndex + 3) = 0x4000;
}

void ReplayEndRecording(unsigned short a) {
    short s;
    short d;
    short t;

    if ((unsigned short)gReplayState & 0x8000) {
        gReplayRing[0] = 0xFFFF;
        gReplayRing[1] = 4;
        gReplayRing[3] = 0x8000;
        gReplayFirst = 0;
        gReplayRecordIndex = 0;
        gReplayPos = 0;
        gReplayState = 0;
        gReplayRing[2] = 0;
        gReplayState = 0x4000;
        return;
    }
    if ((unsigned short)gReplayState & 0x4000) {
        return;
    }
    gReplayState |= 0x4000;
    *ReplayRingAtInline(gReplayRecordIndex + 3) = (*ReplayRingAtInline(gReplayRecordIndex + 3) & 0xFCFF) | ((a & 3) << 8);
    s = gReplayRecordIndex;
    t = s + *ReplayRingAtInline(s + 1);
    if ((unsigned short)t < 0x1000) {
        s = t;
    } else {
        s = t - 0x1000;
    }
    for (;;) {
        d = s - gReplayFirst;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        ReplayDropOldest();
    }
}

void ReplayRecordPad(unsigned short v) {
    short d;

    if ((unsigned short)gReplayState & 0xC000) {
        return;
    }
    if (*ReplayRingAtInline(gReplayPos) == v) {
        ReplayRingAtInline(gReplayPos + 1); /* result unused in the original */
        (*ReplayRingAtInline(gReplayPos + 1))++;
        return;
    }
    if (*ReplayRingAtInline(gReplayPos) != 0xFFFF) {
        d = gReplayPos;
        gReplayPos = d + 2;
        if (gReplayPos >= 0x1000) {
            gReplayPos = 0;
        }
        if (gReplayPos == gReplayFirst) {
            ReplayDropOldest();
            if (gReplayPos == gReplayFirst) {
                *ReplayRingAtInline(gReplayRecordIndex + 1) = 4;
                *ReplayRingAtInline(gReplayRecordIndex + 3) = 0x8000;
                gReplayState |= 0x8000;
                return;
            }
        }
    }
    *ReplayRingAtInline(gReplayPos) = v;
    *ReplayRingAtInline(gReplayPos + 1) = 0;
    d = gReplayPos - gReplayRecordIndex;
    if (d < 0) {
        d += 0x1000;
    }
    *ReplayRingAtInline(gReplayRecordIndex + 1) = d + 2;
}

short ReplayGetIndex(short idx) {
    short n = ReplayGetCountInline();
    unsigned short i;
    short k;

    if (idx < n) {
        idx++;
        idx = n - idx;
    } else {
        idx = 0;
    }
    i = gReplayFirst;
    for (k = 0; k < idx; k++) {
        if (gReplayRing[i] == 0xFFFF) {
            return -1;
        }
        i = gReplayRing[i];
    }
    return i;
}

static inline short ReplayRingAddInline(short a, short b) {
    short r;

    if (b >= 0) {
        r = a + b;
        if (r >= 0x1000) {
            r -= 0x1000;
        }
    } else {
        r = a + b;
        if (r < 0) {
            r += 0x1000;
        }
    }
    return r;
}

short *ReplayGetInfo(short a) {
    short r = ReplayGetIndex(a);
    short t;
    unsigned short v;

    v = gReplayRing[ReplayRingAddInline(r, 3)];
    if (v & 0xC000) {
        gReplayInfo = -1;
        gReplayInfoBlocks = 0;
        gReplayInfoLength = 0;
        gReplayInfoResult = 0;
    } else {
        gReplayInfo = gReplayRing[ReplayRingAddInline(r, 2)];
        t = r;
        t++;
        if (t >= 0x1000) {
            t -= 0x1000;
        }
        gReplayInfoLength = gReplayRing[t];
        gReplayInfoResult = (v >> 8) & 3;
        gReplayInfoBlocks = (gReplayInfoLength + 0x2101) / 0x2000;
    }
    return &gReplayInfo;
}

void ReplayInit(void) {
    gReplayRing[0] = 0xFFFF;
    gReplayRing[1] = 4;
    gReplayFirst = 0;
    gReplayRecordIndex = 0;
    gReplayPos = 0;
    gReplayState = 0;
    gReplayRing[2] = 0;
    gReplayRing[3] = 0x8000;
}

unsigned short ReplayReadPad(void) {
    unsigned short idx = gReplayPos;

    if (idx >= 0x1000) {
        return 0xFFFF;
    }
    if (idx >= gReplayData[1]) {
        return 0xFFFF;
    }
    if (--gReplayRepeatCount == 0xFFFF) {
        gReplayPos = idx + 2;
        if (gReplayPos >= 0x1000) {
            return 0;
        }
        gReplayRepeatCount = gReplayData[gReplayPos + 1];
    }
    return gReplayData[gReplayPos];
}

short ReplayGetCount(void) {
    unsigned short i = gReplayFirst;
    int n = 0;

    for (;;) {
        if (gReplayRing[i] == 0xFFFF) {
            if (!(gReplayRing[i + 3] & 0x8000)) {
                n++;
            }
            return n;
        }
        i = gReplayRing[i];
        n++;
    }
}

unsigned short *ReplayRingAt(short x) {
    int t;

    while ((unsigned short)x >= 0x1000) {
        t = x;
        if (t >= 0) {
            x = t - ((t >> 12) << 12);
        } else {
            x += 0x1000;
        }
    }
    return &gReplayRing[x];
}

void ReplayClear(void) {
    gReplayRing[0] = 0xFFFF;
    gReplayRing[1] = 4;
    gReplayFirst = 0;
    gReplayRecordIndex = 0;
    gReplayPos = 0;
    gReplayState = 0;
    gReplayRing[2] = 0;
    gReplayRing[3] = 0x8000;
}

void ReplayLoadStage(int id) {
    switch (id & 0xFF00) {
    case 0:
        gStageIndex = kDemoReplays[id & 0xFF]->stage;
        gStageRunFlags = kDemoReplays[id & 0xFF]->flags & 0xF;
        break;
    case 0x2000:
        gStageIndex = gReplayLoadBuffer[0].stage;
        gStageRunFlags = gReplayLoadBuffer[0].flags & 0xF;
        break;
    case 0x3000:
        gStageIndex = kLessonReplays[id & 0xFF]->stage;
        gStageRunFlags = kLessonReplays[id & 0xFF]->flags & 0xF;
        break;
    }
}

short ReplayRingAdd(short a, short b) {
    short r;

    if (b >= 0) {
        r = a + b;
        if (r >= 0x1000) {
            r -= 0x1000;
        }
    } else {
        r = a + b;
        if (r < 0) {
            r += 0x1000;
        }
    }
    return r;
}

/* The pad word gPadRaw is read with an absolute lui/lw here although the
 * rest of this TU reaches it through $gp (the original assembler only saw
 * its definition later in the file). maspsx makes every access to a symbol
 * defined in the TU gp-relative, so name it as gMapAttrsAbove + 4 (same address,
 * not defined here) to keep the absolute form. */

