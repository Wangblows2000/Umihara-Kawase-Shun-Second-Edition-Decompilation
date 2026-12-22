#include "lib.h"

extern u_char _svm_vab_used[]; /* _svm_vab_used */
extern u_long _svm_vab_not_send_size;   /* _svm_vab_total_size */
extern short _svm_vab_tid;    /* _svm_vab_tid */
extern u_long _svm_vab_total[]; /* _svm_vab_size */
extern u_long _svm_vab_start[]; /* _svm_vab_start */

void SpuSetTransferMode(long mode);
u_long SpuSetTransferStartAddr(u_long addr);
u_long SpuWritePartly(u_char *addr, u_long size);
void _spu_setInTransfer(long mode);

/* SsVabTransBodyPartly */
short SsVabTransBodyPartly(u_char *addr, u_long bufsize, short vabid)
{
    u_long size;
    short tid;

    if ((u_short)vabid > 16 || _svm_vab_used[vabid] != 2) {
        _spu_setInTransfer(0);
        return -1;
    }
    if (_svm_vab_not_send_size == 0) {
        _svm_vab_not_send_size = _svm_vab_total[vabid];
        _svm_vab_tid = vabid;
        SpuSetTransferMode(0);
        if (SpuSetTransferStartAddr(_svm_vab_start[vabid]) == 0) {
            _svm_vab_not_send_size = 0;
            _svm_vab_tid = -1;
            _spu_setInTransfer(0);
            return -1;
        }
    }
    tid = _svm_vab_tid;
    if (tid != vabid) {
        _spu_setInTransfer(0);
        return -1;
    }
    size = bufsize;
    if (_svm_vab_not_send_size < bufsize) {
        size = _svm_vab_not_send_size;
    }
    _spu_setInTransfer(1);
    SpuWritePartly(addr, size);
    _svm_vab_not_send_size -= size;
    if (_svm_vab_not_send_size != 0) {
        return -2;
    }
    _svm_vab_tid = -1;
    _svm_vab_not_send_size = 0;
    _svm_vab_used[tid] = 1;
    return tid;
}
