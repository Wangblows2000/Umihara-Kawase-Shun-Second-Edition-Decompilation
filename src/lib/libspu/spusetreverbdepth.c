/* libspu spusetreverbdepth.c: SpuSetReverbDepth */

#include "libspu/libspu_int.h"

extern short _spu_rev_depth_l;
extern short _spu_rev_depth_r;

long SpuSetReverbDepth(SpuReverbAttr *attr)
{
    u_long mask = attr->mask;
    int all = (mask == 0);

    if (all || (mask & SPU_REV_DEPTHL)) {
        _spu_RXX->rvolL = attr->depth.left;
        _spu_rev_depth_l = attr->depth.left;
    }
    if (all || (mask & SPU_REV_DEPTHR)) {
        _spu_RXX->rvolR = attr->depth.right;
        _spu_rev_depth_r = attr->depth.right;
    }
    return 0;
}
