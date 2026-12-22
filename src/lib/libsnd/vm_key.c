/* libsnd vm_key.c: key on and key off of notes, and the transfer flag of libspu */

#include "libsnd/libsnd_int.h"

void _spu_setInTransfer(long on)
{
    if (on == 1) {
        _spu_inTransfer = 0;
    } else {
        _spu_inTransfer = 1;
    }
}

long _spu_getInTransfer(void)
{
    return _spu_inTransfer != 1;
}

/* Keys on all tones of the program that have the note in their range. Returns the voices as bits, or -1 for an
   error. Volume 0 is a key off, with the result of _SsVmKeyOff. */
long _SsVmKeyOn(short seq_sep_no, short vab_id, short prog, u_short note, u_short vol, u_short pan)
{
    SEQ_STRUCT *score = &_ss_score[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    u_char vags[128];
    u_char tones[128];
    u_char n;
    u_char i;
    short voice;
    long mask = 0;

    if (_SsVmVSetUp(vab_id, prog) != 0) {
        return -1;
    }
    _svm_cur.seq_sep_no = seq_sep_no;
    _svm_cur.note = note;
    _svm_cur.fine = 0;
    if (seq_sep_no == SVM_SEQ_SE) {
        _svm_cur.vol = vol;
    } else {
        _svm_cur.vol = vol * (short)score->vol[score->channel] / 127;
    }
    _svm_cur.pan = pan;
    _svm_cur.mvol = _svm_pg[prog].mvol;
    _svm_cur.mpan = _svm_pg[prog].mpan;
    _svm_cur.tones = _svm_pg[prog].tones;
    if (_svm_cur.prog >= _svm_vh->ps) {
        return -1;
    }
    if (vol == 0) {
        mask = _SsVmKeyOff(seq_sep_no, vab_id, prog, note);
    } else {
        n = _SsVmSelectToneAndVag(tones, vags);
        for (i = 0; i < n; i++) {
            u_short idx;

            _svm_cur.vag = vags[i];
            _svm_cur.tone = tones[i];
            idx = (char)_svm_cur.tone + _svm_cur.prog * 16;
            _svm_cur.prior = _svm_tn[idx].prior;
            _svm_cur.vag_vol = _svm_tn[idx].vol;
            _svm_cur.vag_pan = _svm_tn[idx].pan;
            _svm_cur.center = _svm_tn[idx].center;
            _svm_cur.shift = _svm_tn[idx].shift;
            _svm_cur.mode = _svm_tn[idx].mode;
            voice = _SsVmAlloc(0);
            _svm_cur.voice = voice;
            if (voice < spuVmMaxVoice) {
                _svm_voice[voice].keystat = 1;
                _svm_voice[_svm_cur.voice].age = 0;
                _svm_voice[_svm_cur.voice].seq_sep_no = seq_sep_no;
                _svm_voice[_svm_cur.voice].vab_id = _svm_cur.vab_id;
                _svm_voice[_svm_cur.voice].prog = _svm_cur.prog;
                _svm_voice[_svm_cur.voice].fake_prog = prog;
                if (seq_sep_no != SVM_SEQ_SE) {
                    _svm_voice[_svm_cur.voice].vol = vol;
                    _svm_voice[_svm_cur.voice].channel = score->channel;
                }
                _svm_voice[_svm_cur.voice].pan = pan;
                _svm_voice[_svm_cur.voice].note_vol = _svm_cur.vol;
                _svm_voice[_svm_cur.voice].tone = (char)_svm_cur.tone;
                _svm_voice[_svm_cur.voice].note = note;
                _svm_voice[_svm_cur.voice].prior = _svm_cur.prior;
                _svm_voice[_svm_cur.voice].vag = _svm_cur.vag;
                _SsVmDoAllocate();
#ifdef DREAMCAST /* the instruments of the game have no noise */
                _SsVmKeyOnNow(n, note2pitch());
#else
                if (_svm_cur.vag == VAG_NOISE) {
                    vmNoiseOn(_svm_cur.voice);
                } else {
                    _SsVmKeyOnNow(n, note2pitch());
                }
#endif
                mask |= 1 << _svm_cur.voice;
            } else {
                mask = -1;
            }
        }
    }
    return mask;
}

/* Keys off the voices that play the note; returns their number */
long _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, u_short note)
{
    u_char i;
    long count = 0;

    for (i = 0; i < spuVmMaxVoice; i++) {
        if (!(_snd_vmask & (1 << i)) && _svm_voice[i].note == note && _svm_voice[i].fake_prog == prog
            && _svm_voice[i].seq_sep_no == seq_sep_no && _svm_voice[i].vab_id == vab_id) {
#ifdef DREAMCAST
            _svm_cur.voice = i;
            _SsVmKeyOffNow(0);
            count++;
#else
            if (_svm_voice[i].vag == VAG_NOISE) {
                vmNoiseOff(i);
                count++;
            } else {
                _svm_cur.voice = i;
                _SsVmKeyOffNow(0);
                count++;
            }
#endif
        }
    }
    return count;
}

/* A note without a sequence; volume and pan are computed from the left and right
   volumes. The three functions from here on are not used in this program. */
void _SsVmSeKeyOn(short vab_id, short prog, u_short note, u_short pitch, int voll, int volr)
{
    u_short vol, pan;

    if ((u_short)voll == (u_short)volr) {
        pan = 64;
        vol = voll;
    } else if ((u_short)volr < (u_short)voll) {
        pan = ((u_short)volr * 64) / (u_short)voll;
        vol = voll;
    } else {
        pan = 127 - ((u_short)voll * 64) / (u_short)volr;
        vol = volr;
    }
    _SsVmKeyOn(SVM_SEQ_SE, vab_id, prog, note, vol, pan);
}

void _SsVmSeKeyOff(short vab_id, short prog, u_short note)
{
    _SsVmKeyOff(SVM_SEQ_SE, vab_id, prog, note);
}

void _SsVmKeyDummy(void)
{
}
