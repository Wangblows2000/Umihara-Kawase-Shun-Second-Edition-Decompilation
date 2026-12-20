#include "snd_int.h"

void func_80062254(short delay);

/* _SsSetNrpnVabAttr19 */
void func_8005FF14(short vab_id, short prog, short tone, VagAtr vagatr, short fn, u_char data)
{
    func_80062254(data);
}
