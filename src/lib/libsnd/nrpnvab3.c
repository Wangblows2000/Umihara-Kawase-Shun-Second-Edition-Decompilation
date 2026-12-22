/* libsnd nrpnvab3.c: NRPN attribute 3: highest note of a tone */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr3(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    vagatr.max = data;
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
}
