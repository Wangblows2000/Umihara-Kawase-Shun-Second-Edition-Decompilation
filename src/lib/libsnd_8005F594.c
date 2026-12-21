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

/* _SsUtBuildADSR; 18 diffs: the original keeps adsr1 in t1 and the sr_mode bit in a1, register allocation and scheduling differ */
#ifdef NON_MATCHING
void func_8005F6A0(ADSR *adsr, u_short *adsr1, u_short *adsr2)
{
    u_short a1, a2;

    a1 = adsr->ar_mode ? 0x8000 : 0;
    a2 = adsr->sr_mode ? 0x8000 : 0;
    if (adsr->sr_dir)
        a2 |= 0x4000;
    if (adsr->rr_mode)
        a2 |= 0x20;
    a1 |= (adsr->ar << 8) & 0x7F00;
    a1 |= (adsr->dr << 4) & 0xF0;
    a1 |= adsr->sl & 0xF;
    a2 |= (adsr->sr << 6) & 0x1FC0;
    a2 |= adsr->rr & 0x1F;
    *adsr1 = a1;
    *adsr2 = a2;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005F594", func_8005F6A0);
#endif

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
