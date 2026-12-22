/* libsnd vm_flush.c: damper pedal on, and output of the voices */

#include "libsnd/libsnd_int.h"

extern long _svm_envx_ptr;             /* current entry of _svm_envx_hist */
extern void (*_svm_autovol_func)(int); /* automatic volume and pan of a voice; never used here */
extern void (*_svm_autopan_func)(int);

/* new notes get a longer release */
void _SsVmDamperOn(void)
{
    _svm_damper = 2;
}

/* Called at every tick: frees the voices that have ended, calls the automatic
   volume and pan functions, and sends the changed registers and the key on and off
   bits to the SPU. */
void _SsVmFlush(void)
{
    int i;
    long mask;
    SpuVoiceAttr attr;
    short lo;
    u_char hi;
    long vmask; /* the voices of the voice manager */
    long bits;

    _svm_envx_ptr = (_svm_envx_ptr + 1) & 0xF;
    _svm_envx_hist[_svm_envx_ptr] = 0;
    for (i = 0; i < spuVmMaxVoice; i++) {
        SpuGetVoiceEnvelope(i, &_svm_voice[i].envx);
        if ((u_short)_svm_voice[i].envx == 0) {
            _svm_envx_hist[_svm_envx_ptr] |= 1 << i;
        }
    }
    if (_svm_auto_kof_mode == 0) {
        /* voices whose envelope was 0 all the time are free */
        mask = -1;
        for (i = 0; i < 15; i++) {
            mask &= _svm_envx_hist[i];
        }
        for (i = 0; i < spuVmMaxVoice; i++) {
            if (mask & (1 << i)) {
                if (_svm_voice[i].keystat == 2) {
                    if (i < 16) {
                        lo = 1 << i;
                        hi = 0;
                    } else {
                        lo = 0;
                        hi = 1 << (i - 16);
                    }
                    SpuSetNoiseVoice(SPU_OFF, (hi << 16) | lo);
                }
                _svm_voice[i].keystat = 0;
            }
        }
    }
    _svm_okon1 &= ~_svm_okof1;
    _svm_okon2 &= ~_svm_okof2;
    for (i = 0; i < 24; i++) {
        if (_svm_voice[i].auto_vol != 0) {
            _svm_autovol_func(i);
        }
        if (_svm_voice[i].auto_pan != 0) {
            _svm_autopan_func(i);
        }
    }
    for (i = 0; i < 24; i++) {
        attr.mask = 0;
        attr.voice = 1 << i;
        if (_svm_sreg_dirty[i] & SVM_DIRTY_VOLL) {
            attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            attr.volume.left = _svm_sreg_buf[i * 8 + 0];
            attr.volume.right = _svm_sreg_buf[i * 8 + 1];
        }
        if (_svm_sreg_dirty[i] & SVM_DIRTY_PITCH) {
            attr.mask |= SPU_VOICE_PITCH;
            attr.pitch = _svm_sreg_buf[i * 8 + 2];
        }
        if (_svm_sreg_dirty[i] & SVM_DIRTY_ADDR) {
            attr.mask |= SPU_VOICE_WDSA;
            attr.addr = _svm_sreg_buf[i * 8 + 3] << 3;
        }
        if (_svm_sreg_dirty[i] & SVM_DIRTY_ADSR1) {
            attr.mask |= SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
            attr.adsr1 = _svm_sreg_buf[i * 8 + 4];
            attr.adsr2 = _svm_sreg_buf[i * 8 + 5];
        }
        if (attr.mask != 0) {
            SpuSetVoiceAttr(&attr);
        }
        _svm_sreg_dirty[i] = 0;
    }
    SpuSetKey(SPU_OFF, ((_svm_okof2 & 0xFF) << 16) | _svm_okof1);
    SpuSetKey(SPU_ON, ((_svm_okon2 & 0xFF) << 16) | _svm_okon1);
    vmask = 0xFFFFFF >> (24 - spuVmMaxVoice);
    bits = ((_svm_orev2 << 16) | _svm_orev1) & vmask;
    SpuSetReverbVoice(SPU_BIT, bits | (SpuGetReverbVoice() & ~vmask));
    bits = ((_svm_onos2 << 16) | _svm_onos1) & vmask;
    SpuSetNoiseVoice(SPU_BIT, bits | (SpuGetNoiseVoice() & ~vmask));
    _svm_okof1 = 0;
    _svm_okof2 = 0;
    _svm_okon1 = 0;
    _svm_okon2 = 0;
    _svm_onos1 = 0;
    _svm_onos2 = 0;
}
