/* Files on the CD and their cache on the heap: src/system/file.c, file_cache.c. */
#ifndef GAME_FILE_H
#define GAME_FILE_H

#include "psyq/types.h"
#include "psyq/libcd.h"
#include "game/util.h"

void FileSystemInit(void);
/* dest NULL: into a block of the cache. "MAP" + stage index and "TEKI" + set
   number (as a character code) name the parts of U3MAP.BIN and U3TEKI.BIN */
void *FileLoad(const char *name, void *dest);
void *FileLoadPart(const char *name, void *dest, int size);
void FileRelease(void *ptr);
CdlFILE *FileFind(CdlFILE *info, const u_char *name);
int FileGetLastSize(void);
short SoundLoadVabBody(const char *name, void *vabHeader);

#define CD_SECTOR_SIZE 2048

extern CdlFILE gLastFileInfo; /* file searched last */
extern int gLastFileSize;     /* bytes of the last load */
extern u_char gSectorBuffer[]; /* [CD_SECTOR_SIZE] last sector of a file */

extern char kMapNamePrefix[];   /* "MAP" */
extern char kEnemyNamePrefix[]; /* "TEKI" */
extern char gMapFileName[8];    /* "MAP" and the stage index: name for FileLoad */

#define ARCHIVE_PART_MAX 64
#define ARCHIVE_TABLE_SIZE 0x200 /* start of an archive: byte offset and size of each part, two ints */
extern int gMapArchiveSector;     /* first sector of U3MAP.BIN */
extern short gMapFileSectors[];   /* [ARCHIVE_PART_MAX] sector offset of each stage map */
extern int gMapFileSizes[];       /* [ARCHIVE_PART_MAX] */
extern int gEnemyArchiveSector;   /* U3TEKI.BIN */
extern short gEnemyFileSectors[]; /* [ARCHIVE_PART_MAX] */
extern int gEnemyFileSizes[];     /* [ARCHIVE_PART_MAX] */

/* ---- Cache. Slot 0 is the file used last ---- */

#define FILE_CACHE_SLOTS 32
#define FILE_CACHE_NAME_SIZE 32

extern void *gFileCacheBuffers[FILE_CACHE_SLOTS];
extern char gFileCacheNames[][FILE_CACHE_NAME_SIZE]; /* [FILE_CACHE_SLOTS] */
extern int gFileCacheSizes[];      /* [FILE_CACHE_SLOTS] */
extern short gFileCacheStates[FILE_CACHE_SLOTS];
#define FILE_CACHE_FREE 0
#define FILE_CACHE_USED 1
#define FILE_CACHE_RELEASED 2 /* not needed any more, but still loaded */

void *FileCacheAlloc(int size, const char *name);
void *FileCacheReclaim(const char *name);
short FileCacheEvict(void);
/* the same as FileCacheEvict, for callers that need it inline */
static inline int FileCacheEvictInline(void)
{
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
/* not called; written out where they are needed. ptr: the buffer of a file */
void FileCacheClear(void);
void FileCacheRelease(void *ptr);
void FileCacheDiscard(void *ptr);

#endif /* GAME_FILE_H */
