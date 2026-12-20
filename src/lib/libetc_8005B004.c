#include "lib.h"

extern int D_8007E788; /* video mode */

/* SetVideoMode */
int func_8005B004(int mode)
{
    int old = D_8007E788;
    D_8007E788 = mode;
    return old;
}

/* GetVideoMode */
int func_8005B018(void)
{
    return D_8007E788;
}
