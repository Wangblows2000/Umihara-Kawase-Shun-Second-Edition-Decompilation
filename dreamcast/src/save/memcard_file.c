/* Memory card (VMU) on the maple bus: its files as whole blocks, for memcard.c. One card is current: the first
   one in the order of the ports and slots. Its root block, FAT and directory stay in memory until the card is
   removed, so only a new card costs the time to read them (15 blocks, a quarter of a second). All functions
   wait for the card; the VBlank thread goes on during that time. They are only called by the game thread. */
#include <string.h>

#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <dc/vmu_pkg.h>
#include <dc/vmufs.h>
#include <kos/net.h>

#include "vmu_card.h"
#include "vmu_lcd.h"

/* Layout of a formatted card. All cards for the console have it, larger ones show several of this kind. */
#define ROOT_BLOCK 255
#define FAT_BLOCK 254
#define DIR_BLOCK 253 /* the first; the others stand before it */
#define DIR_BLOCKS 13
#define USER_BLOCKS 200
#define TOTAL_BLOCKS 256
#define DIR_ENTRIES (DIR_BLOCKS * (int)(VMU_BLOCK_SIZE / sizeof(vmu_dir_t)))
#define ROOT_MAGIC 0x55

static maple_device_t *sDevice;
static volatile int sIsRemoved; /* set in the interrupt when sDevice is gone, also if it is back already */
static int sIsKnown;            /* sState and the blocks below are those of the card */
static int sState = VMU_CARD_NONE;
static unsigned int sRevision;
static vmu_root_t sRoot;
static uint16_t sFat[TOTAL_BLOCKS];
static vmu_dir_t sDir[DIR_ENTRIES];

/* The display of the VMU stands still from this line to the end of the function: for all that talk to the card. */
#define HOLD_DISPLAY() __attribute__((cleanup(DisplayRelease))) int hold = VmuLcdHold()

static void DisplayRelease(int *hold) {
    (void)hold;
    VmuLcdRelease();
}

static void OnDetach(maple_device_t *device, void *data) {
    (void)data;
    if (device == sDevice) {
        sIsRemoved = 1;
    }
}

/* Called at the start of the program. */
void CardInit(void) {
    maple_detach_callback(MAPLE_FUNC_MEMCARD, OnDetach, NULL);
}

int VmuCardIsChanged(void) {
    return sIsRemoved || maple_enum_type(0, MAPLE_FUNC_MEMCARD) != sDevice;
}

static int ReadCard(void) {
    HOLD_DISPLAY();
    size_t i;

    if (vmufs_root_read(sDevice, &sRoot) != 0) {
        return VMU_CARD_ERROR;
    }
    for (i = 0; i < sizeof(sRoot.magic); i++) {
        if (sRoot.magic[i] != ROOT_MAGIC) {
            return VMU_CARD_UNFORMATTED;
        }
    }
    if (sRoot.fat_size != 1 || sRoot.fat_loc >= TOTAL_BLOCKS || sRoot.dir_size == 0 || sRoot.dir_size > DIR_BLOCKS
        || sRoot.dir_loc >= TOTAL_BLOCKS || sRoot.dir_loc < sRoot.dir_size || sRoot.blk_cnt > TOTAL_BLOCKS) {
        return VMU_CARD_ERROR;
    }
    if (vmufs_fat_read(sDevice, &sRoot, sFat) != 0 || vmufs_dir_read(sDevice, &sRoot, sDir) != 0) {
        return VMU_CARD_ERROR;
    }
    return VMU_CARD_READY;
}

int VmuCardMount(void) {
    if (sIsKnown && sState != VMU_CARD_ERROR && !VmuCardIsChanged()) {
        return sState;
    }
    do { /* again if the card is changed meanwhile */
        sDevice = NULL;
        sIsRemoved = 0;
        sDevice = maple_enum_type(0, MAPLE_FUNC_MEMCARD);
        if (sDevice == NULL) {
            sState = VMU_CARD_NONE;
        } else {
            sState = ReadCard();
            if (sState == VMU_CARD_ERROR && !sIsRemoved) {
                sState = ReadCard();
            }
        }
    } while (VmuCardIsChanged());
    sIsKnown = 1;
    sRevision++;
    return sState;
}

unsigned int VmuCardGetRevision(void) {
    return sRevision;
}

/* Whether the directory in memory is that of the card in the slot */
static int IsReady(void) {
    return sIsKnown && sState == VMU_CARD_READY && !VmuCardIsChanged();
}

/* After an error while writing: the card is read again before the next access. */
static int Fail(void) {
    sIsKnown = 0;
    sRevision++;
    return -1;
}

int VmuCardGetFreeBlocks(void) {
    return sIsKnown && sState == VMU_CARD_READY ? vmufs_fat_free(&sRoot, sFat) : -1;
}

int VmuCardNextFile(int place, char *name, short *blocks) {
    int count = sRoot.dir_size * (VMU_BLOCK_SIZE / sizeof(vmu_dir_t));

    if (!IsReady()) {
        return 0;
    }
    for (; place < count; place++) {
        if (sDir[place].filetype != VMU_FILE_NONE) {
            memcpy(name, sDir[place].filename, VMU_FILENAME_SIZE);
            *blocks = sDir[place].filesize;
            return place + 1;
        }
    }
    return 0;
}

int VmuCardFileExists(const char *name) {
    return IsReady() && vmufs_dir_find(&sRoot, sDir, name) >= 0;
}

int VmuCardReadFile(const char *name, int first, void *buffer, int maxBlocks) {
    HOLD_DISPLAY();
    int index, block, i;

    if (!IsReady() || (index = vmufs_dir_find(&sRoot, sDir, name)) < 0) {
        return -1;
    }
    block = sDir[index].firstblk;
    for (i = 0; i < sDir[index].filesize && i < first + maxBlocks; i++) {
        if (block >= sRoot.blk_cnt) { /* the end of the file or damaged */
            return -1;
        }
        if (i >= first) {
            if (vmu_block_read(sDevice, block, (uint8_t *)buffer + (i - first) * VMU_BLOCK_SIZE) != 0) {
                return -1;
            }
        }
        block = sFat[block];
    }
    return i > first ? i - first : 0;
}

/* The FAT goes first: if the card is pulled out in between, blocks are lost but no file is damaged. */
static int WriteTables(void) {
    if (vmufs_fat_write(sDevice, &sRoot, sFat) != 0 || vmufs_dir_write(sDevice, &sRoot, sDir) != 0) {
        return Fail();
    }
    sRevision++;
    return 0;
}

int VmuCardWriteFile(const char *name, const void *buffer, int blocks) {
    HOLD_DISPLAY();
    vmu_dir_t entry;
    int index, freeBlocks;

    if (!IsReady()) {
        return -1;
    }
    index = vmufs_dir_find(&sRoot, sDir, name);
    freeBlocks = vmufs_fat_free(&sRoot, sFat);
    if (index >= 0) {
        freeBlocks += sDir[index].filesize;
    }
    if (freeBlocks < blocks || (index < 0 && vmufs_dir_free(&sRoot, sDir) == 0)) {
        return VMU_CARD_WRITE_FULL;
    }
    if (index >= 0 && vmufs_file_delete(&sRoot, sFat, sDir, name) != 0) {
        return Fail();
    }
    memset(&entry, 0, sizeof(entry));
    entry.filetype = VMU_FILE_DATA;
    entry.copyprotect = VMU_FILE_COPYABLE;
    strncpy(entry.filename, name, VMU_FILENAME_SIZE);
    vmufs_dir_fill_time(&entry);
    if (vmufs_file_write(sDevice, &sRoot, sFat, sDir, &entry, buffer, blocks) != 0) {
        return Fail();
    }
    return WriteTables() == 0 ? VMU_CARD_WRITE_OK : -1;
}

int VmuCardRenameFile(const char *name, const char *newName, const void *buffer, int blocks) {
    HOLD_DISPLAY();
    int index, block, i;

    if (!IsReady() || (index = vmufs_dir_find(&sRoot, sDir, name)) < 0 || sDir[index].filesize < blocks) {
        return -1;
    }
    block = sDir[index].firstblk;
    for (i = 0; i < blocks; i++) {
        if (block >= sRoot.blk_cnt
            || vmu_block_write(sDevice, block, (const uint8_t *)buffer + i * VMU_BLOCK_SIZE) != 0) {
            return Fail();
        }
        block = sFat[block];
    }
    strncpy(sDir[index].filename, newName, VMU_FILENAME_SIZE);
    sDir[index].dirty = true;
    if (vmufs_dir_write(sDevice, &sRoot, sDir) != 0) {
        return Fail();
    }
    sRevision++;
    return 0;
}

int VmuCardDeleteFile(const char *name) {
    HOLD_DISPLAY();
    if (!IsReady() || vmufs_dir_find(&sRoot, sDir, name) < 0) {
        return -1;
    }
    if (vmufs_file_delete(&sRoot, sFat, sDir, name) != 0) {
        return Fail();
    }
    /* here the directory goes first, for the reason given above */
    if (vmufs_dir_write(sDevice, &sRoot, sDir) != 0) {
        return Fail();
    }
    return WriteTables();
}

/* Writes an empty directory, the FAT and the root block. The root block is the last one, so that the card
   still counts as unformatted if this fails. */
int VmuCardFormat(void) {
    HOLD_DISPLAY();
    vmu_dir_t date;
    int i;

    if (!sIsKnown || sState != VMU_CARD_UNFORMATTED || VmuCardIsChanged()) {
        return -1;
    }
    Fail(); /* whatever happens, the card is read again */
    memset(&sRoot, 0, sizeof(sRoot));
    memset(sRoot.magic, ROOT_MAGIC, sizeof(sRoot.magic));
    vmufs_dir_fill_time(&date);
    sRoot.timestamp = date.timestamp;
    sRoot.unk1[0] = ROOT_BLOCK; /* last block of the card, a halfword */
    sRoot.unk1[4] = ROOT_BLOCK; /* place of this block, a halfword */
    sRoot.fat_loc = FAT_BLOCK;
    sRoot.fat_size = 1;
    sRoot.dir_loc = DIR_BLOCK;
    sRoot.dir_size = DIR_BLOCKS;
    sRoot.blk_cnt = USER_BLOCKS;
    sRoot.unk2[0] = 31;   /* reserved blocks, as the file manager of the console writes it */
    sRoot.unk2[4] = 0x80; /* the same: largest VMU game in blocks */
    for (i = 0; i < TOTAL_BLOCKS; i++) {
        sFat[i] = VMU_FAT_UNALLOCATED;
    }
    sFat[ROOT_BLOCK] = VMU_FAT_LAST_IN_FILE;
    sFat[FAT_BLOCK] = VMU_FAT_LAST_IN_FILE;
    for (i = DIR_BLOCK; i > DIR_BLOCK - DIR_BLOCKS + 1; i--) {
        sFat[i] = i - 1;
    }
    sFat[i] = VMU_FAT_LAST_IN_FILE;
    memset(sDir, 0, sizeof(sDir));
    for (i = 0; i < DIR_ENTRIES; i++) {
        sDir[i].dirty = true;
    }
    if (vmufs_dir_write(sDevice, &sRoot, sDir) != 0 || vmufs_fat_write(sDevice, &sRoot, sFat) != 0
        || vmufs_root_write(sDevice, &sRoot) != 0) {
        return -1;
    }
    return 0;
}

/* The icon is shown at twice its size. Color 0 is transparent, as on the PlayStation. */
void VmuCardMakeHeader(void *file, const char *vmuTitle, const char *title, const unsigned char *palette,
                       const unsigned char *icon, int dataSize) {
    vmu_hdr_t *header = file;
    uint8_t *pixels = (uint8_t *)file + VMU_CARD_HEADER_SIZE;
    int i, x, y, color;

    memset(header, 0, sizeof(*header));
    memset(header->desc_short, ' ', sizeof(header->desc_short));
    memset(header->desc_long, ' ', sizeof(header->desc_long));
    memcpy(header->desc_short, vmuTitle, strnlen(vmuTitle, sizeof(header->desc_short)));
    memcpy(header->desc_long, title, strnlen(title, sizeof(header->desc_long)));
    strcpy(header->app_id, "UMIHARA KAWASE");
    header->icon_cnt = 1;
    header->eyecatch_type = VMUPKG_EC_NONE;
    header->data_len = dataSize;
    for (i = 0; i < 16; i++) {
        color = palette[i * 2] | palette[i * 2 + 1] << 8;
        if (color != 0) {
            header->icon_pal[i] = 0xF000 | (color >> 1 & 0xF) << 8 | (color >> 6 & 0xF) << 4 | (color >> 11 & 0xF);
        }
    }
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 16; x++) {
            /* the left pixel is in the low half of a byte there and in the high half here */
            color = icon[y / 2 * 8 + x / 2] >> (x & 1) * 4 & 0xF;
            *pixels++ = color << 4 | color;
        }
    }
    header->crc = net_crc16ccitt(file, VMU_CARD_DATA_OFFSET + dataSize, 0);
}
