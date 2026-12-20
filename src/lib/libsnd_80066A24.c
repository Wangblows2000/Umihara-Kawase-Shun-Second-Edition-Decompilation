#include "lib.h"

short func_80066A94(u_char *addr, short vabid, long (*alloc)(), long sb);
long func_80066A8C();

/* SsVabOpenHead */
short func_80066A24(u_char *addr, short vabid, long sb)
{
    return func_80066A94(addr, vabid, func_80066A8C, sb);
}

/* SsVabOpenHeadSticky */
short func_80066A58(u_char *addr, short vabid, long sb)
{
    return func_80066A94(addr, vabid, func_80066A8C, sb);
}

/* _SsVabDummy */
long func_80066A8C(long a, long b)
{
    return b;
}

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80066A24", func_80066A94);
