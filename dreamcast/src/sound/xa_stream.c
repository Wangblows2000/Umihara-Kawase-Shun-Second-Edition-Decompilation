/* XA tracks: the sound that plays from the disc while the game goes on. tools/xa_tracks.py has made one file of
   each track. One thread reads the file into a buffer of several seconds, so other files can be loaded without a
   gap; a second one decodes it for the stream of KallistiOS. */
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dc/sound/stream.h>
#include <dc/spu.h>
#include <kos/cache.h>
#include <kos/fs.h>
#include <kos/thread.h>
#include "disc_dc.h"
#include "xa_decoder.h"

#define OUTPUT_RATE 44100
#define SECTOR_RATE 75 /* sectors of the original disc for each second */
#define POLL_INTERVAL 32 /* frames between two checks of the position */

#define HEADER_SIZE 2048
#define CHUNK_SIZE 18432 /* 9 sectors, 144 sound groups, 0.43 s */
#define CHUNK_COUNT 16
#define START_CHUNKS 2 /* loaded before the sound starts */

#define STREAM_BUFFER 0x4000 /* bytes for each side in the sound memory, 0.19 s */
#define DECODER_WAIT 20      /* ms */
#define READER_WAIT 50
#define PATH_LENGTH 24
#define DECODER_PRIORITY (PRIO_DEFAULT - 2) /* above the game, below the vertical blank */
#define READER_PRIORITY (PRIO_DEFAULT - 1)
#define THREAD_STACK 0x4000

/* beginning of a track file */
typedef struct {
    char magic[4];
    unsigned int length; /* sectors of the original disc until the track starts again */
    unsigned int groupCount;
} TrackHeader;

typedef struct {
    char path[PATH_LENGTH];
    file_t file;
    unsigned char *chunks;
    short *output[2];    /* left, right: what the stream takes at once, with space for one more group */
    unsigned int length;
    int trackChunks;
    volatile int chunksRead;    /* since the start; the difference is what the buffer holds */
    volatile int chunksPlayed;
    volatile int samplesPlayed; /* since the start of the track, goes on behind its end */
    volatile int restart;
    volatile int quit;
    int group;           /* in the chunk that is decoded */
    int outputCount;     /* decoded samples in output, without those that the stream has taken */
    int outputUsed;      /* taken ones in front of them */
    XaDecoder decoder;
    snd_stream_hnd_t stream;
    kthread_t *reader;
    kthread_t *player;
} XaTrack;

static XaTrack *gTrack; /* the one that plays, or NULL */
static unsigned int gPosition; /* in sectors, at the last check */
static int gPollTimer;

static void FileClose(XaTrack *track) {
    if (track->file != FILEHND_INVALID) {
        fs_close(track->file);
        track->file = FILEHND_INVALID;
    }
}

/* Reads a chunk. After an error the file is opened again the next time, because its handle does not work any more when
   the lid was open. The last one of the track is filled up with zeros, which give silence. */
static int ReadChunk(XaTrack *track, int number) {
    unsigned char *chunk = track->chunks + number % CHUNK_COUNT * CHUNK_SIZE;
    int count = 0;
    int result = 1;

    if (track->file == FILEHND_INVALID) {
        track->file = fs_open(track->path, O_RDONLY);
    }
    if (track->file == FILEHND_INVALID) {
        return 0;
    }
    if (fs_seek(track->file, HEADER_SIZE + number * CHUNK_SIZE, SEEK_SET) < 0) {
        FileClose(track);
        return 0;
    }
    while (count < CHUNK_SIZE && result > 0) {
        result = DiscRead(track->file, chunk + count, CHUNK_SIZE - count);
        if (result > 0) {
            count += result;
        }
    }
    if (count < CHUNK_SIZE) {
        memset(chunk + count, 0, CHUNK_SIZE - count);
    }
    if (result < 0) {
        FileClose(track);
        return 0;
    }
    return 1;
}

static void *ReaderThread(void *param) {
    XaTrack *track = param;

    while (!track->quit) {
        if (track->restart) { /* the player has a higher priority and does not touch these now */
            track->chunksRead = 0;
            track->chunksPlayed = 0;
            track->group = 0;
            track->samplesPlayed = 0;
            track->restart = 0;
        }
        if (track->chunksRead == track->trackChunks || track->chunksRead - track->chunksPlayed == CHUNK_COUNT
            || !ReadChunk(track, track->chunksRead)) {
            thd_sleep(READER_WAIT);
        } else {
            track->chunksRead++;
        }
    }
    return NULL;
}

/* Decodes groups until there are count samples for each side; without data the rest is silent. */
static void DecodeOutput(XaTrack *track, int count) {
    const unsigned char *chunk;

    while (track->outputCount < count) {
        if (track->restart || track->chunksPlayed == track->chunksRead) {
            memset(track->output[0] + track->outputCount, 0, (count - track->outputCount) * sizeof(short));
            memset(track->output[1] + track->outputCount, 0, (count - track->outputCount) * sizeof(short));
            track->outputCount = count;
            break;
        }
        chunk = track->chunks + track->chunksPlayed % CHUNK_COUNT * CHUNK_SIZE;
        track->outputCount += XaDecodeGroup(&track->decoder, chunk + track->group * XA_GROUP_SIZE,
                                            track->output[0] + track->outputCount,
                                            track->output[1] + track->outputCount);
        if (++track->group == CHUNK_SIZE / XA_GROUP_SIZE) {
            track->group = 0;
            track->chunksPlayed++;
        }
    }
}

/* Called by the stream: writes size bytes, half of them to each address of the sound memory. It does not use the
   other kind of callback, where KallistiOS separates the sides: that exchanges each two samples. Samples that were
   not needed the last time are moved to the front. */
static size_t StreamCallback(snd_stream_hnd_t stream, uintptr_t left, uintptr_t right, size_t size) {
    XaTrack *track = snd_stream_get_userdata(stream);
    uintptr_t addresses[2] = {left, right};
    int count = size / (2 * sizeof(short));
    int side;

    for (side = 0; side < 2; side++) {
        memmove(track->output[side], track->output[side] + track->outputUsed, track->outputCount * sizeof(short));
    }
    DecodeOutput(track, count);
    for (side = 0; side < 2; side++) {
        dcache_wback_range((uintptr_t)track->output[side], size / 2);
        spu_memload_dma(addresses[side] & (SPU_RAM_SIZE - 1), track->output[side], size / 2);
    }
    track->outputCount -= count;
    track->outputUsed = count;
    track->samplesPlayed += count;
    return size;
}

static void *PlayerThread(void *param) {
    XaTrack *track = param;

    while (!track->quit && track->chunksRead < START_CHUNKS) {
        thd_sleep(DECODER_WAIT);
    }
    if (!track->quit) {
        snd_stream_start(track->stream, OUTPUT_RATE, 1);
    }
    while (!track->quit) {
        thd_sleep(DECODER_WAIT); /* first: the sound processor needs time to set the position back */
        snd_stream_poll(track->stream);
    }
    return NULL;
}

static kthread_t *CreateThread(XaTrack *track, void *(*function)(void *), prio_t priority, const char *name) {
    kthread_attr_t attributes = {0};

    attributes.stack_size = THREAD_STACK;
    attributes.prio = priority;
    attributes.label = name;
    return thd_create_ex(&attributes, function, track);
}

static void Stop(void) {
    if (gTrack == NULL) {
        return;
    }
    gTrack->quit = 1;
    thd_join(gTrack->player, NULL);
    snd_stream_destroy(gTrack->stream); /* silent before the reader ends, which may wait for the drive */
    thd_join(gTrack->reader, NULL);
    FileClose(gTrack);
    free(gTrack->chunks);
    free(gTrack->output[0]);
    free(gTrack->output[1]);
    free(gTrack);
    gTrack = NULL;
    DiscCacheRelease();
}

/* Stops the track that plays; track >= 0: starts this one. */
void XaPlayTrack(short number) {
    TrackHeader header;
    file_t file;
    XaTrack *track;
    char path[PATH_LENGTH];
    int side;

    Stop();
    if (number < 0) {
        return;
    }
    sprintf(path, "/cd/XA/TRACK%d.XA", number);
    DiscCacheHold(); /* until Stop: the track needs the drive all the time */
    file = fs_open(path, O_RDONLY);
    if (file == FILEHND_INVALID) {
        DiscCacheRelease();
        return;
    }
    if (fs_read(file, &header, sizeof(header)) != sizeof(header) || memcmp(header.magic, "XATR", 4) != 0) {
        fs_close(file);
        DiscCacheRelease();
        return;
    }
    track = calloc(1, sizeof(*track));
    if (track == NULL) {
        fs_close(file);
        DiscCacheRelease();
        return;
    }
    strcpy(track->path, path);
    track->file = file;
    track->length = header.length;
    track->trackChunks = (header.groupCount * XA_GROUP_SIZE + CHUNK_SIZE - 1) / CHUNK_SIZE;
    track->chunks = memalign(32, CHUNK_COUNT * CHUNK_SIZE);
    for (side = 0; side < 2; side++) {
        track->output[side] = memalign(32, STREAM_BUFFER / 2 + XA_GROUP_OUTPUT * sizeof(short));
    }
    if (track->chunks == NULL || track->output[0] == NULL || track->output[1] == NULL) { /* no music, but the game runs */
        free(track->chunks);
        free(track->output[0]);
        free(track->output[1]);
        free(track);
        fs_close(file);
        DiscCacheRelease();
        return;
    }
    XaDecoderInit(&track->decoder);
    track->stream = snd_stream_alloc(NULL, STREAM_BUFFER);
    snd_stream_set_callback_direct(track->stream, StreamCallback);
    snd_stream_set_userdata(track->stream, track);
    track->reader = CreateThread(track, ReaderThread, READER_PRIORITY, "XA reader");
    track->player = CreateThread(track, PlayerThread, DECODER_PRIORITY, "XA player");
    gPosition = 0;
    gPollTimer = 0;
    gTrack = track;
}

/* Called in each frame of the name entry while its track plays: starts the track again after its end. The time
   between two checks is that of the original, and so is the pause before the track begins again. */
void XaUpdateLoop(void) {
    if (gTrack == NULL || ++gPollTimer < POLL_INTERVAL) {
        return;
    }
    gPollTimer = 0;
    if (gPosition > gTrack->length) {
        gTrack->restart = 1;
        gPosition = 0;
    } else {
        gPosition = (unsigned long long)gTrack->samplesPlayed * SECTOR_RATE / OUTPUT_RATE;
    }
}
