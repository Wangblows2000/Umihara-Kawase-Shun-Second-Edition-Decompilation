#include "libsnd/libsnd_int.h"

void SsUtSetReverbDelay(short delay);

/* _SsSetNrpnVabAttr19 */
void _SsSetNrpnVabAttr19(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbDelay(data);
}
