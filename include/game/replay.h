/* Recording and playback of the pad input: src/replay/. The recorded replays
   stand one behind the other in a ring buffer of halfwords. */
#ifndef GAME_REPLAY_H
#define GAME_REPLAY_H

#include "psyq/types.h"

/* Header of a replay, 8 bytes; pairs (pad state, number of frames - 1) of halfwords follow */
typedef struct {
    u_short next;   /* 0x0 index of the next record in gReplayRing, REPLAY_LAST = none; 0 in a file */
#define REPLAY_LAST 0xFFFF
    u_short length; /* 0x2 in halfwords, with this header */
    u_short stage;  /* 0x4 index of gStageDefs */
    u_short flags;  /* 0x6 */
#define REPLAY_FLAG_LIFE_TAKEN 0x0001 /* STAGE_RUN_LIFE_TAKEN at the start */
#define REPLAY_FLAG_RESULT_MASK 0x0300 /* REPLAY_RESULT_* << REPLAY_FLAG_RESULT_SHIFT */
#define REPLAY_FLAG_RESULT_SHIFT 8
#define REPLAY_FLAG_ESCAPED 0x0400   /* in a file: the file name has escapes for '*' and '?' */
#define REPLAY_FLAG_SEPARATOR 0x4000 /* only a mark between two games */
#define REPLAY_FLAG_UNUSED 0x8000    /* may be overwritten */
} ReplayHeader;

/* the same as indices of halfwords, for records in the ring buffer */
#define REPLAY_LENGTH 1
#define REPLAY_STAGE 2
#define REPLAY_FLAGS 3
#define REPLAY_HEADER_LENGTH 4
#define REPLAY_NEW_LENGTH 6 /* new record: header and one empty pair */
#define REPLAY_NO_PAD 0xFFFF /* pad state: empty pair; result of ReplayReadPad: end of the replay */

/* A file ends with a checksum: the sum of the halfwords before it */
#define REPLAY_FILE_SIZE(length) ((length) * 2 + 2)

#define REPLAY_RESULT_ABORTED 0
#define REPLAY_RESULT_FAILED 1
#define REPLAY_RESULT_CLEARED 2

#define REPLAY_RING_SIZE 0x1000 /* halfwords */

/* bits of the pad state that are recorded; the others (START, SELECT) come from the real pad during playback */
#define REPLAY_PAD_MASK 0xF0FF
#define REPLAY_LIVE_PAD_MASK 0x0F00

extern u_short gReplayRing[]; /* [REPLAY_RING_SIZE] */

/* Element x of the ring; x may be outside of the range. */
static inline u_short *ReplayRingAtInline(short x) {
    while ((u_short)x >= REPLAY_RING_SIZE) {
        if (x >= 0) {
            x = x % REPLAY_RING_SIZE;
        } else {
            x += REPLAY_RING_SIZE;
        }
    }
    return &gReplayRing[x];
}

extern u_short gReplayFirst;  /* index of the oldest record */
extern short gReplayRecordIndex; /* index of the record being written */
extern u_short gReplayState;
#define REPLAY_STATE_CLOSED 0x4000  /* no recording is open */
#define REPLAY_STATE_INVALID 0x8000 /* recording given up, the ring must be cleared */
extern u_short *gReplayData;  /* replay that plays, or gReplayRing while recording */
extern u_short gReplayPos;    /* index of the current pair */
extern u_short gReplayRepeatCount; /* playback: frames left of the current pair */

/* result of ReplayGetInfo: these 4 shorts, read as an array */
#define REPLAY_INFO_STAGE 0
#define REPLAY_INFO_LENGTH 1
#define REPLAY_INFO_RESULT 2
#define REPLAY_INFO_BLOCKS 3
extern short gReplayInfo;       /* stage, -1 = separator between two games */
extern short gReplayInfoLength; /* in halfwords */
extern short gReplayInfoResult; /* REPLAY_RESULT_* */
extern short gReplayInfoBlocks; /* size in blocks of the memory card */

/* declared by the callers:
     gReplayLoadBuffer (replay loaded from the card): ReplayHeader [] in replay.c, short [] in memcard.c */

extern ReplayHeader *kDemoReplays[];   /* [4] */
extern ReplayHeader *kLessonReplays[]; /* index: StageDef.lessonReplay */

/* the argument id has the values of STAGE_MODE_* (main.h); negative: new recording */
void ReplayInit(void);
void ReplayClear(void);
void ReplayBegin(short id);
void ReplayLoadStage(int id);
u_short ReplayReadPad(void);
void ReplayRecordPad(u_short pad);
void ReplayEndRecording(u_short result);
short ReplayAddRecord(void); /* replay_ring.c */
void ReplayAddSeparator(void);
void ReplayDropOldest(void);

/* index: 0 = newest record */
short ReplayGetCount(void);
short ReplayGetIndex(short index);
short *ReplayGetInfo(short index);
u_short *ReplayRingAt(short index);
short ReplayRingAdd(short index, short offset);

#endif /* GAME_REPLAY_H */
