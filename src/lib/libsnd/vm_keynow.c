/* libsnd vm_keynow.c: key off and key on of the voice _svm_cur.voice */

#include "libsnd/libsnd_int.h"

void _SsVmKeyOffNow(long unused)
{
    u_short v = _svm_cur.voice;
    u_short lo, hi;

    if (v < 16) {
        lo = 1 << v;
        hi = 0;
    } else {
        lo = 0;
        hi = 1 << (v - 16);
    }
    _svm_voice[v].keystat = 0;
    _svm_voice[v].pitch = 0;
    _svm_voice[v].vag = 0;
    _svm_okof1 |= lo;
    _svm_okof2 |= hi;
    _svm_okon1 &= ~_svm_okof1;
    _svm_okon2 &= ~_svm_okof2;
}

/* Computes the volumes from those of the VAB, program, tone, note and sequence and
   the three pans, and keys the voice on. vag_count is not used. */
void _SsVmKeyOnNow(u_char vag_count, u_short pitch)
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

    vi = _svm_cur.voice * 8;
    vab_vol = _svm_vh->mvol * 0x3FFF;
    seq_left = (_svm_cur.vol * vab_vol) / (127 * 127);
    seq_right = (seq_left * _svm_cur.mvol * _svm_cur.vag_vol) / (127 * 127);
    seq_sep_no = _svm_cur.seq_sep_no;
    score = &_ss_score[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    seq_left = seq_right;
    if (seq_sep_no != SVM_SEQ_SE) {
        seq_left = (seq_right * (u_short)score->voll) / 127;
        seq_right = (seq_right * (u_short)score->volr) / 127;
    }
    pan = (u_char)_svm_cur.vag_pan;
    if (pan < 64) {
        left = seq_left;
        right = (seq_right * pan) / 63;
    } else {
        left = (seq_left * (127 - pan)) / 63;
        right = seq_right;
    }
    pan = (u_char)_svm_cur.mpan;
    if (pan < 64) {
        right = (right * pan) / 63;
    } else {
        left = (left * (127 - pan)) / 63;
    }
    pan = (u_char)_svm_cur.pan;
    if (pan < 64) {
        right = (right * pan) / 63;
    } else {
        left = (left * (127 - pan)) / 63;
    }
    if (_svm_stereo_mono == 1) {
        if (left < right) {
            left = right;
        } else {
            right = left;
        }
    }
    if (_svm_cur.seq_sep_no != SVM_SEQ_SE) {
        left = (left * left) / 0x3FFF;
        right = (right * right) / 0x3FFF;
    }
    _svm_sreg_buf[vi + 2] = pitch;
    _svm_sreg_buf[vi] = left;
    _svm_sreg_buf[vi + 1] = right;
    _svm_sreg_dirty[_svm_cur.voice] |= SVM_DIRTY_VOLL | SVM_DIRTY_VOLR | SVM_DIRTY_PITCH;
    _svm_voice[_svm_cur.voice].pitch = pitch;
    if (_svm_cur.voice < 16) {
        lo = 1 << _svm_cur.voice;
        hi = 0;
    } else {
        lo = 0;
        hi = 1 << (_svm_cur.voice - 16);
    }
    if (_svm_cur.mode & VAG_MODE_REVERB) {
        _svm_orev1 |= lo;
        _svm_orev2 |= hi;
    } else {
        _svm_orev1 &= ~lo;
        _svm_orev2 &= ~hi;
    }
    _svm_onos1 &= ~lo;
    _svm_onos2 &= ~hi;
    _svm_okon1 |= lo;
    _svm_okon2 |= hi;
    _svm_okof1 &= ~_svm_okon1;
    _svm_okof2 &= ~_svm_okon2;
}
