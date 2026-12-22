/* Adds records to the ring buffer of the replays, see replay.c. */
#include "common.h"
#include "game/replay.h"
#include "game/stage.h"

u_short gReplayFirst; /* defined here: reached through $gp */

/* Finds the record to be written next and returns its place in the ring: the
   last one if it is unused, else a new one linked behind it, for the current stage. */
short ReplayAddRecord(void) {
    u_short i = gReplayFirst;
    u_short last;

    for (;;) {
        if (gReplayRing[i] == REPLAY_LAST) {
            if (*ReplayRingAtInline(i + REPLAY_FLAGS) & REPLAY_FLAG_UNUSED) {
                return i;
            }
            last = i;
            if ((i += *ReplayRingAtInline(i + REPLAY_LENGTH)) >= REPLAY_RING_SIZE) {
                i -= REPLAY_RING_SIZE;
            }
            *ReplayRingAtInline(last) = i;
            *ReplayRingAtInline(i) = REPLAY_LAST;
            *ReplayRingAtInline(i + REPLAY_LENGTH) = REPLAY_NEW_LENGTH;
            *ReplayRingAtInline(i + REPLAY_STAGE) = gStageIndex;
            *ReplayRingAtInline(i + REPLAY_FLAGS) = gStageRunFlags & STAGE_RUN_LIFE_TAKEN;
            return i;
        }
        i = *ReplayRingAtInline(i);
    }
}
