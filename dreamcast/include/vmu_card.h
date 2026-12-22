/* Files on the memory card (VMU): dreamcast/src/save/memcard_file.c. Only plain C types, because this header is
   included with the headers of the game (src/save/memcard.c) and with those of KallistiOS. */
#ifndef DREAMCAST_VMU_CARD_H
#define DREAMCAST_VMU_CARD_H

#define VMU_CARD_BLOCK_SIZE 512
#define VMU_CARD_NAME_LENGTH 12   /* a shorter name ends with 0 */
#define VMU_CARD_HEADER_SIZE 0x80 /* titles, palette, CRC */
#define VMU_CARD_ICON_SIZE 0x200  /* 32x32 pixels, 4 bits */
#define VMU_CARD_DATA_OFFSET (VMU_CARD_HEADER_SIZE + VMU_CARD_ICON_SIZE)

/* state of the card; the values of CARD_READY ... in game/save.h */
#define VMU_CARD_READY 0
#define VMU_CARD_NONE 1
#define VMU_CARD_ERROR 2
#define VMU_CARD_UNFORMATTED 4

/* result of VmuCardWriteFile; -1 = error */
#define VMU_CARD_WRITE_OK 0
#define VMU_CARD_WRITE_FULL 1

void CardInit(void); /* the function of game/save.h */

/* Makes the first card in the controller ports the current one and reads its directory, unless that is known. */
int VmuCardMount(void);
/* Whether a card was inserted or removed since then. Takes no time. */
int VmuCardIsChanged(void);
/* Counts up whenever another directory was read or the directory was changed. */
unsigned int VmuCardGetRevision(void);
/* -1 when the card is not ready */
int VmuCardGetFreeBlocks(void);

/* Gives the name of the first file at or behind a place in the directory. Returns the next place, 0 = no more. */
int VmuCardNextFile(int place, char *name, short *blocks);
int VmuCardFileExists(const char *name);
/* Reads up to maxBlocks blocks from block first on. Returns how many, -1 = error. */
int VmuCardReadFile(const char *name, int first, void *buffer, int maxBlocks);
/* Replaces a file of the same name. */
int VmuCardWriteFile(const char *name, const void *buffer, int blocks);
/* Changes the name and writes the first blocks of the file again. The three functions return 0 = done, -1 = error. */
int VmuCardRenameFile(const char *name, const char *newName, const void *buffer, int blocks);
int VmuCardDeleteFile(const char *name);
int VmuCardFormat(void);

/* Writes the header and the icon in front of dataSize bytes that stand at file + VMU_CARD_DATA_OFFSET already.
   vmuTitle: up to 16 characters (ASCII and half-width kana) for the screen of the VMU,
   title: up to 32 bytes of Shift-JIS for the file manager of the console,
   palette, icon: 16 colors of 15 bits and 16x16 pixels of 4 bits, as in a file of the PlayStation. */
void VmuCardMakeHeader(void *file, const char *vmuTitle, const char *title, const unsigned char *palette,
                       const unsigned char *icon, int dataSize);

#endif /* DREAMCAST_VMU_CARD_H */
