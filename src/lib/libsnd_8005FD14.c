#include "snd_int.h"

/* _SsSetNrpnVabAttr13 */
void _SsSetNrpnVabAttr13(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    ADSR adsr;

    func_80062014(vab_id, prog, tone, &vagatr);
    vagatr.vibT = data;
    func_8005F6A0(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    func_80062ED4(vab_id, prog, tone, &vagatr);
}
