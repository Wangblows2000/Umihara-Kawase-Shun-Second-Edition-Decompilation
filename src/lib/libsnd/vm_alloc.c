/* libsnd vm_alloc.c: allocation of voices */

#include "libsnd/libsnd_int.h"

/* Finds a voice for _svm_cur: a free one, else the one with the lowest priority,
   then the lowest envelope, then the highest age. Returns spuVmMaxVoice if there
   is none. */
u_char _SsVmAlloc(long unused)
{
    u_char i;
    u_char found; /* 99 = none */
    u_char cand;  /* best voice that is on */
    u_char cnt;   /* number of voices with a priority that is low enough */
    u_short minvol;
    u_short age;
    u_short prior;

    found = 99;
    minvol = 0xFFFF;
    cnt = 0;
    age = 0;
    cand = 99;
    prior = _svm_cur.prior;
    for (i = 0; i < spuVmMaxVoice; i++) {
        if (!(_snd_vmask & (1 << i))) {
            if (_svm_voice[i].keystat == 0 && (u_short)_svm_voice[i].envx == 0) {
                found = i;
                break;
            }
            if (_svm_voice[i].prior < prior) {
                prior = _svm_voice[i].prior;
                cand = i;
                minvol = _svm_voice[i].envx;
                age = _svm_voice[i].age;
                cnt = 1;
            } else if (_svm_voice[i].prior == prior) {
                cnt++;
                if ((u_short)_svm_voice[i].envx < minvol) {
                    age = _svm_voice[i].age;
                    minvol = _svm_voice[i].envx;
                    cand = i;
                } else if ((u_short)_svm_voice[i].envx == minvol) {
                    if (age < _svm_voice[i].age) {
                        age = _svm_voice[i].age;
                        cand = i;
                    }
                }
            }
        }
    }
    if (found == 99) {
        found = cand;
        if (cnt == 0) {
            found = spuVmMaxVoice;
        }
    }
    if (found < spuVmMaxVoice) {
        for (i = 0; i < spuVmMaxVoice; i++) {
            if (!(_snd_vmask & (1 << i))) {
                _svm_voice[i].age = _svm_voice[i].age + 1;
            }
        }
        _svm_voice[found].age = 0;
        _svm_voice[found].prior = _svm_cur.prior;
        _svm_voice[found].auto_pan = 0;
        _svm_voice[found].auto_vol = 0;
    }
    return found;
}

/* Sets the waveform address and the ADSR values of the voice _svm_cur.voice */
void _SsVmDoAllocate(void)
{
    long i;
    short vi; /* index of the registers of the voice */
    u_short adsr2;
    short rr;
    long tone;

    vi = _svm_cur.voice << 3;
    _svm_voice[_svm_cur.voice].envx = 0x7FFF;
    for (i = 0; i < 16; i++) {
        _svm_envx_hist[i] &= ~(1 << _svm_cur.voice);
    }
    if ((_svm_cur.vag & 1) > 0) {
        _svm_sreg_buf[vi + 3] = ((SVM_PROG *)_svm_pg)[(_svm_cur.vag - 1) / 2].vag_addr[0];
        _svm_sreg_dirty[_svm_cur.voice] |= SVM_DIRTY_ADDR;
    } else {
        _svm_sreg_buf[vi + 3] = ((SVM_PROG *)_svm_pg)[(_svm_cur.vag - 1) / 2].vag_addr[1];
        _svm_sreg_dirty[_svm_cur.voice] |= SVM_DIRTY_ADDR;
    }
    tone = _svm_cur.prog * 16 + (char)_svm_cur.tone;
    _svm_sreg_buf[vi + 4] = _svm_tn[tone].adsr1;
    adsr2 = _svm_tn[tone].adsr2;
    rr = _svm_damper + (adsr2 & 0x1F); /* release rate */
    adsr2 &= 0xFFE0;
    if (rr >= 0x20) {
        rr = 0x1F;
    }
    rr |= adsr2;
    _svm_sreg_buf[vi + 5] = rr;
    _svm_sreg_dirty[_svm_cur.voice] |= SVM_DIRTY_ADSR1 | SVM_DIRTY_ADSR2;
}
