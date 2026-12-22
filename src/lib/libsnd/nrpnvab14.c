/* libsnd nrpnvab14.c: NRPN attribute 14: portamento width of a tone.
   Library bug: adsr is never set, so the ADSR values are lost. */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr14(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    ADSR adsr;

    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    vagatr.porW = data;
    _SsUtBuildADSR(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
