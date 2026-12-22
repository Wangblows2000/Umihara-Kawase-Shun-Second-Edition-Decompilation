/* libsnd nrpnvab10.c: NRPN attributes 10 and 11: release rate of a tone, linear or exponential */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr10(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    _SsUtResolveADSR(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.rr_mode = 0;
    adsr.rr = data;
    _SsUtBuildADSR(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}

/* Library bug: the other members of adsr are never set */
void _SsSetNrpnVabAttr11(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    adsr.rr = data;
    adsr.rr_mode = 1;
    _SsUtBuildADSR(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
