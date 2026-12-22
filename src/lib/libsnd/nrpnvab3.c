#include "libsnd/libsnd_int.h"

/* _SsSetNrpnVabAttr3 */
void _SsSetNrpnVabAttr3(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    vagatr.max = data;
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
