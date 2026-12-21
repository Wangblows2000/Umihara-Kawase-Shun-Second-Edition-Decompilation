#include "snd_int.h"

void func_8005BFD4(void); /* _spu_gcSPU */

/* _spu_gcSPU */
void func_8005BFD4(void)
{
    long i, j;
    u_long addr, size;

    i = 0;
    while (i <= D_8007E87C) {
        if (D_8007E880[i].addr & 0x80000000) {
            j = i + 1;
            while (1) {
                if (D_8007E880[j].addr != 0x2FFFFFFF) {
                    break;
                }
                j++;
            }
            if ((D_8007E880[j].addr & 0x80000000)
                && (D_8007E880[j].addr & 0x0FFFFFFF) == (D_8007E880[i].addr & 0x0FFFFFFF) + D_8007E880[i].size) {
                D_8007E880[j].addr = 0x2FFFFFFF;
                D_8007E880[i].size += D_8007E880[j].size;
                continue;
            }
        }
        i++;
    }
    for (i = 0; i <= D_8007E87C; i++) {
        if (D_8007E880[i].size == 0) {
            D_8007E880[i].addr = 0x2FFFFFFF;
        }
    }
    for (i = 0; i <= D_8007E87C; i++) {
        if (D_8007E880[i].addr & 0x40000000) {
            break;
        }
        for (j = i + 1; j <= D_8007E87C; j++) {
            if (D_8007E880[j].addr & 0x40000000) {
                break;
            }
            if ((D_8007E880[j].addr & 0x0FFFFFFF) < (D_8007E880[i].addr & 0x0FFFFFFF)) {
                addr = D_8007E880[i].addr;
                size = D_8007E880[i].size;
                D_8007E880[i].addr = D_8007E880[j].addr;
                D_8007E880[i].size = D_8007E880[j].size;
                D_8007E880[j].addr = addr;
                D_8007E880[j].size = size;
            }
        }
    }
    for (i = 0; i <= D_8007E87C; i++) {
        if (D_8007E880[i].addr & 0x40000000) {
            break;
        }
        if (D_8007E880[i].addr == 0x2FFFFFFF) {
            D_8007E880[i].addr = D_8007E880[D_8007E87C].addr;
            D_8007E880[i].size = D_8007E880[D_8007E87C].size;
            D_8007E87C = i;
            break;
        }
    }
    for (i = D_8007E87C - 1; i >= 0; i--) {
        if (!(D_8007E880[i].addr & 0x80000000)) {
            break;
        }
        D_8007E880[i].addr = (D_8007E880[i].addr & 0x0FFFFFFF) | 0x40000000;
        D_8007E880[i].size += D_8007E880[D_8007E87C].size;
        D_8007E87C = i;
    }
}

/* SpuFree; 1 diff: maspsx puts the load-delay nop of the memList (symbol) load after the loop label, ASPSX puts it before */
void func_8005C2D4(u_long addr)
{
    long i = 0;

    if (D_8007E878 > 0) {
        do {
            if (D_8007E880[i].addr & 0x40000000)
                goto end;
            if (D_8007E880[i].addr == addr) {
                D_8007E880[i].addr = addr | 0x80000000;
                goto end;
            }
            i++;
        } while (i < D_8007E878);
    }
end:
    func_8005BFD4();
}


