/* Memory card: replay files, system file (stage records and ranking) and the
   card state: src/save/. Slot 1 only. */
#ifndef GAME_SAVE_H
#define GAME_SAVE_H

#include "psyq/types.h"
#include "game/ranking.h"
#include "game/replay.h"
#include "game/stage.h"

/* state of the card, result of CardCheck, CardRefresh and CardPoll */
#define CARD_READY 0
#define CARD_NONE 1
#define CARD_ERROR 2
#define CARD_UNFORMATTED 4
#define CARD_RETRY (-1) /* CardCheck: two tries differ */

/* result of CardLoadReplay and CardLoadSystem; -1 = other error */
#define CARD_LOAD_OK 0
#define CARD_LOAD_NO_CARD 1
#define CARD_LOAD_UNFORMATTED 2
#define CARD_LOAD_NO_FILE 3
#define CARD_LOAD_BAD_DATA 4

/* result of CardSaveReplay and CardSaveSystem; -1 = other error */
#define CARD_SAVE_OK 0
#define CARD_SAVE_FULL 1

#define CARD_NAME_LENGTH 8     /* characters of a replay name in the file name */
#ifdef DREAMCAST
/* VMU: 200 blocks, 241 on some cards. The smallest replay takes two */
#define CARD_FILE_MAX 120
#define CARD_BLOCK_SIZE 0x200
#define CARD_HEADER_SIZE (0x280 + CARD_NAME_LENGTH) /* titles, icon and replay name in front of the data */
#else
#define CARD_BLOCK_COUNT 15
#define CARD_BLOCK_SIZE 0x2000
#define CARD_HEADER_SIZE 0x100 /* title and icon in front of the data */
#endif
#define CARD_ESCAPE_LENGTH 6   /* the first ones can be replaced, see CardMakeFileName; the last two are the marks */

/* replay file on the card, 0x10 bytes. Instances: gCardFiles[CARD_BLOCK_COUNT] */
typedef struct {
    short stage;  /* 0x0 index of gStageDefs */
    short size;   /* 0x2 low 16 bits of the file size */
    short result; /* 0x4 REPLAY_RESULT_* */
    short blocks; /* 0x6 */
    u_char name[CARD_NAME_LENGTH]; /* 0x8 codes of the game font, 0 = end */
} CardFileEntry;

/* saved part of StageDef, 0x14 bytes */
typedef struct {
    u_char bestMinutes;  /* 0x0 see StageDef */
    u_char bestSeconds;  /* 0x1 */
    u_char bestFrames;   /* 0x2 */
    u_char clearedExits; /* 0x3 */
    int reserved18;      /* 0x4 StageDef.reserved18 */
    int reserved1C;      /* 0x8 */
    short reservedC;     /* 0xC always 0 */
    short reservedE;
    int reserved10;
} StageRecord;

/* data of the system file, 0x550 bytes. Instances: buffers of CardLoadSystem and CardSaveSystem.
   Both transfer 0x580 bytes (whole card sectors), 0x30 more than the structure has */
typedef struct {
    StageRecord stages[STAGE_COUNT];    /* 0x000 */
    RankingEntry ranking[RANKING_SIZE]; /* 0x500 */
    int reserved53C[4];                 /* 0x53C always 0 */
    int checksum;                       /* 0x54C sum of the words before it */
} SystemSave;
#define SYSTEM_SAVE_BYTES 0x580
#define SYSTEM_SAVE_WORDS 0x153 /* words of the checksum */

/* first sector of the data of a replay file, 0x80 bytes (unit of a card read) */
typedef struct {
    ReplayHeader header;
    u_char data[0x78];
} CardReplaySector;

/* 0x12 bytes; a structure because it is copied by assignment */
typedef struct {
    char text[18];
} CardFilePrefix;

#define CARD_FILE_ID "BISLPS-00643" /* all files of the game; the system file has only this name */
extern const char kCardFilePrefix[]; /* "bu00:" CARD_FILE_ID; a replay name follows */
#define CARD_PREFIX_LENGTH 17
#define CARD_FILE_ID_LENGTH 12

void CardInit(void); /* memcard_file.c */

/* ---- State ---- */

int CardCheck(void);
int CardCheckAndRead(void);
short CardRefresh(void);
short CardPoll(void);
void CardReadDirectory(void);
short CardGetFileCount(void);
short CardGetFreeBlocks(void);
int CardFormat(void); /* menu_dialogs.c casts the result to short */

/* ---- Files ---- */

CardFileEntry *CardGetFileEntry(short index);
u_char *CardMakeFileName(u_char *name, short escape); /* memcard_file.c */
short CardLoadReplay(short index);
short CardSaveReplay(u_char *name, short replayIndex);
short CardDeleteReplay(short index);
short CardRenameReplay(u_char *name, short index);
#define CARD_SECTOR_SIZE 0x80 /* unit of a transfer */
#define CARD_ROUND_UP(size) (((size) + CARD_SECTOR_SIZE - 1) & ~(CARD_SECTOR_SIZE - 1))
short CardLoadSystem(void);
short CardSaveSystem(void);

/* ---- Parts that are only used as inline copies ---- */

/* result of the event functions; -1 = no event yet */
#define CARD_EVENT_DONE 0
#define CARD_EVENT_ERROR 1
#define CARD_EVENT_TIMEOUT 2
#define CARD_EVENT_NEW 3

short CardTestSwEvent(void);
short CardWaitSwEvent(void);
void CardClearSwEvents(void);
int CardWaitHwEvent(void);
void CardClearHwEvents(void);
void CardWaitPending(void);
u_char CardGameToAscii(u_char code);
u_char CardAsciiToGame(u_char c);

/* ---- Variables ---- */

extern CardFileEntry gCardFiles[]; /* [CARD_BLOCK_COUNT] */
extern short gCardFileEscaped[];   /* [16] REPLAY_FLAG_ESCAPED of each file */
extern short gCardFileCount;
extern short gCardUsedBlocks;      /* by all files, also of other games */
extern short gCardState;           /* CARD_READY ... */
extern short gCardInfoResult;      /* last result of _card_info */
extern short gCardRequestPending;  /* CardPoll waits for an answer */
extern short gCardJustFormatted;   /* the next "done" counts as a new card */
extern u_char gCardFileName[];     /* [0x20] path made by CardMakeFileName */
extern char gCardNewFileName[];    /* [0x20] new path while a replay is renamed */

/* events: software card events and hardware card events */
extern int gCardSwEventDone, gCardSwEventError, gCardSwEventTimeout, gCardSwEventNew;
extern int gCardHwEventDone, gCardHwEventError, gCardHwEventTimeout, gCardHwEventNew;

/* headers of the files, CARD_HEADER_SIZE bytes each */
extern u_char gReplayCardHeader[]; /* the name is written into the title */
#define CARD_HEADER_NAME 0x24 /* offset of the replay name, 2 bytes per character (Shift-JIS) */
extern u_char gSystemCardHeader[];

/* characters 0x20 to 0x7E */
#define CARD_CHAR_FIRST 0x20
#define CARD_CHAR_COUNT 0x5F
extern u_char kAsciiToSjis[][2];
extern u_char kAsciiToGameChar[];

extern char kCardWildcard[8]; /* "bu00:*" */

#endif /* GAME_SAVE_H */
