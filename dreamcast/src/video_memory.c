/* Memory for textures.

   The textures start at multiples of their size (large ones at multiples of 32 KB), and the first one is as far from
   the frame buffers. This is for emulators: they notice changes of a texture by protecting the memory pages of the host
   (4 KB, some have 16 KB) that it covers, and then convert the whole texture again. With the addresses of
   pvr_mem_malloc each texture shared its first and last page with its neighbours, so that a change of one was also a
   change of the other, and the first one shared a page with the frame buffers. Flycast writes those in each frame with
   "Full framebuffer emulation".

   Small textures are placed from the start, large ones from the end of the memory, so that the free room stays in large
   pieces. */
#include <kos.h>
#include <dc/pvr.h>
#include <string.h>

#include "video_memory.h"

#define UNIT (8 * 1024)
#define UNITS_MAX (8 * 1024 * 1024 / UNIT)
#define ALIGNMENT_MAX (32 * 1024)
#define LARGE (64 * 1024) /* placed from the end */

static uint32_t gStart;               /* address of the first unit */
static int gUnits;                    /* units in all */
static uint8_t gUnitLength[UNITS_MAX]; /* first unit of a block: its units; the others of the block: UNIT_INSIDE; 0 = free */
#define UNIT_INSIDE 0xFF

void VideoMemoryInit(void) {
    /* the pool of KallistiOS, which is not used: everything behind the frame buffers up to the end */
    uint32_t start = PVR_RAM_INT_TOP - pvr_mem_available();

    gStart = (start + ALIGNMENT_MAX - 1) & ~(ALIGNMENT_MAX - 1);
    gUnits = (PVR_RAM_INT_TOP - gStart) / UNIT;
    memset(gUnitLength, 0, sizeof(gUnitLength));
}

static int IsFree(int first, int count) {
    int i;

    for (i = 0; i < count; i++) {
        if (gUnitLength[first + i] != 0) {
            return 0;
        }
    }
    return 1;
}

pvr_ptr_t VideoMemoryAlloc(int size) {
    int count = (size + UNIT - 1) / UNIT;
    int step = 1;
    int last, i;

    while (step < count && step < ALIGNMENT_MAX / UNIT) {
        step *= 2;
    }
    last = (gUnits - count) & ~(step - 1);
    for (i = 0; i <= last; i += step) {
        int first = size >= LARGE ? last - i : i;

        if (IsFree(first, count)) {
            memset(&gUnitLength[first], UNIT_INSIDE, count);
            gUnitLength[first] = count;
            return (pvr_ptr_t)(gStart + first * UNIT);
        }
    }
    return NULL;
}

void VideoMemoryFree(pvr_ptr_t memory) {
    int first = ((uint32_t)memory - gStart) / UNIT;

    memset(&gUnitLength[first], 0, gUnitLength[first]);
}

int VideoMemoryAvailable(void) {
    int count = 0;
    int i;

    for (i = 0; i < gUnits; i++) {
        count += gUnitLength[i] == 0;
    }
    return count * UNIT;
}
