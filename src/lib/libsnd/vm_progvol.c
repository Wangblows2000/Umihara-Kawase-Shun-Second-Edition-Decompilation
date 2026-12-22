#include "libsnd/libsnd_int.h"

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

extern ProgAtr *_svm_pg; /* _svm_pg */
long _SsVmVSetUp(short vab_id, short prog);

short _SsVmSetProgVol(short vab_id, short prog, u_char mvol)
{
    if (_SsVmVSetUp(vab_id, prog) != 0) {
        return -1;
    }
    _svm_pg[prog].mvol = mvol;
    return _svm_pg[prog].mvol;
}

long _SsVmVSetUp(short vab_id, short prog);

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

extern char spuVmMaxVoice;             /* spuVmMaxVoice */
extern unsigned int _snd_vmask;     /* _snd_vmask */
extern u_char *_svm_vh;          /* _svm_vh */
extern short _svm_stereo_mono;            /* _svm_stereo_mono */
extern short _svm_sreg_buf[]; /* _svm_sreg_buf, 8 shorts per voice */
extern u_char _svm_sreg_dirty[];         /* _svm_sreg_dirty */

/* _SsVmSetSeqVol */
short _SsVmSetSeqVol(short seq_sep_no, short voll, short volr)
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
        if (!(_snd_vmask & (1 << i)) && _svm_voice[i].seq_sep_no == seq_sep_no && _svm_voice[i].vab_id == score->vab_id) {
            _SsVmVSetUp(_svm_voice[i].vab_id, _svm_voice[i].prog);
            tl = _svm_vh[0x18] * 0x3FFF * (_svm_voice[i].vol * (short)score->vol[_svm_voice[i].channel] / 127) / 16129;
            tr = tl * _svm_pg[_svm_voice[i].pg].mvol * _svm_tn[_svm_voice[i].prog * 16 + _svm_voice[i].tone].vol / 16129;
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
            pan = _svm_pg[_svm_voice[i].pg].mpan;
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
            _svm_sreg_dirty[i] |= 3;
        }
    }
    return seq_sep_no;
}

/* _SsVmGetSeqVol */
short _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr)
{
    SEQ_STRUCT *score = _ss_score[seq_sep_no & 0xFF];

    _svm_cur.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    *voll = score->voll;
    *volr = score->volr;
    return _svm_cur.seq_sep_no;
}

/* _SsVmGetSeqLVol */
short _SsVmGetSeqLVol(short seq_sep_no)
{
    SEQ_STRUCT *score = _ss_score[seq_sep_no & 0xFF];

    _svm_cur.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    return score->voll;
}

/* _SsVmGetSeqRVol */
short _SsVmGetSeqRVol(short seq_sep_no)
{
    SEQ_STRUCT *score = _ss_score[seq_sep_no & 0xFF];

    _svm_cur.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    return score->volr;
}

extern char spuVmMaxVoice;             /* spuVmMaxVoice */
extern unsigned int _snd_vmask;     /* _snd_vmask */
void _SsVmKeyOffNow(int);

/* _SsVmSeqKeyOff */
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

/* _SsVmSelectToneAndVag; the original reads only the low byte of vag (lbu) */
u_char _SsVmSelectToneAndVag(u_char *vag_nums, u_char *tone_nums)
{
    char i;
    u_char count = 0;

    for (i = 0; i < _svm_cur.unk0; i++) {
        if (_svm_tn[_svm_cur.prog * 16 + i].min <= _svm_cur.unk2 && _svm_cur.unk2 <= _svm_tn[_svm_cur.prog * 16 + i].max) {
            tone_nums[count] = *(u_char *)&_svm_tn[_svm_cur.prog * 16 + i].vag;
            vag_nums[count++] = i;
        }
    }
    return count;
}
