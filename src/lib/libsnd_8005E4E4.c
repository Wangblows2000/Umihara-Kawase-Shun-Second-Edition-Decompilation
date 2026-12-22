#include "snd_int.h"

extern long D_800BB868; /* _snd_openflag */

INCLUDE_RODATA("asm/nonmatchings/lib/libsnd_8005E4E4", D_8001157C);

/* SsSeqOpen: the u_char * copy of addr (initialised after seq_no = 0) sets
   the order of the first two insns (found with decomp-permuter) */
typedef struct {
    void (*noteon)();
    void (*programchange)();
    void (*pitchbend)();
    void (*metaevent)();
    void (*control[13])();
    void (*ccentry[20])();
} _SsFCALL;

extern _SsFCALL D_800BB7D0; /* _SsFCALL */
extern char D_8001157C[];   /* "Can't Open Sequence data any more\n\n" */
int printf(char *fmt, ...); /* printf */
short _SsInitSoundSeq(short seq_no, short vab_id, u_char *addr); /* _SsInitSoundSeq */
void _SsNoteOn(); /* _SsNoteOn */
void _SsSetProgramChange(); /* _SsSetProgramChange */
void _SsGetMetaEvent(); /* _SsGetMetaEvent */
void _SsSetPitchBend(); /* _SsSetPitchBend */
void _SsSetControlChange(); /* _SsSetControlChange */
void _SsContBankChange(); /* _SsContBankChange */
void _SsContMainVol(); /* _SsContMainVol */
void _SsContPanpot(); /* _SsContPanpot */
void _SsContExpression(); /* _SsContExpression */
void _SsContDamper(); /* _SsContDamper */
void _SsContNrpn1(); /* _SsContNrpn1 */
void _SsContNrpn2(); /* _SsContNrpn2 */
void _SsContRpn1(); /* _SsContRpn1 */
void _SsContRpn2(); /* _SsContRpn2 */
void _SsContExternal(); /* _SsContExternal */
void _SsContResetAll(); /* _SsContResetAll */
void _SsContDataEntry(); /* _SsContDataEntry */
void _SsSetNrpnVabAttr0(); /* _SsSetNrpnVabAttr0 */
void _SsSetNrpnVabAttr1();
void _SsSetNrpnVabAttr2();
void _SsSetNrpnVabAttr3();
void _SsSetNrpnVabAttr4();
void _SsSetNrpnVabAttr5();
void _SsSetNrpnVabAttr6();
void _SsSetNrpnVabAttr7();
void _SsSetNrpnVabAttr8();
void _SsSetNrpnVabAttr9();
void _SsSetNrpnVabAttr10();
void _SsSetNrpnVabAttr11();
void _SsSetNrpnVabAttr12();
void _SsSetNrpnVabAttr13();
void _SsSetNrpnVabAttr14();
void _SsSetNrpnVabAttr15();
void _SsSetNrpnVabAttr16();
void _SsSetNrpnVabAttr17();
void _SsSetNrpnVabAttr18();
void _SsSetNrpnVabAttr19(); /* _SsSetNrpnVabAttr19 */

short SsSeqOpen(u_long *addr, short vab_id)
{
    short seq_no = 0;
    u_char *data = (u_char *)addr;
    long i;
    short ret;

    if (D_800BB868 == -1) {
        printf(D_8001157C);
        return -1;
    }
    for (i = 0; i < 32; i++) {
        if (!(D_800BB868 & (1 << i))) {
            seq_no = i;
            break;
        }
    }
    D_800BB868 |= 1 << seq_no;
    ret = _SsInitSoundSeq(seq_no, vab_id, data);
    D_800BB7D0.noteon = _SsNoteOn;
    D_800BB7D0.programchange = _SsSetProgramChange;
    D_800BB7D0.metaevent = _SsGetMetaEvent;
    D_800BB7D0.pitchbend = _SsSetPitchBend;
    D_800BB7D0.control[0] = _SsSetControlChange;
    D_800BB7D0.control[1] = _SsContBankChange;
    D_800BB7D0.control[3] = _SsContMainVol;
    D_800BB7D0.control[4] = _SsContPanpot;
    D_800BB7D0.control[5] = _SsContExpression;
    D_800BB7D0.control[6] = _SsContDamper;
    D_800BB7D0.control[7] = _SsContNrpn1;
    D_800BB7D0.control[8] = _SsContNrpn2;
    D_800BB7D0.control[9] = _SsContRpn1;
    D_800BB7D0.control[10] = _SsContRpn2;
    D_800BB7D0.control[11] = _SsContExternal;
    D_800BB7D0.control[12] = _SsContResetAll;
    D_800BB7D0.control[2] = _SsContDataEntry;
    D_800BB7D0.ccentry[0] = _SsSetNrpnVabAttr0;
    D_800BB7D0.ccentry[1] = _SsSetNrpnVabAttr1;
    D_800BB7D0.ccentry[2] = _SsSetNrpnVabAttr2;
    D_800BB7D0.ccentry[3] = _SsSetNrpnVabAttr3;
    D_800BB7D0.ccentry[4] = _SsSetNrpnVabAttr4;
    D_800BB7D0.ccentry[5] = _SsSetNrpnVabAttr5;
    D_800BB7D0.ccentry[6] = _SsSetNrpnVabAttr6;
    D_800BB7D0.ccentry[7] = _SsSetNrpnVabAttr7;
    D_800BB7D0.ccentry[8] = _SsSetNrpnVabAttr8;
    D_800BB7D0.ccentry[9] = _SsSetNrpnVabAttr9;
    D_800BB7D0.ccentry[10] = _SsSetNrpnVabAttr10;
    D_800BB7D0.ccentry[11] = _SsSetNrpnVabAttr11;
    D_800BB7D0.ccentry[12] = _SsSetNrpnVabAttr12;
    D_800BB7D0.ccentry[13] = _SsSetNrpnVabAttr13;
    D_800BB7D0.ccentry[14] = _SsSetNrpnVabAttr14;
    D_800BB7D0.ccentry[15] = _SsSetNrpnVabAttr15;
    D_800BB7D0.ccentry[16] = _SsSetNrpnVabAttr16;
    D_800BB7D0.ccentry[17] = _SsSetNrpnVabAttr17;
    D_800BB7D0.ccentry[18] = _SsSetNrpnVabAttr18;
    D_800BB7D0.ccentry[19] = _SsSetNrpnVabAttr19;
    if (ret == -1) {
        return -1;
    }
    return seq_no;
}
