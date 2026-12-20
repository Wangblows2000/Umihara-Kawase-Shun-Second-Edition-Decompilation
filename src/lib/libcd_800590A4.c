#include "lib.h"

/* libcd: CdRead2, StCdInterrupt */

typedef void (*CdlCB)(u_char, u_char *);

extern int D_800B9370;

extern int func_80056130(u_char com, u_char *param, u_char *result); /* CdControl */
extern CdlCB func_8005611C(CdlCB func);                              /* CdReadyCallback */
extern void *func_8005654C(void *func);                              /* CdDataCallback */
extern void func_80059234(void);                                     /* data_ready_callback */
extern void func_80059584(void);                                     /* StCdInterrupt2 */
void func_80059128(void);

/* CdRead2 */
int func_800590A4(long mode)
{
    u_char param[4];

    param[0] = mode;
    func_80056130(0xE, param, 0);
    if (mode & 0x100) {
        if (mode & 0x20)
            D_800B9370 = 0;
        else
            D_800B9370 = 1;
        func_8005654C(func_80059234);
        func_8005611C((CdlCB)func_80059128);
    }
    return func_80056130(0x1B, 0, 0);
}

/* StCdInterrupt */
void func_80059128(void)
{
    func_80059584();
}
