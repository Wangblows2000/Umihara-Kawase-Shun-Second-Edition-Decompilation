/* Waveforms: decoded to 16 bit samples, which the AICA plays without loss and with exact loops. The largest bank
   and the sound effects need 1.7 of the 2 MB. */
#include <malloc.h>
#include <stdlib.h>
#include <dc/sound/sound.h>
#include <dc/spu.h>
#include <kos/cache.h>
#include <kos/fs.h>
#include <kos/thread.h>
#include "adpcm.h"
#include "disc_dc.h"
#include "platform_dc.h"
#include "sample.h"

#define CACHE_LINE 32
#define PATH_MAX_LENGTH 40
#define RETRY_DELAY 100 /* ms */

void SampleLoad(Sample *sample, const unsigned char *data, int size) {
    AdpcmInfo info;
    short *buffer;
    int bytes;

    sample->address = 0;
    sample->length = 0;
    sample->loopStart = -1;
    if (size < ADPCM_BLOCK_SIZE) {
        return;
    }
    bytes = (AdpcmMaxSamples(size) * sizeof(short) + CACHE_LINE - 1) & ~(CACHE_LINE - 1);
    buffer = memalign(CACHE_LINE, bytes);
    if (buffer == NULL) {
        PlatformFatalError();
    }
    AdpcmDecode(data, size, buffer, &info);
    bytes = ((info.length + 1) * sizeof(short) + CACHE_LINE - 1) & ~(CACHE_LINE - 1);
    sample->address = snd_mem_malloc(bytes);
    if (sample->address == 0) {
        PlatformFatalError();
    }
    sample->length = info.length;
    sample->loopStart = info.loopStart;
    dcache_wback_range((uintptr_t)buffer, bytes);
    spu_memload_dma(sample->address, buffer, bytes);
    free(buffer);
}

void SampleFree(Sample *sample) {
    if (sample->length != 0) {
        snd_mem_free(sample->address);
        sample->length = 0;
    }
}

/* \DIR\NAME.EXT;1 -> /cd/DIR/NAME.EXT */
static void ConvertPath(char *path, const char *name) {
    int length = 3;

    path[0] = '/';
    path[1] = 'c';
    path[2] = 'd';
    for (; *name != '\0' && *name != ';' && length < PATH_MAX_LENGTH - 1; name++) {
        path[length++] = *name == '\\' ? '/' : *name;
    }
    path[length] = '\0';
}

const unsigned char *SampleReadFile(const char *name, int *size, void **buffer) {
    char path[PATH_MAX_LENGTH];
    const unsigned char *cached;
    unsigned char *data;
    file_t file;
    int total;

    ConvertPath(path, name);
    *buffer = NULL;
    cached = DiscCacheFind(path, size);
    if (cached != NULL) {
        return cached;
    }
    DiscCacheHold();
    for (;;) {
        file = fs_open(path, O_RDONLY);
        if (file != FILEHND_INVALID) {
            *size = fs_total(file);
            data = memalign(CACHE_LINE, (*size + CACHE_LINE - 1) & ~(CACHE_LINE - 1));
            if (data == NULL) {
                PlatformFatalError();
            }
            total = DiscRead(file, data, *size);
            fs_close(file);
            if (total == *size) {
                DiscCacheRelease();
                *buffer = data;
                return data;
            }
            free(data);
        }
        thd_sleep(RETRY_DELAY);
    }
}
