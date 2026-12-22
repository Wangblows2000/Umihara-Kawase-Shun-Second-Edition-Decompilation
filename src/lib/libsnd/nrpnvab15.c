#include "libsnd/libsnd_int.h"

void SsUtSetReverbType(short type);

/* _SsSetNrpnVabAttr15 */
void _SsSetNrpnVabAttr15(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbType(data);
}
