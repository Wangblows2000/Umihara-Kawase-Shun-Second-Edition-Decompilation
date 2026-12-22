/* The files of the stages and of the music, kept in memory. A real drive needs up to 0.2 s to find a file and gives
   about 1 MB in a second, so the original waits two to four seconds between two fields. Here a thread reads these files
   into memory during the logo movie and the title screen: all of them (5 MB) without pictures in double resolution, else
   the first ones of the list. What the game needs earlier, it reads from the disc itself.

   The files stand on the disc nearly in the order of kFiles (tools/mkcdi.py), so the drive seldom has to seek. */
#include <arch/arch.h>
#include <arch/stack.h>
#include <arch/timer.h>
#include <kos/thread.h>
#include <malloc.h>
#include <string.h>
#include <unistd.h>

#include "disc_dc.h"

#define PART_SIZE 0x10000 /* read at once: the longest time that another reader waits */
#define QUIET_TIME 300    /* milliseconds after the last use of the drive by the game, which often reads several files */
#define WAIT_TIME 50
#define RETRY_DELAY 500
#define FILE_MEMORY(size) (((size) + DISC_ALIGNMENT - 1) & ~(DISC_ALIGNMENT - 1))
#define CACHE_STACK 0x4000 /* fs_open needs 8.5 KB, most of it for two paths */

/* Memory that is not used for files: 1.5 MB for the movies and the sound, and what the game takes later: its heap
   (src/system/util.c) and stack (main_dc.c). */
#define RESERVE ((1536 + 1344 + 256) * 1024)

/* The first three are needed after the logo movie, which leaves enough time to read them. */
static const char *const kFiles[] = {
    "/cd/U3FONT.BIN",       "/cd/U3SE.BIN",         "/cd/U3TITL.BIN",       "/cd/U3MAP.BIN",
    "/cd/U3TEKI.BIN",       "/cd/U3TRAP.BIN",       "/cd/BGS.BIN",          "/cd/BG0.BIN",
    "/cd/BGP0.TIM",         "/cd/BG1.BIN",          "/cd/BGP1.TIM",         "/cd/BG2.BIN",
    "/cd/BGP2.TIM",         "/cd/BG3.BIN",          "/cd/BGP3.TIM",         "/cd/MUSIC/UMIS_01.VQ",
    "/cd/MUSIC/UMIS_01.VB", "/cd/MUSIC/UMIS_02.VQ", "/cd/MUSIC/UMIS_02.VB", "/cd/MUSIC/UMIS_03.VQ",
    "/cd/MUSIC/UMIS_03.VB", "/cd/MUSIC/UMIS_04.VQ", "/cd/MUSIC/UMIS_04.VB", "/cd/U3GMOV.BIN",
    "/cd/RENSYUU.BIN",      "/cd/REG.BIN",
};
#define FILE_COUNT ((int)(sizeof(kFiles) / sizeof(kFiles[0])))

typedef struct {
    unsigned char *volatile data;
    volatile int size; /* 0 until the file is complete */
} CachedFile;

static CachedFile gFiles[FILE_COUNT];
static int gBudget; /* bytes that are left for further files */
static volatile int gHolders;
static volatile unsigned int gLastUse; /* milliseconds */

const unsigned char *DiscCacheFind(const char *path, int *size) {
    int i;

    for (i = 0; i < FILE_COUNT; i++) {
        if (gFiles[i].size != 0 && strcmp(kFiles[i], path) == 0) {
            *size = gFiles[i].size;
            return gFiles[i].data;
        }
    }
    return NULL;
}

void DiscCacheHold(void) {
    irq_disable_scoped();

    gHolders++;
}

void DiscCacheRelease(void) {
    irq_disable_scoped();

    gLastUse = timer_ms_gettime64();
    gHolders--;
}

static void WaitForDrive(void) {
    while (gHolders > 0 || (unsigned int)timer_ms_gettime64() - gLastUse < QUIET_TIME) {
        thd_sleep(WAIT_TIME);
    }
}

/* Bytes that malloc can still give, in one or more parts. */
static int MemoryAvailable(void) {
    struct mallinfo info = mallinfo();

    return info.fordblks + (int)(_arch_mem_top - THD_KERNEL_STACK_SIZE - (uintptr_t)sbrk(0));
}

static void LoadFile(CachedFile *cached, const char *path) {
    file_t file = FILEHND_INVALID;
    unsigned char *data = NULL;
    int size = 0;
    int done = 0;
    int count;

    do {
        WaitForDrive();
        if (file == FILEHND_INVALID) { /* also after an error: an old handle does not work when the lid was open */
            file = fs_open(path, O_RDONLY);
            if (file == FILEHND_INVALID || fs_seek(file, done, SEEK_SET) != done) {
                count = -1;
            } else {
                count = 0;
            }
        } else {
            count = DiscRead(file, data + done, size - done < PART_SIZE ? size - done : PART_SIZE);
            thd_pass(); /* else a thread that waits for the lock of the file system would not get it before the next part */
            if (count == 0) {
                count = -1;
            }
        }
        if (count < 0) {
            if (file != FILEHND_INVALID) {
                fs_close(file);
                file = FILEHND_INVALID;
            }
            thd_sleep(RETRY_DELAY);
            continue;
        }
        done += count;
        if (data == NULL) {
            size = fs_total(file);
            if (size > gBudget || (data = memalign(DISC_ALIGNMENT, FILE_MEMORY(size))) == NULL) {
                fs_close(file);
                return;
            }
            gBudget -= FILE_MEMORY(size);
        }
    } while (data == NULL || done < size);
    fs_close(file);
    cached->data = data;
    cached->size = size;
}

static void *CacheThread(void *arg) {
    int i;

    (void)arg;
    for (i = 0; i < FILE_COUNT; i++) {
        LoadFile(&gFiles[i], kFiles[i]); /* after one that is too large there may be room for smaller ones */
    }
    return NULL;
}

void DiscCacheInit(void) {
    kthread_attr_t attributes = {0};

    gBudget = MemoryAvailable() - RESERVE;
    gLastUse = timer_ms_gettime64();
    attributes.create_detached = true;
    attributes.stack_size = CACHE_STACK;
    attributes.prio = PRIO_DEFAULT + 1; /* below the game */
    attributes.label = "disc cache";
    thd_create_ex(&attributes, CacheThread, NULL);
}
