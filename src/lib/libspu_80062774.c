#include "snd_int.h"

extern SpuReverbAttr D_800BC840;
long SpuSetReverbModeParam(SpuReverbAttr *attr); /* SpuSetReverbModeParam */

typedef struct {
    u_long mask;
    u_short reg[32];
} SPU_REV_ATTR;

/* _spu_setReverbAttr */
void _spu_setReverbAttr(SPU_REV_ATTR *attr)
{
    u_long mask = attr->mask;
    int all = (mask == 0);

    if (all || (mask & 0x1)) {
        D_8007E798->rev_reg[0] = attr->reg[0];
    }
    if (all || (mask & 0x2)) {
        D_8007E798->rev_reg[1] = attr->reg[1];
    }
    if (all || (mask & 0x4)) {
        D_8007E798->rev_reg[2] = attr->reg[2];
    }
    if (all || (mask & 0x8)) {
        D_8007E798->rev_reg[3] = attr->reg[3];
    }
    if (all || (mask & 0x10)) {
        D_8007E798->rev_reg[4] = attr->reg[4];
    }
    if (all || (mask & 0x20)) {
        D_8007E798->rev_reg[5] = attr->reg[5];
    }
    if (all || (mask & 0x40)) {
        D_8007E798->rev_reg[6] = attr->reg[6];
    }
    if (all || (mask & 0x80)) {
        D_8007E798->rev_reg[7] = attr->reg[7];
    }
    if (all || (mask & 0x100)) {
        D_8007E798->rev_reg[8] = attr->reg[8];
    }
    if (all || (mask & 0x200)) {
        D_8007E798->rev_reg[9] = attr->reg[9];
    }
    if (all || (mask & 0x400)) {
        D_8007E798->rev_reg[10] = attr->reg[10];
    }
    if (all || (mask & 0x800)) {
        D_8007E798->rev_reg[11] = attr->reg[11];
    }
    if (all || (mask & 0x1000)) {
        D_8007E798->rev_reg[12] = attr->reg[12];
    }
    if (all || (mask & 0x2000)) {
        D_8007E798->rev_reg[13] = attr->reg[13];
    }
    if (all || (mask & 0x4000)) {
        D_8007E798->rev_reg[14] = attr->reg[14];
    }
    if (all || (mask & 0x8000)) {
        D_8007E798->rev_reg[15] = attr->reg[15];
    }
    if (all || (mask & 0x10000)) {
        D_8007E798->rev_reg[16] = attr->reg[16];
    }
    if (all || (mask & 0x20000)) {
        D_8007E798->rev_reg[17] = attr->reg[17];
    }
    if (all || (mask & 0x40000)) {
        D_8007E798->rev_reg[18] = attr->reg[18];
    }
    if (all || (mask & 0x80000)) {
        D_8007E798->rev_reg[19] = attr->reg[19];
    }
    if (all || (mask & 0x100000)) {
        D_8007E798->rev_reg[20] = attr->reg[20];
    }
    if (all || (mask & 0x200000)) {
        D_8007E798->rev_reg[21] = attr->reg[21];
    }
    if (all || (mask & 0x400000)) {
        D_8007E798->rev_reg[22] = attr->reg[22];
    }
    if (all || (mask & 0x800000)) {
        D_8007E798->rev_reg[23] = attr->reg[23];
    }
    if (all || (mask & 0x1000000)) {
        D_8007E798->rev_reg[24] = attr->reg[24];
    }
    if (all || (mask & 0x2000000)) {
        D_8007E798->rev_reg[25] = attr->reg[25];
    }
    if (all || (mask & 0x4000000)) {
        D_8007E798->rev_reg[26] = attr->reg[26];
    }
    if (all || (mask & 0x8000000)) {
        D_8007E798->rev_reg[27] = attr->reg[27];
    }
    if (all || (mask & 0x10000000)) {
        D_8007E798->rev_reg[28] = attr->reg[28];
    }
    if (all || (mask & 0x20000000)) {
        D_8007E798->rev_reg[29] = attr->reg[29];
    }
    if (all || (mask & 0x40000000)) {
        D_8007E798->rev_reg[30] = attr->reg[30];
    }
    if (all || (mask & 0x80000000)) {
        D_8007E798->rev_reg[31] = attr->reg[31];
    }
}

/* SsUtSetReverbDepth */
void SsUtSetReverbDepth(short ldepth, short rdepth)
{
    D_800BC840.mask = 6;
    D_800BC840.depth.left = ldepth * 0x7FFF / 127;
    D_800BC840.depth.right = rdepth * 0x7FFF / 127;
    SpuSetReverbModeParam(&D_800BC840);
}
