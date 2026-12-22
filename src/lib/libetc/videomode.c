/* libetc videomode.c: video mode, MODE_NTSC or MODE_PAL */

#include "lib.h"
#include "psyq/libetc.h"

extern int video_mode; /* MODE_NTSC or MODE_PAL */

/* only stores it; returns the old one */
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
