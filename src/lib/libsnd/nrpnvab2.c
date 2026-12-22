/* libsnd nrpnvab2.c: NRPN attribute 2: lowest note of a tone */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr2(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    vagatr.min = data;
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
