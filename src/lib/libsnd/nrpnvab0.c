#include "libsnd/libsnd_int.h"

/* _SsSetNrpnVabAttr0 */
void _SsSetNrpnVabAttr0(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    vagatr.prior = data;
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
