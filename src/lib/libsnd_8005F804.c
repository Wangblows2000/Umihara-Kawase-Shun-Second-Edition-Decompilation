#include "snd_int.h"

/* _SsSetNrpnVabAttr6 */
void _SsSetNrpnVabAttr6(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    func_80062014(vab_id, prog, tone, &vagatr);
    func_8005F644(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.dr = data;
    func_8005F6A0(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    func_80062ED4(vab_id, prog, tone, &vagatr);
}
