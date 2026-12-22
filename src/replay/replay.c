/* Replays: recording of the pad input into the ring buffer gReplayRing, playback
   from the ring, the memory card or the data of the program, and access to the
   records. The format is described in replay.h. */
#include "common.h"
#include "game/main.h"
#include "game/replay.h"
#include "game/save.h"
#include "game/stage.h"

extern ReplayHeader gReplayLoadBuffer[]; /* not in replay.h: memcard.c needs another type */

/* Defined here: reached through $gp */
short gReplayInfo;
short gReplayInfoLength;
short gReplayInfoResult;
short gReplayInfoBlocks;
u_short *gReplayData;
u_short gReplayRepeatCount;
u_short gReplayFirst;
u_short gReplayPos;
short gReplayRecordIndex;
u_short gReplayState;

/* Inline copies of ReplayGetCount, ReplayClear and ReplayRingAdd for this file */
static inline short ReplayGetCountInline(void) {
    u_short i = gReplayFirst;
    int n = 0;

    for (;;) {
        if (gReplayRing[i] == REPLAY_LAST) {
            if (!(gReplayRing[i + REPLAY_FLAGS] & REPLAY_FLAG_UNUSED)) {
                n++;
            }
            return n;
        }
        i = gReplayRing[i];
        n++;
    }
}

static inline void ReplayClearInline(void) {
    gReplayRing[0] = REPLAY_LAST;
    gReplayRing[REPLAY_LENGTH] = REPLAY_HEADER_LENGTH;
    gReplayFirst = 0;
    gReplayRecordIndex = 0;
    gReplayPos = 0;
    gReplayState = 0;
    gReplayRing[REPLAY_STAGE] = 0;
    gReplayRing[REPLAY_FLAGS] = REPLAY_FLAG_UNUSED;
}

/* Drops the oldest record, unless it is the only one. */
void ReplayDropOldest(void) {
    if (*ReplayRingAtInline(gReplayFirst) != REPLAY_LAST) {
        gReplayFirst = *ReplayRingAtInline(gReplayFirst);
    }
}

/* Starts the record gReplayRecordIndex; old records are dropped until the
   ring has room for it. */
static inline void ReplayOpenRecord(void) {
    short used;

    for (;;) {
        gReplayRecordIndex = ReplayAddRecord();
        used = gReplayRecordIndex - gReplayFirst;
        if (used < 0) {
            used += REPLAY_RING_SIZE;
        }
        if (used < REPLAY_RING_SIZE - REPLAY_NEW_LENGTH) {
            break;
        }
        ReplayDropOldest();
    }
}

/* Starts the playback of a replay (id: STAGE_MODE_* | number) or, with a negative id,
   a new recording for the current stage. */
void ReplayBegin(short id) {
    if (id >= 0) {
        switch (id & 0xFF00) { /* STAGE_MODE_* */
        case STAGE_MODE_DEMO:
            gReplayData = (u_short *)kDemoReplays[id & STAGE_MODE_NUMBER_MASK];
            gReplayPos = REPLAY_HEADER_LENGTH - 2; /* before the first pair */
            gReplayRepeatCount = 0;
            break;
        case STAGE_MODE_REPLAY:
            gReplayData = (u_short *)gReplayLoadBuffer;
            gReplayPos = REPLAY_HEADER_LENGTH - 2; /* before the first pair */
            gReplayRepeatCount = 0;
            break;
        case STAGE_MODE_LESSON:
            gReplayData = (u_short *)kLessonReplays[id & STAGE_MODE_NUMBER_MASK];
            gReplayPos = REPLAY_HEADER_LENGTH - 2; /* before the first pair */
            gReplayRepeatCount = 0;
            break;
        }
        return;
    }
    gReplayData = gReplayRing;
    if (gReplayState & REPLAY_STATE_INVALID) {
        ReplayClearInline();
    }
    ReplayOpenRecord();
    gReplayState &= ~REPLAY_STATE_CLOSED;
    *ReplayRingAtInline(gReplayRecordIndex) = REPLAY_LAST;
    *ReplayRingAtInline(gReplayRecordIndex + REPLAY_LENGTH) = REPLAY_NEW_LENGTH;
    *ReplayRingAtInline(gReplayRecordIndex + REPLAY_STAGE) = gStageIndex;
    *ReplayRingAtInline(gReplayRecordIndex + REPLAY_FLAGS) = gStageRunFlags & STAGE_RUN_LIFE_TAKEN;
    gReplayRepeatCount = 0;
    gReplayPos = gReplayRecordIndex + REPLAY_HEADER_LENGTH;
    *ReplayRingAtInline(gReplayPos) = REPLAY_NO_PAD;
    *ReplayRingAtInline(gReplayPos + 1) = REPLAY_NO_PAD;
}

/* Adds an empty record that separates two games. */
void ReplayAddSeparator(void) {
    if (gReplayState & REPLAY_STATE_INVALID) {
        ReplayClearInline();
    }
    ReplayOpenRecord();
    *ReplayRingAtInline(gReplayRecordIndex) = REPLAY_LAST;
    *ReplayRingAtInline(gReplayRecordIndex + REPLAY_LENGTH) = REPLAY_HEADER_LENGTH;
    *ReplayRingAtInline(gReplayRecordIndex + REPLAY_STAGE) = 0;
    *ReplayRingAtInline(gReplayRecordIndex + REPLAY_FLAGS) = REPLAY_FLAG_SEPARATOR;
}

/* Closes the recording with a REPLAY_RESULT_*. Older records are dropped until
   there is room for the next header behind the record. */
void ReplayEndRecording(u_short result) {
    short end;
    short used;
    short sum;

    if (gReplayState & REPLAY_STATE_INVALID) {
        ReplayClearInline();
        gReplayState = REPLAY_STATE_CLOSED;
        return;
    }
    if (gReplayState & REPLAY_STATE_CLOSED) {
        return;
    }
    gReplayState |= REPLAY_STATE_CLOSED;
    *ReplayRingAtInline(gReplayRecordIndex + REPLAY_FLAGS) =
        (*ReplayRingAtInline(gReplayRecordIndex + REPLAY_FLAGS) & ~REPLAY_FLAG_RESULT_MASK)
        | ((result & 3) << REPLAY_FLAG_RESULT_SHIFT);
    end = gReplayRecordIndex;
    sum = end + *ReplayRingAtInline(end + REPLAY_LENGTH);
    if ((u_short)sum < REPLAY_RING_SIZE) {
        end = sum;
    } else {
        end = sum - REPLAY_RING_SIZE;
    }
    for (;;) {
        used = end - gReplayFirst;
        if (used < 0) {
            used += REPLAY_RING_SIZE;
        }
        if (used < REPLAY_RING_SIZE - REPLAY_NEW_LENGTH) {
            break;
        }
        ReplayDropOldest();
    }
}

/* Records the pad state of one frame: the counter of the last pair goes up or a new pair
   starts. When the ring is full the oldest record is dropped; when the record fills the
   ring alone, the recording is given up. */
void ReplayRecordPad(u_short pad) {
    short length;

    if (gReplayState & (REPLAY_STATE_CLOSED | REPLAY_STATE_INVALID)) {
        return;
    }
    if (*ReplayRingAtInline(gReplayPos) == pad) {
        ReplayRingAtInline(gReplayPos + 1); /* no effect, but the original code has it */
        (*ReplayRingAtInline(gReplayPos + 1))++;
        return;
    }
    if (*ReplayRingAtInline(gReplayPos) != REPLAY_NO_PAD) {
        length = gReplayPos;
        gReplayPos = length + 2;
        if (gReplayPos >= REPLAY_RING_SIZE) {
            gReplayPos = 0;
        }
        if (gReplayPos == gReplayFirst) {
            ReplayDropOldest();
            if (gReplayPos == gReplayFirst) { /* it was the only one */
                *ReplayRingAtInline(gReplayRecordIndex + REPLAY_LENGTH) = REPLAY_HEADER_LENGTH;
                *ReplayRingAtInline(gReplayRecordIndex + REPLAY_FLAGS) = REPLAY_FLAG_UNUSED;
                gReplayState |= REPLAY_STATE_INVALID;
                return;
            }
        }
    }
    *ReplayRingAtInline(gReplayPos) = pad;
    *ReplayRingAtInline(gReplayPos + 1) = 0;
    length = gReplayPos - gReplayRecordIndex;
    if (length < 0) {
        length += REPLAY_RING_SIZE;
    }
    *ReplayRingAtInline(gReplayRecordIndex + REPLAY_LENGTH) = length + 2;
}

/* Place in the ring of a record, 0 = newest; the oldest one if index is too large. */
short ReplayGetIndex(short index) {
    short count = ReplayGetCountInline();
    u_short i;
    short k;

    if (index < count) {
        index++;
        index = count - index;
    } else {
        index = 0;
    }
    i = gReplayFirst;
    for (k = 0; k < index; k++) {
        if (gReplayRing[i] == REPLAY_LAST) {
            return -1;
        }
        i = gReplayRing[i];
    }
    return i;
}

static inline short ReplayRingAddInline(short index, short offset) {
    short r;

    if (offset >= 0) {
        r = index + offset;
        if (r >= REPLAY_RING_SIZE) {
            r -= REPLAY_RING_SIZE;
        }
    } else {
        r = index + offset;
        if (r < 0) {
            r += REPLAY_RING_SIZE;
        }
    }
    return r;
}

/* Sets and returns gReplayInfo to gReplayInfoBlocks for a record, 0 = newest. The size in blocks is
   too small for long replays: the original takes the length in halfwords for bytes. */
short *ReplayGetInfo(short index) {
    short record = ReplayGetIndex(index);
    short lengthIndex;
    u_short flags;

    flags = gReplayRing[ReplayRingAddInline(record, REPLAY_FLAGS)];
    if (flags & (REPLAY_FLAG_SEPARATOR | REPLAY_FLAG_UNUSED)) {
        gReplayInfo = -1;
        gReplayInfoBlocks = 0;
        gReplayInfoLength = 0;
        gReplayInfoResult = 0;
    } else {
        gReplayInfo = gReplayRing[ReplayRingAddInline(record, REPLAY_STAGE)];
        lengthIndex = record;
        lengthIndex++;
        if (lengthIndex >= REPLAY_RING_SIZE) {
            lengthIndex -= REPLAY_RING_SIZE;
        }
        gReplayInfoLength = gReplayRing[lengthIndex];
        gReplayInfoResult = (flags >> REPLAY_FLAG_RESULT_SHIFT) & 3;
#ifdef DREAMCAST /* the blocks of a VMU are small, so the error would show for most replays */
        gReplayInfoBlocks =
            (REPLAY_FILE_SIZE(gReplayInfoLength) + CARD_HEADER_SIZE + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE;
#else
        gReplayInfoBlocks = (gReplayInfoLength + 2 + CARD_HEADER_SIZE + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE;
#endif
    }
    return &gReplayInfo;
}

/* Empties the ring; called at the start of the program. */
void ReplayInit(void) {
    ReplayClearInline();
}

/* Pad state of the next frame of the playback; REPLAY_NO_PAD at the end. */
u_short ReplayReadPad(void) {
    u_short pos = gReplayPos;

    if (pos >= REPLAY_RING_SIZE) {
        return REPLAY_NO_PAD;
    }
    if (pos >= gReplayData[REPLAY_LENGTH]) {
        return REPLAY_NO_PAD;
    }
    if (--gReplayRepeatCount == 0xFFFF) {
        gReplayPos = pos + 2;
        if (gReplayPos >= REPLAY_RING_SIZE) {
            return 0;
        }
        gReplayRepeatCount = gReplayData[gReplayPos + 1];
    }
    return gReplayData[gReplayPos];
}

/* Number of records; the last one only counts when it is in use. */
short ReplayGetCount(void) {
    u_short i = gReplayFirst;
    int n = 0;

    for (;;) {
        if (gReplayRing[i] == REPLAY_LAST) {
            if (!(gReplayRing[i + REPLAY_FLAGS] & REPLAY_FLAG_UNUSED)) {
                n++;
            }
            return n;
        }
        i = gReplayRing[i];
        n++;
    }
}

/* Element x of the ring; x may be outside of the range. Never called. */
u_short *ReplayRingAt(short x) {
    return ReplayRingAtInline(x);
}

/* The same as ReplayInit. Never called. */
void ReplayClear(void) {
    ReplayClearInline();
}

/* Takes the stage and the run flags from the header of a replay; id as in ReplayBegin. */
void ReplayLoadStage(int id) {
    switch (id & 0xFF00) { /* STAGE_MODE_* */
    case STAGE_MODE_DEMO:
        gStageIndex = kDemoReplays[id & STAGE_MODE_NUMBER_MASK]->stage;
        gStageRunFlags = kDemoReplays[id & STAGE_MODE_NUMBER_MASK]->flags & 0xF;
        break;
    case STAGE_MODE_REPLAY:
        gStageIndex = gReplayLoadBuffer[0].stage;
        gStageRunFlags = gReplayLoadBuffer[0].flags & 0xF;
        break;
    case STAGE_MODE_LESSON:
        gStageIndex = kLessonReplays[id & STAGE_MODE_NUMBER_MASK]->stage;
        gStageRunFlags = kLessonReplays[id & STAGE_MODE_NUMBER_MASK]->flags & 0xF;
        break;
    }
}

/* index + offset with one wrap at the end of the ring. Never called. */
short ReplayRingAdd(short index, short offset) {
    return ReplayRingAddInline(index, offset);
}
