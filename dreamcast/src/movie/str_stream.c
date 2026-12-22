/* Reads a .STR movie from the disc.

   The files on the Dreamcast disc have the sectors of the original disc with 2336 bytes each (subheader, data, error
   correction), because the sound sectors use more than the 2048 bytes of a normal file. 64 of these sectors are
   exactly 73 sectors of the Dreamcast disc: the size of one read. A thread reads ahead into a ring of three such parts.
   The pictures and the sound have their own places in the ring; a part is free when both have passed it.

   On the PS1 the CD was the clock of the movie: 75 or 150 sectors per second. Both movies have 30 pictures per second,
   so here each one stays for two VBlanks. The rate of the screen is not exactly 60 Hz; the time of the sectors, which
   is also that of the sound, corrects the difference: one VBlank more or less every few hundred pictures. */
#include <kos.h>
#include <arch/timer.h>
#include <dc/sq.h>
#include <malloc.h>
#include <string.h>
#include "disc_dc.h"
#include "str_sound.h"
#include "str_stream.h"

#define PART_SECTORS 64
#define PART_SIZE (PART_SECTORS * STR_SECTOR_SIZE)
#define PART_COUNT 3
#define READ_TRIES 3
#define RING_SECTORS (PART_SECTORS * PART_COUNT)
#define PREFILL_SECTORS (PART_SECTORS * 2) /* loaded before the movie starts */

#define VBLANKS_PER_FRAME 2
#define VBLANK_TIME 16683 /* microseconds */
#define SECOND 1000000

/* subheader, the first 8 bytes of a sector */
#define SUBMODE 2
#define SUBMODE_AUDIO 0x04

/* header of a picture sector behind the subheader, 32 bytes */
typedef struct {
    uint16_t id;
    uint16_t type;
    uint16_t chunk; /* number of this sector in the picture */
    uint16_t chunkCount;
    uint32_t frameNumber;
    uint32_t dataSize;
    uint16_t width;
    uint16_t height;
    uint32_t unused[3];
} StrSectorHeader;

#define STR_SECTOR_ID 0x0160
#define CHUNK_SIZE 2016
#define CHUNK_MAX 8

extern int VSync(int mode); /* timer.c: -1 returns the VBlank count */

static file_t gStrFile;
static uint8_t *gStrRing;
static kthread_t *gStrThread;
static mutex_t gStrMutex = MUTEX_INITIALIZER;
static condvar_t gStrChanged = COND_INITIALIZER; /* one of the following has changed: */
static int gStrLoaded;   /* sectors read so far */
static int gStrPicture;  /* next sector for the pictures */
static int gStrSound;    /* first sector that the sound still needs */
static int gStrSoundPosition; /* the search for the next sound sector goes on here */
static int gStrLoadEnd;  /* no more sectors come */
static int gStrStop;     /* the thread has to end */

static int gStrSpeed;     /* sectors per second */
static int gStrClockRuns;
static int gStrStartBlank;     /* VBlank count and time ... */
static uint64_t gStrStartTime; /* ... at which sector 0 would have come from the drive */
static int gStrFirstSound;    /* first sound sector */
static int gStrSoundRuns;
static int gStrWasLate;        /* the drive was too slow for the last picture */

/* The picture in one piece; the decoder reads up to 4 bytes behind it. */
static uint16_t gStrFrameData[(CHUNK_SIZE * CHUNK_MAX + 32) / 2] __attribute__((aligned(32)));

static uint8_t *StrSector(int sector) {
    return gStrRing + sector % RING_SECTORS * STR_SECTOR_SIZE;
}

/* Reads part after part while there is room. At the end other files can be read. */
static void *StrReadThread(void *unused) {
    int used;
    int size = 0;
    int tries;

    (void)unused;
    mutex_lock(&gStrMutex);
    while (!gStrStop) {
        used = gStrPicture < gStrSound ? gStrPicture : gStrSound;
        if (gStrLoaded + PART_SECTORS > used + RING_SECTORS) {
            cond_wait(&gStrChanged, &gStrMutex);
            continue;
        }
        mutex_unlock(&gStrMutex);
        for (tries = 0; tries < READ_TRIES; tries++) {
            size = DiscRead(gStrFile, StrSector(gStrLoaded), PART_SIZE);
            if (size >= 0) {
                break;
            }
        }
        mutex_lock(&gStrMutex);
        if (size > 0) {
            gStrLoaded += size / STR_SECTOR_SIZE;
        }
        if (size != PART_SIZE) {
            gStrLoadEnd = 1;
            gStrStop = 1;
        }
        cond_broadcast(&gStrChanged);
    }
    mutex_unlock(&gStrMutex);
    DiscCacheRelease();
    return NULL;
}

/* Waits until the sectors before `end` are loaded. Returns 0 if they never come. */
static int StrWaitLoaded(int end) {
    int isLoaded;

    mutex_lock(&gStrMutex);
    while (gStrLoaded < end && !gStrLoadEnd) {
        /* The pictures have used everything and only the sound still keeps its sectors: it does not go on (that depends on
           the sound processor). The movie has to end nevertheless, so the sound loses them. */
        if (gStrPicture == gStrLoaded && gStrLoaded + PART_SECTORS > gStrSound + RING_SECTORS) {
            gStrSound = gStrSoundPosition = gStrPicture;
            cond_broadcast(&gStrChanged);
        }
        gStrWasLate = 1;
        cond_wait(&gStrChanged, &gStrMutex);
    }
    isLoaded = gStrLoaded >= end;
    mutex_unlock(&gStrMutex);
    return isLoaded;
}

static void StrRelease(int *position, int sector) {
    mutex_lock(&gStrMutex);
    *position = sector;
    cond_broadcast(&gStrChanged);
    mutex_unlock(&gStrMutex);
}

/* For str_sound.c: the next sound sector, valid until the next call, or NULL if none is loaded. */
static const uint8_t *StrNextSound(void) {
    int position = gStrSoundPosition; /* also changed in StrWaitLoaded; then a sector may be heard twice */
    int isSound = 0;

    while (position < gStrLoaded && !isSound) {
        isSound = (StrSector(position)[SUBMODE] & SUBMODE_AUDIO) != 0;
        position++;
    }
    gStrSoundPosition = position;
    /* everything in front of the sector is free */
    StrRelease(&gStrSound, isSound ? position - 1 : position);
    return isSound ? StrSector(position - 1) : NULL;
}

int StrOpen(const char *path, int sectorsPerSecond, int volume) {
    kthread_attr_t attr = {0};

    DiscCacheHold();
    gStrFile = fs_open(path, O_RDONLY);
    if (gStrFile < 0) {
        DiscCacheRelease();
        return 0;
    }
    gStrRing = memalign(32, PART_SIZE * PART_COUNT);
    if (gStrRing == NULL) {
        fs_close(gStrFile);
        DiscCacheRelease();
        return 0;
    }
    gStrLoaded = gStrPicture = gStrSound = gStrSoundPosition = 0;
    gStrLoadEnd = gStrStop = 0;
    gStrSpeed = sectorsPerSecond;
    gStrClockRuns = gStrSoundRuns = gStrWasLate = 0;
    /* The CD functions wait by giving the time to threads of the same priority only: with a higher one the game would
       stand still during a seek. */
    attr.prio = thd_get_prio(thd_get_current());
    attr.stack_size = 16 * 1024;
    attr.label = "movie";
    gStrThread = thd_create_ex(&attr, StrReadThread, NULL);
    StrWaitLoaded(PREFILL_SECTORS);
    gStrWasLate = 0;
    for (gStrFirstSound = 0; gStrFirstSound < gStrLoaded; gStrFirstSound++) {
        if (StrSector(gStrFirstSound)[SUBMODE] & SUBMODE_AUDIO) {
            break;
        }
    }
    StrSoundOpen(StrNextSound, volume);
    return 1;
}

int StrReadFrame(StrFrame *frame) {
    const StrSectorHeader *header;
    const uint8_t *sector;
    int position;
    int isComplete;

    for (;;) {
        position = gStrPicture;
        if (!StrWaitLoaded(position + 1)) {
            return 0;
        }
        sector = StrSector(position);
        header = (const StrSectorHeader *)(sector + 8);
        isComplete = 0;
        if (!(sector[SUBMODE] & SUBMODE_AUDIO) && header->id == STR_SECTOR_ID && header->chunk < CHUNK_MAX) {
            memcpy((uint8_t *)gStrFrameData + header->chunk * CHUNK_SIZE, header + 1, CHUNK_SIZE);
            if (header->chunk == header->chunkCount - 1) {
                frame->number = header->frameNumber;
                frame->width = header->width;
                frame->height = header->height;
                frame->sector = position;
                frame->data = gStrFrameData;
                isComplete = 1;
            }
        }
        StrRelease(&gStrPicture, position + 1);
        if (isComplete) {
            return 1;
        }
    }
}

void StrUploadPicture(void *texture, int textureWidth, const unsigned char *picture, int width, int height) {
    uint32_t *dst = sq_lock(texture);

    while (height-- != 0) {
        sq_fast_cpy(dst, picture, width * 2 / 32);
        picture += width * 2;
        dst += textureWidth * 2 / 4;
    }
    sq_unlock();
}

/* Time at which a sector had arrived completely, counted from the start of the movie */
static int StrArrivalTime(int sector) {
    return (int)((int64_t)(sector + 1) * SECOND / gStrSpeed);
}

void StrWaitFrame(const StrFrame *frame) {
    int elapsed;
    int blank;
    int early;

    if (!gStrClockRuns) {
        gStrClockRuns = 1;
        gStrStartBlank = VSync(-1);
        gStrStartTime = timer_us_gettime64();
    }
    blank = gStrStartBlank + frame->number * VBLANKS_PER_FRAME; /* the picture has to be complete before it */
    if (gStrWasLate && VSync(-1) >= blank) {
        /* the drive has stopped the movie, picture and sound, as it would on the PS1 */
        gStrStartBlank += VSync(-1) + 1 - blank;
        gStrStartTime = timer_us_gettime64() - StrArrivalTime(frame->sector);
        gStrWasLate = 0;
        return;
    }
    gStrWasLate = 0;
    while (VSync(-1) + 1 < blank) {
        VSync(0);
        elapsed = timer_us_gettime64() - gStrStartTime;
        if (!gStrSoundRuns && elapsed + VBLANK_TIME / 2 >= StrArrivalTime(gStrFirstSound)) {
            gStrSoundRuns = 1;
            StrSoundStart();
        }
    }
    early = StrArrivalTime(frame->sector) - (int)(timer_us_gettime64() - gStrStartTime) - VBLANK_TIME;
    if (early > VBLANK_TIME * 2) {
        gStrStartBlank++;
    } else if (early < -VBLANK_TIME * 2) {
        gStrStartBlank--;
    }
}

void StrClose(void) {
    StrSoundClose();
    mutex_lock(&gStrMutex);
    gStrStop = 1;
    cond_broadcast(&gStrChanged);
    mutex_unlock(&gStrMutex);
    thd_join(gStrThread, NULL);
    fs_close(gStrFile);
    free(gStrRing);
}
