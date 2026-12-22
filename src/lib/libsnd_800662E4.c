#include "snd_int.h"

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

extern u_char D_800BC960[];     /* _svm_vab_used */
extern long D_800BC9C0[];       /* _svm_vab_start */
extern u_short D_800BC9B8;      /* _svm_vab_count? */
extern short D_800BC922;        /* kMaxPrograms */
typedef struct {
    char pad0[0x18];
    u_char mvol; /* 0x18 */
} VabHdr;

extern VabHdr *D_800BC898[];   /* _svm_vab_vh */
extern ProgAtr *D_800BC858[];
extern VagAtr *D_800BC8E0[];
extern ProgAtr *D_800BC924;     /* _svm_pg */
extern VabHdr *D_800BC92C;     /* _svm_vh */
extern SVM_CUR1 D_800BC941;
void SpuFree(long addr); /* SpuFree */
long _spu_getInTransfer(void);
void _spu_setInTransfer(long mode);

extern char D_800BC934;            /* spuVmMaxVoice */
extern unsigned int D_8007E9D8;    /* _snd_vmask */
extern short D_800BC954;
extern short D_800BC920;           /* mono flag */
extern u_short D_800BC670[];       /* _svm_sreg_buf, 8 per voice */
extern u_char D_800BC650[];        /* _svm_sreg_dirty */
short func_80066884(short vab_id, short prog);

/* _SsVmSetVol
 * Two results below are computed and then overwritten; the target keeps traces
 * of both, but no code, so their exact wording is inferred:
 * - the gain in the `vol` block: the /127 and /(127*127) constants are hoisted
 *   out of the loop although only one use is left;
 * - the note pan clamp before the last `balance`: the register order of v, pan
 *   and count is explained by one more in-loop read of both v and pan plus a
 *   branch that jump2 removed. The target has no load of the voice pan, so that
 *   operand is a guess. */
long func_800662E4(short seq_sep_no, short vab_id, short prog, u_short vol, u_short pan)
{
    long count = 0;
    short v;
    SEQ_STRUCT *score = &D_800BB870[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    u_long lvol, rvol;
    long master_gain, initial_gain;
    u_long left, right;
    u_char balance;
    long tone_index;

    func_80066884(vab_id, prog);
    D_800BC954 = seq_sep_no;
    if (pan == 0) {
        pan = 1;
    }
    if (vol == 0) {
        vol = 1;
    }
    for (v = 0; v < D_800BC934; v++) {
        if (D_8007E9D8 & (1 << v)) {
            continue;
        }
        if (D_800BC110[v].seq_sep_no != seq_sep_no || D_800BC110[v].pg != prog
            || D_800BC110[v].vab_id != vab_id) {
            continue;
        }
        if ((short)score->vol[score->channel] != vol) {
            if ((short)score->vol[score->channel] == 0) {
                score->vol[score->channel] = 1;
            }
            initial_gain = D_800BC110[v].vol * vol / 127;
            master_gain = D_800BC92C->mvol * 0x3FFF;
            lvol = initial_gain * master_gain / (127 * 127);
        }
        initial_gain = D_800BC110[v].vol * vol / 127;
        master_gain = D_800BC92C->mvol * 0x3FFF;
        lvol = initial_gain * master_gain / (127 * 127);
        tone_index = D_800BC110[v].prog * 16 + D_800BC110[v].tone;
        rvol = (lvol * D_800BC924[prog].mvol * D_800BC930[tone_index].vol) / (127 * 127);
        lvol = (rvol * (u_short)score->voll) / 127;
        rvol = (rvol * (u_short)score->volr) / 127;
        balance = D_800BC930[tone_index].pan;
        if (balance < 64) {
            left = lvol;
            right = (rvol * balance) / 63;
        } else {
            right = rvol;
            left = (lvol * (127 - balance)) / 63;
        }
        balance = D_800BC924[D_800BC110[v].pg].mpan;
        if (balance < 64) {
            right = (right * balance) / 63;
        } else {
            left = (left * (127 - balance)) / 63;
        }
        balance = D_800BC110[v].pan;
        if (balance < pan) {
            balance = pan;
        }
        balance = pan;
        if (balance < 64) {
            right = (right * balance) / 63;
        } else {
            left = (left * (127 - balance)) / 63;
        }
        if (D_800BC920 == 1) {
            if (left < right) {
                left = right;
            } else {
                right = left;
            }
        }
        left = (left * left) / 0x3FFF;
        right = (right * right) / 0x3FFF;
        D_800BC670[v * 8] = left;
        D_800BC670[v * 8 + 1] = right;
        D_800BC650[v] |= 3;
        count++;
    }
    return count;
}

/* _SsVmVSetUp */
short func_80066884(short vab_id, short prog)
{
    if ((u_short)vab_id >= 16 || D_800BC960[vab_id] != 1 || prog >= D_800BC922)
        return -1;
    D_800BC92C = D_800BC898[vab_id];
    D_800BC924 = D_800BC858[vab_id];
    D_800BC930 = D_800BC8E0[vab_id];
    D_800BC941.vab_id = vab_id;
    D_800BC941.prog = prog;
    D_800BC941.tones = D_800BC924[prog].unk8;
    return 0;
}

extern char D_800BC934; /* reserved voices */

/* SsSetReservedVoice */
char SsSetReservedVoice(char voices)
{
    if (voices < 1 || voices > 24)
        return -1;
    D_800BC934 = voices;
    return voices;
}

/* SsVabClose */
void SsVabClose(short vab_id)
{
    long used;

    if ((u_short)vab_id >= 16) {
        return;
    }
    used = D_800BC960[vab_id];
    if (used < 3 && used != 0) {
        SpuFree(D_800BC9C0[vab_id]);
        D_800BC960[vab_id] = 0;
        D_800BC9B8--;
        if (_spu_getInTransfer() == 1) {
            _spu_setInTransfer(0);
        }
    }
}
