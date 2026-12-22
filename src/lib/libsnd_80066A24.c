#include "snd_int.h"

short _SsVabOpenHeadWithMode(u_char *addr, short vabid, long (*alloc)(), long sb);
long func_80066A8C();

/* SsVabOpenHead */
short SsVabOpenHead(u_char *addr, short vabid, long sb)
{
    return _SsVabOpenHeadWithMode(addr, vabid, func_80066A8C, sb);
}

/* SsVabOpenHeadSticky */
short SsVabOpenHeadSticky(u_char *addr, short vabid, long sb)
{
    return _SsVabOpenHeadWithMode(addr, vabid, func_80066A8C, sb);
}

/* _SsVabDummy */
long func_80066A8C(long a, long b)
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

extern u_char D_800BC960[];     /* _svm_vab_used */
extern u_short D_800BC9B8;      /* _svm_vab_count */
extern VabHdr *D_800BC898[];    /* _svm_vab_vh */
extern long D_800BC938;
extern short D_800BC922;        /* kMaxPrograms */
extern SVM_PROG *D_800BC858[];  /* _svm_vab_pg */
extern VagAtr *D_800BC8E0[];    /* _svm_vab_tn */
extern long D_800BC9C0[];       /* _svm_vab_start */
extern long D_800BC978[];       /* _svm_vab_total */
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
                if (D_800BC960[i] == 0) {
                    D_800BC960[i] = 1;
                    D_800BC9B8++;
                    vab_id = i;
                    break;
                }
            }
        } else if (D_800BC960[vabid] == 0) {
            D_800BC960[vabid] = 1;
            D_800BC9B8++;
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
    D_800BC898[vab_id] = (VabHdr *)p;
    p += 0x20;
    hdr = (VabHdr *)addr;
    D_800BC938 = 0;
    form = hdr->form;
    if ((form >> 8) != 0x564142) {
        D_800BC960[vab_id] = 0;
        _spu_setInTransfer(0);
        D_800BC9B8--;
        return -1;
    }
    if ((form & 0xFF) == 'p' && hdr->ver >= 5) {
        D_800BC922 = 128;
    } else {
        D_800BC922 = 64;
    }
    if (hdr->ps > D_800BC922) {
        D_800BC960[vab_id] = 0;
        _spu_setInTransfer(0);
        D_800BC9B8--;
        return -1;
    }
    D_800BC858[vab_id] = (SVM_PROG *)p;
    prog = (SVM_PROG *)p;
    p += D_800BC922 * 16;
    for (i = 0, n = 0; i < D_800BC922; i++) {
        prog[i].reserved1 = n;
        if (prog[i].tones != 0) {
            n++;
        }
    }
    n = 0;
    D_800BC8E0[vab_id] = (VagAtr *)p;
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
        D_800BC960[vab_id] = 0;
        _spu_setInTransfer(0);
        D_800BC9B8--;
        return -1;
    }
    D_800BC9C0[vab_id] = spu_addr;
    n = 0;
    for (i = 0; i <= vs; i++) {
        n += vag_lens[i];
        if (i % 2 == 0) {
            prog[i / 2].vag_addr[0] = (spu_addr + n) >> 3;
        } else {
            prog[i / 2].vag_addr[1] = (spu_addr + n) >> 3;
        }
    }
    D_800BC978[vab_id] = n;
    D_800BC960[vab_id] = 2;
    return vab_id;
}
