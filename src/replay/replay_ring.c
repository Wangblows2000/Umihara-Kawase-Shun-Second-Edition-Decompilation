#include "common.h"

typedef struct {
    /* 0x0 */ short unk0;
    /* 0x2 */ short unk2;
    /* 0x4 */ short unk4;
    /* 0x6 */ short unk6;
    /* 0x8 */ unsigned char unk8[8];
} Unk800B5190; /* 0x10 */

extern Unk800B5190 gCardFiles[];
extern short gCardFileEscaped[];
extern unsigned char kAsciiToGameChar[];

short gCardInfoResult;
short gCardState;
short gCardUsedBlocks;
short gCardFileCount;
short gCardRequestPending;
int gCardSwEventDone;
int gCardSwEventError;
int gCardSwEventTimeout;
int gCardSwEventNew;
int gCardHwEventDone;
int gCardHwEventError;
int gCardHwEventTimeout;
int gCardHwEventNew;
short gCardJustFormatted;

int CardCheckAndRead(void);

typedef struct {
    /* 0x00 */ unsigned char unk0, unk1, unk2, unk3, unk4, unk5;
    /* 0x06 */ unsigned short unk6;
    /* 0x08 */ unsigned char unk8, unk9, unkA;
} Entry12; /* 0xC */

typedef struct {
    /* 0x00 */ char pad0[0x14];
    /* 0x14 */ unsigned char unk14[4];
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ char pad20[8];
} StageInfo; /* 0x28 */

typedef struct {
    unsigned char unk0[4];
    int unk4;
    int unk8;
    short unkC;
    short unkE;
    int unk10;
} StageSave; /* 0x14 */

typedef struct {
    /* 0x000 */ StageSave stage[64];
    /* 0x500 */ Entry12 rec[5];
    /* 0x53C */ int unk53C[4];
    /* 0x54C */ int sum;
} SaveData; /* 0x550 */

extern StageInfo gStageDefs[];
extern Entry12 gRanking[];
extern char kCardFilePrefix[];
extern unsigned char gSystemCardHeader[]; /* 0x100-byte memory card file header */
int write();

int CardCheck(void);
int open();
int read();
int close();
int CardMakeFileName();
int TestEvent();
int erase();
int _card_info();
int _card_format();

int _card_info();
int _card_load();
int _card_clear();
void CardReadDirectory();

static inline void CardClearSwEventsInline(void)
{
    TestEvent(gCardSwEventDone);
    TestEvent(gCardSwEventError);
    TestEvent(gCardSwEventTimeout);
    TestEvent(gCardSwEventNew);
}

static inline short CardWaitSwEventInline(void)
{
    short r;

    do {
        if (TestEvent(gCardSwEventDone) == 1) {
            if (!gCardJustFormatted) {
                r = 0;
                continue;
            }
        } else if (TestEvent(gCardSwEventError) == 1) {
            r = 1;
            continue;
        } else if (TestEvent(gCardSwEventTimeout) == 1) {
            r = 2;
            continue;
        } else if (TestEvent(gCardSwEventNew) != 1) {
            r = -1;
            continue;
        }
        gCardJustFormatted = 0;
        r = 3;
    } while (r < 0);
    return r;
}

static inline void CardClearHwEventsInline(void)
{
    TestEvent(gCardHwEventDone);
    TestEvent(gCardHwEventError);
    TestEvent(gCardHwEventTimeout);
    TestEvent(gCardHwEventNew);
}

static inline int CardWaitHwEventInline(void)
{
    for (;;) {
        if (TestEvent(gCardHwEventDone) == 1) {
            return 0;
        }
        if (TestEvent(gCardHwEventError) == 1) {
            return 1;
        }
        if (TestEvent(gCardHwEventTimeout) == 1) {
            return 2;
        }
        if (TestEvent(gCardHwEventNew) == 1) {
            return 3;
        }
    }
}


struct DIRENTRY {
    char name[20];
    int attr;
    int size;
    struct DIRENTRY *next;
    int head;
    char system[4];
};

typedef struct {
    char magic[4];
    u16 unk4;
    u16 unk6;
    char pad[0x78];
} CardHdr;

char kCardWildcard[8];
struct DIRENTRY *firstfile(char *name, struct DIRENTRY *d);
struct DIRENTRY *nextfile(struct DIRENTRY *d);
int strncmp(char *a, char *b, int n);
int strcmp(char *a, char *b);
int lseek();

static inline unsigned char CardAsciiToGameInline(unsigned char c)
{
    if ((unsigned char)(c - 0x20) >= 0x5F) {
        return 0;
    }
    return kAsciiToGameChar[c - 0x20];
}
extern char gCardNewFileName[];
extern unsigned char kAsciiToSjis[][2];
int strcpy();
int rename();

static inline unsigned char CardGameToAsciiInline(unsigned char c)
{
    short i;

    for (i = 0; i < 0x5F; i++) {
        if (kAsciiToGameChar[i] == c) {
            return i + 0x20;
        }
    }
    return 0;
}

extern unsigned char gReplayCardHeader[];
extern unsigned char kAsciiToSjis[][2];
extern u16 gReplayRing[];
short *ReplayGetInfo(short);
short ReplayGetIndex(short);

static inline unsigned char CardGameToAsciiInline2(unsigned char c)
{
    short i;

    for (i = 0; i < 0x5F; i++) {
        if (kAsciiToGameChar[i] == c) {
            return i + 0x20;
        }
    }
    return 0;
}
extern short gReplayLoadBuffer[];
int lseek();

static inline Unk800B5190 *CardGetFileEntryInline(short i)
{
    return &gCardFiles[i];
}

extern u16 gReplayRing[]; /* 0x1000-entry ring buffer */
extern short gStageIndex;
extern u16 gStageRunFlags;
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
            RB(idx + 3) = gStageRunFlags & 1;
            return idx;
        }
        idx = RB(idx);
    }
}
