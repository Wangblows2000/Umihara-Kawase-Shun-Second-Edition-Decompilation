#include "libsnd/libsnd_int.h"

short _SsVabOpenHeadWithMode(u_char *addr, short vabid, long (*alloc)(), long sb);
long _SsVabDummy();

/* SsVabOpenHeadSticky */
short SsVabOpenHeadSticky(u_char *addr, short vabid, long sb)
{
    return _SsVabOpenHeadWithMode(addr, vabid, _SsVabDummy, sb);
}

/* SsVabFakeHead */
short SsVabFakeHead(u_char *addr, short vabid, long sb)
{
    return _SsVabOpenHeadWithMode(addr, vabid, _SsVabDummy, sb);
}

/* _SsVabDummy */
long _SsVabDummy(long a, long b)
{
    return b;
}

typedef struct {
    u_long form;     /* 0x00 */
    long ver;        /* 0x04 */
    long id;         /* 0x08 */
    u_long fsize;    /* 0x0C */
    u_short reserved0; /* 0x10 */
    u_short ps;      /* 0x12 */
    u_short ts;      /* 0x14 */
    u_short vs;      /* 0x16 */
} VabHdr;

/* ProgAtr as the voice manager keeps it */
typedef struct {
    u_char tones;
    u_char pad1[7];
    long reserved1;      /* 0x08 index of the first used program */
    u_short vag_addr[2]; /* 0x0C SPU addresses of the VAGs, >> 3 */
} SVM_PROG;

extern u_char _svm_vab_used[];     /* _svm_vab_used */
extern u_short _svm_vab_count;      /* _svm_vab_count */
extern VabHdr *_svm_vab_vh[];    /* _svm_vab_vh */
extern long _svm_vab_not_send_size;
extern short kMaxPrograms;        /* kMaxPrograms */
extern SVM_PROG *_svm_vab_pg[];  /* _svm_vab_pg */
extern VagAtr *_svm_vab_tn[];    /* _svm_vab_tn */
extern long _svm_vab_start[];       /* _svm_vab_start */
extern long _svm_vab_total[];       /* _svm_vab_total */
long _spu_getInTransfer(void);       /* _spu_getInTransfer */
void _spu_setInTransfer(long mode);  /* _spu_setInTransfer */

/* _SsVabOpenHeadWithMode: the original keeps the constant 1 of the in-transfer test in s1 and branches straight to the epilogue */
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
    u_char vs;
    u_short sz;
    u_long spu_addr;

    vab_id = 16;
    if (_spu_getInTransfer() == 1) {
        return -1;
    }
    _spu_setInTransfer(1);
    if (vabid < 16) {
        if (vabid == -1) {
            for (i = 0; i < 16; i++) {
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
    if (vab_id >= 16) {
    fail:
        _spu_setInTransfer(0);
        return -1;
    }
    p = addr;
    _svm_vab_vh[vab_id] = (VabHdr *)p;
    p += 0x20;
    hdr = (VabHdr *)addr;
    _svm_vab_not_send_size = 0;
    form = hdr->form;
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
    _svm_vab_pg[vab_id] = (SVM_PROG *)p;
    prog = (SVM_PROG *)p;
    p += kMaxPrograms * 16;
    for (i = 0, n = 0; i < kMaxPrograms; i++) {
        prog[i].reserved1 = n;
        if (prog[i].tones != 0) {
            n++;
        }
    }
    n = 0;
    _svm_vab_tn[vab_id] = (VagAtr *)p;
    p += hdr->ps * 512;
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
    n = (n + 0x3F) & ~0x3F;
    spu_addr = alloc(n, sb, vab_id);
    if (spu_addr == -1) {
        return -1;
    }
    if (spu_addr + n > 0x80000) {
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
    _svm_vab_used[vab_id] = 2;
    return vab_id;
}
