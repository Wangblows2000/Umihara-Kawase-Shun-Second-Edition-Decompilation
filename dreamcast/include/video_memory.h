/* Memory for textures (dreamcast/src/video_memory.c), instead of pvr_mem_malloc and pvr_mem_free. */
#ifndef VIDEO_MEMORY_H
#define VIDEO_MEMORY_H

#include <dc/pvr.h>

void VideoMemoryInit(void); /* after pvr_init */
/* NULL if there is no room of this size in one piece */
pvr_ptr_t VideoMemoryAlloc(int size);
void VideoMemoryFree(pvr_ptr_t memory);
int VideoMemoryAvailable(void); /* free bytes, also in several pieces */

#endif /* VIDEO_MEMORY_H */
