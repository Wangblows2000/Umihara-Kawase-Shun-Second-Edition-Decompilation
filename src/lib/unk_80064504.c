#include "snd_int.h"

extern char D_800BC934;         /* spuVmMaxVoice */
extern unsigned int D_8007E9D8; /* _snd_vmask */

/* _SsVmAlloc */
u_char func_80064504(void)
{
    u_char i;
    u_char found;
    u_char cand;
    u_char cnt;
    u_short minvol;
    u_short age;
    u_short prior;

    found = 99;
    minvol = 0xFFFF;
    cnt = 0;
    age = 0;
    cand = 99;
    prior = D_800BC940.prior;
    for (i = 0; i < D_800BC934; i++) {
        if (!(D_8007E9D8 & (1 << i))) {
            if (D_800BC110[i].unk1D == 0 && (u_short)D_800BC110[i].unk6 == 0) {
                found = i;
                break;
            }
            if (D_800BC110[i].prior < prior) {
                prior = D_800BC110[i].prior;
                cand = i;
                minvol = D_800BC110[i].unk6;
                age = D_800BC110[i].unk2;
                cnt = 1;
            } else if (D_800BC110[i].prior == prior) {
                cnt++;
                if ((u_short)D_800BC110[i].unk6 < minvol) {
                    age = D_800BC110[i].unk2;
                    minvol = D_800BC110[i].unk6;
                    cand = i;
                } else if ((u_short)D_800BC110[i].unk6 == minvol) {
                    if (age < D_800BC110[i].unk2) {
                        age = D_800BC110[i].unk2;
                        cand = i;
                    }
                }
            }
        }
    }
    if (found == 99) {
        found = cand;
        if (cnt == 0) {
            found = D_800BC934;
        }
    }
    if (found < D_800BC934) {
        for (i = 0; i < D_800BC934; i++) {
            if (!(D_8007E9D8 & (1 << i))) {
                D_800BC110[i].unk2 = D_800BC110[i].unk2 + 1;
            }
        }
        D_800BC110[found].unk2 = 0;
        D_800BC110[found].prior = D_800BC940.prior;
        D_800BC110[found].unk2A = 0;
        D_800BC110[found].unk1E = 0;
    }
    return found;
}

/* _SsVmDoAllocate; 32 diffs: cse picks &_svm_cur.vag / &_svm_cur.prog as address anchors in the original */
#ifdef NON_MATCHING
/* ProgAtr as the voice manager uses it: the SPU addresses of the VAGs are kept in its reserved words */
typedef struct {
    char pad0[0xC];
    u_short vag_addr[2]; /* 0xC */
} SVM_PG;

extern SVM_PG *D_800BC924;     /* _svm_pg */
extern u_short D_800BC670[];   /* _svm_sreg_buf, 8 per voice */
extern u_char D_800BC650[];    /* _svm_sreg_dirty */
extern long D_800BC7F8[];      /* _svm_envx_hist */
extern short D_800BC8D8;       /* _svm_rr_add */

void func_80064774(void)
{
    long i;
    short vi;
    long adsr2;
    short rr;
    VagAtr *tn;

    vi = D_800BC940.voice << 3;
    D_800BC110[D_800BC940.voice].unk6 = 0x7FFF;
    for (i = 0; i < 16; i++) {
        D_800BC7F8[i] &= ~(1 << D_800BC940.voice);
    }
    if ((D_800BC940.vag & 1) > 0) {
        D_800BC670[vi + 3] = D_800BC924[(D_800BC940.vag - 1) / 2].vag_addr[0];
        D_800BC650[D_800BC940.voice] |= 8;
    } else {
        D_800BC670[vi + 3] = D_800BC924[(D_800BC940.vag - 1) / 2].vag_addr[1];
        D_800BC650[D_800BC940.voice] |= 8;
    }
    tn = &D_800BC930[D_800BC940.prog * 16 + (char)D_800BC940.tone];
    D_800BC670[vi + 4] = tn->adsr1;
    adsr2 = tn->adsr2;
    rr = D_800BC8D8 + (adsr2 & 0x1F);
    if (rr >= 0x20) {
        rr = 0x1F;
    }
    D_800BC670[vi + 5] = rr | (adsr2 & 0xFFE0);
    D_800BC650[D_800BC940.voice] |= 0x30;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/unk_80064504", func_80064774);
#endif
