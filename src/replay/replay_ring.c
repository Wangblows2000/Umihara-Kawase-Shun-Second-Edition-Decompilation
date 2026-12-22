#include "common.h"
#include "game/replay.h"
#include "game/stage.h"

u16 gReplayFirst;
#define RB(e) (*({                                  \
    short t = (e);                                  \
    while ((u16)t >= 0x1000) {                      \
        if (t >= 0) {                               \
            t = t % 0x1000;                         \
        } else {                                    \
            t += 0x1000;                            \
        }                                           \
    }                                               \
    &gReplayRing[t];                                 \
}))

short ReplayAddRecord(void)
{
    u16 idx = gReplayFirst;
    u16 old;

    for (;;) {
        if (gReplayRing[idx] == 0xFFFF) {
            if (RB(idx + 3) & 0x8000) {
                return idx;
            }
            old = idx;
            if ((idx += RB(idx + 1)) >= 0x1000) {
                idx -= 0x1000;
            }
            RB(old) = idx;
            RB(idx) = 0xFFFF;
            RB(idx + 1) = 6;
            RB(idx + 2) = gStageIndex;
            RB(idx + 3) = ((unsigned short)gStageRunFlags) & 1;
            return idx;
        }
        idx = RB(idx);
    }
}
