#include "libsnd/libsnd_int.h"

void SsUtSetReverbDepth(short left, short right);

/* _SsSetNrpnVabAttr16 */
void _SsSetNrpnVabAttr16(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbDepth(data, data);
}
