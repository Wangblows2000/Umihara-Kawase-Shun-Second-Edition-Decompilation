/* The XA sound of a .STR movie: decodes the sectors that str_stream.c finds between those of the pictures, for a stream
   of KallistiOS. The sides are separated here and not by the stream, which would put each two samples into the wrong
   order. */
#include <kos.h>
#include <arch/cache.h>
#include <dc/sound/stream.h>
#include <dc/spu.h>
#include <string.h>
#include "sound_dc.h"
#include "str_sound.h"
#include "../sound/xa_decoder.h"

#define OUTPUT_RATE 44100
#define SUBHEADER_SIZE 8
#define SECTOR_GROUPS 18

#define STREAM_BUFFER 0x4000 /* bytes for each side in the sound memory, 0.19 s */
#define REQUEST_MAX (STREAM_BUFFER / 2 / 2) /* samples for each side that the stream takes at once */
#define SOUND_MEMORY_MASK 0x1FFFFF
#define POLL_WAIT 20         /* ms */
#define SOUND_PRIORITY (PRIO_DEFAULT - 2) /* above the game, below the vertical blank */

static const unsigned char *(*gStrSoundNext)(void);
static const unsigned char *gStrSoundSector; /* the one that is decoded */
static int gStrSoundGroup;                   /* next group in it */
static XaDecoder gStrSoundDecoder;
static snd_stream_hnd_t gStrSoundStream;
static kthread_t *gStrSoundThread;
static volatile int gStrSoundStop;
static int gStrSoundVolume;

/* one request, and up to one group that was decoded too much */
static short gStrSoundLeft[REQUEST_MAX + XA_GROUP_OUTPUT] __attribute__((aligned(32)));
static short gStrSoundRight[REQUEST_MAX + XA_GROUP_OUTPUT] __attribute__((aligned(32)));
static int gStrSoundCount; /* decoded samples for each side that the stream has not taken yet */

/* Decodes until there are count samples for each side. Without data the rest is silent. */
static void StrSoundDecode(int count) {
    while (gStrSoundCount < count) {
        if (gStrSoundSector == NULL) {
            gStrSoundSector = gStrSoundNext();
            gStrSoundGroup = 0;
        }
        if (gStrSoundSector == NULL) {
            memset(gStrSoundLeft + gStrSoundCount, 0, (count - gStrSoundCount) * sizeof(short));
            memset(gStrSoundRight + gStrSoundCount, 0, (count - gStrSoundCount) * sizeof(short));
            gStrSoundCount = count;
            return;
        }
        gStrSoundCount +=
            XaDecodeGroup(&gStrSoundDecoder, gStrSoundSector + SUBHEADER_SIZE + gStrSoundGroup * XA_GROUP_SIZE,
                          gStrSoundLeft + gStrSoundCount, gStrSoundRight + gStrSoundCount);
        if (++gStrSoundGroup == SECTOR_GROUPS) {
            gStrSoundSector = NULL;
        }
    }
}

/* Called by the stream: left and right are places in the sound memory, size is for both. */
static size_t StrSoundCallback(snd_stream_hnd_t stream, uintptr_t left, uintptr_t right, size_t size) {
    int count = size / (2 * sizeof(short));

    (void)stream;
    StrSoundDecode(count);
    dcache_wback_range((uintptr_t)gStrSoundLeft, size / 2);
    dcache_wback_range((uintptr_t)gStrSoundRight, size / 2);
    spu_memload_dma(left & SOUND_MEMORY_MASK, gStrSoundLeft, size / 2);
    spu_memload_dma(right & SOUND_MEMORY_MASK, gStrSoundRight, size / 2);
    gStrSoundCount -= count;
    memmove(gStrSoundLeft, gStrSoundLeft + count, gStrSoundCount * sizeof(short));
    memmove(gStrSoundRight, gStrSoundRight + count, gStrSoundCount * sizeof(short));
    return size;
}

static void *StrSoundRun(void *unused) {
    (void)unused;
    while (!gStrSoundStop) {
        thd_sleep(POLL_WAIT); /* first: the sound processor needs time to set the position back */
        snd_stream_poll(gStrSoundStream);
    }
    return NULL;
}

void StrSoundOpen(const unsigned char *(*next)(void), int volume) {
    gStrSoundNext = next;
    gStrSoundSector = NULL;
    gStrSoundCount = 0;
    gStrSoundThread = NULL;
    gStrSoundVolume = volume;
    XaDecoderInit(&gStrSoundDecoder);
    SoundDriverStart(); /* the logo movie plays before the sound of the game is started */
    gStrSoundStream = snd_stream_alloc(NULL, STREAM_BUFFER);
    if (gStrSoundStream != SND_STREAM_INVALID) {
        snd_stream_set_callback_direct(gStrSoundStream, StrSoundCallback);
    }
}

void StrSoundStart(void) {
    kthread_attr_t attributes = {0};

    if (gStrSoundStream == SND_STREAM_INVALID) {
        return;
    }
    snd_stream_start(gStrSoundStream, OUTPUT_RATE, 1); /* fills the whole buffer first */
    snd_stream_volume(gStrSoundStream, gStrSoundVolume);
    gStrSoundStop = 0;
    attributes.prio = SOUND_PRIORITY;
    attributes.stack_size = 16 * 1024;
    attributes.label = "movie sound";
    gStrSoundThread = thd_create_ex(&attributes, StrSoundRun, NULL);
}

void StrSoundClose(void) {
    if (gStrSoundStream == SND_STREAM_INVALID) {
        return;
    }
    if (gStrSoundThread != NULL) {
        gStrSoundStop = 1;
        thd_join(gStrSoundThread, NULL);
    }
    snd_stream_destroy(gStrSoundStream);
}
