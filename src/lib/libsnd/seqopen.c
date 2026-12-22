/* libsnd seqopen.c: SsSeqOpen */

#include "libsnd/libsnd_int.h"
#include "psyq/stdio.h"

/* Opens a sequence with the VAB vab_id and sets the functions for the events. Returns its number, or -1. */
short SsSeqOpen(u_long *addr, short vab_id)
{
    short seq_no = 0;
    u_char *data = (u_char *)addr; /* a copy: without it the order of the code differs */
    long i;
    short ret;

    if (_snd_openflag == -1) {
        printf("Can't Open Sequence data any more\n\n");
        return -1;
    }
    for (i = 0; i < SND_SEQ_MAX; i++) {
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
