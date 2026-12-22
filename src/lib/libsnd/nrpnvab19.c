/* libsnd nrpnvab19.c: NRPN attribute 19: reverb delay (delay) */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr19(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbDelay(data);
}
