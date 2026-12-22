/* libsnd nrpnvab17.c: NRPN attribute 17: reverb feedback */

#include "libsnd/libsnd_int.h"

void _SsSetNrpnVabAttr17(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbFeedback(data);
}
