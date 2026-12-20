#include "snd_int.h"

void func_80062E54(short feedback);

/* _SsSetNrpnVabAttr17 */
void func_8005FEB4(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    func_80062E54(data);
}
