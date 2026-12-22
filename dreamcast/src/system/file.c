/* Loading of files from the GD-ROM: the Dreamcast version of
   src/system/file.c, which it replaces. The cache of src/system/file_cache.c is the same. */
#include <kos/fs.h>
#include <kos/thread.h>
#include <string.h>

#include "game/file.h"
#include "game/main.h"
#include "disc_dc.h"
#include "platform_dc.h"
#include "sound_dc.h"

#define FILE_ROOT "/cd/"
#define RETRY_DELAY 100 /* milliseconds, after an error or while the drive is open */

/* all memory of the Dreamcast that can be allocated */
#define RAM_START 0x8C000000
#define RAM_END 0x8D000000

/* part of a file */
typedef struct {
    const unsigned char *cached; /* the whole file, if it is in memory */
    file_t file;
    int offset;
    int size;
} FilePart;

#define READ_BUFFER_SIZE 0x10000

static char gReadBuffer[READ_BUFFER_SIZE] __attribute__((aligned(DISC_ALIGNMENT)));

/* the number n of a part, the last character of "MAPn" and "TEKIn" */
#define PART_INDEX(name, prefixLength) ((signed char)(name)[prefixLength])

/* Finds a file by the name that the game uses ("\NAME.BIN;1", "\DIR\NAME.BIN;1"). The names "MAP"
   and "TEKI" with one more character stand for a part of U3MAP.BIN and
   U3TEKI.BIN. Returns 0 if that is not possible now. */
static int PartOpen(FilePart *part, const char *name) {
    char path[64];
    char *p;
    int index;
    int total;

    part->offset = 0;
    if (strncmp(name, "MAP", 3) == 0) {
        index = PART_INDEX(name, 3);
        part->offset = gMapFileSectors[index] * CD_SECTOR_SIZE;
        part->size = gMapFileSizes[index];
        name = "\\U3MAP.BIN;1";
    } else if (strncmp(name, "TEKI", 4) == 0) {
        index = PART_INDEX(name, 4);
        part->offset = gEnemyFileSectors[index] * CD_SECTOR_SIZE;
        part->size = gEnemyFileSizes[index];
        name = "\\U3TEKI.BIN;1";
    } else {
        part->size = -1;
    }
    strcpy(path, FILE_ROOT);
    strncat(path, name + (name[0] == '\\'), sizeof(path) - sizeof(FILE_ROOT));
    for (p = path; *p != 0 && *p != ';'; p++) {
        if (*p == '\\') {
            *p = '/';
        }
    }
    *p = 0;
    part->file = FILEHND_INVALID;
    part->cached = DiscCacheFind(path, &total);
    if (part->cached == NULL) {
        part->file = fs_open(path, O_RDONLY);
        if (part->file == FILEHND_INVALID) {
            return 0;
        }
        total = fs_total(part->file);
    }
    if (part->size < 0) {
        part->size = total;
    }
    return 1;
}

/* Reads size bytes. Returns 0 after an error. The drive writes whole sectors only to addresses that can be divided by
   32; KallistiOS reads into others one sector for each command, which is ten times slower. So everything goes through
   gReadBuffer. */
static int PartRead(FilePart *part, char *buffer, int size) {
    if (part->cached != NULL) {
        memcpy(buffer, part->cached + part->offset, size);
        return 1;
    }
    if (fs_seek(part->file, part->offset, SEEK_SET) != part->offset) {
        return 0;
    }
    while (size > 0) {
        int count = DiscRead(part->file, gReadBuffer, size < READ_BUFFER_SIZE ? size : READ_BUFFER_SIZE);

        if (count <= 0) {
            return 0;
        }
        memcpy(buffer, gReadBuffer, count);
        buffer += count;
        size -= count;
    }
    return 1;
}

/* Loads the first `size` bytes of a file (0 = all) to dest, or into a new cache
   block if dest is NULL, and returns the buffer. A released copy in the cache is
   used instead if there is one. Repeats everything until it succeeds. */
void *FileLoadPart(const char *name, void *dest, int size) {
    void *buffer = FileCacheReclaim(name);

    if (buffer != NULL) {
        return buffer;
    }
    buffer = dest;
    DiscCacheHold();
    for (;;) {
        FilePart part;

        if (PartOpen(&part, name)) {
            int isRead;

            if (size == 0) {
                size = part.size;
            }
            gLastFileSize = size;
            if (buffer == NULL) {
                buffer = FileCacheAlloc(((size + 3) & ~3) + 4, name);
                if (buffer == NULL) {
                    FatalError();
                }
            }
            isRead = PartRead(&part, buffer, size);
            if (part.cached == NULL) {
                fs_close(part.file);
            }
            if (isRead) {
                DiscCacheRelease();
                return buffer;
            }
        }
        thd_sleep(RETRY_DELAY);
    }
}

/* Loads a whole file, see FileLoadPart. */
void *FileLoad(const char *name, void *dest) {
    return FileLoadPart(name, dest, 0);
}

/* Opens the sound bank with the header vabHeader and loads its waveforms from the
   file into the sound memory. Returns the number of the bank. */
short SoundLoadVabBody(const char *name, void *vabHeader) {
    return SoundBankLoad(name, vabHeader);
}

/* Frees the released file that was used longest ago. Returns 0, or 1 if there is
   none. */
short FileCacheEvict(void) {
    return FileCacheEvictInline();
}

/* Gives back a buffer of FileLoad: a file in the cache stays there until its
   memory is needed, another heap block is freed. Ignores NULL and addresses that
   are not in the main memory. */
void FileRelease(void *ptr) {
    short i;

    if ((u_int)ptr < RAM_START || (u_int)ptr >= RAM_END) {
        return;
    }
    for (i = 0; i < FILE_CACHE_SLOTS; i++) {
        if (gFileCacheStates[i] == FILE_CACHE_USED && gFileCacheBuffers[i] == ptr) {
            gFileCacheStates[i] = FILE_CACHE_RELEASED;
            return;
        }
    }
    HeapFree(ptr);
}

/* Returns the size of the file loaded last. */
int FileGetLastSize(void) {
    return gLastFileSize;
}
