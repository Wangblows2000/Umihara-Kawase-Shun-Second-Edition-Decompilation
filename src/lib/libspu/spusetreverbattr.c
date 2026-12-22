/* libspu spusetreverbattr.c: _spu_setReverbAttr, and SsUtSetReverbDepth of libsnd */

#include "libsnd/libsnd_int.h"

/* writes the reverb registers in param->mask (0: all) */
void _spu_setReverbAttr(SPU_REV_PARAM *param)
{
    u_long mask = param->mask;
    int all = (mask == 0);

    if (all || (mask & (1 << 0))) {
        _spu_RXX->rev_reg[0] = param->reg[0];
    }
    if (all || (mask & (1 << 1))) {
        _spu_RXX->rev_reg[1] = param->reg[1];
    }
    if (all || (mask & (1 << 2))) {
        _spu_RXX->rev_reg[2] = param->reg[2];
    }
    if (all || (mask & (1 << 3))) {
        _spu_RXX->rev_reg[3] = param->reg[3];
    }
    if (all || (mask & (1 << 4))) {
        _spu_RXX->rev_reg[4] = param->reg[4];
    }
    if (all || (mask & (1 << 5))) {
        _spu_RXX->rev_reg[5] = param->reg[5];
    }
    if (all || (mask & (1 << 6))) {
        _spu_RXX->rev_reg[6] = param->reg[6];
    }
    if (all || (mask & (1 << 7))) {
        _spu_RXX->rev_reg[7] = param->reg[7];
    }
    if (all || (mask & (1 << 8))) {
        _spu_RXX->rev_reg[8] = param->reg[8];
    }
    if (all || (mask & (1 << 9))) {
        _spu_RXX->rev_reg[9] = param->reg[9];
    }
    if (all || (mask & (1 << 10))) {
        _spu_RXX->rev_reg[10] = param->reg[10];
    }
    if (all || (mask & (1 << 11))) {
        _spu_RXX->rev_reg[11] = param->reg[11];
    }
    if (all || (mask & (1 << 12))) {
        _spu_RXX->rev_reg[12] = param->reg[12];
    }
    if (all || (mask & (1 << 13))) {
        _spu_RXX->rev_reg[13] = param->reg[13];
    }
    if (all || (mask & (1 << 14))) {
        _spu_RXX->rev_reg[14] = param->reg[14];
    }
    if (all || (mask & (1 << 15))) {
        _spu_RXX->rev_reg[15] = param->reg[15];
    }
    if (all || (mask & (1 << 16))) {
        _spu_RXX->rev_reg[16] = param->reg[16];
    }
    if (all || (mask & (1 << 17))) {
        _spu_RXX->rev_reg[17] = param->reg[17];
    }
    if (all || (mask & (1 << 18))) {
        _spu_RXX->rev_reg[18] = param->reg[18];
    }
    if (all || (mask & (1 << 19))) {
        _spu_RXX->rev_reg[19] = param->reg[19];
    }
    if (all || (mask & (1 << 20))) {
        _spu_RXX->rev_reg[20] = param->reg[20];
    }
    if (all || (mask & (1 << 21))) {
        _spu_RXX->rev_reg[21] = param->reg[21];
    }
    if (all || (mask & (1 << 22))) {
        _spu_RXX->rev_reg[22] = param->reg[22];
    }
    if (all || (mask & (1 << 23))) {
        _spu_RXX->rev_reg[23] = param->reg[23];
    }
    if (all || (mask & (1 << 24))) {
        _spu_RXX->rev_reg[24] = param->reg[24];
    }
    if (all || (mask & (1 << 25))) {
        _spu_RXX->rev_reg[25] = param->reg[25];
    }
    if (all || (mask & (1 << 26))) {
        _spu_RXX->rev_reg[26] = param->reg[26];
    }
    if (all || (mask & (1 << 27))) {
        _spu_RXX->rev_reg[27] = param->reg[27];
    }
    if (all || (mask & (1 << 28))) {
        _spu_RXX->rev_reg[28] = param->reg[28];
    }
    if (all || (mask & (1 << 29))) {
        _spu_RXX->rev_reg[29] = param->reg[29];
    }
    if (all || (mask & (1 << 30))) {
        _spu_RXX->rev_reg[30] = param->reg[30];
    }
    if (all || (mask & (1 << 31))) {
        _spu_RXX->rev_reg[31] = param->reg[31];
    }
}

/* 0-127 */
void SsUtSetReverbDepth(short ldepth, short rdepth)
{
    _svm_rattr.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    _svm_rattr.depth.left = ldepth * 0x7FFF / 127;
    _svm_rattr.depth.right = rdepth * 0x7FFF / 127;
    SpuSetReverbModeParam(&_svm_rattr);
}
