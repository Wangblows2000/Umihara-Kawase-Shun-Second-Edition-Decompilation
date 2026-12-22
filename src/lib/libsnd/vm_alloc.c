#include "libsnd/libsnd_int.h"

extern char spuVmMaxVoice;         /* spuVmMaxVoice */
extern unsigned int _snd_vmask; /* _snd_vmask */

/* _SsVmAlloc */
u_char _SsVmAlloc(void)
{
    u_char i;
    u_char found;
    u_char cand;
    u_char cnt;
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
            if (_svm_voice[i].unk1D == 0 && (u_short)_svm_voice[i].unk6 == 0) {
                found = i;
                break;
            }
            if (_svm_voice[i].prior < prior) {
                prior = _svm_voice[i].prior;
                cand = i;
                minvol = _svm_voice[i].unk6;
                age = _svm_voice[i].unk2;
                cnt = 1;
            } else if (_svm_voice[i].prior == prior) {
                cnt++;
                if ((u_short)_svm_voice[i].unk6 < minvol) {
                    age = _svm_voice[i].unk2;
                    minvol = _svm_voice[i].unk6;
                    cand = i;
                } else if ((u_short)_svm_voice[i].unk6 == minvol) {
                    if (age < _svm_voice[i].unk2) {
                        age = _svm_voice[i].unk2;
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
                _svm_voice[i].unk2 = _svm_voice[i].unk2 + 1;
            }
        }
        _svm_voice[found].unk2 = 0;
        _svm_voice[found].prior = _svm_cur.prior;
        _svm_voice[found].unk2A = 0;
        _svm_voice[found].unk1E = 0;
    }
    return found;
}

/* _SsVmDoAllocate; 4 aligned diffs, all in the last sreg_buf store: the target has `addu v0,a1,a2; sh v1,2(v0)`,
 * the draft `addiu v0,a1,2; addu v0,a2,v0; sh v1,0(v0)`. combine builds (mem (plus (plus base idx) 2)) from the
 * three insns, but 2.7.2's find_split_point never splits a SET_DEST; 2.8.1's does. With that hunk backported in
 * a private cc1 this draft matches exactly.
 * Indexing _svm_tn (no VagAtr pointer) with a u_short adsr2 masked before the clamp took it from 21 to 5,
 * `rr |= adsr2` before the store from 5 to 4. */
/* ProgAtr as the voice manager uses it: the SPU addresses of the VAGs are kept in its reserved words */
typedef struct {
    char pad0[0xC];
    u_short vag_addr[2]; /* 0xC */
} SVM_PG;

extern SVM_PG *_svm_pg;     /* _svm_pg */
extern u_short _svm_sreg_buf[];   /* _svm_sreg_buf, 8 per voice */
extern u_char _svm_sreg_dirty[];    /* _svm_sreg_dirty */
extern long _svm_envx_hist[];      /* _svm_envx_hist */
extern short _svm_damper;       /* _svm_rr_add */

void _SsVmDoAllocate(void)
{
    long i;
    short vi;
    u_short adsr2;
    short rr;
    long tone;

    vi = _svm_cur.voice << 3;
    _svm_voice[_svm_cur.voice].unk6 = 0x7FFF;
    for (i = 0; i < 16; i++) {
        _svm_envx_hist[i] &= ~(1 << _svm_cur.voice);
    }
    if ((_svm_cur.vag & 1) > 0) {
        _svm_sreg_buf[vi + 3] = _svm_pg[(_svm_cur.vag - 1) / 2].vag_addr[0];
        _svm_sreg_dirty[_svm_cur.voice] |= 8;
    } else {
        _svm_sreg_buf[vi + 3] = _svm_pg[(_svm_cur.vag - 1) / 2].vag_addr[1];
        _svm_sreg_dirty[_svm_cur.voice] |= 8;
    }
    tone = _svm_cur.prog * 16 + (char)_svm_cur.tone;
    _svm_sreg_buf[vi + 4] = _svm_tn[tone].adsr1;
    adsr2 = _svm_tn[tone].adsr2;
    rr = _svm_damper + (adsr2 & 0x1F);
    adsr2 &= 0xFFE0;
    if (rr >= 0x20) {
        rr = 0x1F;
    }
    rr |= adsr2;
    _svm_sreg_buf[vi + 5] = rr;
    _svm_sreg_dirty[_svm_cur.voice] |= 0x30;
}
