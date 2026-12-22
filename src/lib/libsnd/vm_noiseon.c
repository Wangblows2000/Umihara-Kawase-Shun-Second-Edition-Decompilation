/* libsnd vm_noiseon.c: key on of a noise voice */

#include "libsnd/libsnd_int.h"

/* As _SsVmKeyOnNow, but the note sets the clock of the noise generator, and this
   voice becomes the only one with noise. */
void vmNoiseOn(u_char voice)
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

    seq_sep_no = _svm_cur.seq_sep_no;
    vab_vol = _svm_vh->mvol * 0x3FFF;
    seq_left = (_svm_cur.vol * vab_vol) / (127 * 127);
    seq_right = (seq_left * _svm_cur.mvol * _svm_cur.vag_vol) / (127 * 127);
    score = &_ss_score[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    seq_left = seq_right;
    if (seq_sep_no != SVM_SEQ_SE) {
        seq_left = (seq_right * (u_short)score->voll) / 127;
        seq_right = (seq_right * (u_short)score->volr) / 127;
    }
    pan = (char)_svm_cur.vag_pan;
    if (pan < 64) {
        left = seq_left;
        right = (seq_right * pan) / 63;
    } else {
        left = (seq_left * (127 - pan)) / 63;
        right = seq_right;
    }
    pan = (char)_svm_cur.mpan;
    if (pan < 64) {
        right = (right * pan) / 63;
    } else {
        left = (left * (127 - pan)) / 63;
    }
    pan = (char)_svm_cur.pan;
    if (pan < 64) {
        right = (pan * right) / 63;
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
    voice_index = voice;
    SpuSetNoiseClock((_svm_cur.note - (char)_svm_cur.center) & 0x3F);
    _svm_sreg_buf[voice_index * 8 + 1] = right;
    _svm_sreg_buf[voice_index * 8] = left;
    _svm_sreg_dirty[voice_index] |= SVM_DIRTY_VOLL | SVM_DIRTY_VOLR;
    if ((u_int)voice_index < 16) {
        lo = 1 << voice_index;
        hi = 0;
    } else {
        lo = 0;
        hi = 1 << (voice_index - 16);
    }
    _svm_voice[voice].pitch = 10;
    for (i = 0; i < spuVmMaxVoice; i++) {
        if (!(_snd_vmask & (1 << i))) {
            _svm_voice[i].keystat &= 1;
        }
    }
    _svm_voice[voice].keystat = 2; /* noise */
    _svm_okon1 |= lo;
    _svm_okon2 |= hi;
    _svm_okof1 &= ~_svm_okon1;
    _svm_okof2 &= ~_svm_okon2;
    if (_svm_cur.mode & VAG_MODE_REVERB) {
        _svm_orev1 |= lo;
        _svm_orev2 |= hi;
    } else {
        _svm_orev1 &= ~lo;
        _svm_orev2 &= ~hi;
    }
    _svm_onos1 = lo;
    _svm_onos2 = hi;
}
