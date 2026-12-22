/* Loading of files from the CD, with the cache of file_cache.c, and of sound
   banks into the sound memory. */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libsnd.h"
#include "psyq/libspu.h"
#include "psyq/strings.h"
#include "game/file.h"
#include "game/main.h"
#include "game/util.h"

/* Defined here: reached through $gp */
int gEnemyArchiveSector;
int gLastFileSize;
int gMapArchiveSector;

/* tries to find a file and to start the drive before everything is repeated */
#define CD_RETRIES 29

/* Loads the first `size` bytes of a file (0 = all) to dest, or into a new cache
   block if dest is NULL, and returns the buffer. A released copy in the cache is
   used instead if there is one. Repeats everything until it succeeds. */
void *FileLoadPart(const char *name, void *dest, int size) {
    CdlFILE info;
    int unused[2]; /* never used, but part of the stack frame */
    u_char result[8];
    void *buffer;
    short retries;
    int rest;
    int state;
    int blockSize;
    short i;

    buffer = FileCacheReclaim(name);
    if (buffer != NULL) {
        return buffer;
    }
    for (;;) {
        buffer = NULL;
        retries = CD_RETRIES;
        do { /* runs once, left with break after an error */
            do {
                if (FileFind(&info, name) != NULL) {
                    break;
                }
            } while (--retries > 0);
            gLastFileInfo = info;
            if (retries <= 0) {
                break;
            }
            while (CdControl(CdlSetloc, &info.pos, NULL) == 0) {
            }
            if (retries <= 0) {
                break;
            }
            if (size == 0) {
                size = info.size;
            }
            gLastFileSize = size;
            blockSize = (size + 3) & ~3;
            if (dest != NULL) {
                buffer = dest;
            } else {
                buffer = FileCacheAlloc(blockSize + 4, name);
                if (buffer == NULL) {
                    FatalError();
                }
            }
            rest = size % CD_SECTOR_SIZE;
            if (size >= CD_SECTOR_SIZE) {
                while (CdRead(size / CD_SECTOR_SIZE, buffer, CdlModeSpeed) == 0) {
                }
                if (retries <= 0) {
                    break;
                }
                while ((state = CdReadSync(0, result)) > 0) {
                }
                if (state == -1) {
                    retries = 0;
                    break;
                }
            }
            if (rest > 0) {
                /* the last sector goes through gSectorBuffer */
                if (size >= CD_SECTOR_SIZE) {
                    CdIntToPos(CdPosToInt(&info.pos) + size / CD_SECTOR_SIZE, &info.pos);
                    while (CdControl(CdlSetloc, &info.pos, NULL) == 0) {
                    }
                    if (retries <= 0) {
                        break;
                    }
                }
                while (CdRead(1, gSectorBuffer, CdlModeSpeed) == 0) {
                }
                if (retries <= 0) {
                    break;
                }
                while ((state = CdReadSync(1, result)) > 0) {
                }
                if (state == -1) {
                    retries = 0;
                    break;
                }
                bcopy(gSectorBuffer, (char *)buffer + (size - rest), rest + 1);
            }
        } while (0);
        if (retries > 0) {
            break;
        }
        if (buffer != NULL && dest == NULL) {
            for (i = 0; i < FILE_CACHE_SLOTS; i++) {
                if (gFileCacheStates[i] == FILE_CACHE_USED && gFileCacheBuffers[i] == buffer) {
                    break;
                }
            }
            if (i < FILE_CACHE_SLOTS) {
                gFileCacheStates[i] = FILE_CACHE_FREE;
            }
            HeapFree(buffer);
        }
    }
    return buffer;
}

#define VAB_CHUNK_SIZE 0x20000

/* Opens the sound bank with the header vabHeader and streams its body from the
   file into the sound memory through a buffer of 128 KB. Returns the number of
   the bank. Repeats everything until it succeeds. */
short SoundLoadVabBody(const char *name, void *vabHeader) {
    CdlFILE info;
    int unused[2]; /* never used, but part of the stack frame */
    u_char result[8];
    void *buffer;
    int spuAddress;
    short vab;
    short retries;
    int size;
    int pos;
    int chunkSize;
    int state;

    while ((buffer = HeapAlloc(VAB_CHUNK_SIZE)) == NULL) {
        if (FileCacheEvictInline() != 0) {
            FatalError();
        }
    }
    for (;;) {
        vab = -1;
        spuAddress = -1;
        retries = CD_RETRIES;
        do {
            if (FileFind(&info, name) != NULL) {
                break;
            }
        } while (--retries > 0);
        gLastFileInfo = info;
        if (retries > 0) {
            while (--retries > 0) {
                if (CdControl(CdlSetloc, &info.pos, NULL) != 0) {
                    break;
                }
            }
            if (retries > 0) {
                size = info.size;
                spuAddress = SpuMalloc(size);
                if (spuAddress == -1) {
                    FatalError();
                }
                vab = SsVabOpenHeadSticky(vabHeader, -1, spuAddress);
                if (vab == -1) {
                    FatalError();
                }
                for (pos = 0; pos < size; pos += chunkSize) {
                    if (pos + VAB_CHUNK_SIZE > size) {
                        chunkSize = size - pos;
                    } else {
                        chunkSize = VAB_CHUNK_SIZE;
                    }
                    /* the test is the wrong way round: after a failure it goes on without a new try */
                    while (CdRead(VAB_CHUNK_SIZE / CD_SECTOR_SIZE, buffer, CdlModeSpeed) == 0) {
                        if (--retries > 0) {
                            break;
                        }
                    }
                    if (retries <= 0) {
                        break;
                    }
                    while ((state = CdReadSync(1, result)) > 0) {
                    }
                    if (state == -1) {
                        retries = 0;
                        break;
                    }
                    CdIntToPos(CdPosToInt(&info.pos) + VAB_CHUNK_SIZE / CD_SECTOR_SIZE, &info.pos);
                    while (--retries > 0) {
                        if (CdControl(CdlSetloc, &info.pos, NULL) != 0) {
                            break;
                        }
                    }
                    if (retries <= 0) {
                        break;
                    }
                    state = SsVabTransBodyPartly(buffer, chunkSize, vab);
                    SsVabTransCompleted(1);
                    if (state == -1) {
                        FatalError();
                    }
                    if (state != -2) { /* -2: more data wanted */
                        break;
                    }
                }
                if (retries > 0) {
                    break;
                }
            }
        }
        if (spuAddress != -1) {
            SpuFree(spuAddress);
        }
        if (vab >= 0) {
            SsVabClose(vab);
        }
    }
    HeapFree(buffer);
    return vab;
}

/* Frees the released file that was used longest ago. Returns 0, or 1 if there is
   none. */
short FileCacheEvict(void) {
    short i;

    for (i = FILE_CACHE_SLOTS - 1; i >= 0; i--) {
        if (gFileCacheStates[i] == FILE_CACHE_RELEASED) {
            break;
        }
    }
    if (i >= 0) {
        gFileCacheStates[i] = FILE_CACHE_FREE;
        HeapFree(gFileCacheBuffers[i]);
        return 0;
    }
    return 1;
}

/* Loads a whole file, see FileLoadPart. */
void *FileLoad(const char *name, void *dest) {
    return FileLoadPart(name, dest, 0);
}

/* Gives back a buffer of FileLoad: a file in the cache stays there until its
   memory is needed, another heap block is freed. Ignores NULL and addresses that
   are not in the main memory. */
void FileRelease(void *ptr) {
    short i;

    if (ptr == NULL) {
        return;
    }
    if ((u_int)ptr <= 0x801FFFFF) {
        for (i = 0; i < FILE_CACHE_SLOTS; i++) {
            if (gFileCacheStates[i] == FILE_CACHE_USED && gFileCacheBuffers[i] == ptr) {
                break;
            }
        }
        if (i < FILE_CACHE_SLOTS) {
            gFileCacheStates[i] = FILE_CACHE_RELEASED;
        } else {
            HeapFree(ptr);
        }
    }
}

/* Fills info with the position and size of a file. The names "MAP" and "TEKI"
   with one more character n stand for part n of U3MAP.BIN and U3TEKI.BIN, others
   are searched on the CD. Returns info, or NULL if there is no such file. */
CdlFILE *FileFind(CdlFILE *info, const u_char *name) {
    if (strncmp(name, kMapNamePrefix, 3) == 0) {
        info->name[0] = 0;
        info->size = gMapFileSizes[name[3]];
        CdIntToPos(gMapArchiveSector + gMapFileSectors[name[3]], &info->pos);
    } else if (strncmp(name, kEnemyNamePrefix, 4) != 0) {
        return CdSearchFile(info, name);
    } else {
        info->name[0] = 0;
        info->size = gEnemyFileSizes[name[4]];
        CdIntToPos(gEnemyArchiveSector + gEnemyFileSectors[name[4]], &info->pos);
    }
    return info;
}

/* The last four functions have no caller; copies of the first three are written
   out where they are needed. */

/* Marks all slots of the cache free. */
void FileCacheClear(void) {
    short i;

    for (i = 0; i < FILE_CACHE_SLOTS; i++) {
        gFileCacheStates[i] = FILE_CACHE_FREE;
    }
}

/* Takes a used file out of the cache and frees its buffer. */
void FileCacheDiscard(void *ptr) {
    short i;

    for (i = 0; i < FILE_CACHE_SLOTS; i++) {
        if (gFileCacheStates[i] == FILE_CACHE_USED && gFileCacheBuffers[i] == ptr) {
            break;
        }
    }
    if (i < FILE_CACHE_SLOTS) {
        gFileCacheStates[i] = FILE_CACHE_FREE;
    }
    HeapFree(ptr);
}

/* FileRelease without its tests of the address. */
void FileCacheRelease(void *ptr) {
    short i;

    for (i = 0; i < FILE_CACHE_SLOTS; i++) {
        if (gFileCacheStates[i] == FILE_CACHE_USED && gFileCacheBuffers[i] == ptr) {
            break;
        }
    }
    if (i < FILE_CACHE_SLOTS) {
        gFileCacheStates[i] = FILE_CACHE_RELEASED;
    } else {
        HeapFree(ptr);
    }
}

/* Returns the size of the file loaded last. */
int FileGetLastSize(void) {
    return gLastFileSize;
}
