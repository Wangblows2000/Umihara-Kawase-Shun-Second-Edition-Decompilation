/* libsnd ssserialvol.c: volume (0-127) of the CD (SS_SERIAL_A) or the external input (SS_SERIAL_B) */

#include "psyq/libsnd.h"
#include "psyq/libspu.h"

void SsSetSerialVol(char s_num, short voll, short volr)
{
    SpuCommonAttr attr;

    if (s_num == SS_SERIAL_A) {
        attr.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR;
        if (voll >= 0x80) {
            voll = 0x7F;
        }
        if (volr >= 0x80) {
            volr = 0x7F;
        }
        attr.cd.volume.left = voll * 258;
        attr.cd.volume.right = volr * 258;
    }
    if (s_num == SS_SERIAL_B) {
        attr.mask = SPU_COMMON_EXTVOLL | SPU_COMMON_EXTVOLR;
        if (voll >= 0x80) {
            voll = 0x7F;
        }
        if (volr >= 0x80) {
            volr = 0x7F;
        }
        attr.ext.volume.left = voll * 258;
        attr.ext.volume.right = volr * 258;
    }
    SpuSetCommonAttr(&attr);
}
