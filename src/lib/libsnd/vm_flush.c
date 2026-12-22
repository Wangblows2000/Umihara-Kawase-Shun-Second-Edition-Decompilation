#include "libsnd/libsnd_int.h"

extern short _svm_damper;

void _SsVmDamperOn(void)
{
    _svm_damper = 2;
}

extern long _svm_envx_ptr;          /* _svm_envx_ptr */
extern long _svm_envx_hist[];        /* _svm_envx_hist */
extern char spuVmMaxVoice;          /* spuVmMaxVoice */
extern char _svm_auto_kof_mode;          /* _svm_auto_kof_mode */
extern u_short _svm_okof1;       /* _svm_okon1 */
extern u_short _svm_okof2;       /* _svm_okon2 */
extern u_short _svm_okon1;       /* _svm_okof1 */
extern u_short _svm_okon2;       /* _svm_okof2 */
extern u_short _svm_orev1;       /* _svm_orev1 */
extern u_short _svm_orev2;       /* _svm_orev2 */
extern u_short _svm_onos1;       /* _svm_onos1 */
extern u_short _svm_onos2;       /* _svm_onos2 */
extern void (*_svm_autovol_func)(int);  /* _autovol */
extern void (*_svm_autopan_func)(int);  /* _autopan */
extern u_char _svm_sreg_dirty[];      /* _svm_sreg_dirty */
extern u_short _svm_sreg_buf[];     /* _svm_sreg_buf, 8 per voice */
void SpuGetVoiceEnvelope(int vNum, short *envx);           /* SpuGetVoiceEnvelope */
long SpuSetNoiseVoice(long on_off, long voice_bit);     /* SpuSetNoiseVoice */
void SpuSetKey(long on_off, u_long voice_bit);   /* SpuSetKey */
void SpuSetVoiceAttr(SpuVoiceAttr *attr);              /* SpuSetVoiceAttr */
long SpuGetReverbVoice(void);                            /* SpuGetReverbVoice */
long SpuSetReverbVoice(long on_off, long voice_bit);     /* SpuSetReverbVoice */
long SpuGetNoiseVoice(void);                            /* SpuGetNoiseVoice */

/* _SsVmFlush */
void _SsVmFlush(void)
{
    int i;
    long mask;
    SpuVoiceAttr attr;
    short lo;
    u_char hi;
    long vmask;
    long bits;

    _svm_envx_ptr = (_svm_envx_ptr + 1) & 0xF;
    _svm_envx_hist[_svm_envx_ptr] = 0;
    for (i = 0; i < spuVmMaxVoice; i++) {
        SpuGetVoiceEnvelope(i, &_svm_voice[i].unk6);
        if ((u_short)_svm_voice[i].unk6 == 0) {
            _svm_envx_hist[_svm_envx_ptr] |= 1 << i;
        }
    }
    if (_svm_auto_kof_mode == 0) {
        mask = -1;
        for (i = 0; i < 15; i++) {
            mask &= _svm_envx_hist[i];
        }
        for (i = 0; i < spuVmMaxVoice; i++) {
            if (mask & (1 << i)) {
                if (_svm_voice[i].unk1D == 2) {
                    if (i < 16) {
                        lo = 1 << i;
                        hi = 0;
                    } else {
                        lo = 0;
                        hi = 1 << (i - 16);
                    }
                    SpuSetNoiseVoice(0, (hi << 16) | lo);
                }
                _svm_voice[i].unk1D = 0;
            }
        }
    }
    _svm_okon1 &= ~_svm_okof1;
    _svm_okon2 &= ~_svm_okof2;
    for (i = 0; i < 24; i++) {
        if (_svm_voice[i].unk1E != 0) {
            _svm_autovol_func(i);
        }
        if (_svm_voice[i].unk2A != 0) {
            _svm_autopan_func(i);
        }
    }
    for (i = 0; i < 24; i++) {
        attr.mask = 0;
        attr.voice = 1 << i;
        if (_svm_sreg_dirty[i] & 1) {
            attr.mask = 3;
            attr.volume.left = _svm_sreg_buf[i * 8 + 0];
            attr.volume.right = _svm_sreg_buf[i * 8 + 1];
        }
        if (_svm_sreg_dirty[i] & 4) {
            attr.mask |= 0x10;
            attr.pitch = _svm_sreg_buf[i * 8 + 2];
        }
        if (_svm_sreg_dirty[i] & 8) {
            attr.mask |= 0x80;
            attr.addr = _svm_sreg_buf[i * 8 + 3] << 3;
        }
        if (_svm_sreg_dirty[i] & 0x10) {
            attr.mask |= 0x60000;
            attr.adsr1 = _svm_sreg_buf[i * 8 + 4];
            attr.adsr2 = _svm_sreg_buf[i * 8 + 5];
        }
        if (attr.mask != 0) {
            SpuSetVoiceAttr(&attr);
        }
        _svm_sreg_dirty[i] = 0;
    }
    SpuSetKey(0, ((_svm_okof2 & 0xFF) << 16) | _svm_okof1);
    SpuSetKey(1, ((_svm_okon2 & 0xFF) << 16) | _svm_okon1);
    vmask = 0xFFFFFF >> (24 - spuVmMaxVoice);
    bits = ((_svm_orev2 << 16) | _svm_orev1) & vmask;
    SpuSetReverbVoice(8, bits | (SpuGetReverbVoice() & ~vmask));
    bits = ((_svm_onos2 << 16) | _svm_onos1) & vmask;
    SpuSetNoiseVoice(8, bits | (SpuGetNoiseVoice() & ~vmask));
    _svm_okof1 = 0;
    _svm_okof2 = 0;
    _svm_okon1 = 0;
    _svm_okon2 = 0;
    _svm_onos1 = 0;
    _svm_onos2 = 0;
}
