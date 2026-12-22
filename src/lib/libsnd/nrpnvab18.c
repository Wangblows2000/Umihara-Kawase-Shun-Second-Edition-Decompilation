#include "libsnd/libsnd_int.h"

void SsUtSetReverbDelay(short delay);

/* _SsSetNrpnVabAttr18 */
void _SsSetNrpnVabAttr18(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbDelay(data);
}
