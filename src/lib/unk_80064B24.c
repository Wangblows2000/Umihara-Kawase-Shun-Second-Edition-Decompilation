#include "snd_int.h"

typedef struct {
    char pad0[0x18];
    u_char mvol; /* 0x18 */
} VabHdr;

extern VabHdr *D_800BC92C;      /* _svm_vh */
extern short D_800BC920;        /* _svm_stereo_mono */
extern char D_800BC934;         /* spuVmMaxVoice */
extern unsigned int D_8007E9D8; /* _snd_vmask */
extern u_short D_800BC670[];    /* _svm_sreg_buf, 8 per voice */
extern u_char D_800BC650[];     /* _svm_sreg_dirty */
extern u_short D_800BC100;      /* _svm_okon1 */
extern u_short D_800BC102;      /* _svm_okon2 */
extern u_short D_800BC838;      /* _svm_okof1 */
extern u_short D_800BC83A;      /* _svm_okof2 */
extern u_short D_800BC104;      /* _svm_orev1 */
extern u_short D_800BC106;      /* _svm_orev2 */
extern u_short D_800BC108;      /* _svm_onos1 */
extern u_short D_800BC10A;      /* _svm_onos2 */
long func_80065094(long n);     /* noise clock from note */

/* vmNoiseOn */
#ifdef NON_MATCHING
void func_80064B24(u_char vc)
{
    long t;
    u_long vol;
    u_long voll;
    u_long volr;
    u_long l;
    u_long r;
    u_long p;
    SEQ_STRUCT *score;
    u_short lo;
    u_short hi;
    short i;

    score = &D_800BB870[D_800BC940.seq_sep_no & 0xFF][(D_800BC940.seq_sep_no & 0xFF00) >> 8];
    t = D_800BC940.vol * (D_800BC92C->mvol * 0x3FFF) / 16129;
    vol = (u_long)(t * D_800BC940.mvol * D_800BC940.vag_vol) / 16129;
    voll = volr = vol;
    if (D_800BC940.seq_sep_no != 0x21) {
        voll = vol * (u_short)score->voll / 127;
        volr = vol * (u_short)score->volr / 127;
    }
    p = D_800BC940.vag_pan;
    if (p < 64) {
        r = volr * p / 63;
        l = voll;
    } else {
        l = voll * (127 - p) / 63;
        r = volr;
    }
    p = D_800BC940.mpan;
    if (p < 64)
        r = r * p / 63;
    else
        l = l * (127 - p) / 63;
    p = D_800BC940.pan;
    if (p < 64)
        r = p * r / 63;
    else
        l = l * (127 - p) / 63;
    if (D_800BC920 == 1) {
        if (l < r)
            l = r;
        else
            r = l;
    }
    if (D_800BC940.seq_sep_no != 0x21) {
        l = l * l / 0x3FFF;
        r = r * r / 0x3FFF;
    }
    func_80065094((D_800BC940.unk2 - (char)D_800BC940.unk10) & 0x3F);
    D_800BC670[vc * 8 + 1] = r;
    D_800BC670[vc * 8] = l;
    D_800BC650[vc] |= 3;
    if (vc < 16) {
        lo = 1 << vc;
        hi = 0;
    } else {
        lo = 0;
        hi = 1 << (vc - 16);
    }
    D_800BC110[vc].unk4 = 10;
    for (i = 0; i < D_800BC934; i++) {
        if (!(D_8007E9D8 & (1 << i)))
            D_800BC110[i].unk1D &= 1;
    }
    D_800BC110[vc].unk1D = 2;
    D_800BC100 |= lo;
    D_800BC102 |= hi;
    D_800BC838 &= ~D_800BC100;
    D_800BC83A &= ~D_800BC102;
    if (D_800BC940.mode & 4) {
        D_800BC104 |= lo;
        D_800BC106 |= hi;
    } else {
        D_800BC104 &= ~lo;
        D_800BC106 &= ~hi;
    }
    D_800BC108 = lo;
    D_800BC10A = hi;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/unk_80064B24", func_80064B24);
#endif
