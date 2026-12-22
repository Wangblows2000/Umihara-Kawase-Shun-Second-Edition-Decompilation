#include "snd_int.h"

/* _SsSetNrpnVabAttr10 */
void _SsSetNrpnVabAttr10(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    func_80062014(vab_id, prog, tone, &vagatr);
    func_8005F644(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.rr_mode = 0;
    adsr.rr = data;
    func_8005F6A0(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    func_80062ED4(vab_id, prog, tone, &vagatr);
}

/* _SsSetNrpnVabAttr11 */
void _SsSetNrpnVabAttr11(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    func_80062014(vab_id, prog, tone, &vagatr);
    adsr.rr = data;
    adsr.rr_mode = 1;
    func_8005F6A0(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    func_80062ED4(vab_id, prog, tone, &vagatr);
}
