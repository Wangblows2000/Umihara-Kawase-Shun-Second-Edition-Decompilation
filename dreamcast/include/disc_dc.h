/* Reading from the disc: dreamcast/src/system/disc_read.c and disc_cache.c. */
#ifndef DREAMCAST_DISC_DC_H
#define DREAMCAST_DISC_DC_H

#include <kos/fs.h>

#define DISC_ALIGNMENT 32 /* of the buffers */

/* Reads up to size bytes at the position of the file. Returns their number, 0 at the end of the file, or -1 after an
   error; then the position is the same as before. */
int DiscRead(file_t file, void *buffer, int size);

/* Starts the thread that reads the files of the stages and of the music into free memory while the game does not use
   the drive. */
void DiscCacheInit(void);

/* Returns a file ("/cd/NAME.BIN") and its size if it is in memory already, else NULL. It stays there. */
const unsigned char *DiscCacheFind(const char *path, int *size);

/* Between these two calls the drive belongs to the caller; they can be nested. The thread of the cache ends the part
   that it reads just now, which takes less than 0.1 s. */
void DiscCacheHold(void);
void DiscCacheRelease(void);

#endif
