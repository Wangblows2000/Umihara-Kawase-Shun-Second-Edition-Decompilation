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
extern ProgAtr *D_800BC898[];
extern ProgAtr *D_800BC858[];
extern VagAtr *D_800BC8E0[];
extern ProgAtr *D_800BC924;     /* _svm_pg */
extern ProgAtr *D_800BC92C;
extern SVM_CUR1 D_800BC941;
void func_8005C2D4(long addr); /* SpuFree */
long func_80063D3C(void);
void func_80063D14(long mode);

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_800662E4", func_800662E4);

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
#ifdef NON_MATCHING
char func_80066944(char voices)
{
    if (voices < 1 || voices > 24)
        return -1;
    D_800BC934 = voices;
    return voices;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_800662E4", func_80066944);
#endif

/* SsVabClose */
void func_80066974(short vab_id)
{
    long used;

    if ((u_short)vab_id >= 16) {
        return;
    }
    used = D_800BC960[vab_id];
    if (used < 3 && used != 0) {
        func_8005C2D4(D_800BC9C0[vab_id]);
        D_800BC960[vab_id] = 0;
        D_800BC9B8--;
        if (func_80063D3C() == 1) {
            func_80063D14(0);
        }
    }
}
