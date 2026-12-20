#include "snd_int.h"

/* _SsSetNrpnVabAttr8 */
void func_8005F964(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    func_80062014(vab_id, prog, tone, &vagatr);
    func_8005F644(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.sr_mode = 0;
    adsr.sr = data;
    func_8005F6A0(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    func_80062ED4(vab_id, prog, tone, &vagatr);
}

/* _SsSetNrpnVabAttr9 */
void func_8005FA14(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    func_80062014(vab_id, prog, tone, &vagatr);
    func_8005F644(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.sr_mode = 1;
    adsr.sr = data;
    func_8005F6A0(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    func_80062ED4(vab_id, prog, tone, &vagatr);
}
