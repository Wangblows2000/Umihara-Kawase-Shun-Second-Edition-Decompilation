#include "libsnd/libsnd_int.h"

/* _SsSetNrpnVabAttr12 */
void _SsSetNrpnVabAttr12(vab_id, prog, tone, vagatr, fn, data)
short vab_id;
short prog;
short tone;
VagAtr vagatr;
short fn;
int data;
{
    ADSR adsr;

    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    if ((u_char)(data - 1) < 0x3F) {
        adsr.sr_dir = 0;
    } else if ((u_char)(data - 0x40) < 0x40) {
        adsr.sr_dir = 1;
    }
    _SsUtBuildADSR(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
