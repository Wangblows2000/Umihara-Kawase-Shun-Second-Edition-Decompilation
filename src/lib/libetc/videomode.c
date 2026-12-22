#include "lib.h"
#include "psyq/libetc.h"

extern int video_mode; /* MODE_NTSC or MODE_PAL */

int SetVideoMode(int mode)
{
    int old = video_mode;
    video_mode = mode;
    return old;
}

int GetVideoMode(void)
{
    return video_mode;
}
