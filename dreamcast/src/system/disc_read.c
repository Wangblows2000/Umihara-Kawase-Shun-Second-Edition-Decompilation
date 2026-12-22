/* KallistiOS moves most of the data with DMA, but fs_read reports a failed transfer (scratched disc, open lid) as
   a successful one, and the buffer keeps its old contents. So a mark is written to the end of the buffer, which is there
   after an error only. */
#include <arch/cache.h>
#include <string.h>
#include "disc_dc.h"

static const unsigned int kMark[DISC_ALIGNMENT / 4] = {
    0x5B1E93C7, 0xA2D40F68, 0x3C97E15A, 0xD80B62F4, 0x17F5AC39, 0xE64A8D02, 0x91C3704E, 0x4F28BBD6,
};

int DiscRead(file_t file, void *buffer, int size) {
    int dmaSize = size & ~(DISC_ALIGNMENT - 1); /* the rest does not come with DMA */
    unsigned char *last = (unsigned char *)buffer + dmaSize - DISC_ALIGNMENT;
    off_t position = fs_tell(file);
    int count;

    if (dmaSize > 0) {
        memcpy(last, kMark, sizeof(kMark));
        dcache_wback_range((uintptr_t)last, sizeof(kMark)); /* KallistiOS drops the cached data before the transfer */
    }
    count = fs_read(file, buffer, size);
    if (count < 0 || (count >= dmaSize && dmaSize > 0 && memcmp(last, kMark, sizeof(kMark)) == 0)) {
        fs_seek(file, position, SEEK_SET);
        return -1;
    }
    return count;
}
