#include "common.h"
#include "psyq/kernel.h"
#include "psyq/libapi.h"
#include "psyq/strings.h"
#include "game/ranking.h"
#include "game/replay.h"
#include "game/save.h"
#include "game/stage.h"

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

extern char kCardFilePrefix[];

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

char kCardWildcard[8];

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
    CardReplaySector hdr;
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
                    gCardFiles[n].name[i] = CardAsciiToGameInline(c);
                }
                for (; i < 8; i++) {
                    gCardFiles[n].name[i] = 0;
                }
                gCardFiles[n].size = de.size;
                gCardFiles[n].blocks = (de.size + 0x1FFF) / 0x2000;
                if (n >= 15) {
                    break;
                }
                n++;
            }
        } while (nextfile(&de) == &de);
    }
    for (i = 0; i < n; i++) {
        gCardFiles[i].stage = 0;
        gCardFiles[i].result = 0;
        fd = open(CardMakeFileName(gCardFiles[i].name, -1), 1);
        if (fd != -1) {
            if (lseek(fd, 0x100, 0) != -1 && read(fd, &hdr, 0x80) == 0x80) {
                gCardFiles[i].stage = hdr.header.stage;
                gCardFiles[i].result = (hdr.header.flags >> 8) & 3;
                gCardFileEscaped[i] = hdr.header.flags & 0x400;
            }
            close(fd);
        }
        if (gCardFileEscaped[i] != 0) {
            q = gCardFiles[i].name;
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
    p = CardMakeFileName(gCardFiles[slot].name, gCardFileEscaped[slot]);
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

static inline CardFileEntry *CardGetFileEntryInline(short i)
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
    if (slot >= gCardFileCount || !(p = CardMakeFileName(CardGetFileEntryInline(slot)->name, gCardFileEscaped[slot]))) {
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
    SystemSave save;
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
        save.stages[i].bestMinutes = gStageDefs[i].bestMinutes;
        save.stages[i].bestSeconds = gStageDefs[i].bestSeconds;
        save.stages[i].bestFrames = gStageDefs[i].bestFrames;
        save.stages[i].clearedExits = gStageDefs[i].clearedExits;
        save.stages[i].reserved18 = gStageDefs[i].reserved18;
        save.stages[i].reserved1C = gStageDefs[i].reserved1C;
        save.stages[i].unkC = 0;
        save.stages[i].unkE = 0;
        save.stages[i].unk10 = 0;
    }
    for (i = 0; i < 5; i++) {
        save.ranking[i] = gRanking[i];
    }
    for (i = 0; i < 4; i++) {
        save.unk53C[i] = 0;
    }
    w = (int *)&save;
    sum = 0;
    for (i = 0; i < 0x153; i++) {
        sum += w[i];
    }
    save.checksum = sum;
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
    SystemSave save;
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
    if (save.checksum != sum) {
        return 4;
    }
    for (i = 0; i < 0x40; i++) {
        gStageDefs[i].bestMinutes = save.stages[i].bestMinutes;
        gStageDefs[i].bestSeconds = save.stages[i].bestSeconds;
        gStageDefs[i].bestFrames = save.stages[i].bestFrames;
        gStageDefs[i].clearedExits = save.stages[i].clearedExits;
        gStageDefs[i].reserved18 = save.stages[i].reserved18;
        gStageDefs[i].reserved1C = save.stages[i].reserved1C;
    }
    for (i = 0; i < 5; i++) {
        gRanking[i] = save.ranking[i];
    }
    return 0;
}

short CardGetFileCount(void)
{
    return gCardFileCount;
}

CardFileEntry *CardGetFileEntry(short i)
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

short CardDeleteReplay(short i)
{
    int r;

    if (i < gCardFileCount) {
        r = CardMakeFileName(gCardFiles[i].name, gCardFileEscaped[i]);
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

