#include "snd_int.h"

extern u_short D_800BC838;
extern u_short D_800BC83A;
extern u_short D_800BC100;
extern u_short D_800BC102;

/* _SsVmKeyOffNow? clears the current voice and marks it in the key-off masks */
void func_80065124(void)
{
    u_short v = D_800BC940.voice;
    u_short lo, hi;

    if (v < 16) {
        lo = 1 << v;
        hi = 0;
    } else {
        lo = 0;
        hi = 1 << (v - 16);
    }
    D_800BC110[v].unk1D = 0;
    D_800BC110[v].unk4 = 0;
    D_800BC110[v].unk0 = 0;
    D_800BC838 |= lo;
    D_800BC83A |= hi;
    D_800BC100 &= ~D_800BC838;
    D_800BC102 &= ~D_800BC83A;
}

typedef struct {
    char pad0[0x18];
    u_char mvol; /* 0x18 */
} VabHdr;

extern VabHdr *D_800BC92C;   /* _svm_vh */
extern short D_800BC920;     /* _svm_stereo_mono */
extern u_short D_800BC670[]; /* _svm_sreg_buf, 8 per voice */
extern u_short D_800BC672[];
extern u_short D_800BC674[];
extern u_char D_800BC650[];  /* _svm_sreg_dirty */
extern u_short D_800BC104;   /* _svm_orev1 */
extern u_short D_800BC106;   /* _svm_orev2 */
extern u_short D_800BC108;   /* _svm_onos1 */
extern u_short D_800BC10A;   /* _svm_onos2 */

/* _SsVmKeyOnNow: score index ((x & 0xFF00) >> 8 combined to srl), sreg_buf address anchors and l/r registers differ */
#ifdef NON_MATCHING
void func_800651E4(short vag_count, u_short pitch)
{
    long vab_vol;
    u_long seq_left;
    u_long seq_right;
    u_long left;
    u_long right;
    u_short vi;
    short seq_sep_no;
    SEQ_STRUCT *score;
    u_long pan;
    int lo;
    int hi;

    vi = D_800BC940.voice * 8;
    vab_vol = D_800BC92C->mvol * 0x3FFF;
    seq_left = (D_800BC940.vol * vab_vol) / (127 * 127);
    seq_right = (seq_left * D_800BC940.mvol * D_800BC940.vag_vol) / (127 * 127);
    seq_sep_no = D_800BC940.seq_sep_no;
    score = &D_800BB870[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    seq_left = seq_right;
    if (seq_sep_no != 0x21) {
        seq_left = (seq_right * (u_short)score->voll) / 127;
        seq_right = (seq_right * (u_short)score->volr) / 127;
    }
    pan = (u_char)D_800BC940.vag_pan;
    if (pan < 64) {
        left = seq_left;
        right = (seq_right * pan) / 63;
    } else {
        left = (seq_left * (127 - pan)) / 63;
        right = seq_right;
    }
    pan = (u_char)D_800BC940.mpan;
    if (pan < 64) {
        right = (right * pan) / 63;
    } else {
        left = (left * (127 - pan)) / 63;
    }
    pan = (u_char)D_800BC940.pan;
    if (pan < 64) {
        right = (right * pan) / 63;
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
    D_800BC674[vi] = pitch;
    D_800BC670[vi] = left;
    D_800BC672[vi] = right;
    D_800BC650[D_800BC940.voice] |= 7;
    D_800BC110[D_800BC940.voice].unk4 = pitch;
    if (D_800BC940.voice < 16) {
        lo = 1 << D_800BC940.voice;
        hi = 0;
    } else {
        lo = 0;
        hi = 1 << (D_800BC940.voice - 16);
    }
    if (D_800BC940.mode & 4) {
        D_800BC104 |= lo;
        D_800BC106 |= hi;
    } else {
        D_800BC104 &= ~lo;
        D_800BC106 &= ~hi;
    }
    D_800BC108 &= ~lo;
    D_800BC10A &= ~hi;
    D_800BC100 |= lo;
    D_800BC102 |= hi;
    D_800BC838 &= ~D_800BC100;
    D_800BC83A &= ~D_800BC102;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/unk_80065124", func_800651E4);
#endif
