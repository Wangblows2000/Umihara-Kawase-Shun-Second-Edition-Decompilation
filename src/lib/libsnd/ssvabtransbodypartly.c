/* libsnd ssvabtransbodypartly.c: SsVabTransBodyPartly */

#include "libsnd/libsnd_int.h"

extern short _svm_vab_tid; /* VAB that is sent, -1 none */

/* Sends the next bufsize bytes of the waveforms to the sound memory. Returns the
   VAB number after the last part, -2 if there is more, -1 on error. */
short SsVabTransBodyPartly(u_char *addr, u_long bufsize, short vabid)
{
    u_long size;
    short tid;

    if ((u_short)vabid > SVM_VAB_MAX || _svm_vab_used[vabid] != 2) {
        _spu_setInTransfer(0);
        return -1;
    }
    if (_svm_vab_not_send_size == 0) {
        _svm_vab_not_send_size = _svm_vab_total[vabid];
        _svm_vab_tid = vabid;
        SpuSetTransferMode(SpuTransByDMA);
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
