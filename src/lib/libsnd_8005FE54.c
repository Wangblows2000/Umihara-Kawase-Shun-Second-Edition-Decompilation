#include "snd_int.h"

void func_80062CD4(short type);

/* _SsSetNrpnVabAttr15 */
void func_8005FE54(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    func_80062CD4(data);
}
