#include "libsnd/libsnd_int.h"

/* _SsSetNrpnVabAttr4 */
void _SsSetNrpnVabAttr4(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    _SsUtResolveADSR(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.ar_mode = 0;
    adsr.ar = data;
    _SsUtBuildADSR(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}

/* _SsUtResolveADSR */
void _SsUtResolveADSR(u_short adsr1, u_short adsr2, ADSR *adsr)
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

/* _SsUtBuildADSR */
void _SsUtBuildADSR(ADSR *adsr, u_short *adsr1, u_short *adsr2)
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

/* _SsSetNrpnVabAttr5 */
void _SsSetNrpnVabAttr5(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    ADSR adsr;

    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    _SsUtResolveADSR(vagatr.adsr1, vagatr.adsr2, &adsr);
    adsr.ar_mode = 1;
    adsr.ar = data;
    _SsUtBuildADSR(&adsr, &vagatr.adsr1, &vagatr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
