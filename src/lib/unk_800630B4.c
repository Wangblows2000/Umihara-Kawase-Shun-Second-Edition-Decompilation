#include "snd_int.h"

extern short D_800BC8D8;

void func_800630B4(void)
{
    D_800BC8D8 = 2;
}

extern long D_800BC7F4;          /* _svm_envx_ptr */
extern long D_800BC7F8[];        /* _svm_envx_hist */
extern char D_800BC934;          /* spuVmMaxVoice */
extern char D_800BC970;          /* _svm_auto_kof_mode */
extern u_short D_800BC838;       /* _svm_okon1 */
extern u_short D_800BC83A;       /* _svm_okon2 */
extern u_short D_800BC100;       /* _svm_okof1 */
extern u_short D_800BC102;       /* _svm_okof2 */
extern u_short D_800BC104;       /* _svm_orev1 */
extern u_short D_800BC106;       /* _svm_orev2 */
extern u_short D_800BC108;       /* _svm_onos1 */
extern u_short D_800BC10A;       /* _svm_onos2 */
extern void (*D_800BC7F0)(int);  /* _autovol */
extern void (*D_800BC668)(int);  /* _autopan */
extern u_char D_800BC650[];      /* _svm_sreg_dirty */
extern u_short D_800BC670[];     /* _svm_sreg_buf, 8 per voice */
void SpuGetVoiceEnvelope(int vNum, short *envx);           /* SpuGetVoiceEnvelope */
long SpuSetNoiseVoice(long on_off, long voice_bit);     /* SpuSetNoiseVoice */
void SpuSetKey(long on_off, u_long voice_bit);   /* SpuSetKey */
void SpuSetVoiceAttr(SpuVoiceAttr *attr);              /* SpuSetVoiceAttr */
long SpuGetReverbVoice(void);                            /* SpuGetReverbVoice */
long SpuSetReverbVoice(long on_off, long voice_bit);     /* SpuSetReverbVoice */
long SpuGetNoiseVoice(void);                            /* SpuGetNoiseVoice */

/* _SsVmFlush */
void func_800630C4(void)
{
    int i;
    long mask;
    SpuVoiceAttr attr;
    short lo;
    u_char hi;
    long vmask;
    long bits;

    D_800BC7F4 = (D_800BC7F4 + 1) & 0xF;
    D_800BC7F8[D_800BC7F4] = 0;
    for (i = 0; i < D_800BC934; i++) {
        SpuGetVoiceEnvelope(i, &D_800BC110[i].unk6);
        if ((u_short)D_800BC110[i].unk6 == 0) {
            D_800BC7F8[D_800BC7F4] |= 1 << i;
        }
    }
    if (D_800BC970 == 0) {
        mask = -1;
        for (i = 0; i < 15; i++) {
            mask &= D_800BC7F8[i];
        }
        for (i = 0; i < D_800BC934; i++) {
            if (mask & (1 << i)) {
                if (D_800BC110[i].unk1D == 2) {
                    if (i < 16) {
                        lo = 1 << i;
                        hi = 0;
                    } else {
                        lo = 0;
                        hi = 1 << (i - 16);
                    }
                    SpuSetNoiseVoice(0, (hi << 16) | lo);
                }
                D_800BC110[i].unk1D = 0;
            }
        }
    }
    D_800BC100 &= ~D_800BC838;
    D_800BC102 &= ~D_800BC83A;
    for (i = 0; i < 24; i++) {
        if (D_800BC110[i].unk1E != 0) {
            D_800BC7F0(i);
        }
        if (D_800BC110[i].unk2A != 0) {
            D_800BC668(i);
        }
    }
    for (i = 0; i < 24; i++) {
        attr.mask = 0;
        attr.voice = 1 << i;
        if (D_800BC650[i] & 1) {
            attr.mask = 3;
            attr.volume.left = D_800BC670[i * 8 + 0];
            attr.volume.right = D_800BC670[i * 8 + 1];
        }
        if (D_800BC650[i] & 4) {
            attr.mask |= 0x10;
            attr.pitch = D_800BC670[i * 8 + 2];
        }
        if (D_800BC650[i] & 8) {
            attr.mask |= 0x80;
            attr.addr = D_800BC670[i * 8 + 3] << 3;
        }
        if (D_800BC650[i] & 0x10) {
            attr.mask |= 0x60000;
            attr.adsr1 = D_800BC670[i * 8 + 4];
            attr.adsr2 = D_800BC670[i * 8 + 5];
        }
        if (attr.mask != 0) {
            SpuSetVoiceAttr(&attr);
        }
        D_800BC650[i] = 0;
    }
    SpuSetKey(0, ((D_800BC83A & 0xFF) << 16) | D_800BC838);
    SpuSetKey(1, ((D_800BC102 & 0xFF) << 16) | D_800BC100);
    vmask = 0xFFFFFF >> (24 - D_800BC934);
    bits = ((D_800BC106 << 16) | D_800BC104) & vmask;
    SpuSetReverbVoice(8, bits | (SpuGetReverbVoice() & ~vmask));
    bits = ((D_800BC10A << 16) | D_800BC108) & vmask;
    SpuSetNoiseVoice(8, bits | (SpuGetNoiseVoice() & ~vmask));
    D_800BC838 = 0;
    D_800BC83A = 0;
    D_800BC100 = 0;
    D_800BC102 = 0;
    D_800BC108 = 0;
    D_800BC10A = 0;
}
