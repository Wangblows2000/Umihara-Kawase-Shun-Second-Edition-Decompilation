#include "libsnd/libsnd_int.h"

extern long _spu_inTransfer; /* _spu_inTransfer */

/* _spu_setInTransfer */
void _spu_setInTransfer(long mode)
{
    if (mode == 1) {
        _spu_inTransfer = 0;
    } else {
        _spu_inTransfer = 1;
    }
}

extern long _spu_inTransfer; /* _spu_inTransfer */

/* _spu_getInTransfer */
long _spu_getInTransfer(void)
{
    return _spu_inTransfer != 1;
}

extern char spuVmMaxVoice; /* spuVmMaxVoice */

typedef struct {
    u_char tones;
    u_char mvol;
    u_char prior;
    u_char mode;
    u_char mpan;
    u_char reserved0;
    short attr;
    u_long reserved1;
    u_long reserved2;
} ProgAtr;

typedef struct {
    char pad0[0x12];
    u_short ps; /* 0x12 */
} VabHdr;

extern ProgAtr *_svm_pg; /* _svm_pg */
extern VabHdr *_svm_vh;  /* _svm_vh */
long _SsVmVSetUp(short vab_id, short prog);                  /* _SsVmVSetUp */
u_char _SsVmSelectToneAndVag(u_char *tones, u_char *vags);             /* _SsVmSelectToneAndVag */
u_char _SsVmAlloc();                                        /* _SsVmAlloc */
void _SsVmDoAllocate(void);                                      /* _SsVmDoAllocate */
void vmNoiseOn(u_char voice);                              /* vmNoiseOn */
u_short note2pitch(void);                                   /* note2pitch */
void _SsVmKeyOnNow(u_char voice, u_short pitch);               /* vmPSetUp */
long _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, u_short note); /* _SsVmKeyOff */

/* _SsVmKeyOn */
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
    _svm_cur.unk2 = note;
    _svm_cur.fine = 0;
    if (seq_sep_no == 0x21) {
        _svm_cur.vol = vol;
    } else {
        _svm_cur.vol = vol * (short)score->vol[score->channel] / 127;
    }
    _svm_cur.pan = pan;
    _svm_cur.mvol = _svm_pg[prog].mvol;
    _svm_cur.mpan = _svm_pg[prog].mpan;
    _svm_cur.unk0 = _svm_pg[prog].tones;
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
            _svm_cur.unk10 = _svm_tn[idx].center;
            _svm_cur.unk11 = _svm_tn[idx].shift;
            _svm_cur.mode = _svm_tn[idx].mode;
            voice = _SsVmAlloc(0);
            _svm_cur.voice = voice;
            if (voice < spuVmMaxVoice) {
                _svm_voice[voice].unk1D = 1;
                _svm_voice[_svm_cur.voice].unk2 = 0;
                _svm_voice[_svm_cur.voice].seq_sep_no = seq_sep_no;
                _svm_voice[_svm_cur.voice].vab_id = _svm_cur.vab_id;
                _svm_voice[_svm_cur.voice].prog = _svm_cur.prog;
                _svm_voice[_svm_cur.voice].pg = prog;
                if (seq_sep_no != 0x21) {
                    _svm_voice[_svm_cur.voice].vol = vol;
                    _svm_voice[_svm_cur.voice].channel = score->channel;
                }
                _svm_voice[_svm_cur.voice].pan = pan;
                _svm_voice[_svm_cur.voice].unk36 = _svm_cur.vol;
                _svm_voice[_svm_cur.voice].tone = (char)_svm_cur.tone;
                _svm_voice[_svm_cur.voice].note = note;
                _svm_voice[_svm_cur.voice].prior = _svm_cur.prior;
                _svm_voice[_svm_cur.voice].unk0 = _svm_cur.vag;
                _SsVmDoAllocate();
                if (_svm_cur.vag == 0xFF) {
                    vmNoiseOn(_svm_cur.voice);
                } else {
                    _SsVmKeyOnNow(n, note2pitch());
                }
                mask |= 1 << _svm_cur.voice;
            } else {
                mask = -1;
            }
        }
    }
    return mask;
}

extern char spuVmMaxVoice;         /* spuVmMaxVoice */
extern unsigned int _snd_vmask; /* _snd_vmask */
void vmNoiseOff(u_char voice);
void _SsVmKeyOffNow(int);

/* _SsVmKeyOff */
long _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, u_short note)
{
    u_char i;
    long count = 0;

    for (i = 0; i < spuVmMaxVoice; i++) {
        if (!(_snd_vmask & (1 << i)) && _svm_voice[i].note == note && _svm_voice[i].pg == prog
            && _svm_voice[i].seq_sep_no == seq_sep_no && _svm_voice[i].vab_id == vab_id) {
            if (_svm_voice[i].unk0 == 0xFF) {
                vmNoiseOff(i);
                count++;
            } else {
                _svm_cur.voice = i;
                _SsVmKeyOffNow(0);
                count++;
            }
        }
    }
    return count;
}

long _SsVmKeyOn(short seq_sep_no, short vab_id, short prog, u_short note, u_short vol, u_short pan); /* _SsVmKeyOn */

/* SsVoKeyOn */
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
    _SsVmKeyOn(0x21, vab_id, prog, note, vol, pan);
}

long _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, u_short note); /* _SsVmKeyOff */

/* SsVoKeyOff */
void _SsVmSeKeyOff(short vab_id, short prog, u_short note)
{
    _SsVmKeyOff(0x21, vab_id, prog, note);
}

void _SsVmKeyDummy(void)
{
}
