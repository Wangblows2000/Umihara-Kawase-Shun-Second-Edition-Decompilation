#include "lib.h"

/* libcd: CdRead2, StCdInterrupt */

typedef void (*CdlCB)(u_char, u_char *);

extern int StMode;

extern int CdControl(u_char com, u_char *param, u_char *result); /* CdControl */
extern CdlCB CdReadyCallback(CdlCB func);                              /* CdReadyCallback */
extern void *CdDataCallback(void *func);                              /* CdDataCallback */
extern void data_ready_callback(void);                                     /* data_ready_callback */
extern void StCdInterrupt(void);                                     /* StCdInterrupt2 */
void st_cd_ready(void);

/* CdRead2 */
int CdRead2(long mode)
{
    u_char param[4];

    param[0] = mode;
    CdControl(0xE, param, 0);
    if (mode & 0x100) {
        if (mode & 0x20)
            StMode = 0;
        else
            StMode = 1;
        CdDataCallback(data_ready_callback);
        CdReadyCallback((CdlCB)st_cd_ready);
    }
    return CdControl(0x1B, 0, 0);
}

/* StCdInterrupt */
void st_cd_ready(void)
{
    StCdInterrupt();
}
