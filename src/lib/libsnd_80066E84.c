#include "lib.h"

extern u_char D_800BC960[]; /* _svm_vab_used */
extern u_long D_800BC938;   /* _svm_vab_total_size */
extern short D_8007F218;    /* _svm_vab_tid */
extern u_long D_800BC978[]; /* _svm_vab_size */
extern u_long D_800BC9C0[]; /* _svm_vab_start */

void func_80067014(long mode);
u_long func_8005C634(u_long addr);
u_long func_80067044(u_char *addr, u_long size);
void func_80063D14(long mode);

#ifdef NON_MATCHING
/* SsVabTransBodyPartly */
short func_80066E84(u_char *addr, u_long bufsize, short vabid)
{
    u_long size;
    short tid;

    if ((u_short)vabid > 16 || D_800BC960[vabid] != 2) {
        func_80063D14(0);
        return -1;
    }
    if (D_800BC938 == 0) {
        D_800BC938 = D_800BC978[vabid];
        D_8007F218 = vabid;
        func_80067014(0);
        if (func_8005C634(D_800BC9C0[vabid]) == 0) {
            D_800BC938 = 0;
            D_8007F218 = -1;
            func_80063D14(0);
            return -1;
        }
    }
    tid = D_8007F218;
    if (tid != vabid) {
        func_80063D14(0);
        return -1;
    }
    size = bufsize;
    if (D_800BC938 < bufsize) {
        size = D_800BC938;
    }
    func_80063D14(1);
    func_80067044(addr, size);
    D_800BC938 -= size;
    if (D_800BC938 != 0) {
        return -2;
    }
    D_8007F218 = -1;
    D_800BC938 = 0;
    D_800BC960[tid] = 1;
    return tid;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80066E84", func_80066E84);
#endif
