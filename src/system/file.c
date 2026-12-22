#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libsnd.h"
#include "psyq/libspu.h"
#include "psyq/strings.h"
#include "game/file.h"
#include "game/main.h"
#include "game/util.h"

int gEnemyArchiveSector;
int gLastFileSize;
int gMapArchiveSector;

/* Loads a file from CD (cached copy first), retrying until it succeeds. */
void *FileLoadPart(char *name, void *dest, int size)
{
    CdlFILE hdr;
    int pad[2];
    unsigned char res[8];
    void *buf;
    short retry;
    int rem;
    int r;
    int n;
    short i;

    buf = FileCacheReclaim(name);
    if (buf != NULL) {
        return buf;
    }
    for (;;) {
        buf = NULL;
        retry = 29;
        do {
            do {
                if (FileFind((CdlFILE *)&hdr, (unsigned char *)name) != NULL) {
                    break;
                }
            } while (--retry > 0);
            gLastFileInfo = hdr;
            if (retry <= 0) break;
            while (CdControl(2, &hdr, 0) == 0) {
            }
            if (retry <= 0) break;
            if (size == 0) {
                size = ((int)hdr.size);
            }
            gLastFileSize = size;
            n = (size + 3) & ~3;
            if (dest != NULL) {
                buf = dest;
            } else {
                buf = FileCacheAlloc(n + 4, name);
                if (buf == NULL) {
                    FatalError();
                }
            }
            rem = size % 2048;
            if (size >= 0x800) {
                while (CdRead(size / 2048, buf, 0x80) == 0) {
                }
                if (retry <= 0) break;
                while ((r = CdReadSync(0, res)) > 0) {
                }
                if (r == -1) {
                    retry = 0;
                    break;
                }
            }
            if (rem > 0) {
                if (size >= 0x800) {
                    CdIntToPos(CdPosToInt(&hdr) + size / 2048, &hdr);
                    while (CdControl(2, &hdr, 0) == 0) {
                    }
                    if (retry <= 0) break;
                }
                while (CdRead(1, gSectorBuffer, 0x80) == 0) {
                }
                if (retry <= 0) break;
                while ((r = CdReadSync(1, res)) > 0) {
                }
                if (r == -1) {
                    retry = 0;
                    break;
                }
                bcopy(gSectorBuffer, (char *)buf + (size - rem), rem + 1);
            }
        } while (0);
        if (retry > 0) {
            break;
        }
        if (buf != NULL && dest == NULL) {
            for (i = 0; i < 32; i++) {
                if (gFileCacheStates[i] == 1 && gFileCacheBuffers[i] == buf) {
                    break;
                }
            }
            if (i < 32) {
                gFileCacheStates[i] = 0;
            }
            HeapFree(buf);
        }
    }
    return buf;
}

static inline int FileCacheEvictInline2(void)
{
    short i;

    for (i = 31; i >= 0; i--) {
        if (gFileCacheStates[i] == 2) {
            break;
        }
    }
    if (i >= 0) {
        gFileCacheStates[i] = 0;
        HeapFree(gFileCacheBuffers[i]);
        return 0;
    }
    return 1;
}

/* Loads a VAB body from CD into SPU RAM through a 128KB bounce buffer. */
short SoundLoadVabBody(char *name, void *vh)
{
    CdlFILE hdr;
    int pad[2];
    unsigned char res[8];
    void *buf;
    int spu;
    short vab;
    short retry;
    int size;
    int pos;
    int chunk;
    int r;

    while ((buf = HeapAlloc(0x20000)) == NULL) {
        if (FileCacheEvictInline2() != 0) {
            FatalError();
        }
    }
    for (;;) {
        vab = -1;
        spu = -1;
        retry = 29;
        do {
            if (FileFind((CdlFILE *)&hdr, (unsigned char *)name) != NULL) {
                break;
            }
        } while (--retry > 0);
        gLastFileInfo = hdr;
        if (retry > 0) {
            while (--retry > 0) {
                if (CdControl(2, &hdr, 0) != 0) {
                    break;
                }
            }
            if (retry > 0) {
                size = ((int)hdr.size);
                spu = SpuMalloc(size);
                if (spu == -1) {
                    FatalError();
                }
                vab = SsVabOpenHeadSticky(vh, -1, spu);
                if (vab == -1) {
                    FatalError();
                }
                for (pos = 0; pos < size; pos += chunk) {
                    if (pos + 0x20000 > size) {
                        chunk = size - pos;
                    } else {
                        chunk = 0x20000;
                    }
                    while (CdRead(0x40, buf, 0x80) == 0) {
                        if (--retry > 0) {
                            break;
                        }
                    }
                    if (retry <= 0) {
                        break;
                    }
                    while ((r = CdReadSync(1, res)) > 0) {
                    }
                    if (r == -1) {
                        retry = 0;
                        break;
                    }
                    CdIntToPos(CdPosToInt(&hdr) + 0x40, &hdr);
                    while (--retry > 0) {
                        if (CdControl(2, &hdr, 0) != 0) {
                            break;
                        }
                    }
                    if (retry <= 0) {
                        break;
                    }
                    r = SsVabTransBodyPartly(buf, chunk, vab);
                    SsVabTransCompleted(1);
                    if (r == -1) {
                        FatalError();
                    }
                    if (r != -2) {
                        break;
                    }
                }
                if (retry > 0) {
                    break;
                }
            }
        }
        if (spu != -1) {
            SpuFree(spu);
        }
        if (vab >= 0) {
            SsVabClose(vab);
        }
    }
    HeapFree(buf);
    return vab;
}

short FileCacheEvict(void)
{
    short i;

    for (i = 31; i >= 0; i--) {
        if (gFileCacheStates[i] == 2) {
            break;
        }
    }
    if (i >= 0) {
        gFileCacheStates[i] = 0;
        HeapFree(gFileCacheBuffers[i]);
        return 0;
    }
    return 1;
}

void *FileLoad(char *name, void *dest)
{
    return FileLoadPart(name, dest, 0);
}

void FileRelease(void *p)
{
    short i;

    if (p == NULL) {
        return;
    }
    if ((unsigned int)p <= 0x801FFFFF) {
        for (i = 0; i < 32; i++) {
            if (gFileCacheStates[i] == 1 && gFileCacheBuffers[i] == p) {
                break;
            }
        }
        if (i < 32) {
            gFileCacheStates[i] = 2;
        } else {
            HeapFree(p);
        }
    }
}

CdlFILE *FileFind(CdlFILE *hdr, unsigned char *name)
{
    if (strncmp(name, kMapNamePrefix, 3) == 0) {
        hdr->name[0] = 0;
        hdr->size = gMapFileSizes[name[3]];
        CdIntToPos(gMapArchiveSector + gMapFileSectors[name[3]], hdr);
    } else if (strncmp(name, kEnemyNamePrefix, 4) != 0) {
        return (CdlFILE *)CdSearchFile(hdr, name);
    } else {
        hdr->name[0] = 0;
        hdr->size = gEnemyFileSizes[name[4]];
        CdIntToPos(gEnemyArchiveSector + gEnemyFileSectors[name[4]], hdr);
    }
    return hdr;
}

void FileCacheClear(void)
{
    short i;

    for (i = 0; i < 32; i++) {
        gFileCacheStates[i] = 0;
    }
}

void FileCacheDiscard(void *p)
{
    short i;

    for (i = 0; i < 32; i++) {
        if (gFileCacheStates[i] == 1 && gFileCacheBuffers[i] == p) {
            break;
        }
    }
    if (i < 32) {
        gFileCacheStates[i] = 0;
    }
    HeapFree(p);
}

void FileCacheRelease(void *p)
{
    short i;

    for (i = 0; i < 32; i++) {
        if (gFileCacheStates[i] == 1 && gFileCacheBuffers[i] == p) {
            break;
        }
    }
    if (i < 32) {
        gFileCacheStates[i] = 2;
    } else {
        HeapFree(p);
    }
}

int FileGetLastSize(void)
{
    return gLastFileSize;
}
