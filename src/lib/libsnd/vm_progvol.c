/* libsnd vm_progvol.c: volumes of programs and sequences, and more of the voice manager.
   _SsVmGetProgVol, _SsVmSetProgPan, _SsVmGetProgPan, _SsVmGetSeqLVol and _SsVmGetSeqRVol
   are not used in this program. */

#include "libsnd/libsnd_int.h"

short _SsVmSetProgVol(short vab_id, short prog, u_char mvol)
{
    if (_SsVmVSetUp(vab_id, prog) != 0) {
        return -1;
    }
    _svm_pg[prog].mvol = mvol;
    return _svm_pg[prog].mvol;
}

short _SsVmGetProgVol(short vab_id, short prog)
{
    if (_SsVmVSetUp(vab_id, prog) != 0) {
        return -1;
    }
    return _svm_pg[prog].mvol;
}

short _SsVmSetProgPan(short vab_id, short prog, u_char mpan)
{
    if (_SsVmVSetUp(vab_id, prog) != 0) {
        return -1;
    }
    _svm_pg[prog].mpan = mpan;
    return _svm_pg[prog].mpan;
}

short _SsVmGetProgPan(short vab_id, short prog)
{
    if (_SsVmVSetUp(vab_id, prog) != 0) {
        return -1;
    }
    return _svm_pg[prog].mpan;
}

/* Sets the volume of a sequence and computes the volumes of its voices again; see _SsVmKeyOnNow */
short _SsVmSetSeqVol(short seq_sep_no, u_short voll, u_short volr, short unused)
{
    SEQ_STRUCT *score;
    short i;
    u_int tl, tr;
    u_short l, r;
    u_char pan;

    score = _ss_score[seq_sep_no & 0xFF] + ((seq_sep_no & 0xFF00) >> 8);
    score->voll = voll;
    score->volr = volr;
    if ((u_short)score->voll >= 0x7F) {
        score->voll = 0x7F;
    }
    if ((u_short)score->volr >= 0x7F) {
        score->volr = 0x7F;
    }
    for (i = 0; i < spuVmMaxVoice; i++) {
        if (!(_snd_vmask & (1 << i)) && _svm_voice[i].seq_sep_no == seq_sep_no
            && _svm_voice[i].vab_id == score->vab_id) {
            _SsVmVSetUp(_svm_voice[i].vab_id, _svm_voice[i].prog);
            tl = _svm_vh->mvol * 0x3FFF * (_svm_voice[i].vol * (short)score->vol[_svm_voice[i].channel] / 127)
                 / (127 * 127);
            tr = tl * _svm_pg[_svm_voice[i].fake_prog].mvol
                 * _svm_tn[_svm_voice[i].prog * 16 + _svm_voice[i].tone].vol / (127 * 127);
            tl = tr * (u_short)score->voll / 127;
            tr = tr * (u_short)score->volr / 127;
            pan = _svm_tn[_svm_voice[i].prog * 16 + _svm_voice[i].tone].pan;
            if (pan < 64) {
                l = tl;
                r = tr * pan / 63;
            } else {
                l = tl * (127 - pan) / 63;
                r = tr;
            }
            pan = _svm_pg[_svm_voice[i].fake_prog].mpan;
            if (pan < 64) {
                r = r * pan / 63;
            } else {
                l = l * (127 - pan) / 63;
            }
            pan = _svm_voice[i].pan;
            if (pan < 64) {
                r = r * pan / 63;
            } else {
                l = l * (127 - pan) / 63;
            }
            if (_svm_stereo_mono == 1) {
                if (l < r) {
                    l = r;
                } else {
                    r = l;
                }
            }
            l = l * l / 0x3FFF;
            r = r * r / 0x3FFF;
            _svm_sreg_buf[i * 8] = l;
            _svm_sreg_buf[i * 8 + 1] = r;
            _svm_sreg_dirty[i] |= SVM_DIRTY_VOLL | SVM_DIRTY_VOLR;
        }
    }
    return seq_sep_no;
}

short _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr)
{
    SEQ_STRUCT *score = _ss_score[seq_sep_no & 0xFF];

    _svm_cur.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    *voll = score->voll;
    *volr = score->volr;
    return _svm_cur.seq_sep_no;
}

short _SsVmGetSeqLVol(short seq_sep_no)
{
    SEQ_STRUCT *score = _ss_score[seq_sep_no & 0xFF];

    _svm_cur.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    return score->voll;
}

short _SsVmGetSeqRVol(short seq_sep_no)
{
    SEQ_STRUCT *score = _ss_score[seq_sep_no & 0xFF];

    _svm_cur.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    return score->volr;
}

void _SsVmSeqKeyOff(short seq_sep_no)
{
    u_char i;

    for (i = 0; i < spuVmMaxVoice; i++) {
        if (!(_snd_vmask & (1 << i)) && _svm_voice[i].seq_sep_no == seq_sep_no) {
            _svm_cur.voice = i;
            _SsVmKeyOffNow(0);
        }
    }
}

/* Collects the tones of the current program with _svm_cur.note in their range; returns their number */
u_char _SsVmSelectToneAndVag(u_char *tones, u_char *vags)
{
    char i;
    u_char count = 0;

    for (i = 0; i < _svm_cur.tones; i++) {
        if (_svm_tn[_svm_cur.prog * 16 + i].min <= _svm_cur.note
            && _svm_cur.note <= _svm_tn[_svm_cur.prog * 16 + i].max) {
            vags[count] = _svm_tn[_svm_cur.prog * 16 + i].vag;
            tones[count++] = i;
        }
    }
    return count;
}
