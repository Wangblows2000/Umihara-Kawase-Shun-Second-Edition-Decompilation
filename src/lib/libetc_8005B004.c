#include "lib.h"

extern int D_8007E788; /* video mode */

/* SetVideoMode */
int SetVideoMode(int mode)
{
    int old = D_8007E788;
    D_8007E788 = mode;
    return old;
}

/* GetVideoMode */
int GetVideoMode(void)
{
    return D_8007E788;
}
