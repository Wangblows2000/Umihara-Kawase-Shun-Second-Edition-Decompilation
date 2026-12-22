/* libsnd vm_pitchbend.c: pitch bend of the voices of a program; pitch 64 is the center */

#include "libsnd/libsnd_int.h"

/* one voice; returns 1 if it belongs to the sequence and program */
short _SsVmPBVoice(short voice, short seq_sep_no, short vab_id, short prog, u_short pitch)
{
    short pb;
    u_short tn;
    u_short fine;
    u_short note;
    u_short bent;

    pb = pitch - 64;
    if (_svm_voice[voice].seq_sep_no == seq_sep_no && _svm_voice[voice].vab_id == vab_id
        && _svm_voice[voice].fake_prog == prog) {
        note = _svm_voice[voice].note;
        tn = _svm_voice[voice].tone + _svm_cur.prog * 16;
        if (pb > 0) {
            int t = pb * _svm_tn[tn].pbmax;
            bent = note + t / 63;
            fine = (t % 63) * 2;
        } else if (pb < 0) {
            int t = pb * _svm_tn[tn].pbmin;
            bent = note + t / 64 - 1;
            fine = (t % 64) * 2 + 127;
        } else {
            bent = note;
            fine = 0;
        }
        _svm_cur.tone = _svm_voice[voice].tone;
        _svm_cur.voice = voice;
        _svm_sreg_buf[voice * 8 + 2] = note2pitch2(bent, fine);
        _svm_sreg_dirty[voice] |= SVM_DIRTY_PITCH;
        return 1;
    } else {
        return 0;
    }
}

/* all voices; returns the number of changed ones */
long _SsVmPitchBend(short seq_sep_no, short vab_id, short prog, u_short pitch)
{
    long ret = 0;
    short i;

    _SsVmVSetUp(vab_id, prog);
    _svm_cur.seq_sep_no = seq_sep_no;
    for (i = 0; i < spuVmMaxVoice; i++) {
        ret += _SsVmPBVoice(i, seq_sep_no, vab_id, prog, pitch);
    }
    return ret;
}
