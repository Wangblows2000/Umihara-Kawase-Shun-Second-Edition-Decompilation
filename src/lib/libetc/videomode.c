#include "lib.h"

extern int video_mode; /* video mode */

/* SetVideoMode */
int SetVideoMode(int mode)
{
    int old = video_mode;
    video_mode = mode;
    return old;
}

/* GetVideoMode */
int GetVideoMode(void)
{
    return video_mode;
}
