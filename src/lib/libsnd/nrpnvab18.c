/* libsnd nrpnvab18.c: NRPN attribute 18: reverb delay (echo) */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr18(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbDelay(data);
}
