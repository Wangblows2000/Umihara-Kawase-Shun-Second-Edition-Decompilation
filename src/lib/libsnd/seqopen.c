#include "libsnd/libsnd_int.h"

extern long _snd_openflag; /* _snd_openflag */

INCLUDE_RODATA("asm/nonmatchings/lib/libsnd/seqopen", str_cant_open_seq);

/* SsSeqOpen: the u_char * copy of addr (initialised after seq_no = 0) sets
   the order of the first two insns (found with decomp-permuter) */
typedef struct {
    void (*noteon)();
    void (*programchange)();
    void (*pitchbend)();
    void (*metaevent)();
    void (*control[13])();
    void (*ccentry[20])();
} SsFCALL;

extern SsFCALL _SsFCALL;
extern char str_cant_open_seq[];   /* "Can't Open Sequence data any more\n\n" */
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

    if (_snd_openflag == -1) {
        printf(str_cant_open_seq);
        return -1;
    }
    for (i = 0; i < 32; i++) {
        if (!(_snd_openflag & (1 << i))) {
            seq_no = i;
            break;
        }
    }
    _snd_openflag |= 1 << seq_no;
    ret = _SsInitSoundSeq(seq_no, vab_id, data);
    _SsFCALL.noteon = _SsNoteOn;
    _SsFCALL.programchange = _SsSetProgramChange;
    _SsFCALL.metaevent = _SsGetMetaEvent;
    _SsFCALL.pitchbend = _SsSetPitchBend;
    _SsFCALL.control[0] = _SsSetControlChange;
    _SsFCALL.control[1] = _SsContBankChange;
    _SsFCALL.control[3] = _SsContMainVol;
    _SsFCALL.control[4] = _SsContPanpot;
    _SsFCALL.control[5] = _SsContExpression;
    _SsFCALL.control[6] = _SsContDamper;
    _SsFCALL.control[7] = _SsContNrpn1;
    _SsFCALL.control[8] = _SsContNrpn2;
    _SsFCALL.control[9] = _SsContRpn1;
    _SsFCALL.control[10] = _SsContRpn2;
    _SsFCALL.control[11] = _SsContExternal;
    _SsFCALL.control[12] = _SsContResetAll;
    _SsFCALL.control[2] = _SsContDataEntry;
    _SsFCALL.ccentry[0] = _SsSetNrpnVabAttr0;
    _SsFCALL.ccentry[1] = _SsSetNrpnVabAttr1;
    _SsFCALL.ccentry[2] = _SsSetNrpnVabAttr2;
    _SsFCALL.ccentry[3] = _SsSetNrpnVabAttr3;
    _SsFCALL.ccentry[4] = _SsSetNrpnVabAttr4;
    _SsFCALL.ccentry[5] = _SsSetNrpnVabAttr5;
    _SsFCALL.ccentry[6] = _SsSetNrpnVabAttr6;
    _SsFCALL.ccentry[7] = _SsSetNrpnVabAttr7;
    _SsFCALL.ccentry[8] = _SsSetNrpnVabAttr8;
    _SsFCALL.ccentry[9] = _SsSetNrpnVabAttr9;
    _SsFCALL.ccentry[10] = _SsSetNrpnVabAttr10;
    _SsFCALL.ccentry[11] = _SsSetNrpnVabAttr11;
    _SsFCALL.ccentry[12] = _SsSetNrpnVabAttr12;
    _SsFCALL.ccentry[13] = _SsSetNrpnVabAttr13;
    _SsFCALL.ccentry[14] = _SsSetNrpnVabAttr14;
    _SsFCALL.ccentry[15] = _SsSetNrpnVabAttr15;
    _SsFCALL.ccentry[16] = _SsSetNrpnVabAttr16;
    _SsFCALL.ccentry[17] = _SsSetNrpnVabAttr17;
    _SsFCALL.ccentry[18] = _SsSetNrpnVabAttr18;
    _SsFCALL.ccentry[19] = _SsSetNrpnVabAttr19;
    if (ret == -1) {
        return -1;
    }
    return seq_no;
}
