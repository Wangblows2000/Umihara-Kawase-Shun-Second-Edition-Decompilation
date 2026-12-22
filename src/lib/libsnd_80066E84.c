#include "lib.h"

extern u_char D_800BC960[]; /* _svm_vab_used */
extern u_long D_800BC938;   /* _svm_vab_total_size */
extern short D_8007F218;    /* _svm_vab_tid */
extern u_long D_800BC978[]; /* _svm_vab_size */
extern u_long D_800BC9C0[]; /* _svm_vab_start */

void SpuSetTransferMode(long mode);
u_long SpuSetTransferStartAddr(u_long addr);
u_long SpuWritePartly(u_char *addr, u_long size);
void _spu_setInTransfer(long mode);

/* SsVabTransBodyPartly */
short SsVabTransBodyPartly(u_char *addr, u_long bufsize, short vabid)
{
    u_long size;
    short tid;

    if ((u_short)vabid > 16 || D_800BC960[vabid] != 2) {
        _spu_setInTransfer(0);
        return -1;
    }
    if (D_800BC938 == 0) {
        D_800BC938 = D_800BC978[vabid];
        D_8007F218 = vabid;
        SpuSetTransferMode(0);
        if (SpuSetTransferStartAddr(D_800BC9C0[vabid]) == 0) {
            D_800BC938 = 0;
            D_8007F218 = -1;
            _spu_setInTransfer(0);
            return -1;
        }
    }
    tid = D_8007F218;
    if (tid != vabid) {
        _spu_setInTransfer(0);
        return -1;
    }
    size = bufsize;
    if (D_800BC938 < bufsize) {
        size = D_800BC938;
    }
    _spu_setInTransfer(1);
    SpuWritePartly(addr, size);
    D_800BC938 -= size;
    if (D_800BC938 != 0) {
        return -2;
    }
    D_8007F218 = -1;
    D_800BC938 = 0;
    D_800BC960[tid] = 1;
    return tid;
}
