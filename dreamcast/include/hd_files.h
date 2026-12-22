/* Pictures in double resolution on the disc: dreamcast/src/hd_files.c. */
#ifndef HD_FILES_H
#define HD_FILES_H

#include <stdint.h>

/* Reads the index and the groups that always stay in memory (the player). Returns 0 if the disc has no such
   pictures. */
int HdFilesInit(void);

/* Looks for the picture that LoadImage gets as w x h texels of 16 bits. Returns 2 * h rows of 2 * w texels, valid
   until the next call, or NULL if there is none. Reads the disc if the group of the picture is not in memory. */
const uint16_t *HdFilesFind(const void *data, int w, int h);

/* A stage or menu begins: groups that could not be read are tried again when they are wanted. */
void HdFilesRetry(void);

#ifdef PROFILE
extern struct {
    int found, missed; /* pictures */
    int hashed;        /* bytes */
    int loads;         /* groups read from the disc */
    int unpacks;       /* groups unpacked */
    int loadTime;      /* microseconds of all of them */
    int memory;        /* bytes for the groups */
} gHdFilesStats;
#endif

#endif /* HD_FILES_H */
