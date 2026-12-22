/* libsnd nrpnvab15.c: NRPN attribute 15: reverb type */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr15(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbType(data);
}
