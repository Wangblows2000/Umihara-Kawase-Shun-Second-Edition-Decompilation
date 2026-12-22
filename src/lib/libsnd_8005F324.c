#include "snd_int.h"

/* _SsSetNrpnVabAttr0 */
void _SsSetNrpnVabAttr0(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    func_80062014(vab_id, prog, tone, &vagatr);
    vagatr.prior = data;
    func_80062ED4(vab_id, prog, tone, &vagatr);
}
