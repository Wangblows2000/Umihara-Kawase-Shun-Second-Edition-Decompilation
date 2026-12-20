#include "snd_int.h"

/* _SsSetNrpnVabAttr4 */
void func_8005F594(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    func_80062014(vab_id, prog, tone, &vagatr);
    func_8005F644(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.ar_mode = 0;
    adsr.ar = data;
    func_8005F6A0(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    func_80062ED4(vab_id, prog, tone, &vagatr);
}

/* _SsUtResolveADSR */
void func_8005F644(u_short adsr1, u_short adsr2, ADSR *adsr)
{
    adsr->ar_mode = adsr1 & 0x8000;
    adsr->sr_mode = adsr2 & 0x8000;
    adsr->sr_dir = adsr2 & 0x4000;
    adsr->rr_mode = adsr2 & 0x20;
    adsr->ar = (adsr1 >> 8) & 0x7F;
    adsr->dr = (adsr1 >> 4) & 0xF;
    adsr->sl = adsr1 & 0xF;
    adsr->sr = (adsr2 >> 6) & 0x7F;
    adsr->rr = adsr2 & 0x1F;
}

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005F594", func_8005F6A0);

/* _SsSetNrpnVabAttr5 */
void func_8005F744(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    func_80062014(vab_id, prog, tone, &vagatr);
    func_8005F644(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.ar_mode = 1;
    adsr.ar = data;
    func_8005F6A0(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    func_80062ED4(vab_id, prog, tone, &vagatr);
}
