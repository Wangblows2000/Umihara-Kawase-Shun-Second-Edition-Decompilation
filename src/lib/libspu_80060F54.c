#include "snd_int.h"

extern short D_8007E820;
extern short D_8007E822;

/* SpuSetReverbDepth */
long SpuSetReverbDepth(SpuReverbAttr *attr)
{
    u_long mask = attr->mask;
    int all = (mask == 0);

    if (all || (mask & 2)) {
        D_8007E798->rvolL = attr->depth.left;
        D_8007E820 = attr->depth.left;
    }
    if (all || (mask & 4)) {
        D_8007E798->rvolR = attr->depth.right;
        D_8007E822 = attr->depth.right;
    }
    return 0;
}
