/* Files on the CD and their cache on the heap: src/system/file.c, file_cache.c. */
#ifndef GAME_FILE_H
#define GAME_FILE_H

#include "psyq/types.h"
#include "psyq/libcd.h"

void FileSystemInit(void);
/* dest NULL: into a block of the cache. "MAP" + stage index and "TEKI" + set
   number (as a character code) name the parts of U3MAP.BIN and U3TEKI.BIN */
void *FileLoad(char *name, void *dest);
void *FileLoadPart(char *name, void *dest, int size);
void FileRelease(void *ptr);
CdlFILE *FileFind(CdlFILE *info, u_char *name);
int FileGetLastSize(void);
short SoundLoadVabBody(char *name, void *vabHeader);

extern CdlFILE gLastFileInfo; /* file searched last */
extern int gLastFileSize;     /* bytes of the last load */
extern u_char gSectorBuffer[]; /* [0x800] last sector of a file */

extern char kMapNamePrefix[];   /* "MAP" */
extern char kEnemyNamePrefix[]; /* "TEKI" */
extern char gMapFileName[8];    /* "MAP" and the stage index: name for FileLoad */

#define ARCHIVE_PART_MAX 64
extern int gMapArchiveSector;     /* first sector of U3MAP.BIN */
extern short gMapFileSectors[];   /* [ARCHIVE_PART_MAX] sector offset of each stage map */
extern int gMapFileSizes[];       /* [ARCHIVE_PART_MAX] */
extern int gEnemyArchiveSector;   /* U3TEKI.BIN */
extern short gEnemyFileSectors[]; /* [ARCHIVE_PART_MAX] */
extern int gEnemyFileSizes[];     /* [ARCHIVE_PART_MAX] */

/* ---- Cache. Slot 0 is the file used last ---- */

#define FILE_CACHE_SLOTS 32

extern void *gFileCacheBuffers[FILE_CACHE_SLOTS];
extern char gFileCacheNames[][32]; /* [FILE_CACHE_SLOTS] */
extern int gFileCacheSizes[];      /* [FILE_CACHE_SLOTS] */
extern short gFileCacheStates[FILE_CACHE_SLOTS];
#define FILE_CACHE_FREE 0
#define FILE_CACHE_USED 1
#define FILE_CACHE_RELEASED 2 /* not needed any more, but still loaded */

int FileCacheAlloc(int size, char *name);
int FileCacheReclaim(char *name);
short FileCacheEvict(void);
/* only used as inline copies: */
void FileCacheClear(void);
void FileCacheRelease(void *ptr);
void FileCacheDiscard(void *ptr);

#endif /* GAME_FILE_H */
