/* Memory card: state of the card, directory, and the replay files and the
   system file. Slot 1 only. Every file starts with CARD_HEADER_SIZE bytes of
   title and icon; the data follows. */
#include "common.h"
#include "psyq/kernel.h"
#include "psyq/libapi.h"
#include "psyq/strings.h"
#include "game/ranking.h"
#include "game/replay.h"
#include "game/save.h"
#include "game/stage.h"

/* codes of the game font */
#define GAME_CHAR_0 0x10
#define GAME_CHAR_ASTERISK 0x4F
#define GAME_CHAR_GREATER 0x59
#define GAME_CHAR_QUESTION 0x5A
#define GAME_CHAR_LOWER_A 0x62

#define REPLAY_FLAGS_OFFSET 6 /* ReplayHeader.flags */
#define CARD_HEADER_BLOCKS 3  /* offset of the number of blocks in the header */
#define CARD_CHANNEL 0 /* slot 1 */

/* Defined here: reached through $gp */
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
char kCardWildcard[8];

/* Inline copies of the event functions at the end of the file. A test also clears an event. */
static inline void CardClearSwEventsInline(void) {
    TestEvent(gCardSwEventDone);
    TestEvent(gCardSwEventError);
    TestEvent(gCardSwEventTimeout);
    TestEvent(gCardSwEventNew);
}

/* One test of the events of the file system; -1: none yet. After CardFormat the first
   "done" counts as a new card. */
static inline short CardTestSwEventInline(void) {
    if (TestEvent(gCardSwEventDone) == 1) {
        if (!gCardJustFormatted) {
            return CARD_EVENT_DONE;
        }
    } else if (TestEvent(gCardSwEventError) == 1) {
        return CARD_EVENT_ERROR;
    } else if (TestEvent(gCardSwEventTimeout) == 1) {
        return CARD_EVENT_TIMEOUT;
    } else if (TestEvent(gCardSwEventNew) != 1) {
        return -1;
    }
    gCardJustFormatted = 0;
    return CARD_EVENT_NEW;
}

static inline short CardWaitSwEventInline(void) {
    short r;

    do {
        r = CardTestSwEventInline();
    } while (r < 0);
    return r;
}

static inline void CardClearHwEventsInline(void) {
    TestEvent(gCardHwEventDone);
    TestEvent(gCardHwEventError);
    TestEvent(gCardHwEventTimeout);
    TestEvent(gCardHwEventNew);
}

static inline int CardWaitHwEventInline(void) {
    for (;;) {
        if (TestEvent(gCardHwEventDone) == 1) {
            return CARD_EVENT_DONE;
        }
        if (TestEvent(gCardHwEventError) == 1) {
            return CARD_EVENT_ERROR;
        }
        if (TestEvent(gCardHwEventTimeout) == 1) {
            return CARD_EVENT_TIMEOUT;
        }
        if (TestEvent(gCardHwEventNew) == 1) {
            return CARD_EVENT_NEW;
        }
    }
}

/* Code in the game font, 0 for a character that it does not have */
static inline u_char CardAsciiToGameInline(u_char c) {
    if ((u_char)(c - CARD_CHAR_FIRST) >= CARD_CHAR_COUNT) {
        return 0;
    }
    return kAsciiToGameChar[c - CARD_CHAR_FIRST];
}

/* Reads the directory: used blocks of all files, and the replays of this game with
   stage, result and name. The system file has only the prefix as its name and is left out.
   Escaped wildcards in the names are restored, see CardMakeFileName. */
void CardReadDirectory(void) {
    struct DIRENTRY entry;
    CardReplaySector sector;
    short blocks;
    short count;
    short i;
    u_char c;
    u_char *name;
    int escapeMask;
    int j;
    int fd;

    blocks = 0;
    count = 0;
    if (firstfile(kCardWildcard, &entry) == &entry) {
        do {
            blocks += (entry.size + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE;
            if (strncmp(entry.name, CARD_FILE_ID, CARD_FILE_ID_LENGTH) == 0
                && strcmp(entry.name, CARD_FILE_ID) != 0) {
                for (i = 0; i < CARD_NAME_LENGTH; i++) {
                    c = entry.name[CARD_FILE_ID_LENGTH + i];
                    if (c < CARD_CHAR_FIRST) {
                        break;
                    }
                    gCardFiles[count].name[i] = CardAsciiToGameInline(c);
                }
                for (; i < CARD_NAME_LENGTH; i++) {
                    gCardFiles[count].name[i] = 0;
                }
                gCardFiles[count].size = entry.size;
                gCardFiles[count].blocks = (entry.size + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE;
                if (count >= CARD_BLOCK_COUNT) { /* tested after the entry was written */
                    break;
                }
                count++;
            }
        } while (nextfile(&entry) == &entry);
    }
    for (i = 0; i < count; i++) {
        gCardFiles[i].stage = 0;
        gCardFiles[i].result = 0;
        fd = open(CardMakeFileName(gCardFiles[i].name, -1), FREAD);
        if (fd != -1) {
            if (lseek(fd, CARD_HEADER_SIZE, 0) != -1 && read(fd, &sector, CARD_SECTOR_SIZE) == CARD_SECTOR_SIZE) {
                gCardFiles[i].stage = sector.header.stage;
                gCardFiles[i].result = (sector.header.flags >> REPLAY_FLAG_RESULT_SHIFT) & 3;
                gCardFileEscaped[i] = sector.header.flags & REPLAY_FLAG_ESCAPED;
            }
            close(fd);
        }
        if (gCardFileEscaped[i] != 0) {
            name = gCardFiles[i].name;
            if ((u_char)(name[6] - GAME_CHAR_0) < 8 && (c = name[7]) >= GAME_CHAR_0 && c < GAME_CHAR_0 + 8) {
                escapeMask = ((name[6] - GAME_CHAR_0) << 3) + (c - GAME_CHAR_0);
                for (j = 0; j < CARD_ESCAPE_LENGTH; j++) {
                    if (escapeMask & 0x20) {
                        if (name[j] == GAME_CHAR_LOWER_A) {
                            name[j] = GAME_CHAR_ASTERISK;
                        }
                        if (name[j] == GAME_CHAR_GREATER) {
                            name[j] = GAME_CHAR_QUESTION;
                        }
                    }
                    escapeMask <<= 1;
                }
                name[6] = name[7] = name[8] = 0; /* [8] is the first byte of the next entry, which is set later */
            }
        }
    }
    gCardUsedBlocks = blocks;
    gCardFileCount = count;
}

/* Asks whether a card is in the slot. */
static inline void CardRequestInfo(void) {
    CardClearSwEventsInline();
    _card_info(CARD_CHANNEL);
}

/* Makes the BIOS accept a new card, then requests the reading of its directory. */
static inline void CardRequestLoad(void) {
    CardClearHwEventsInline();
    _card_clear(CARD_CHANNEL);
    CardWaitHwEventInline();
    CardClearSwEventsInline();
    _card_load(CARD_CHANNEL);
}

/* The CARD_* state for the event (not CARD_EVENT_DONE) that ended the loading of the directory. */
static inline int CardStateFromEvent(short event) {
    switch (event) {
    case CARD_EVENT_ERROR:
    default:
        return CARD_ERROR;
    case CARD_EVENT_TIMEOUT:
        return CARD_NONE;
    case CARD_EVENT_NEW:
        return CARD_UNFORMATTED;
    }
}

/* Checks the card twice, if the first try fails. Returns the CARD_* state, CARD_RETRY when
   the two tries differ. */
int CardCheck(void) {
    short r;
    short first;

    CardRequestInfo();
    gCardInfoResult = CardWaitSwEventInline();
    CardRequestLoad();
    first = CardWaitSwEventInline();
    if (first == CARD_EVENT_DONE) {
        return CARD_READY;
    }
    CardRequestInfo();
    CardWaitSwEventInline();
    CardRequestLoad();
    r = CardWaitSwEventInline();
    if (r != first) {
        return CARD_RETRY;
    }
    return CardStateFromEvent(r);
}

/* Like CardCheck; also empties the list of files and reads it again when the card is ready. */
int CardCheckAndRead(void) {
    short r;
    short first;

    CardRequestInfo();
    gCardInfoResult = CardWaitSwEventInline();
    CardRequestLoad();
    first = CardWaitSwEventInline();
    gCardFileCount = 0;
    if (first == CARD_EVENT_DONE) {
        CardReadDirectory();
        return CARD_READY;
    }
    CardRequestInfo();
    CardWaitSwEventInline();
    CardRequestLoad();
    r = CardWaitSwEventInline();
    if (r != first) {
        return CARD_RETRY;
    }
    return CardStateFromEvent(r);
}

/* Called in each frame of a menu: looks for a change of the card without waiting.
   Returns the CARD_* state. */
short CardPoll(void) {
    short r;

    if (!gCardRequestPending) {
        CardRequestInfo();
        gCardRequestPending = 1;
    }
    r = CardTestSwEventInline();
    if (r >= 0) {
        gCardRequestPending = 0;
        if (r != gCardInfoResult) {
            gCardInfoResult = r;
            do {
                gCardState = CardCheckAndRead();
            } while (gCardState < 0);
        }
    }
    return gCardState;
}

/* Formats the card if it is unformatted. Returns 0 = done, 1 = failed, -1 = other state. */
int CardFormat(void) {
    int result;

    if (gCardRequestPending) {
        CardWaitSwEventInline();
    }
    gCardRequestPending = 0;
    do {
        gCardState = CardCheckAndRead();
    } while (gCardState < 0);
    if (gCardState == CARD_UNFORMATTED) {
        result = _card_format(CARD_CHANNEL);
        gCardJustFormatted = 1;
        result = result != 1;
    } else {
        result = -1;
    }
    return result;
}

/* ASCII code of a character of the game font, 0 if it has none */
static inline u_char CardGameToAsciiInline(u_char c) {
    short i;

    for (i = 0; i < CARD_CHAR_COUNT; i++) {
        if (kAsciiToGameChar[i] == c) {
            return i + CARD_CHAR_FIRST;
        }
    }
    return 0;
}

/* Renames a replay file, writes the new name into the title of its header, sets
   REPLAY_FLAG_ESCAPED and corrects the checksum. Returns 0 = done, 1 = failed. */
short CardRenameReplay(u_char *name, short index) {
    u_char buf[CARD_HEADER_SIZE];
    short failed;
    char *path;
    int fd;
    int i;
    int c;
    int size;
    int offset;
    int n;
    int length;
    int isChanged;
    u_short sum;
    int j;

    if (index >= gCardFileCount) {
        return 1;
    }
    path = CardMakeFileName(name, 1);
    if (path == 0) {
        return 1;
    }
    strcpy(gCardNewFileName, path);
    path = CardMakeFileName(gCardFiles[index].name, gCardFileEscaped[index]);
    if (path == 0) {
        return 1;
    }
    failed = rename(path, gCardNewFileName) != 1;
    if (failed) {
        return failed;
    }
    fd = open(gCardNewFileName, FREAD | FWRITE);
    if (fd == -1) {
        return 1;
    }
    failed = 1;
    do { /* runs once; any error leaves it with break */
        if (read(fd, buf, CARD_HEADER_SIZE) != CARD_HEADER_SIZE) {
            break;
        }
        for (i = 0; i < CARD_NAME_LENGTH; i++) {
            c = CardGameToAsciiInline(name[i]);
            if (c < CARD_CHAR_FIRST) {
                break;
            }
            buf[CARD_HEADER_NAME + i * 2] = kAsciiToSjis[c - CARD_CHAR_FIRST][0];
            buf[CARD_HEADER_NAME + 1 + i * 2] = kAsciiToSjis[c - CARD_CHAR_FIRST][1];
        }
        for (; i < CARD_NAME_LENGTH; i++) {
            buf[CARD_HEADER_NAME + i * 2] = kAsciiToSjis[0][0];
            buf[CARD_HEADER_NAME + 1 + i * 2] = kAsciiToSjis[0][1];
        }
        if (lseek(fd, 0, 0) == -1) {
            break;
        }
        if (write(fd, buf, CARD_HEADER_SIZE) != CARD_HEADER_SIZE) {
            break;
        }
        size = CARD_SECTOR_SIZE; /* until the header is read */
        sum = 0;
        offset = 0;
        do {
            n = size - offset;
            isChanged = 0;
            if (n >= (int)sizeof(buf)) {
                n = sizeof(buf);
            }
            length = CARD_ROUND_UP(n);
            if (lseek(fd, offset + CARD_HEADER_SIZE, 0) == -1) {
                break;
            }
            if (read(fd, buf, length) != length) {
                break;
            }
            if (offset == 0) {
                size = REPLAY_FILE_SIZE((short)((ReplayHeader *)buf)->length);
                ((ReplayHeader *)buf)->flags |= REPLAY_FLAG_ESCAPED;
                if (size < n) {
                    n = size;
                }
                isChanged = 1;
            }
            for (j = 0; j < n / 2; j++) {
                if (offset + j * 2 >= size - 2) {
                    ((u_short *)buf)[j] = sum;
                    isChanged = 1;
                } else {
                    sum += ((u_short *)buf)[j];
                }
            }
            if (isChanged) {
                length = CARD_ROUND_UP(n);
                if (lseek(fd, offset + CARD_HEADER_SIZE, 0) == -1) {
                    break;
                }
                if (write(fd, buf, length) != length) {
                    break;
                }
            }
            offset += n;
        } while (offset < size);
        if (offset >= size) {
            failed = 0;
        }
    } while (0);
    close(fd);
    return failed;
}

/* Writes a replay from the ring buffer to the card. name: codes of the game font,
   index: 0 = newest replay. Returns CARD_SAVE_*, -1 = other error. */
short CardSaveReplay(u_char *name, short index) {
    u_short buf[0x100];
    short r;
    short i;
    short j;
    short ringPos;
    u_char c;
    char *path;
    int fd;
    int noFile; /* -1 */
    u_long size;
    u_long blocks;
    u_long offset;
    u_long n;
    u_long position;
    u_short sum;
    short err;

    if (gCardRequestPending) {
        CardWaitSwEventInline();
    }
    do {
        r = CardCheck();
    } while (r < 0);
    if (r != CARD_READY) {
        return -1;
    }
    path = CardMakeFileName(name, 1);
    if (path == 0) {
        return -1;
    }
    size = REPLAY_FILE_SIZE(ReplayGetInfo(index)[REPLAY_INFO_LENGTH]);
    blocks = (size + CARD_HEADER_SIZE + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE;
    fd = open(path, FWRITE);
    noFile = fd;
    if (fd == -1) { /* new file: create it, then open it again */
        fd = open(path, (blocks << 16) | FCREAT);
        if (fd == noFile) {
            return CARD_SAVE_FULL;
        }
        close(fd);
        fd = open(path, FWRITE);
        if (fd == noFile) {
            return -1;
        }
    }
    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        c = CardGameToAsciiInline(name[i]);
        if (c < CARD_CHAR_FIRST) {
            break;
        }
        gReplayCardHeader[CARD_HEADER_NAME + i * 2] = kAsciiToSjis[c - CARD_CHAR_FIRST][0];
        gReplayCardHeader[CARD_HEADER_NAME + 1 + i * 2] = kAsciiToSjis[c - CARD_CHAR_FIRST][1];
    }
    for (; i < CARD_NAME_LENGTH; i++) {
        gReplayCardHeader[CARD_HEADER_NAME + i * 2] = kAsciiToSjis[0][0];
        gReplayCardHeader[CARD_HEADER_NAME + 1 + i * 2] = kAsciiToSjis[0][1];
    }
    sum = 0;
    err = 1;
    ringPos = ReplayGetIndex(index);
    if (write(fd, gReplayCardHeader, CARD_HEADER_SIZE) == CARD_HEADER_SIZE) {
        for (offset = 0; offset < size; offset += n) {
            n = size - offset;
            if (n > sizeof(buf)) {
                n = sizeof(buf);
            }
            for (j = 0; j < (int)(n / 2); j++) {
                position = offset + j * 2;
                if (position != 0) {
                    buf[j] = gReplayRing[ringPos];
                    if (position == REPLAY_FLAGS_OFFSET) {
                        buf[j] |= REPLAY_FLAG_ESCAPED;
                    }
                } else {
                    buf[j] = 0; /* ReplayHeader.next */
                }
                if (offset + j * 2 >= size - 2) {
                    buf[j] = sum;
                } else {
                    sum += buf[j];
                }
                ringPos++;
                if (ringPos >= REPLAY_RING_SIZE) {
                    ringPos = 0;
                }
            }
            n = CARD_ROUND_UP(n);
            if (write(fd, buf, n) != n) {
                break;
            }
        }
        if (offset >= size) {
            err = 0;
        }
    }
    if (close(fd) == -1) {
        err = 1;
    }
    if (err) {
        return -1;
    }
    return CARD_SAVE_OK;
}

extern short gReplayLoadBuffer[]; /* not in replay.h: replay.c needs another type */

static inline CardFileEntry *CardGetFileEntryInline(short i) {
    return &gCardFiles[i];
}

/* Reads a replay file into gReplayLoadBuffer and checks its checksum. Returns CARD_LOAD_*,
   -1 = other error. */
short CardLoadReplay(short index) {
    short r;
    short n;
    int size;
    short i;
    short sum;
    short err;
    int length;
    u_char *path;
    int fd;

    if (gCardRequestPending) {
        CardWaitSwEventInline();
    }
    do {
        r = CardCheck();
    } while (r < 0);
    if (r == CARD_NONE) {
        return CARD_LOAD_NO_CARD;
    }
    if (r == CARD_UNFORMATTED) {
        return CARD_LOAD_UNFORMATTED;
    }
    if (r != CARD_READY) {
        return -1;
    }
    if (index >= gCardFileCount
        || !(path = CardMakeFileName(CardGetFileEntryInline(index)->name, gCardFileEscaped[index]))) {
        return -1;
    }
    fd = open(path, FREAD);
    err = -1;
    if (fd == -1) {
        return CARD_LOAD_NO_FILE;
    }
    if (lseek(fd, CARD_HEADER_SIZE, 0) != -1
        && read(fd, gReplayLoadBuffer, CARD_SECTOR_SIZE) == CARD_SECTOR_SIZE) {
        n = REPLAY_FILE_SIZE(gReplayLoadBuffer[1]);
        size = n;
        if (size <= 0) {
            length = 0; /* no effect, but the original code needs it */
        }
        if (n > 0 && n <= REPLAY_RING_SIZE * 2) {
            if (size > CARD_SECTOR_SIZE) {
                length = (size - 1) & 0xFFFF80; /* the rest in whole sectors */
                if (read(fd, &gReplayLoadBuffer[CARD_SECTOR_SIZE / 2], length) != length) {
                    goto done;
                }
            }
            for (i = sum = 0; i < size / 2 - 1; i++) {
                sum += gReplayLoadBuffer[i];
            }
            err = (gReplayLoadBuffer[i] != sum) ? CARD_LOAD_BAD_DATA : CARD_LOAD_OK;
        }
    }
done:
    if (close(fd) == -1) {
        err = -1;
    }
    return err ? CARD_LOAD_BAD_DATA : CARD_LOAD_OK;
}

/* Writes the stage records and the ranking to the system file. Returns CARD_SAVE_*, -1 = other error. */
short CardSaveSystem(void) {
    SystemSave save;
    short r;
    short i;
    int sum;
    int *words;
    int fd;
    int noFile; /* -1 */
    short err;

    do {
        r = CardCheck();
    } while (r < 0);
    if (r != CARD_READY) {
        return -1;
    }
    for (i = 0; i < STAGE_COUNT; i++) {
        save.stages[i].bestMinutes = gStageDefs[i].bestMinutes;
        save.stages[i].bestSeconds = gStageDefs[i].bestSeconds;
        save.stages[i].bestFrames = gStageDefs[i].bestFrames;
        save.stages[i].clearedExits = gStageDefs[i].clearedExits;
        save.stages[i].reserved18 = gStageDefs[i].reserved18;
        save.stages[i].reserved1C = gStageDefs[i].reserved1C;
        save.stages[i].reservedC = 0;
        save.stages[i].reservedE = 0;
        save.stages[i].reserved10 = 0;
    }
    for (i = 0; i < RANKING_SIZE; i++) {
        save.ranking[i] = gRanking[i];
    }
    for (i = 0; i < 4; i++) {
        save.reserved53C[i] = 0;
    }
    words = (int *)&save;
    sum = 0;
    for (i = 0; i < SYSTEM_SAVE_WORDS; i++) {
        sum += words[i];
    }
    save.checksum = sum;
    gSystemCardHeader[CARD_HEADER_BLOCKS] = 1;
    fd = open(kCardFilePrefix, FWRITE);
    noFile = fd;
    if (fd == -1) { /* new file: create it, then open it again */
        fd = open(kCardFilePrefix, (1 << 16) | FCREAT);
        if (fd == noFile) {
            return CARD_SAVE_FULL;
        }
        close(fd);
        fd = open(kCardFilePrefix, FWRITE);
        if (fd == noFile) {
            return -1;
        }
    }
    err = 1;
    if (write(fd, gSystemCardHeader, CARD_HEADER_SIZE) == CARD_HEADER_SIZE) {
        if (write(fd, &save, SYSTEM_SAVE_BYTES) != SYSTEM_SAVE_BYTES) {
            err = 1;
        } else {
            err = 0;
        }
    }
    if (close(fd) == -1) {
        err = 1;
    }
    if (err) {
        return -1;
    }
    return CARD_SAVE_OK;
}

/* Reads the stage records and the ranking from the system file. Returns CARD_LOAD_*, -1 = other error. */
short CardLoadSystem(void) {
    SystemSave save;
    u_char header[CARD_HEADER_SIZE];
    short r;
    int fd;
    short err;
    short i;
    int sum;
    int *words;

    do {
        r = CardCheck();
    } while (r < 0);
    if (r == CARD_NONE) {
        return CARD_LOAD_NO_CARD;
    }
    if (r == CARD_UNFORMATTED) {
        return CARD_LOAD_UNFORMATTED;
    }
    if (r != CARD_READY) {
        return -1;
    }
    fd = open(kCardFilePrefix, FREAD);
    if (fd == -1) {
        return CARD_LOAD_NO_FILE;
    }
    err = CARD_LOAD_BAD_DATA;
    if (read(fd, header, CARD_HEADER_SIZE) == CARD_HEADER_SIZE && header[CARD_HEADER_BLOCKS] == 1) {
        if (read(fd, &save, SYSTEM_SAVE_BYTES) != SYSTEM_SAVE_BYTES) {
            err = CARD_LOAD_BAD_DATA;
        } else {
            err = CARD_LOAD_OK;
        }
    }
    if (close(fd) == -1) {
        err = CARD_LOAD_BAD_DATA;
    }
    if (err) {
        return err;
    }
    words = (int *)&save;
    sum = 0;
    for (i = 0; i < SYSTEM_SAVE_WORDS; i++) {
        sum += words[i];
    }
    if (save.checksum != sum) {
        return CARD_LOAD_BAD_DATA;
    }
    for (i = 0; i < STAGE_COUNT; i++) {
        gStageDefs[i].bestMinutes = save.stages[i].bestMinutes;
        gStageDefs[i].bestSeconds = save.stages[i].bestSeconds;
        gStageDefs[i].bestFrames = save.stages[i].bestFrames;
        gStageDefs[i].clearedExits = save.stages[i].clearedExits;
        gStageDefs[i].reserved18 = save.stages[i].reserved18;
        gStageDefs[i].reserved1C = save.stages[i].reserved1C;
    }
    for (i = 0; i < RANKING_SIZE; i++) {
        gRanking[i] = save.ranking[i];
    }
    return CARD_LOAD_OK;
}

short CardGetFileCount(void) {
    return gCardFileCount;
}

/* 0 when there is no such file */
CardFileEntry *CardGetFileEntry(short index) {
    if (index < 0 || index >= gCardFileCount) {
        return 0;
    }
    return &gCardFiles[index];
}

/* Checks the card, reads its directory and returns the CARD_* state. */
short CardRefresh(void) {
    gCardRequestPending = 0;
    do {
        gCardState = CardCheckAndRead();
    } while (gCardState < 0);
    return gCardState;
}

/* -1 when the card is not ready */
short CardGetFreeBlocks(void) {
    if (!gCardState) {
        return CARD_BLOCK_COUNT - gCardUsedBlocks;
    }
    return -1;
}

/* Returns 0 = done, 1 = failed. */
short CardDeleteReplay(short index) {
    u_char *path;

    if (index < gCardFileCount) {
        path = CardMakeFileName(gCardFiles[index].name, gCardFileEscaped[index]);
        if (path) {
            return erase(path) != 1;
        }
    }
    return 1;
}

/* The functions from here on are never called; the code above has inline copies of them. */
short CardTestSwEvent(void) {
    if (TestEvent(gCardSwEventDone) == 1) {
        if (!gCardJustFormatted) {
            return CARD_EVENT_DONE;
        }
    } else if (TestEvent(gCardSwEventError) == 1) {
        return CARD_EVENT_ERROR;
    } else if (TestEvent(gCardSwEventTimeout) == 1) {
        return CARD_EVENT_TIMEOUT;
    } else if (TestEvent(gCardSwEventNew) != 1) {
        return -1;
    }
    gCardJustFormatted = 0;
    return CARD_EVENT_NEW;
}

short CardWaitSwEvent(void) {
    return CardWaitSwEventInline();
}

void CardClearSwEvents(void) {
    CardClearSwEventsInline();
}

int CardWaitHwEvent(void) {
    return CardWaitHwEventInline();
}

void CardClearHwEvents(void) {
    CardClearHwEventsInline();
}

u_char CardGameToAscii(u_char c) {
    short i;

    for (i = 0; i < CARD_CHAR_COUNT; i++) {
        if (kAsciiToGameChar[i] == c) {
            return i + CARD_CHAR_FIRST;
        }
    }
    return 0;
}

u_char CardAsciiToGame(u_char c) {
    if ((u_char)(c - CARD_CHAR_FIRST) >= CARD_CHAR_COUNT) {
        return 0;
    }
    return kAsciiToGameChar[c - CARD_CHAR_FIRST];
}

void CardWaitPending(void) {
    if (gCardRequestPending) {
        CardWaitSwEventInline();
    }
}

