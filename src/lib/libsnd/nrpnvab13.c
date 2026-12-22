#include "libsnd/libsnd_int.h"

/* _SsSetNrpnVabAttr13 */
void _SsSetNrpnVabAttr13(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    ADSR adsr;

    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    vagatr.vibT = data;
    _SsUtBuildADSR(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
