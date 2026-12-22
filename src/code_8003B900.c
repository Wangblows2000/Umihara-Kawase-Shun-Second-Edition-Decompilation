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

void CardReadDirectory(void)
{
    struct DIRENTRY de;
    CardHdr hdr;
    short blocks;
    short n;
    short i;
    unsigned char c;
    unsigned char *q;
    int mask;
    int j;
    int fd;

    blocks = 0;
    n = 0;
    if (firstfile(kCardWildcard, &de) == &de) {
        do {
            blocks += (de.size + 0x1FFF) / 0x2000;
            if (strncmp(de.name, "BISLPS-00643", 12) == 0 && strcmp(de.name, "BISLPS-00643") != 0) {
                for (i = 0; i < 8; i++) {
                    c = de.name[12 + i];
                    if (c < 0x20) {
                        break;
                    }
                    gCardFiles[n].unk8[i] = CardAsciiToGameInline(c);
                }
                for (; i < 8; i++) {
                    gCardFiles[n].unk8[i] = 0;
                }
                gCardFiles[n].unk2 = de.size;
                gCardFiles[n].unk6 = (de.size + 0x1FFF) / 0x2000;
                if (n >= 15) {
                    break;
                }
                n++;
            }
        } while (nextfile(&de) == &de);
    }
    for (i = 0; i < n; i++) {
        gCardFiles[i].unk0 = 0;
        gCardFiles[i].unk4 = 0;
        fd = open(CardMakeFileName(gCardFiles[i].unk8, -1), 1);
        if (fd != -1) {
            if (lseek(fd, 0x100, 0) != -1 && read(fd, &hdr, 0x80) == 0x80) {
                gCardFiles[i].unk0 = hdr.unk4;
                gCardFiles[i].unk4 = (hdr.unk6 >> 8) & 3;
                gCardFileEscaped[i] = hdr.unk6 & 0x400;
            }
            close(fd);
        }
        if (gCardFileEscaped[i] != 0) {
            q = gCardFiles[i].unk8;
            if ((unsigned char)(q[6] - 0x10) < 8 && (c = q[7]) >= 0x10 && c < 0x18) {
                mask = ((q[6] - 0x10) << 3) + (c - 0x10);
                for (j = 0; j < 6; j++) {
                    if (mask & 0x20) {
                        if (q[j] == 0x62) {
                            q[j] = 0x4F;
                        }
                        if (q[j] == 0x59) {
                            q[j] = 0x5A;
                        }
                    }
                    mask <<= 1;
                }
                q[6] = q[7] = q[8] = 0;
            }
        }
    }
    gCardUsedBlocks = blocks;
    gCardFileCount = n;
}

int CardCheck(void)
{
    short r;
    short first;

    CardClearSwEventsInline();
    _card_info(0);
    r = CardWaitSwEventInline();
    gCardInfoResult = r;
    CardClearHwEventsInline();
    _card_clear(0);
    CardWaitHwEventInline();
    CardClearSwEventsInline();
    _card_load(0);
    r = CardWaitSwEventInline();
    first = r;
    if (first == 0) {
        return 0;
    }
    CardClearSwEventsInline();
    _card_info(0);
    r = CardWaitSwEventInline();
    CardClearHwEventsInline();
    _card_clear(0);
    CardWaitHwEventInline();
    CardClearSwEventsInline();
    _card_load(0);
    r = CardWaitSwEventInline();
    if (r != first) {
        return -1;
    }
    switch (r) {
    case 1:
    default:
        return 2;
    case 2:
        return 1;
    case 3:
        return 4;
    }
}

int CardCheckAndRead(void)
{
    short r;
    short first;

    CardClearSwEventsInline();
    _card_info(0);
    r = CardWaitSwEventInline();
    gCardInfoResult = r;
    CardClearHwEventsInline();
    _card_clear(0);
    CardWaitHwEventInline();
    CardClearSwEventsInline();
    _card_load(0);
    r = CardWaitSwEventInline();
    gCardFileCount = 0;
    first = r;
    if (first == 0) {
        CardReadDirectory();
        return 0;
    }
    CardClearSwEventsInline();
    _card_info(0);
    r = CardWaitSwEventInline();
    CardClearHwEventsInline();
    _card_clear(0);
    CardWaitHwEventInline();
    CardClearSwEventsInline();
    _card_load(0);
    r = CardWaitSwEventInline();
    if (r != first) {
        return -1;
    }
switch (r) {
    case 1:
    default:
        return 2;
    case 2:
        return 1;
    case 3:
        return 4;
    }
}

short CardPoll(void)
{
    short r;

    if (!gCardRequestPending) {
        TestEvent(gCardSwEventDone);
        TestEvent(gCardSwEventError);
        TestEvent(gCardSwEventTimeout);
        TestEvent(gCardSwEventNew);
        _card_info(0);
        gCardRequestPending = 1;
    }
    if (TestEvent(gCardSwEventDone) == 1) {
        if (!gCardJustFormatted) {
            r = 0;
            goto end;
        }
    } else if (TestEvent(gCardSwEventError) == 1) {
        r = 1;
        goto end;
    } else if (TestEvent(gCardSwEventTimeout) == 1) {
        r = 2;
        goto end;
    } else if (TestEvent(gCardSwEventNew) != 1) {
        r = -1;
        goto end;
    }
    gCardJustFormatted = 0;
    r = 3;
end:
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

int CardFormat(void)
{
    short r;
    int t;

    if (gCardRequestPending) {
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
    }
    gCardRequestPending = 0;
    do {
        gCardState = CardCheckAndRead();
    } while (gCardState < 0);
    if (gCardState == 4) {
        t = _card_format(0);
        gCardJustFormatted = 1;
        t = t != 1;
    } else {
        t = -1;
    }
    return t;
}

/* Renames a save file on the card and rewrites the title in its header, with
 * a new checksum. Every failure after the open leaves through `break`, so
 * the file is always closed. The one-trip do/while (0) is inferred from the
 * register allocation: size, flag, i and the title index get the target
 * registers only with one more loop level around this code. */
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

short CardRenameReplay(unsigned char *name, short slot)
{
    unsigned char buf[0x100];
    short ret;
    char *p;
    int fd;
    int i;
    int c;
    int size;
    int off;
    int n;
    int len;
    int flag;
    u16 sum;
    u16 *w;
    int j;
    int k;

    if (slot >= gCardFileCount) {
        return 1;
    }
    p = CardMakeFileName(name, 1);
    if (p == 0) {
        return 1;
    }
    strcpy(gCardNewFileName, p);
    p = CardMakeFileName(gCardFiles[slot].unk8, gCardFileEscaped[slot]);
    if (p == 0) {
        return 1;
    }
    ret = rename(p, gCardNewFileName) != 1;
    if (ret) {
        return ret;
    }
    fd = open(gCardNewFileName, 3);
    if (fd == -1) {
        return 1;
    }
    ret = 1;
    do {
        if (read(fd, buf, 0x100) != 0x100) {
            break;
        }
        for (i = 0; i < 8; i++) {
            c = CardGameToAsciiInline(name[i]);
            if (c < 0x20) {
                break;
            }
            buf[0x24 + i * 2] = kAsciiToSjis[c - 0x20][0];
            buf[0x25 + i * 2] = kAsciiToSjis[c - 0x20][1];
        }
        for (; i < 8; i++) {
            buf[0x24 + i * 2] = kAsciiToSjis[0][0];
            buf[0x25 + i * 2] = kAsciiToSjis[0][1];
        }
        if (lseek(fd, 0, 0) == -1) {
            break;
        }
        if (write(fd, buf, 0x100) != 0x100) {
            break;
        }
            size = 0x80;
            sum = 0;
            off = 0;
            do {
                n = size - off;
                flag = 0;
                if (n >= 0x100) {
                    n = 0x100;
                }
                len = (n + 0x7F) & ~0x7F;
                if (lseek(fd, off + 0x100, 0) == -1) {
                    break;
                }
                if (read(fd, buf, len) != len) {
                    break;
                }
                if (off == 0) {
                    size = ((short *)buf)[1] * 2 + 2;
                    ((u16 *)buf)[3] |= 0x400;
                    if (size < n) {
                        n = size;
                    }
                    flag = 1;
                }
                for (j = 0; j < n / 2; j++) {
                    if (off + j * 2 >= size - 2) {
                        ((u16 *)buf)[j] = sum;
                        flag = 1;
                    } else {
                        sum += ((u16 *)buf)[j];
                    }
                }
                if (flag) {
                    len = (n + 0x7F) & ~0x7F;
                    if (lseek(fd, off + 0x100, 0) == -1) {
                        break;
                    }
                    if (write(fd, buf, len) != len) {
                        break;
                    }
                }
                off += n;
            } while (off < size);
            if (off >= size) {
                ret = 0;
            }
    } while (0);
    close(fd);
    return ret;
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

short CardSaveReplay(unsigned char *name, short slot)
{
    u16 buf[0x100];
    short r;
    short i;
    short j;
    short k;
    unsigned char c;
    char *p;
    int fd;
    int fd0;
    u32 size;
    u32 blocks;
    u32 off;
    u32 n;
    u32 idx;
    u16 sum;
    short err;

    if (gCardRequestPending) {
        CardWaitSwEventInline();
    }
    do {
        r = CardCheck();
    } while (r < 0);
    if (r != 0) {
        return -1;
    }
    p = (char *)CardMakeFileName(name, 1);
    if (p == 0) {
        return -1;
    }
    size = ReplayGetInfo(slot)[1] * 2 + 2;
    blocks = (size + 0x20FF) >> 13;
    fd = open(p, 2);
    fd0 = fd;
    if (fd == -1) {
        fd = open(p, (blocks << 16) | 0x200);
        if (fd == fd0) {
            return 1;
        }
        close(fd);
        fd = open(p, 2);
        if (fd == fd0) {
            return -1;
        }
    }
    for (i = 0; i < 8; i++) {
        c = CardGameToAsciiInline2(name[i]);
        if (c < 0x20) {
            break;
        }
        gReplayCardHeader[0x24 + i * 2] = kAsciiToSjis[c - 0x20][0];
        gReplayCardHeader[0x25 + i * 2] = kAsciiToSjis[c - 0x20][1];
    }
    for (; i < 8; i++) {
        gReplayCardHeader[0x24 + i * 2] = kAsciiToSjis[0][0];
        gReplayCardHeader[0x25 + i * 2] = kAsciiToSjis[0][1];
    }
    sum = 0;
    err = 1;
    k = ReplayGetIndex(slot);
    if (write(fd, gReplayCardHeader, 0x100) == 0x100) {
        for (off = 0; off < size; off += n) {
            n = size - off;
            if (n > 0x200) {
                n = 0x200;
            }
            for (j = 0; j < (int)(n / 2); j++) {
                idx = off + j * 2;
                if (idx != 0) {
                    buf[j] = gReplayRing[k];
                    if (idx == 6) {
                        buf[j] |= 0x400;
                    }
                } else {
                    buf[j] = 0;
                }
                if (off + j * 2 >= size - 2) {
                    buf[j] = sum;
                } else {
                    sum += buf[j];
                }
                k++;
                if (k >= 0x1000) {
                    k = 0;
                }
            }
            n = (n + 0x7F) & ~0x7F;
            if (write(fd, buf, n) != n) {
                break;
            }
        }
        if (off >= size) {
            err = 0;
        }
    }
    if (close(fd) == -1) {
        err = 1;
    }
    if (err) {
        return -1;
    }
    return 0;
}

/* Checks a save file: reads its size, then its data, and compares the
 * checksum stored in the last halfword. Returns 0 (good), 4 (bad) or the card
 * status.
 * - The bound is `size / 2 - 1`: size is even, so combine drops the sign-bit
 *   add; its leftover `use` gives the 8 spare frame bytes.
 * - `if (size <= 0) len = 0;` never matters (len is set again before it is
 *   read). Its presence is inferred: 2*x is live in two basic blocks in the
 *   target although no branch is left between them, which is what a removed
 *   `if` with a dead store leaves behind. The exact wording is not known.
 * - `for (i = sum = 0; ...)`: the first test is against r, known 0. */
extern short gReplayLoadBuffer[];
int lseek();

static inline Unk800B5190 *CardGetFileEntryInline(short i)
{
    return &gCardFiles[i];
}

short CardLoadReplay(short slot)
{
    short r;
    short n;
    int size;
    short i;
    short sum;
    short err;
    int len;
    int p;
    int fd;

    if (gCardRequestPending) {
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
    }
    do {
        r = CardCheck();
    } while (r < 0);
    if (r == 1) {
        return 1;
    }
    if (r == 4) {
        return 2;
    }
    if (r != 0) {
        return -1;
    }
    if (slot >= gCardFileCount || !(p = CardMakeFileName(CardGetFileEntryInline(slot)->unk8, gCardFileEscaped[slot]))) {
        return -1;
    }
    fd = open(p, 1);
    err = -1;
    if (fd == -1) {
        return 3;
    }
    if (lseek(fd, 0x100, 0) != -1 && read(fd, gReplayLoadBuffer, 0x80) == 0x80) {
        n = gReplayLoadBuffer[1] * 2 + 2;
        size = n;
        if (size <= 0) {
            len = 0;
        }
        if (n > 0 && n <= 0x2000) {
            if (size > 0x80) {
                len = (size - 1) & 0xFFFF80;
                if (read(fd, &gReplayLoadBuffer[0x40], len) != len) {
                    goto close;
                }
            }
            for (i = sum = 0; i < size / 2 - 1; i++) {
                sum += gReplayLoadBuffer[i];
            }
            err = (gReplayLoadBuffer[i] != sum) ? 4 : 0;
        }
    }
close:
    if (close(fd) == -1) {
        err = -1;
    }
    return err ? 4 : 0;
}

short CardSaveSystem(void)
{
    SaveData save;
    short r;
    short i;
    int sum;
    int *w;
    int fd;
    int fd0;
    short err;

    do {
        r = CardCheck();
    } while (r < 0);
    if (r != 0) {
        return -1;
    }
    for (i = 0; i < 0x40; i++) {
        save.stage[i].unk0[0] = gStageDefs[i].unk14[0];
        save.stage[i].unk0[1] = gStageDefs[i].unk14[1];
        save.stage[i].unk0[2] = gStageDefs[i].unk14[2];
        save.stage[i].unk0[3] = gStageDefs[i].unk14[3];
        save.stage[i].unk4 = gStageDefs[i].unk18;
        save.stage[i].unk8 = gStageDefs[i].unk1C;
        save.stage[i].unkC = 0;
        save.stage[i].unkE = 0;
        save.stage[i].unk10 = 0;
    }
    for (i = 0; i < 5; i++) {
        save.rec[i] = gRanking[i];
    }
    for (i = 0; i < 4; i++) {
        save.unk53C[i] = 0;
    }
    w = (int *)&save;
    sum = 0;
    for (i = 0; i < 0x153; i++) {
        sum += w[i];
    }
    save.sum = sum;
    gSystemCardHeader[3] = 1;
    fd = open(kCardFilePrefix, 2);
    fd0 = fd;
    if (fd == -1) {
        fd = open(kCardFilePrefix, 0x10200);
        if (fd == fd0) {
            return 1;
        }
        close(fd);
        fd = open(kCardFilePrefix, 2);
        if (fd == fd0) {
            return -1;
        }
    }
    err = 1;
    if (write(fd, gSystemCardHeader, 0x100) == 0x100) {
        if (write(fd, &save, 0x580) != 0x580) {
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
    return 0;
}

short CardLoadSystem(void)
{
    SaveData save;
    unsigned char hdr[0x100];
    short r;
    int fd;
    short err;
    short i;
    int sum;
    int *w;

    do {
        r = CardCheck();
    } while (r < 0);
    if (r == 1) {
        return 1;
    }
    if (r == 4) {
        return 2;
    }
    if (r != 0) {
        return -1;
    }
    fd = open(kCardFilePrefix, 1);
    if (fd == -1) {
        return 3;
    }
    err = 4;
    if (read(fd, hdr, 0x100) == 0x100 && hdr[3] == 1) {
        if (read(fd, &save, 0x580) != 0x580) {
            err = 4;
        } else {
            err = 0;
        }
    }
    if (close(fd) == -1) {
        err = 4;
    }
    if (err) {
        return err;
    }
    w = (int *)&save;
    sum = 0;
    for (i = 0; i < 0x153; i++) {
        sum += w[i];
    }
    if (save.sum != sum) {
        return 4;
    }
    for (i = 0; i < 0x40; i++) {
        gStageDefs[i].unk14[0] = save.stage[i].unk0[0];
        gStageDefs[i].unk14[1] = save.stage[i].unk0[1];
        gStageDefs[i].unk14[2] = save.stage[i].unk0[2];
        gStageDefs[i].unk14[3] = save.stage[i].unk0[3];
        gStageDefs[i].unk18 = save.stage[i].unk4;
        gStageDefs[i].unk1C = save.stage[i].unk8;
    }
    for (i = 0; i < 5; i++) {
        gRanking[i] = save.rec[i];
    }
    return 0;
}

short CardGetFileCount(void)
{
    return gCardFileCount;
}

Unk800B5190 *CardGetFileEntry(short i)
{
    if (i < 0 || i >= gCardFileCount) {
        return 0;
    }
    return &gCardFiles[i];
}

short CardRefresh(void)
{
    gCardRequestPending = 0;
    do {
        gCardState = CardCheckAndRead();
    } while (gCardState < 0);
    return gCardState;
}

short CardGetFreeBlocks(void)
{
    if (!gCardState) {
        return 15 - gCardUsedBlocks;
    }
    return -1;
}

int CardDeleteReplay(short i)
{
    int r;

    if (i < gCardFileCount) {
        r = CardMakeFileName(gCardFiles[i].unk8, gCardFileEscaped[i]);
        if (r) {
            return erase(r) != 1;
        }
    }
    return 1;
}

short CardTestSwEvent(void)
{
    if (TestEvent(gCardSwEventDone) == 1) {
        if (!gCardJustFormatted) {
            return 0;
        }
    } else if (TestEvent(gCardSwEventError) == 1) {
        return 1;
    } else if (TestEvent(gCardSwEventTimeout) == 1) {
        return 2;
    } else if (TestEvent(gCardSwEventNew) != 1) {
        return -1;
    }
    gCardJustFormatted = 0;
    return 3;
}

short CardWaitSwEvent(void)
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

void CardClearSwEvents(void)
{
    TestEvent(gCardSwEventDone);
    TestEvent(gCardSwEventError);
    TestEvent(gCardSwEventTimeout);
    TestEvent(gCardSwEventNew);
}

int CardWaitHwEvent(void)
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

void CardClearHwEvents(void)
{
    TestEvent(gCardHwEventDone);
    TestEvent(gCardHwEventError);
    TestEvent(gCardHwEventTimeout);
    TestEvent(gCardHwEventNew);
}

unsigned char CardGameToAscii(unsigned char c)
{
    short i;

    for (i = 0; i < 0x5F; i++) {
        if (kAsciiToGameChar[i] == c) {
            return i + 0x20;
        }
    }
    return 0;
}

unsigned char CardAsciiToGame(unsigned char c)
{
    if ((unsigned char)(c - 0x20) >= 0x5F) {
        return 0;
    }
    return kAsciiToGameChar[c - 0x20];
}

void CardWaitPending(void)
{
    short r;

    if (gCardRequestPending) {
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
    }
}

extern u16 gReplayRing[]; /* 0x1000-entry ring buffer */
extern short gStageIndex;
extern u16 gStageRunFlags;
u16 gReplayFirst;

/* ring-buffer element with index wrapped into 0..0xFFF; a statement
 * expression gives each use its own short temp (an inline function or a
 * function-wide temp allocate differently) */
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
