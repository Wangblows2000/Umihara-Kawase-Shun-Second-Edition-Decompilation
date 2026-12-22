/* libsnd nrpnvab16.c: NRPN attribute 16: reverb depth */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr16(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbDepth(data, data);
}
