#include "libsnd/libsnd_int.h"

void SsUtSetReverbFeedback(short feedback);

/* _SsSetNrpnVabAttr17 */
void _SsSetNrpnVabAttr17(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    SsUtSetReverbFeedback(data);
}
