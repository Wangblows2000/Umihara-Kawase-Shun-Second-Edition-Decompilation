#include "snd_int.h"

/* _SsVmInit; 2 diffs: reorg fills the voice-count branch slot from the join (lui of attr.mask) in the original */
#ifdef NON_MATCHING
extern short D_800BC8D8;      /* _svm_rr_add */
extern char D_800BCA08[];     /* SPU malloc table */
extern short D_800BC670[];    /* _svm_sreg_buf */
extern u_char D_800BC650[];   /* _svm_sreg_dirty */
extern u_short D_800BC9B8;
extern u_char D_800BC960[];   /* _svm_vab_used */
extern char D_800BC934;       /* spuVmMaxVoice */
extern SpuReverbAttr D_800BC840; /* _svm_rattr */
extern short D_800BC100;
extern short D_800BC102;
extern short D_800BC838;
extern short D_800BC104;
extern short D_800BC106;
extern short D_800BC108;
extern short D_800BC10A;
extern char D_800BC970;
extern short D_800BC920;
extern long D_800BC938;
extern short D_800BC922;
void func_80063D14(long flag);             /* _spu_setInTransfer */
long func_80063CB4(long num, char *top);   /* SpuInitMalloc */
void func_8005C744(SpuVoiceAttr *attr);    /* SpuSetVoiceAttr */
void func_80065124(long flag);
void func_800630C4(void);                  /* _SsVmFlush */

void func_80063964(char voice_count)
{
    u_short i;
    long n;
    SpuVoiceAttr attr;

    func_80063D14(0);
    D_800BC8D8 = 0;
    func_80063CB4(32, D_800BCA08);
    for (i = 0; i < 0xC0; i++) {
        D_800BC670[i] = 0;
    }
    for (i = 0; i < 24; i++) {
        D_800BC650[i] = 0;
    }
    D_800BC9B8 = 0;
    for (i = 0; i < 16; i++) {
        D_800BC960[i] = 0;
    }
    n = voice_count;
    if (n < 0 || n >= 24) {
        D_800BC934 = 24;
    } else {
        D_800BC934 = n;
    }
    attr.mask = 0x60093;
    attr.pitch = 0x1000;
    attr.addr = 0x1000;
    attr.volume.left = 0;
    attr.volume.right = 0;
    attr.adsr1 = 0x80FF;
    attr.adsr2 = 0x4000;
    for (i = 0; i < D_800BC934; i++) {
        D_800BC110[i].unk2 = 24;
        D_800BC110[i].unk0 = 0xFF;
        D_800BC110[i].unk1D = 0;
        D_800BC110[i].unk4 = 0;
        D_800BC110[i].unk6 = 0;
        D_800BC110[i].seq_sep_no = -1;
        D_800BC110[i].prog = 0;
        D_800BC110[i].pg = 0;
        D_800BC110[i].tone = 0xFF;
        D_800BC110[i].vol = 0;
        D_800BC110[i].channel = 0;
        D_800BC110[i].pan = 64;
        D_800BC110[i].unk36 = 0;
        D_800BC110[i].unk1E = 0;
        D_800BC110[i].unk20 = 0;
        D_800BC110[i].unk22 = 0;
        D_800BC110[i].unk24 = 0;
        D_800BC110[i].unk2A = 0;
        D_800BC110[i].unk2C = 0;
        D_800BC110[i].unk2E = 0;
        D_800BC110[i].unk30 = 0;
        D_800BC110[i].unk32 = 0;
        D_800BC110[i].unk26 = 0;
        attr.voice = 1 << i;
        func_8005C744(&attr);
        D_800BC940.voice = i;
        func_80065124(1);
    }
    D_800BC840.mask = 0;
    D_800BC840.depth.left = 0x3FFF;
    D_800BC840.depth.right = 0x3FFF;
    D_800BC840.mode = 0;
    D_800BC100 = 0;
    D_800BC102 = 0;
    D_800BC838 = 0;
    D_800BC104 = 0;
    D_800BC106 = 0;
    D_800BC108 = 0;
    D_800BC10A = 0;
    D_800BC970 = 0;
    D_800BC920 = 0;
    D_800BC938 = 0;
    D_800BC922 = 0x80;
    func_800630C4();
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80063964", func_80063964);
#endif

/* SpuInitMalloc */
long func_80063CB4(long num, char *top)
{
    if (num > 0) {
        ((SPU_MALLOC *)top)->addr = 0x40001010;
        D_8007E880 = (SPU_MALLOC *)top;
        D_8007E87C = 0;
        D_8007E878 = num;
        ((SPU_MALLOC *)top)->size = (0x10000 << D_8007E7C0) - 0x1010;
        return num;
    }
    return 0;
}
