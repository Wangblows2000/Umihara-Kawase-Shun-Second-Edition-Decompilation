/* Memory card: state of the card, list of the replays, and the replay files and the system file on a VMU.
   The replacement of src/save/memcard.c with the same functions and results; the access to the card is in
   memcard_file.c.

   Every file is a normal VMS file with titles, icon and CRC. A replay file holds its name and then
   the replay with its checksum as on the PlayStation; the system file holds a SystemSave. The name of a replay
   cannot be the name of the file, because a VMU only has 12 characters for that: the file name is the name of
   the game and five characters calculated from the name of the replay. */
#include <string.h>

#include "common.h"
#include "game/ranking.h"
#include "game/replay.h"
#include "game/save.h"
#include "game/stage.h"
#include "vmu_card.h"

#define FILE_PREFIX "UMIHARA" /* all files of the game */
#define FILE_PREFIX_LENGTH 7
#define FILE_KEY_COUNT (36 * 36 * 36 * 36 * 36)
static const char kSystemFileName[] = FILE_PREFIX "__SYS"; /* no key has an underscore */

/* title and icon in the headers of the PlayStation files */
#define PS_HEADER_TITLE 4
#define PS_HEADER_GAME_LENGTH 14   /* bytes of the title: name of the game and a blank */
#define PS_HEADER_SYSTEM_LENGTH 28 /* the whole title of the system file */
#define PS_HEADER_PALETTE 0x60
#define PS_HEADER_ICON 0x80

#ifdef ENGLISH
#define ENGLISH_TITLE "Umihara Kawase Shun" /* the name of the game in the titles */
#endif

/* data of a replay file */
typedef struct {
    u_char name[CARD_NAME_LENGTH]; /* codes of the game font, 0 = end */
    ReplayHeader header;           /* the pairs and the checksum follow */
} ReplayFile;

typedef struct {
    CardFileEntry entry;
    char fileName[VMU_CARD_NAME_LENGTH];
} CardFile;

#define FILE_BLOCKS_MAX 18 /* a replay that fills the ring buffer */
#define FILE_BLOCKS(dataSize) ((VMU_CARD_DATA_OFFSET + (int)(dataSize) + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE)

static CardFile sCardFiles[CARD_FILE_MAX];
static u_int sListRevision; /* directory from which the list was made */
static u_int sFileBuffer[FILE_BLOCKS_MAX * CARD_BLOCK_SIZE / 4];
#define FILE_DATA ((u_char *)sFileBuffer + VMU_CARD_DATA_OFFSET)

extern short gReplayLoadBuffer[]; /* not in replay.h: replay.c needs another type */

/* ---- Names ---- */

u_char CardGameToAscii(u_char c) {
    short i;

    for (i = 0; i < CARD_CHAR_COUNT; i++) {
        if (kAsciiToGameChar[i] == c) {
            return i + CARD_CHAR_FIRST;
        }
    }
    return 0;
}

/* Signs of the English name entry: in the font they have the order of ASCII, in the names of the PlayStation files
   kana had their places. */
#ifdef ENGLISH
#define IS_ENGLISH_SIGN(c) ((c) > 0 && (c) < 0x40 && CardGameToAscii(c) == 0)
#else
#define IS_ENGLISH_SIGN(c) 0
#endif

/* Copies the name of a replay up to a code that is no character, without the blanks at the end. This is what
   the file name kept on the PlayStation. Returns the length. */
static int CopyReplayName(u_char *dst, const u_char *src) {
    int length;
    int i;

    for (length = 0; length < CARD_NAME_LENGTH; length++) {
        if (src[length] == 0 || (CardGameToAscii(src[length]) == 0 && !IS_ENGLISH_SIGN(src[length]))) {
            break;
        }
    }
    while (length > 0 && src[length - 1] == kAsciiToGameChar[0]) {
        length--;
    }
    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        dst[i] = i < length ? src[i] : 0;
    }
    return length;
}

/* Index of the replay with a name (as CopyReplayName makes it), -1 = none */
static int FindReplay(const u_char *name) {
    int i;

    for (i = 0; i < gCardFileCount; i++) {
        if (memcmp(sCardFiles[i].entry.name, name, CARD_NAME_LENGTH) == 0) {
            return i;
        }
    }
    return -1;
}

/* File name for a new replay. The same name gives the same file on every card, unless another replay has it. */
static void MakeFileName(char *fileName, const u_char *name) {
    u_int key = 0;
    u_int rest;
    int digit;
    int i;

    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        key = key * 0x01000193 ^ name[i];
    }
    memcpy(fileName, FILE_PREFIX, FILE_PREFIX_LENGTH);
    do {
        key %= FILE_KEY_COUNT;
        rest = key++;
        for (i = VMU_CARD_NAME_LENGTH - 1; i >= FILE_PREFIX_LENGTH; i--) {
            digit = rest % 36;
            fileName[i] = digit < 10 ? '0' + digit : 'A' + digit - 10;
            rest /= 36;
        }
    } while (VmuCardFileExists(fileName));
}

#ifdef ENGLISH
/* Makes the header of a replay file with the name that stands in its data: the name of the game and of the replay, in
   ASCII. Kana from another version become half-width characters on the VMU itself, see below, and Shift-JIS in the
   title for the file list of the console. */
static void MakeReplayHeader(int dataSize) {
    char vmuTitle[17];
    char title[33];
    ReplayFile *file = (ReplayFile *)FILE_DATA;
    int length;
    int kana;
    int c;
    int i;

    memset(title, ' ', sizeof(title) - 1);
    title[sizeof(title) - 1] = 0;
    length = sizeof(ENGLISH_TITLE " ") - 1;
    memcpy(title, ENGLISH_TITLE, length - 1);
    strcpy(vmuTitle, FILE_PREFIX " ");
    for (i = 0; i < CARD_NAME_LENGTH && file->name[i] != 0; i++) {
        c = CardGameToAscii(file->name[i]);
        kana = -1;
        if (IS_ENGLISH_SIGN(file->name[i])) {
            c = file->name[i] + CARD_CHAR_FIRST;
        } else if (c == '+') {
            c = '-'; /* the long dash, which the name entry has as a hyphen */
        } else if (c > ' ' && c < '0') {
            kana = c + 0xA6 - 0x21; /* wo, small kana, a to e */
        } else if (c > '9' && c < 'A') {
            kana = c + 0xB5 - 0x3A; /* o to sa */
        } else if (c > 'Z') {
            kana = c + 0xBC - 0x5B; /* shi to n, the marks */
        }
        if (kana < 0) {
            vmuTitle[FILE_PREFIX_LENGTH + 1 + i] = c;
            if (length < (int)sizeof(title) - 1) {
                title[length++] = c;
            }
        } else {
            vmuTitle[FILE_PREFIX_LENGTH + 1 + i] = kana;
            if (length < (int)sizeof(title) - 2) {
                title[length++] = kAsciiToSjis[c - CARD_CHAR_FIRST][0];
                title[length++] = kAsciiToSjis[c - CARD_CHAR_FIRST][1];
            }
        }
    }
    vmuTitle[FILE_PREFIX_LENGTH + 1 + i] = 0;
    VmuCardMakeHeader(sFileBuffer, vmuTitle, title, &gReplayCardHeader[PS_HEADER_PALETTE],
                      &gReplayCardHeader[PS_HEADER_ICON], dataSize);
}
#else
/* Makes the header of a replay file with the name that stands in its data: the name of the game and of the
   replay, for the VMU itself in its half-width characters. These have the order of kAsciiToSjis, but the
   digits and the letters stand between the kana there. */
static void MakeReplayHeader(int dataSize) {
    char vmuTitle[17];
    char title[33];
    ReplayFile *file = (ReplayFile *)FILE_DATA;
    int c;
    int i;

    memset(title, ' ', sizeof(title) - 1);
    title[sizeof(title) - 1] = 0;
    memcpy(title, &gReplayCardHeader[PS_HEADER_TITLE], PS_HEADER_GAME_LENGTH);
    strcpy(vmuTitle, FILE_PREFIX " ");
    for (i = 0; i < CARD_NAME_LENGTH && file->name[i] != 0; i++) {
        c = CardGameToAscii(file->name[i]);
        title[PS_HEADER_GAME_LENGTH + i * 2] = kAsciiToSjis[c - CARD_CHAR_FIRST][0];
        title[PS_HEADER_GAME_LENGTH + i * 2 + 1] = kAsciiToSjis[c - CARD_CHAR_FIRST][1];
        if (c > ' ' && c < '0') {
            c += 0xA6 - 0x21; /* wo, small kana, a to e */
        } else if (c > '9' && c < 'A') {
            c += 0xB5 - 0x3A; /* o to sa */
        } else if (c > 'Z') {
            c += 0xBC - 0x5B; /* shi to n, the marks */
        }
        vmuTitle[FILE_PREFIX_LENGTH + 1 + i] = c;
    }
    vmuTitle[FILE_PREFIX_LENGTH + 1 + i] = 0;
    VmuCardMakeHeader(sFileBuffer, vmuTitle, title, &gReplayCardHeader[PS_HEADER_PALETTE],
                      &gReplayCardHeader[PS_HEADER_ICON], dataSize);
}
#endif

/* ---- State ---- */

/* Makes the list of the replays with stage, result and name. The name and the header of a replay stand in the
   second block of its file. */
void CardReadDirectory(void) {
    char name[VMU_CARD_NAME_LENGTH];
    ReplayFile *file = (ReplayFile *)&((u_char *)sFileBuffer)[VMU_CARD_DATA_OFFSET - CARD_BLOCK_SIZE];
    CardFileEntry *entry;
    short blocks;
    int place;

    sListRevision = VmuCardGetRevision();
    gCardFileCount = 0;
    place = 0;
    while (gCardFileCount < CARD_FILE_MAX && (place = VmuCardNextFile(place, name, &blocks)) != 0) {
        if (strncmp(name, FILE_PREFIX, FILE_PREFIX_LENGTH) != 0
            || strncmp(name, kSystemFileName, VMU_CARD_NAME_LENGTH) == 0) {
            continue;
        }
        entry = &sCardFiles[gCardFileCount].entry;
        memset(entry, 0, sizeof(*entry));
        memcpy(sCardFiles[gCardFileCount].fileName, name, VMU_CARD_NAME_LENGTH);
        entry->size = blocks * CARD_BLOCK_SIZE;
        entry->blocks = blocks;
        if (VmuCardReadFile(name, 1, sFileBuffer, 1) == 1) {
            CopyReplayName(entry->name, file->name);
            if (file->header.stage < STAGE_COUNT) {
                entry->stage = file->header.stage;
            }
            entry->result = (file->header.flags >> REPLAY_FLAG_RESULT_SHIFT) & 3;
        }
        gCardFileCount++;
    }
}

/* Returns the CARD_* state. */
int CardCheck(void) {
    return VmuCardMount();
}

/* Like CardCheck; also reads the list of files when the card is ready. CARD_RETRY: it was changed meanwhile. */
int CardCheckAndRead(void) {
    int state = VmuCardMount();

    if (state != CARD_READY) {
        gCardFileCount = 0;
        sListRevision = VmuCardGetRevision();
    } else if (sListRevision != VmuCardGetRevision()) {
        CardReadDirectory();
        if (VmuCardIsChanged()) {
            return CARD_RETRY;
        }
    }
    return state;
}

/* Checks the card, reads its directory and returns the CARD_* state. */
short CardRefresh(void) {
    do {
        gCardState = CardCheckAndRead();
    } while (gCardState < 0);
    return gCardState;
}

/* Called in each frame of a menu: looks for a change of the card without waiting.
   Returns the CARD_* state. */
short CardPoll(void) {
    if (VmuCardIsChanged() || sListRevision != VmuCardGetRevision()) {
        CardRefresh();
    }
    return gCardState;
}

/* Formats the card if it is unformatted. Returns 0 = done, 1 = failed, -1 = other state. */
int CardFormat(void) {
    if (CardRefresh() != CARD_UNFORMATTED) {
        return -1;
    }
    return VmuCardFormat() != 0;
}

short CardGetFileCount(void) {
    return gCardFileCount;
}

/* 0 when there is no such file */
CardFileEntry *CardGetFileEntry(short index) {
    if (index < 0 || index >= gCardFileCount) {
        return 0;
    }
    return &sCardFiles[index].entry;
}

/* -1 when the card is not ready */
short CardGetFreeBlocks(void) {
    return VmuCardGetFreeBlocks();
}

/* ---- Replays ---- */

/* Reads a whole replay file into sFileBuffer. Returns the size of the replay in bytes, 0 = not a good file. */
static int ReadReplayFile(short index) {
    int blocks = VmuCardReadFile(sCardFiles[index].fileName, 0, sFileBuffer, FILE_BLOCKS_MAX);
    int size = REPLAY_FILE_SIZE(((ReplayFile *)FILE_DATA)->header.length);

    if (blocks < 2 || size > REPLAY_RING_SIZE * 2 || FILE_BLOCKS(CARD_NAME_LENGTH + size) > blocks) {
        return 0;
    }
    return size;
}

/* Renames a replay file: its name in the data, the titles, and the name of the file.
   Returns 0 = done, 1 = failed. */
short CardRenameReplay(u_char *name, short index) {
    u_char newName[CARD_NAME_LENGTH];
    char fileName[VMU_CARD_NAME_LENGTH];
    int other;
    int size;

    if (index >= gCardFileCount || CopyReplayName(newName, name) == 0) {
        return 1;
    }
    other = FindReplay(newName);
    if (other >= 0) {
        return other != index; /* the name that it has already is no error */
    }
    size = ReadReplayFile(index);
    if (size == 0) {
        return 1;
    }
    memcpy(((ReplayFile *)FILE_DATA)->name, newName, CARD_NAME_LENGTH);
    size += CARD_NAME_LENGTH;
    MakeReplayHeader(size);
    MakeFileName(fileName, newName);
    return VmuCardRenameFile(sCardFiles[index].fileName, fileName, sFileBuffer, 2) != 0;
}

/* Writes a replay from the ring buffer to the card. name: codes of the game font,
   index: 0 = newest replay. Returns CARD_SAVE_*, -1 = other error. */
short CardSaveReplay(u_char *name, short index) {
    ReplayFile *file = (ReplayFile *)FILE_DATA;
    u_short *data = (u_short *)&file->header;
    char fileName[VMU_CARD_NAME_LENGTH];
    u_short sum;
    short ringPos;
    int size;
    int count;
    int i;

    if (CardRefresh() != CARD_READY) {
        return -1;
    }
    memset(sFileBuffer, 0, sizeof(sFileBuffer));
    if (CopyReplayName(file->name, name) == 0) {
        return -1;
    }
    size = REPLAY_FILE_SIZE(ReplayGetInfo(index)[REPLAY_INFO_LENGTH]);
    if (size > REPLAY_RING_SIZE * 2) {
        return -1;
    }
    ringPos = ReplayGetIndex(index);
    count = size / 2 - 1;
    sum = 0;
    for (i = 0; i < count; i++) {
        data[i] = i != 0 ? gReplayRing[ringPos] : 0; /* ReplayHeader.next */
        sum += data[i];
        ringPos++;
        if (ringPos >= REPLAY_RING_SIZE) {
            ringPos = 0;
        }
    }
    data[count] = sum;
    size += CARD_NAME_LENGTH;
    MakeReplayHeader(size);
    i = FindReplay(file->name);
    if (i >= 0) {
        memcpy(fileName, sCardFiles[i].fileName, VMU_CARD_NAME_LENGTH);
    } else {
        MakeFileName(fileName, file->name);
    }
    return VmuCardWriteFile(fileName, sFileBuffer, FILE_BLOCKS(size));
}

/* Reads a replay file into gReplayLoadBuffer and checks its checksum. Returns CARD_LOAD_*,
   -1 = other error. */
short CardLoadReplay(short index) {
    int state;
    int size;
    int i;
    short sum;

    state = CardCheck();
    if (state == CARD_NONE) {
        return CARD_LOAD_NO_CARD;
    }
    if (state == CARD_UNFORMATTED) {
        return CARD_LOAD_UNFORMATTED;
    }
    if (state != CARD_READY || index >= gCardFileCount) {
        return -1;
    }
    if (!VmuCardFileExists(sCardFiles[index].fileName)) {
        return CARD_LOAD_NO_FILE;
    }
    size = ReadReplayFile(index);
    if (size == 0) {
        return CARD_LOAD_BAD_DATA;
    }
    memcpy(gReplayLoadBuffer, &((ReplayFile *)FILE_DATA)->header, size);
    for (i = sum = 0; i < size / 2 - 1; i++) {
        sum += gReplayLoadBuffer[i];
    }
    return gReplayLoadBuffer[i] != sum ? CARD_LOAD_BAD_DATA : CARD_LOAD_OK;
}

/* Returns 0 = done, 1 = failed. */
short CardDeleteReplay(short index) {
    if (index < gCardFileCount) {
        return VmuCardDeleteFile(sCardFiles[index].fileName) != 0;
    }
    return 1;
}

/* ---- System file ---- */

static int SumSystemSave(SystemSave *save) {
    u_int *words = (u_int *)save;
    u_int sum = 0;
    int i;

    for (i = 0; i < SYSTEM_SAVE_WORDS; i++) {
        sum += words[i];
    }
    return sum;
}

/* Writes the stage records and the ranking to the system file. Returns CARD_SAVE_*, -1 = other error. */
short CardSaveSystem(void) {
    SystemSave *save = (SystemSave *)FILE_DATA;
#ifdef ENGLISH
    char title[] = ENGLISH_TITLE " System Data";
#else
    char title[PS_HEADER_SYSTEM_LENGTH + 1];
#endif
    int i;

    if (CardCheck() != CARD_READY) {
        return -1;
    }
    memset(sFileBuffer, 0, sizeof(sFileBuffer));
    for (i = 0; i < STAGE_COUNT; i++) {
        save->stages[i].bestMinutes = gStageDefs[i].bestMinutes;
        save->stages[i].bestSeconds = gStageDefs[i].bestSeconds;
        save->stages[i].bestFrames = gStageDefs[i].bestFrames;
        save->stages[i].clearedExits = gStageDefs[i].clearedExits;
        save->stages[i].reserved18 = gStageDefs[i].reserved18;
        save->stages[i].reserved1C = gStageDefs[i].reserved1C;
    }
    for (i = 0; i < RANKING_SIZE; i++) {
        save->ranking[i] = gRanking[i];
    }
    save->checksum = SumSystemSave(save);
#ifndef ENGLISH
    memcpy(title, &gSystemCardHeader[PS_HEADER_TITLE], PS_HEADER_SYSTEM_LENGTH);
    title[PS_HEADER_SYSTEM_LENGTH] = 0;
#endif
    VmuCardMakeHeader(sFileBuffer, FILE_PREFIX " SYSTEM", title, &gSystemCardHeader[PS_HEADER_PALETTE],
                      &gSystemCardHeader[PS_HEADER_ICON], sizeof(SystemSave));
    return VmuCardWriteFile(kSystemFileName, sFileBuffer, FILE_BLOCKS(sizeof(SystemSave)));
}

/* Reads the stage records and the ranking from the system file. Returns CARD_LOAD_*, -1 = other error. */
short CardLoadSystem(void) {
    SystemSave *save = (SystemSave *)FILE_DATA;
    int state;
    int i;

    state = CardCheck();
    if (state == CARD_NONE) {
        return CARD_LOAD_NO_CARD;
    }
    if (state == CARD_UNFORMATTED) {
        return CARD_LOAD_UNFORMATTED;
    }
    if (state != CARD_READY) {
        return -1;
    }
    if (!VmuCardFileExists(kSystemFileName)) {
        return CARD_LOAD_NO_FILE;
    }
    if (VmuCardReadFile(kSystemFileName, 0, sFileBuffer, FILE_BLOCKS_MAX) < FILE_BLOCKS(sizeof(SystemSave))
        || save->checksum != SumSystemSave(save)) {
        return CARD_LOAD_BAD_DATA;
    }
    for (i = 0; i < STAGE_COUNT; i++) {
        gStageDefs[i].bestMinutes = save->stages[i].bestMinutes;
        gStageDefs[i].bestSeconds = save->stages[i].bestSeconds;
        gStageDefs[i].bestFrames = save->stages[i].bestFrames;
        gStageDefs[i].clearedExits = save->stages[i].clearedExits;
        gStageDefs[i].reserved18 = save->stages[i].reserved18;
        gStageDefs[i].reserved1C = save->stages[i].reserved1C;
    }
    for (i = 0; i < RANKING_SIZE; i++) {
        gRanking[i] = save->ranking[i];
    }
    return CARD_LOAD_OK;
}
