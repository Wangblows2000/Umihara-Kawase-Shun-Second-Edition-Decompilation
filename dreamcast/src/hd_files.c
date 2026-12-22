/* Pictures in double resolution on the disc.

   HD.IDX names each picture by two hashes of the data that the game gives to
   LoadImage, so the game does not have to know about them. The pictures are in
   HD.DAT, in groups of those that are loaded together (the pictures of a file of
   the game). A group is read and unpacked when the first of its pictures is wanted,
   which happens while the game loads its own files. During play only pictures of the
   player are uploaded; that group is always there. The others stay in memory packed,
   as long as there is room.

   The numbers in both files are little endian:
   HD.IDX: IndexHeader, GroupEntry[groupCount], PictureEntry[pictureCount], sorted by the hashes.
   HD.DAT: each group starts at a sector; one block of the LZ4 format, or stored if packedSize == size. */
#include <kos/fs.h>
#include <kos/thread.h>
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "disc_dc.h"
#include "hd_files.h"

#define INDEX_FILE "/cd/HD.IDX"
#define DATA_FILE "/cd/HD.DAT"
#define SECTOR_SIZE 2048
#define READ_SIZE 0x20000 /* of one command: other threads read from the disc, too */
#define READ_TRIES 3      /* the pictures are not necessary: after so many errors the normal ones are shown */
#define RETRY_DELAY 100   /* milliseconds */

/* Two blocks of fixed size for the groups, taken once at the start: with a piece of malloc for each group the heap would
   soon have no large piece left for the movies and songs. */
#define UNPACKED_SIZE (1408 * 1024) /* the groups whose pictures are being uploaded, at least the largest one */
#define PACKED_SIZE (2048 * 1024)   /* those used last, so that the next stage does not need the disc for them */

typedef struct {
    char magic[4]; /* "UKHD" */
    uint32_t version;
    uint32_t groupCount;
    uint32_t pictureCount;
} IndexHeader;
#define INDEX_VERSION 1

typedef struct {
    uint32_t sector;
    uint32_t packedSize;
    uint32_t size;
    uint32_t flags;
} GroupEntry;
#define GROUP_KEEP 1 /* stays in memory */

typedef struct {
    uint32_t hash1, hash2;
    uint16_t w, h; /* of the original, in texels of 16 bits and rows */
    uint16_t group;
    uint16_t reserved;
    uint32_t offset; /* in the unpacked group */
} PictureEntry;

/* a group in memory */
typedef struct {
    uint8_t *data;   /* the pictures, NULL: not unpacked */
    uint8_t *packed; /* as on the disc, NULL: not there */
    uint32_t lastUse;
    int isBad; /* it could not be read since the last HdFilesRetry */
} Group;

/* The groups in a block stand one behind the other without gaps. */
#define STORE_MAX 64
typedef struct {
    uint8_t *memory;
    int size;
    int used;
    int count;
    struct {
        uint8_t **data; /* Group.data or Group.packed */
        Group *group;
        int size;
    } parts[STORE_MAX];
} Store;

static Store gUnpacked, gPacked;

static IndexHeader *gIndex; /* NULL: no pictures */
static GroupEntry *gGroupEntries;
static PictureEntry *gPictures;
static Group *gGroups;
static uint32_t gUseCount;

/* Bit for each size of picture that occurs. Most of the small uploads during play (palettes, digits) have another one
   and need no hash. */
#define SIZE_SET 1024
static uint32_t gSizes[SIZE_SET / 32];

#ifdef PROFILE
#include <arch/timer.h>
__typeof__(gHdFilesStats) gHdFilesStats;
#define STAT_ADD(name, value) (gHdFilesStats.name += (value))
#else
#define STAT_ADD(name, value) ((void)0)
#endif

static int SizeNumber(int w, int h) {
    return (w * 33 ^ h) & (SIZE_SET - 1);
}

/* ---- Files ---- */

/* Reads size bytes from the offset of a file to a buffer that has room for whole blocks of DISC_ALIGNMENT bytes.
   Returns 0 if that is not possible. */
static int FileRead(const char *name, uint32_t offset, uint8_t *buffer, int size) {
    int try;

    for (try = 0; try < READ_TRIES; try++) {
        int done = 0;
        file_t file;

        DiscCacheHold();
        file = fs_open(name, O_RDONLY);
        if (file == FILEHND_INVALID) {
            if (offset == 0) {
                DiscCacheRelease();
                return 0; /* the index: the disc has none */
            }
        } else {
            if (fs_seek(file, offset, SEEK_SET) == (off_t)offset) {
                while (done < size) {
                    int count = DiscRead(file, buffer + done, size - done < READ_SIZE ? size - done : READ_SIZE);

                    if (count <= 0) {
                        break;
                    }
                    done += count;
                }
            }
            fs_close(file);
            if (done == size) {
                DiscCacheRelease();
                return 1;
            }
        }
        DiscCacheRelease();
        thd_sleep(RETRY_DELAY);
    }
    return 0;
}

/* Size of a file, -1 if it does not exist. */
static int FileSize(const char *name) {
    file_t file = fs_open(name, O_RDONLY);
    int size;

    if (file == FILEHND_INVALID) {
        return -1;
    }
    size = fs_total(file);
    fs_close(file);
    return size;
}

/* ---- LZ4 ---- */

/* Copies in steps of 4 bytes if both addresses allow it. The areas may overlap if source > dest, or if they are at
   least 4 bytes apart. */
static inline uint8_t *BytesCopy(uint8_t *dest, const uint8_t *source, int count) {
    if ((((uintptr_t)dest ^ (uintptr_t)source) & 3) == 0 && count >= 8) {
        while ((uintptr_t)dest & 3) {
            *dest++ = *source++;
            count--;
        }
        for (; count >= 4; count -= 4) {
            *(uint32_t *)dest = *(const uint32_t *)source;
            dest += 4;
            source += 4;
        }
    }
    while (count-- > 0) {
        *dest++ = *source++;
    }
    return dest;
}

/* Unpacks a block. The packed data may stand at the end of the same buffer, see UNPACK_MARGIN. Returns 0 if the data
   is damaged. */
static int Lz4Unpack(const uint8_t *in, int inSize, uint8_t *out, int outSize) {
    const uint8_t *inEnd = in + inSize;
    uint8_t *start = out;
    uint8_t *outEnd = out + outSize;

    while (in < inEnd) {
        int token = *in++;
        int length = token >> 4;
        int distance;
        int byte;

        if (length == 15) {
            do {
                if (in >= inEnd) {
                    return 0;
                }
                byte = *in++;
                length += byte;
            } while (byte == 255);
        }
        if (length > inEnd - in || length > outEnd - out) {
            return 0;
        }
        out = BytesCopy(out, in, length);
        in += length;
        if (in == inEnd) { /* the last sequence has no repeated part */
            break;
        }
        if (inEnd - in < 2) {
            return 0;
        }
        distance = in[0] | in[1] << 8;
        in += 2;
        length = token & 15;
        if (length == 15) {
            do {
                if (in >= inEnd) {
                    return 0;
                }
                byte = *in++;
                length += byte;
            } while (byte == 255);
        }
        length += 4;
        if (distance == 0 || distance > out - start || length > outEnd - out) {
            return 0;
        }
        if (distance >= 4) {
            out = BytesCopy(out, out - distance, length);
        } else {
            do {
                *out = *(out - distance);
                out++;
            } while (--length > 0);
        }
    }
    return out == outEnd;
}

/* ---- Groups ---- */

#define ALIGNED(size) (((size) + DISC_ALIGNMENT - 1) & ~(DISC_ALIGNMENT - 1))

static int StoreInit(Store *store, int size) {
    store->memory = memalign(DISC_ALIGNMENT, size);
    store->size = size;
    STAT_ADD(memory, size);
    return store->memory != NULL;
}

/* Removes a part and moves those behind it, so that no gap remains. */
static void StoreRemove(Store *store, int number) {
    uint8_t *start = *store->parts[number].data;
    int size = store->parts[number].size;
    int i;

    memmove(start, start + size, store->memory + store->used - (start + size));
    *store->parts[number].data = NULL;
    store->used -= size;
    store->count--;
    for (i = number; i < store->count; i++) {
        store->parts[i] = store->parts[i + 1];
        *store->parts[i].data -= size;
    }
}

/* Makes room for a group; those that were not used for the longest time are removed for it. data: Group.data or
   Group.packed. Returns 0 if it is larger than the block. */
static int StoreAdd(Store *store, Group *group, uint8_t **data, int size) {
    size = ALIGNED(size);
    if (size > store->size) {
        return 0;
    }
    while (store->used + size > store->size || store->count == STORE_MAX) {
        int oldest = 0;
        int i;

        for (i = 1; i < store->count; i++) {
            if (store->parts[i].group->lastUse < store->parts[oldest].group->lastUse) {
                oldest = i;
            }
        }
        StoreRemove(store, oldest);
    }
    *data = store->memory + store->used;
    store->parts[store->count].data = data;
    store->parts[store->count].group = group;
    store->parts[store->count].size = size;
    store->count++;
    store->used += size;
    return 1;
}

/* Reads a group from the disc as it is. */
static int GroupRead(int number) {
    const GroupEntry *entry = &gGroupEntries[number];
    Group *group = &gGroups[number];

    if (!StoreAdd(&gPacked, group, &group->packed, entry->packedSize)) {
        return 0;
    }
    if (!FileRead(DATA_FILE, entry->sector * SECTOR_SIZE, group->packed, entry->packedSize)) {
        StoreRemove(&gPacked, gPacked.count - 1);
        return 0;
    }
    STAT_ADD(loads, 1);
    return 1;
}

/* Gets the pictures of a group. Returns 0 if that is not possible. */
static int GroupLoad(int number) {
    const GroupEntry *entry = &gGroupEntries[number];
    Group *group = &gGroups[number];
    int isLoaded = 1;
#ifdef PROFILE
    uint64_t time = timer_us_gettime64();
#endif

    if (group->isBad) {
        return 0;
    }
    group->lastUse = ++gUseCount;
    if (group->packed == NULL && !GroupRead(number)) {
        group->isBad = 1;
        return 0;
    }
    if (entry->flags & GROUP_KEEP) {
        group->data = memalign(DISC_ALIGNMENT, ALIGNED(entry->size));
        if (group->data == NULL) {
            return 0;
        }
        STAT_ADD(memory, ALIGNED(entry->size));
    } else if (!StoreAdd(&gUnpacked, group, &group->data, entry->size)) {
        return 0;
    }
    if (entry->packedSize != entry->size) {
        isLoaded = Lz4Unpack(group->packed, entry->packedSize, group->data, entry->size);
    } else {
        memcpy(group->data, group->packed, entry->size);
    }
    if (!isLoaded) {
        if (entry->flags & GROUP_KEEP) {
            free(group->data);
            group->data = NULL;
        } else {
            StoreRemove(&gUnpacked, gUnpacked.count - 1);
        }
        group->isBad = 1;
        return 0;
    }
    STAT_ADD(unpacks, 1);
#ifdef PROFILE
    gHdFilesStats.loadTime += timer_us_gettime64() - time;
#endif
    return 1;
}

void HdFilesRetry(void) {
    uint32_t i;

    if (gIndex != NULL) {
        for (i = 0; i < gIndex->groupCount; i++) {
            gGroups[i].isBad = 0;
        }
    }
}

/* ---- Index ---- */

/* Returns 1 if the numbers of the index fit together and into the file. */
static int IndexCheck(int size) {
    const IndexHeader *header = gIndex;
    uint32_t i;

    if (size < (int)sizeof(*header) || memcmp(header->magic, "UKHD", 4) != 0 || header->version != INDEX_VERSION
        || header->groupCount > 0xFFFF || header->pictureCount > 0xFFFFF
        || sizeof(*header) + header->groupCount * sizeof(GroupEntry) + header->pictureCount * sizeof(PictureEntry)
               > (uint32_t)size) {
        return 0;
    }
    for (i = 0; i < header->pictureCount; i++) {
        const PictureEntry *picture = &gPictures[i];

        if (picture->group >= header->groupCount || (picture->offset & 3)
            || picture->offset + (uint32_t)picture->w * picture->h * 8 > gGroupEntries[picture->group].size) {
            return 0;
        }
    }
    return 1;
}

int HdFilesInit(void) {
    int size = FileSize(INDEX_FILE);
    uint32_t i;

    if (size <= 0) {
        return 0;
    }
    gIndex = memalign(DISC_ALIGNMENT, (size + DISC_ALIGNMENT - 1) & ~(DISC_ALIGNMENT - 1));
    if (gIndex == NULL) {
        return 0;
    }
    if (FileRead(INDEX_FILE, 0, (uint8_t *)gIndex, size)) {
        gGroupEntries = (GroupEntry *)(gIndex + 1);
        gPictures = (PictureEntry *)(gGroupEntries + gIndex->groupCount);
        if (IndexCheck(size) && StoreInit(&gUnpacked, UNPACKED_SIZE) && StoreInit(&gPacked, PACKED_SIZE)
            && (gGroups = calloc(gIndex->groupCount, sizeof(Group))) != NULL) {
            for (i = 0; i < gIndex->pictureCount; i++) {
                int number = SizeNumber(gPictures[i].w, gPictures[i].h);

                gSizes[number >> 5] |= 1u << (number & 31);
            }
            for (i = 0; i < gIndex->groupCount; i++) {
                if ((gGroupEntries[i].flags & GROUP_KEEP) && GroupLoad(i)) {
                    StoreRemove(&gPacked, gPacked.count - 1);
                }
            }
            return 1;
        }
    }
    free(gUnpacked.memory);
    free(gPacked.memory);
    free(gIndex);
    gIndex = NULL;
    return 0;
}

/* The key of a picture: two hashes of its data as numbers of 32 bits. */
static void PictureHash(const void *data, int w, int h, uint32_t *hash1, uint32_t *hash2) {
    uint32_t h1 = 0x811C9DC5 ^ (uint32_t)(w << 16 | h);
    uint32_t h2 = 0x9E3779B9 + (uint32_t)(w << 16 | h);
    int count = w * h / 2;
    const uint16_t *halves = data;

#define HASH_STEP(d) \
    h1 = (h1 ^ (d)) * 0x01000193; \
    h1 ^= h1 >> 15; \
    h2 = (h2 << 5 | h2 >> 27) + (d); \
    h2 *= 0x85EBCA6B

    if (((uintptr_t)data & 3) == 0) {
        const uint32_t *words = data;

        for (; count > 0; count--) {
            uint32_t d = *words++;

            HASH_STEP(d);
        }
        halves = (const uint16_t *)words;
    } else {
        for (; count > 0; count--) {
            uint32_t d = halves[0] | (uint32_t)halves[1] << 16;

            halves += 2;
            HASH_STEP(d);
        }
    }
    if (w * h & 1) {
        uint32_t d = *halves;

        HASH_STEP(d);
    }
    STAT_ADD(hashed, w * h * 2);
    *hash1 = h1;
    *hash2 = h2;
}

const uint16_t *HdFilesFind(const void *data, int w, int h) {
    uint32_t hash1, hash2;
    int number = SizeNumber(w, h);
    int low, high;

    if (gIndex == NULL || !(gSizes[number >> 5] >> (number & 31) & 1) || ((uintptr_t)data & 1)) {
        return NULL;
    }
    PictureHash(data, w, h, &hash1, &hash2);
    low = 0;
    high = gIndex->pictureCount;
    while (low < high) {
        int middle = (low + high) >> 1;
        const PictureEntry *picture = &gPictures[middle];

        if (picture->hash1 < hash1 || (picture->hash1 == hash1 && picture->hash2 < hash2)) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    if (low < (int)gIndex->pictureCount) {
        const PictureEntry *picture = &gPictures[low];
        Group *group = &gGroups[picture->group];

        if (picture->hash1 == hash1 && picture->hash2 == hash2 && picture->w == w && picture->h == h
            && (group->data != NULL || GroupLoad(picture->group))) {
            group->lastUse = ++gUseCount;
            STAT_ADD(found, 1);
            return (const uint16_t *)(group->data + picture->offset);
        }
    }
    STAT_ADD(missed, 1);
    return NULL;
}
