/* libsnd vm_setvol.c: channel volume and pan, selection of a VAB, SsVabClose */

#include "libsnd/libsnd_int.h"

/* Computes the volumes of the voices of a program again after a change of the
   channel volume or pan. Returns their number. The first computation of lvol and
   the clamp of balance have no effect, but the compiled code shows that something
   like them was there. */
long _SsVmSetVol(short seq_sep_no, short vab_id, short prog, u_short vol, u_short pan)
{
    long count = 0;
    short v;
    SEQ_STRUCT *score = &_ss_score[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    u_long lvol, rvol;
    long master_gain, initial_gain;
    u_long left, right;
    u_char balance;
    long tone_index;

    _SsVmVSetUp(vab_id, prog);
    _svm_cur.seq_sep_no = seq_sep_no;
    if (pan == 0) {
        pan = 1;
    }
    if (vol == 0) {
        vol = 1;
    }
    for (v = 0; v < spuVmMaxVoice; v++) {
        if (_snd_vmask & (1 << v)) {
            continue;
        }
        if (_svm_voice[v].seq_sep_no != seq_sep_no || _svm_voice[v].fake_prog != prog
            || _svm_voice[v].vab_id != vab_id) {
            continue;
        }
        if ((short)score->vol[score->channel] != vol) {
            if ((short)score->vol[score->channel] == 0) {
                score->vol[score->channel] = 1;
            }
            initial_gain = _svm_voice[v].vol * vol / 127;
            master_gain = _svm_vh->mvol * 0x3FFF;
            lvol = initial_gain * master_gain / (127 * 127);
        }
        initial_gain = _svm_voice[v].vol * vol / 127;
        master_gain = _svm_vh->mvol * 0x3FFF;
        lvol = initial_gain * master_gain / (127 * 127);
        tone_index = _svm_voice[v].prog * 16 + _svm_voice[v].tone;
        rvol = (lvol * _svm_pg[prog].mvol * _svm_tn[tone_index].vol) / (127 * 127);
        lvol = (rvol * (u_short)score->voll) / 127;
        rvol = (rvol * (u_short)score->volr) / 127;
        balance = _svm_tn[tone_index].pan;
        if (balance < 64) {
            left = lvol;
            right = (rvol * balance) / 63;
        } else {
            right = rvol;
            left = (lvol * (127 - balance)) / 63;
        }
        balance = _svm_pg[_svm_voice[v].fake_prog].mpan;
        if (balance < 64) {
            right = (right * balance) / 63;
        } else {
            left = (left * (127 - balance)) / 63;
        }
        balance = _svm_voice[v].pan;
        if (balance < pan) {
            balance = pan;
        }
        balance = pan;
        if (balance < 64) {
            right = (right * balance) / 63;
        } else {
            left = (left * (127 - balance)) / 63;
        }
        if (_svm_stereo_mono == 1) {
            if (left < right) {
                left = right;
            } else {
                right = left;
            }
        }
        left = (left * left) / 0x3FFF;
        right = (right * right) / 0x3FFF;
        _svm_sreg_buf[v * 8] = left;
        _svm_sreg_buf[v * 8 + 1] = right;
        _svm_sreg_dirty[v] |= SVM_DIRTY_VOLL | SVM_DIRTY_VOLR;
        count++;
    }
    return count;
}

/* Selects the tables of a VAB and a program; returns 0, or -1 */
long _SsVmVSetUp(short vab_id, short prog)
{
    if ((u_short)vab_id >= SVM_VAB_MAX || _svm_vab_used[vab_id] != 1 || prog >= kMaxPrograms)
        return -1;
    _svm_vh = _svm_vab_vh[vab_id];
    _svm_pg = _svm_vab_pg[vab_id];
    _svm_tn = _svm_vab_tn[vab_id];
    _svm_cur.vab_id = vab_id;
    _svm_cur.fake_prog = prog;
    _svm_cur.prog = ((SVM_PROG *)_svm_pg)[prog].index;
    return 0;
}

/* the voice manager uses only the first voices (1-24); returns the number, or -1 */
char SsSetReservedVoice(char voices)
{
    if (voices < 1 || voices > 24)
        return -1;
    spuVmMaxVoice = voices;
    return voices;
}

/* also frees the sound memory of the VAB */
void SsVabClose(short vab_id)
{
    long used;

    if ((u_short)vab_id >= SVM_VAB_MAX) {
        return;
    }
    used = _svm_vab_used[vab_id];
    if (used < 3 && used != 0) {
        SpuFree(_svm_vab_start[vab_id]);
        _svm_vab_used[vab_id] = 0;
        _svm_vab_count--;
        if (_spu_getInTransfer() == 1) {
            _spu_setInTransfer(0);
        }
    }
}
