#include "snd_int.h"

extern long D_800BB868; /* _snd_openflag */

INCLUDE_RODATA("asm/nonmatchings/lib/libsnd_8005E4E4", D_8001157C);

/* SsSeqOpen; 2 diffs: the first two insns (seq_no = 0 and the copy of addr to a2) are scheduled the other way round */
#ifdef NON_MATCHING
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
int func_80050974(char *fmt, ...); /* printf */
short func_80060544(short seq_no, short vab_id, u_char *addr); /* _SsInitSoundSeq */
void func_800603F4(); /* _SsNoteOn */
void func_800604D4(); /* _SsSetProgramChange */
void func_80060224(); /* _SsGetMetaEvent */
void func_8005FF44(); /* _SsSetPitchBend */
void func_8005FFF4(); /* _SsSetControlChange */
void func_8005E774(); /* _SsContBankChange */
void func_8005EB74(); /* _SsContMainVol */
void func_8005EC44(); /* _SsContPanpot */
void func_8005ED14(); /* _SsContExpression */
void func_8005EE04(); /* _SsContDamper */
void func_8005EF44(); /* _SsContNrpn1 */
void func_8005F044(); /* _SsContNrpn2 */
void func_8005F184(); /* _SsContRpn1 */
void func_8005F1F4(); /* _SsContRpn2 */
void func_8005EEB4(); /* _SsContExternal */
void func_8005F264(); /* _SsContResetAll */
void func_8005E7F4(); /* _SsContDataEntry */
void func_8005F324(); /* _SsSetNrpnVabAttr0 */
void func_8005F3B4();
void func_8005F474();
void func_8005F504();
void func_8005F594();
void func_8005F744();
void func_8005F804();
void func_8005F8B4();
void func_8005F964();
void func_8005FA14();
void func_8005FAD4();
void func_8005FB84();
void func_8005FC34();
void func_8005FD14();
void func_8005FDB4();
void func_8005FE54();
void func_8005FE84();
void func_8005FEB4();
void func_8005FEE4();
void func_8005FF14(); /* _SsSetNrpnVabAttr19 */

short func_8005E4E4(u_char *addr, short vab_id)
{
    short seq_no;
    long i;
    short ret;

    seq_no = 0;
    if (D_800BB868 == -1) {
        func_80050974(D_8001157C);
        return -1;
    }
    for (i = 0; i < 32; i++) {
        if (!(D_800BB868 & (1 << i))) {
            seq_no = i;
            break;
        }
    }
    D_800BB868 |= 1 << seq_no;
    ret = func_80060544(seq_no, vab_id, addr);
    D_800BB7D0.noteon = func_800603F4;
    D_800BB7D0.programchange = func_800604D4;
    D_800BB7D0.metaevent = func_80060224;
    D_800BB7D0.pitchbend = func_8005FF44;
    D_800BB7D0.control[0] = func_8005FFF4;
    D_800BB7D0.control[1] = func_8005E774;
    D_800BB7D0.control[3] = func_8005EB74;
    D_800BB7D0.control[4] = func_8005EC44;
    D_800BB7D0.control[5] = func_8005ED14;
    D_800BB7D0.control[6] = func_8005EE04;
    D_800BB7D0.control[7] = func_8005EF44;
    D_800BB7D0.control[8] = func_8005F044;
    D_800BB7D0.control[9] = func_8005F184;
    D_800BB7D0.control[10] = func_8005F1F4;
    D_800BB7D0.control[11] = func_8005EEB4;
    D_800BB7D0.control[12] = func_8005F264;
    D_800BB7D0.control[2] = func_8005E7F4;
    D_800BB7D0.ccentry[0] = func_8005F324;
    D_800BB7D0.ccentry[1] = func_8005F3B4;
    D_800BB7D0.ccentry[2] = func_8005F474;
    D_800BB7D0.ccentry[3] = func_8005F504;
    D_800BB7D0.ccentry[4] = func_8005F594;
    D_800BB7D0.ccentry[5] = func_8005F744;
    D_800BB7D0.ccentry[6] = func_8005F804;
    D_800BB7D0.ccentry[7] = func_8005F8B4;
    D_800BB7D0.ccentry[8] = func_8005F964;
    D_800BB7D0.ccentry[9] = func_8005FA14;
    D_800BB7D0.ccentry[10] = func_8005FAD4;
    D_800BB7D0.ccentry[11] = func_8005FB84;
    D_800BB7D0.ccentry[12] = func_8005FC34;
    D_800BB7D0.ccentry[13] = func_8005FD14;
    D_800BB7D0.ccentry[14] = func_8005FDB4;
    D_800BB7D0.ccentry[15] = func_8005FE54;
    D_800BB7D0.ccentry[16] = func_8005FE84;
    D_800BB7D0.ccentry[17] = func_8005FEB4;
    D_800BB7D0.ccentry[18] = func_8005FEE4;
    D_800BB7D0.ccentry[19] = func_8005FF14;
    if (ret == -1) {
        return -1;
    }
    return seq_no;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005E4E4", func_8005E4E4);
#endif
