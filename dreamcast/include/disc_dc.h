/* Reading from the disc: dreamcast/src/system/disc_read.c. */
#ifndef DREAMCAST_DISC_DC_H
#define DREAMCAST_DISC_DC_H

#include <kos/fs.h>

#define DISC_ALIGNMENT 32 /* of the buffers */

/* Reads up to size bytes at the position of the file. Returns their number, 0 at the end of the file, or -1 after an
   error; then the position is the same as before. */
int DiscRead(file_t file, void *buffer, int size);

#endif
