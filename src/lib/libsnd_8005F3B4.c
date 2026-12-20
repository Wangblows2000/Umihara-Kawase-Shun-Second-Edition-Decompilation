#include "snd_int.h"

void func_80062E94(void); /* SsUtReverbOff */
void func_80062EB4(void); /* SsUtReverbOn */

/* _SsSetNrpnVabAttr1 */
void func_8005F3B4(short vab_id, short prog, short tone, VagAtr vagatr, short fn, int data)
{
    u_char mode;

    func_80062014(vab_id, prog, tone, &vagatr);
    mode = data;
    vagatr.mode = mode;
    func_80062ED4(vab_id, prog, tone, &vagatr);
    if (mode == 0) {
        func_80062E94();
    } else if (mode == 4) {
        func_80062EB4();
    }
}
