#include "libsnd/libsnd_int.h"

typedef struct {
    u_char tones;
    u_char mvol;
    u_char prior;
    u_char mode;
    u_char mpan;
    u_char reserved0;
    short attr;
    u_char unk8;
    u_char pad9[7];
} ProgAtr;

typedef struct {
    char vab_id;  /* 0x941 */
    char pad[4];
    char prog;    /* 0x946 */
    char tones;   /* 0x947 */
} SVM_CUR1;

extern u_char _svm_vab_used[];     /* _svm_vab_used */
extern long _svm_vab_start[];       /* _svm_vab_start */
extern u_short _svm_vab_count;      /* _svm_vab_count? */
extern short kMaxPrograms;        /* kMaxPrograms */
typedef struct {
    char pad0[0x18];
    u_char mvol; /* 0x18 */
} VabHdr;

extern VabHdr *_svm_vab_vh[];   /* _svm_vab_vh */
extern ProgAtr *_svm_vab_pg[];
extern VagAtr *_svm_vab_tn[];
extern ProgAtr *_svm_pg;     /* _svm_pg */
extern VabHdr *_svm_vh;     /* _svm_vh */
extern SVM_CUR1 _svm_cur_vab;
void SpuFree(long addr); /* SpuFree */
long _spu_getInTransfer(void);
void _spu_setInTransfer(long mode);

extern char spuVmMaxVoice;            /* spuVmMaxVoice */
extern unsigned int _snd_vmask;    /* _snd_vmask */
extern short _svm_cur_seq;
extern short _svm_stereo_mono;           /* mono flag */
extern u_short _svm_sreg_buf[];       /* _svm_sreg_buf, 8 per voice */
extern u_char _svm_sreg_dirty[];        /* _svm_sreg_dirty */
short _SsVmVSetUp(short vab_id, short prog);

/* _SsVmSetVol
 * Two results below are computed and then overwritten; the target keeps traces
 * of both, but no code, so their exact wording is inferred:
 * - the gain in the `vol` block: the /127 and /(127*127) constants are hoisted
 *   out of the loop although only one use is left;
 * - the note pan clamp before the last `balance`: the register order of v, pan
 *   and count is explained by one more in-loop read of both v and pan plus a
 *   branch that jump2 removed. The target has no load of the voice pan, so that
 *   operand is a guess. */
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
    _svm_cur_seq = seq_sep_no;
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
        if (_svm_voice[v].seq_sep_no != seq_sep_no || _svm_voice[v].pg != prog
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
        balance = _svm_pg[_svm_voice[v].pg].mpan;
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
        _svm_sreg_dirty[v] |= 3;
        count++;
    }
    return count;
}

/* _SsVmVSetUp */
short _SsVmVSetUp(short vab_id, short prog)
{
    if ((u_short)vab_id >= 16 || _svm_vab_used[vab_id] != 1 || prog >= kMaxPrograms)
        return -1;
    _svm_vh = _svm_vab_vh[vab_id];
    _svm_pg = _svm_vab_pg[vab_id];
    _svm_tn = _svm_vab_tn[vab_id];
    _svm_cur_vab.vab_id = vab_id;
    _svm_cur_vab.prog = prog;
    _svm_cur_vab.tones = _svm_pg[prog].unk8;
    return 0;
}

extern char spuVmMaxVoice; /* reserved voices */

/* SsSetReservedVoice */
char SsSetReservedVoice(char voices)
{
    if (voices < 1 || voices > 24)
        return -1;
    spuVmMaxVoice = voices;
    return voices;
}

/* SsVabClose */
void SsVabClose(short vab_id)
{
    long used;

    if ((u_short)vab_id >= 16) {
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
