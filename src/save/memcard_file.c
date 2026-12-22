#include "common.h"
#include "psyq/libapi.h"
#include "psyq/strings.h"
#include "game/save.h"

short gCardInfoResult;
short gCardState;
short gCardFileCount;
short gCardRequestPending;
int gCardSwEventDone;
int gCardSwEventError;
int gCardSwEventTimeout;
int gCardSwEventNew;
int gCardHwEventDone;
int gCardHwEventError;
int gCardHwEventTimeout;
int gCardHwEventNew;
short gCardJustFormatted;

void CardInit(void)
{
    gCardSwEventDone = OpenEvent(0xF4000001, 4, 0x2000, 0);
    gCardSwEventError = OpenEvent(0xF4000001, 0x8000, 0x2000, 0);
    gCardSwEventTimeout = OpenEvent(0xF4000001, 0x100, 0x2000, 0);
    gCardSwEventNew = OpenEvent(0xF4000001, 0x2000, 0x2000, 0);
    gCardHwEventDone = OpenEvent(0xF0000011, 4, 0x2000, 0);
    gCardHwEventError = OpenEvent(0xF0000011, 0x8000, 0x2000, 0);
    gCardHwEventTimeout = OpenEvent(0xF0000011, 0x100, 0x2000, 0);
    gCardHwEventNew = OpenEvent(0xF0000011, 0x2000, 0x2000, 0);
    InitCARD(1);
    StartCARD();
    _bu_init();
    EnableEvent(gCardSwEventDone);
    EnableEvent(gCardSwEventError);
    EnableEvent(gCardSwEventTimeout);
    EnableEvent(gCardSwEventNew);
    EnableEvent(gCardHwEventDone);
    EnableEvent(gCardHwEventError);
    EnableEvent(gCardHwEventTimeout);
    EnableEvent(gCardHwEventNew);
    gCardFileCount = 0;
    gCardRequestPending = 0;
    gCardInfoResult = 0;
    gCardState = 0;
    gCardJustFormatted = 0;
}

/* Memory card file name prefix; also used by the save code (code_8003B900) */
const char kCardFilePrefix[] = "bu00:BISLPS-00643";

unsigned char *CardMakeFileName(unsigned char *src, short port)
{
    short i;
    short j;
    unsigned char c;
    int k;
    int mask;

    *(CardFilePrefix *)gCardFileName = *(CardFilePrefix *)kCardFilePrefix;
    for (i = 0; i < 8; i++) {
        c = src[i];
        if (c == 0) {
            break;
        }
        for (j = 0; j < 0x5F; j++) {
            if (kAsciiToGameChar[j] == c) {
                j += 0x20;
                goto found;
            }
        }
        j = 0;
    found:
        gCardFileName[0x11 + i] = j;
    }
    for (; i < 8; i++) {
        gCardFileName[0x11 + i] = 0;
    }
    for (i = 7; i >= 0; i--) {
        if (gCardFileName[0x11 + i] != ' ') {
            break;
        }
        gCardFileName[0x11 + i] = 0;
    }
    if (strcmp(gCardFileName, kCardFilePrefix) == 0) {
        return 0;
    }
    if ((unsigned short)(port + 1) >= 2) {
        mask = 0;
        for (k = 0; k < 6; k++) {
            mask <<= 1;
            if (gCardFileName[0x11 + k] == '*') {
                gCardFileName[0x11 + k] = 'a';
                mask |= 1;
            }
            if (gCardFileName[0x11 + k] == '?') {
                gCardFileName[0x11 + k] = '>';
                mask |= 1;
            }
        }
        if (mask) {
            for (k = 0; k < 6; k++) {
                if (gCardFileName[0x11 + k] == 0) {
                    gCardFileName[0x11 + k] = ' ';
                }
            }
            gCardFileName[0x17] = '0' + ((mask >> 3) & 7);
            gCardFileName[0x18] = '0' + (mask & 7);
            gCardFileName[0x19] = 0;
        }
    }
    return gCardFileName;
}
