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
void func_80064B24(u_char vc)
{
    long vab_vol;
    u_long seq_left;
    u_long seq_right;
    u_long left;
    u_long right;
    short seq_sep_no;
    SEQ_STRUCT *score;
    u_long pan;
    int voice_index;
    short i;
    int lo;
    int hi;

    seq_sep_no = D_800BC940.seq_sep_no;
    vab_vol = D_800BC92C->mvol * 0x3FFF;
    seq_left = (D_800BC940.vol * vab_vol) / (127 * 127);
    seq_right = (seq_left * D_800BC940.mvol * D_800BC940.vag_vol) / (127 * 127);
    score = &D_800BB870[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    seq_left = seq_right;
    if (seq_sep_no != 0x21) {
        seq_left = (seq_right * (u_short)score->voll) / 127;
        seq_right = (seq_right * (u_short)score->volr) / 127;
    }
    pan = (char)D_800BC940.vag_pan;
    if (pan < 64) {
        left = seq_left;
        right = (seq_right * pan) / 63;
    } else {
        left = (seq_left * (127 - pan)) / 63;
        right = seq_right;
    }
    pan = (char)D_800BC940.mpan;
    if (pan < 64) {
        right = (right * pan) / 63;
    } else {
        left = (left * (127 - pan)) / 63;
    }
    pan = (char)D_800BC940.pan;
    if (pan < 64) {
        right = (pan * right) / 63;
    } else {
        left = (left * (127 - pan)) / 63;
    }
    if (D_800BC920 == 1) {
        if (left < right) {
            left = right;
        } else {
            right = left;
        }
    }
    if (D_800BC940.seq_sep_no != 0x21) {
        left = (left * left) / 0x3FFF;
        right = (right * right) / 0x3FFF;
    }
    voice_index = vc;
    func_80065094((D_800BC940.unk2 - (char)D_800BC940.unk10) & 0x3F);
    D_800BC670[voice_index * 8 + 1] = right;
    D_800BC670[voice_index * 8] = left;
    D_800BC650[voice_index] |= 3;
    if ((u_int)voice_index < 16) {
        lo = 1 << voice_index;
        hi = 0;
    } else {
        lo = 0;
        hi = 1 << (voice_index - 16);
    }
    D_800BC110[vc].unk4 = 10;
    for (i = 0; i < D_800BC934; i++) {
        if (!(D_8007E9D8 & (1 << i))) {
            D_800BC110[i].unk1D &= 1;
        }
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
