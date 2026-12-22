#include "libsnd/libsnd_int.h"

void SsUtReverbOff(void); /* SsUtReverbOff */
void SsUtReverbOn(void); /* SsUtReverbOn */

/* _SsSetNrpnVabAttr1 */
void _SsSetNrpnVabAttr1(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    u_char mode;

    SsUtGetVagAtr(vab_id, prog, tone, &vagatr);
    mode = data;
    vagatr.mode = mode;
    SsUtSetVagAtr(vab_id, prog, tone, &vagatr);
    if (mode == 0) {
        SsUtReverbOff();
    } else if (mode == 4) {
        SsUtReverbOn();
    }
}
