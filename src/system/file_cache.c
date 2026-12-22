/* Cache of loaded files on the heap, and the start of the file system. Slot 0
   is the file used last, so the oldest one has the highest index. */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/strings.h"
#include "game/file.h"
#include "game/player.h"
#include "game/util.h"

/* Looks for a released file with this name, marks it used and moves it to slot 0.
   Returns its buffer, or NULL if it is not there. */
void *FileCacheReclaim(const char *name) {
    short i;
    void *buffer;
    int size;

    for (i = 0; i < FILE_CACHE_SLOTS; i++) {
        if (gFileCacheStates[i] == FILE_CACHE_RELEASED && strcmp(gFileCacheNames[i], name) == 0) {
            buffer = gFileCacheBuffers[i];
            size = gFileCacheSizes[i];
            for (; i > 0; i--) {
                gFileCacheBuffers[i] = gFileCacheBuffers[i - 1];
                gFileCacheSizes[i] = gFileCacheSizes[i - 1];
                gFileCacheStates[i] = gFileCacheStates[i - 1];
                strncpy(gFileCacheNames[i], gFileCacheNames[i - 1], FILE_CACHE_NAME_SIZE);
            }
            gFileCacheBuffers[0] = buffer;
            gFileCacheSizes[0] = size;
            gFileCacheStates[0] = FILE_CACHE_USED;
            strncpy(gFileCacheNames[0], name, FILE_CACHE_NAME_SIZE);
            return buffer;
        }
    }
    return NULL;
}

/* Allocates size bytes on the heap, freeing released files if necessary, and
   enters the block into slot 0 under this name. Returns the block, or NULL if there
   is not enough memory. If all slots are in use, the block is not entered. */
void *FileCacheAlloc(int size, const char *name) {
    short i;
    void *buffer;

    while ((buffer = HeapAlloc(size)) == NULL) {
        if (FileCacheEvictInline()) {
            return NULL;
        }
    }
    for (i = 0; i < FILE_CACHE_SLOTS; i++) {
        if (gFileCacheStates[i] == FILE_CACHE_FREE) {
            break;
        }
    }
    if (i >= FILE_CACHE_SLOTS) {
        return buffer;
    }
    for (; i > 0; i--) {
        gFileCacheBuffers[i] = gFileCacheBuffers[i - 1];
        gFileCacheSizes[i] = gFileCacheSizes[i - 1];
        gFileCacheStates[i] = gFileCacheStates[i - 1];
        strncpy(gFileCacheNames[i], gFileCacheNames[i - 1], FILE_CACHE_NAME_SIZE);
    }
    gFileCacheBuffers[0] = buffer;
    gFileCacheSizes[0] = size;
    gFileCacheStates[0] = FILE_CACHE_USED;
    strncpy(gFileCacheNames[0], name, FILE_CACHE_NAME_SIZE);
    return buffer;
}

/* Defined here: reached through $gp */
int gEnemyArchiveSector;
int gMapArchiveSector;

/* inline copy of FileCacheClear (file.c) */
static inline void FileCacheClearInline(void) {
    short i;

    for (i = 0; i < FILE_CACHE_SLOTS; i++) {
        gFileCacheStates[i] = FILE_CACHE_FREE;
    }
}

/* Starts the CD library, loads the player graphics and reads where the parts of
   the two archives (stage maps, enemy sprites) are. The number of parts is a
   quarter of the first offset, but at most ARCHIVE_PART_MAX. */
void FileSystemInit(void) {
    int *table; /* byte offset and size of each part */
    short count;
    short i;

#ifndef DREAMCAST
    CdInit();
    CdSetDebug(0);
#endif
    FileCacheClearInline();
    gPlayerGfxFile = FileLoad("\\U3PLY.BIN;1", NULL);

    table = FileLoadPart("\\U3MAP.BIN;1", NULL, ARCHIVE_TABLE_SIZE);
#ifndef DREAMCAST
    gMapArchiveSector = CdPosToInt(&gLastFileInfo.pos);
#endif
    count = table[0] >> 2;
    if (count > ARCHIVE_PART_MAX) {
        count = ARCHIVE_PART_MAX;
    }
    for (i = 0; i < count; i++) {
        gMapFileSectors[i] = table[i * 2] / CD_SECTOR_SIZE;
        gMapFileSizes[i] = table[i * 2 + 1];
    }
    FileRelease(table);

    table = FileLoadPart("\\U3TEKI.BIN;1", NULL, ARCHIVE_TABLE_SIZE);
#ifndef DREAMCAST
    gEnemyArchiveSector = CdPosToInt(&gLastFileInfo.pos);
#endif
    count = table[0] >> 2;
    if (count > ARCHIVE_PART_MAX) {
        count = ARCHIVE_PART_MAX;
    }
    for (i = 0; i < count; i++) {
        gEnemyFileSectors[i] = table[i * 2] / CD_SECTOR_SIZE;
        gEnemyFileSizes[i] = table[i * 2 + 1];
    }
    FileRelease(table);
}
