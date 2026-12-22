/* libsnd vab_open.c: opening of VABs */

#include "libsnd/libsnd_int.h"

short _SsVabOpenHeadWithMode(u_char *addr, short vabid, long (*alloc)(), long sb);
long _SsVabDummy();

/* sb: address in the sound memory for the waveforms */
short SsVabOpenHeadSticky(u_char *addr, short vabid, long sb)
{
    return _SsVabOpenHeadWithMode(addr, vabid, _SsVabDummy, sb);
}

/* the same */
short SsVabFakeHead(u_char *addr, short vabid, long sb)
{
    return _SsVabOpenHeadWithMode(addr, vabid, _SsVabDummy, sb);
}

/* allocation function of both: returns the address that the program has given */
long _SsVabDummy(long a, long b)
{
    return b;
}

/* Takes a VAB number (vabid, or any free one for -1), checks the header at addr
   and computes the addresses of the waveforms from the one that alloc returns.
   Returns the VAB number, or -1. */
short _SsVabOpenHeadWithMode(u_char *addr, short vabid, long (*alloc)(), long sb)
{
    long vag_lens[256];
    u_long form;
    short vab_id;
    VabHdr *hdr;
    SVM_PROG *prog;
    u_char *p;
    u_short *vag_size;
    long i;
    long n;
    u_char vs; /* number of the last waveform */
    u_short sz;
    u_long spu_addr;

    vab_id = SVM_VAB_MAX;
    if (_spu_getInTransfer() == 1) {
        return -1;
    }
    _spu_setInTransfer(1);
    if (vabid < SVM_VAB_MAX) {
        if (vabid == -1) {
            for (i = 0; i < SVM_VAB_MAX; i++) {
                if (_svm_vab_used[i] == 0) {
                    _svm_vab_used[i] = 1;
                    _svm_vab_count++;
                    vab_id = i;
                    break;
                }
            }
        } else if (_svm_vab_used[vabid] == 0) {
            _svm_vab_used[vabid] = 1;
            _svm_vab_count++;
            vab_id = vabid;
        }
    } else {
        goto fail;
    }
    if (vab_id >= SVM_VAB_MAX) {
    fail:
        _spu_setInTransfer(0);
        return -1;
    }
    p = addr;
    _svm_vab_vh[vab_id] = (VabHdr *)p;
    p += sizeof(VabHdr);
    hdr = (VabHdr *)addr;
    _svm_vab_not_send_size = 0;
    form = hdr->form;
    /* the identification is "VABp" */
    if ((form >> 8) != 0x564142) {
        _svm_vab_used[vab_id] = 0;
        _spu_setInTransfer(0);
        _svm_vab_count--;
        return -1;
    }
    if ((form & 0xFF) == 'p' && hdr->ver >= 5) {
        kMaxPrograms = 128;
    } else {
        kMaxPrograms = 64;
    }
    if (hdr->ps > kMaxPrograms) {
        _svm_vab_used[vab_id] = 0;
        _spu_setInTransfer(0);
        _svm_vab_count--;
        return -1;
    }
    _svm_vab_pg[vab_id] = (ProgAtr *)p;
    prog = (SVM_PROG *)p;
    p += kMaxPrograms * sizeof(ProgAtr);
    for (i = 0, n = 0; i < kMaxPrograms; i++) {
        prog[i].index = n;
        if (prog[i].tones != 0) {
            n++;
        }
    }
    n = 0;
    _svm_vab_tn[vab_id] = (VagAtr *)p;
    p += hdr->ps * 16 * sizeof(VagAtr);
    vag_size = (u_short *)p;
    vs = hdr->vs;
    for (i = 0; i < 256; i++) {
        if (i <= vs) {
            sz = *vag_size;
            if (hdr->ver >= 5) {
                vag_lens[i] = sz << 3;
            } else {
                vag_lens[i] = sz << 2;
            }
            n += vag_lens[i];
        }
        vag_size++;
    }
    n = (n + 0x3F) & ~0x3F; /* the DMA sends blocks of 64 bytes */
    spu_addr = alloc(n, sb, vab_id);
    if (spu_addr == -1) {
        return -1;
    }
    if (spu_addr + n > SPU_MEM_SIZE) {
        _svm_vab_used[vab_id] = 0;
        _spu_setInTransfer(0);
        _svm_vab_count--;
        return -1;
    }
    _svm_vab_start[vab_id] = spu_addr;
    n = 0;
    for (i = 0; i <= vs; i++) {
        n += vag_lens[i];
        if (i % 2 == 0) {
            prog[i / 2].vag_addr[0] = (spu_addr + n) >> 3;
        } else {
            prog[i / 2].vag_addr[1] = (spu_addr + n) >> 3;
        }
    }
    _svm_vab_total[vab_id] = n;
    _svm_vab_used[vab_id] = 2; /* the waveforms are missing */
    return vab_id;
}
