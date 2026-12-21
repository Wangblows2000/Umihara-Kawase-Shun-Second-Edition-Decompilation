#include "snd_int.h"

extern long D_8007E7CC; /* _spu_inTransfer */

/* _spu_setInTransfer */
void func_80063D14(long mode)
{
    if (mode == 1) {
        D_8007E7CC = 0;
    } else {
        D_8007E7CC = 1;
    }
}

extern long D_8007E7CC; /* _spu_inTransfer */

/* _spu_getInTransfer */
long func_80063D3C(void)
{
    return D_8007E7CC != 1;
}

extern char D_800BC934; /* spuVmMaxVoice */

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

extern ProgAtr *D_800BC924; /* _svm_pg */
extern VabHdr *D_800BC92C;  /* _svm_vh */
long func_80066884(short vab_id, short prog);                  /* _SsVmVSetUp */
u_char func_80066214(u_char *tones, u_char *vags);             /* _SsVmSelectToneAndVag */
u_char func_80064504();                                        /* _SsVmAlloc */
void func_80064774(void);                                      /* _SsVmDoAllocate */
void func_80064B24(u_char voice);                              /* vmNoiseOn */
u_short func_80064944(void);                                   /* note2pitch */
void func_800651E4(u_char voice, u_short pitch);               /* vmPSetUp */
long func_80064270(short seq_sep_no, short vab_id, short prog, u_short note); /* _SsVmKeyOff */

/* _SsVmKeyOn: differs only in the score index ((x & 0xFF00) >> 8 is combined to srl) and the s-register choice */
#ifdef NON_MATCHING
long func_80063D54(short seq_sep_no, short vab_id, short prog, u_short note, u_short vol, u_short pan)
{
    SEQ_STRUCT *score = &D_800BB870[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    u_char vags[128];
    u_char tones[128];
    u_char n;
    u_char i;
    short voice;
    long mask = 0;

    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    D_800BC940.seq_sep_no = seq_sep_no;
    D_800BC940.unk2 = note;
    D_800BC940.fine = 0;
    if (seq_sep_no == 0x21) {
        D_800BC940.vol = vol;
    } else {
        D_800BC940.vol = vol * (short)score->vol[score->channel] / 127;
    }
    D_800BC940.pan = pan;
    D_800BC940.mvol = D_800BC924[prog].mvol;
    D_800BC940.mpan = D_800BC924[prog].mpan;
    D_800BC940.unk0 = D_800BC924[prog].tones;
    if (D_800BC940.prog >= D_800BC92C->ps) {
        return -1;
    }
    if (vol == 0) {
        mask = func_80064270(seq_sep_no, vab_id, prog, note);
    } else {
        n = func_80066214(tones, vags);
        for (i = 0; i < n; i++) {
            u_short idx;

            D_800BC940.vag = vags[i];
            D_800BC940.tone = tones[i];
            idx = (char)D_800BC940.tone + D_800BC940.prog * 16;
            D_800BC940.prior = D_800BC930[idx].prior;
            D_800BC940.vag_vol = D_800BC930[idx].vol;
            D_800BC940.vag_pan = D_800BC930[idx].pan;
            D_800BC940.unk10 = D_800BC930[idx].center;
            D_800BC940.unk11 = D_800BC930[idx].shift;
            D_800BC940.mode = D_800BC930[idx].mode;
            voice = func_80064504(0);
            D_800BC940.voice = voice;
            if (voice < D_800BC934) {
                D_800BC110[voice].unk1D = 1;
                D_800BC110[D_800BC940.voice].unk2 = 0;
                D_800BC110[D_800BC940.voice].seq_sep_no = seq_sep_no;
                D_800BC110[D_800BC940.voice].vab_id = D_800BC940.vab_id;
                D_800BC110[D_800BC940.voice].prog = D_800BC940.prog;
                D_800BC110[D_800BC940.voice].pg = prog;
                if (seq_sep_no != 0x21) {
                    D_800BC110[D_800BC940.voice].vol = vol;
                    D_800BC110[D_800BC940.voice].channel = score->channel;
                }
                D_800BC110[D_800BC940.voice].pan = pan;
                D_800BC110[D_800BC940.voice].unk36 = D_800BC940.vol;
                D_800BC110[D_800BC940.voice].tone = (char)D_800BC940.tone;
                D_800BC110[D_800BC940.voice].note = note;
                D_800BC110[D_800BC940.voice].prior = D_800BC940.prior;
                D_800BC110[D_800BC940.voice].unk0 = D_800BC940.vag;
                func_80064774();
                if (D_800BC940.vag == 0xFF) {
                    func_80064B24(D_800BC940.voice);
                } else {
                    func_800651E4(n, func_80064944());
                }
                mask |= 1 << D_800BC940.voice;
            } else {
                mask = -1;
            }
        }
    }
    return mask;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80063D14", func_80063D54);
#endif

extern char D_800BC934;         /* spuVmMaxVoice */
extern unsigned int D_8007E9D8; /* _snd_vmask */
void func_800650E4(u_char voice);
void func_80065124(int);

/* _SsVmKeyOff */
long func_80064270(short seq_sep_no, short vab_id, short prog, u_short note)
{
    u_char i;
    long count = 0;

    for (i = 0; i < D_800BC934; i++) {
        if (!(D_8007E9D8 & (1 << i)) && D_800BC110[i].note == note && D_800BC110[i].pg == prog
            && D_800BC110[i].seq_sep_no == seq_sep_no && D_800BC110[i].vab_id == vab_id) {
            if (D_800BC110[i].unk0 == 0xFF) {
                func_800650E4(i);
                count++;
            } else {
                D_800BC940.voice = i;
                func_80065124(0);
                count++;
            }
        }
    }
    return count;
}

long func_80063D54(short seq_sep_no, short vab_id, short prog, u_short note, u_short vol, u_short pan); /* _SsVmKeyOn */

/* SsVoKeyOn */
void func_800643D0(short vab_id, short prog, u_short note, u_short pitch, int voll, int volr)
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
    func_80063D54(0x21, vab_id, prog, note, vol, pan);
}

long func_80064270(short seq_sep_no, short vab_id, short prog, u_short note); /* _SsVmKeyOff */

/* SsVoKeyOff */
void func_800644BC(short vab_id, short prog, u_short note)
{
    func_80064270(0x21, vab_id, prog, note);
}

void func_800644F0(void)
{
}
