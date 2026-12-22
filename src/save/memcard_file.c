/* Start of the memory card and the file names of the replays. */
#include "common.h"
#include "psyq/libapi.h"
#include "psyq/strings.h"
#include "game/save.h"

/* Defined here: reached through $gp */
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

/* Opens the events of the card, starts the card BIOS and clears the state. */
void CardInit(void) {
    gCardSwEventDone = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, 0);
    gCardSwEventError = OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, 0);
    gCardSwEventTimeout = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, 0);
    gCardSwEventNew = OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, 0);
    gCardHwEventDone = OpenEvent(HwCARD, EvSpIOE, EvMdNOINTR, 0);
    gCardHwEventError = OpenEvent(HwCARD, EvSpERROR, EvMdNOINTR, 0);
    gCardHwEventTimeout = OpenEvent(HwCARD, EvSpTIMOUT, EvMdNOINTR, 0);
    gCardHwEventNew = OpenEvent(HwCARD, EvSpNEW, EvMdNOINTR, 0);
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
    gCardState = CARD_READY;
    gCardJustFormatted = 0;
}

const char kCardFilePrefix[] = "bu00:" CARD_FILE_ID;

/* Makes the path of a replay file from its name (codes of the game font).
   escape other than 0 and -1: the wildcards '*' and '?' in the first six
   characters become 'a' and '>', and two octal digits at the end mark their
   places. Returns gCardFileName, or 0 for an empty name. */
u_char *CardMakeFileName(u_char *name, short escape) {
    short i;
    short j;
    u_char code;
    int k;
    int escapeMask;

    *(CardFilePrefix *)gCardFileName = *(CardFilePrefix *)kCardFilePrefix;
    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        code = name[i];
        if (code == 0) {
            break;
        }
        for (j = 0; j < CARD_CHAR_COUNT; j++) {
            if (kAsciiToGameChar[j] == code) {
                j += CARD_CHAR_FIRST;
                goto found;
            }
        }
        j = 0;
    found:
        gCardFileName[CARD_PREFIX_LENGTH + i] = j;
    }
    for (; i < CARD_NAME_LENGTH; i++) {
        gCardFileName[CARD_PREFIX_LENGTH + i] = 0;
    }
    for (i = CARD_NAME_LENGTH - 1; i >= 0; i--) {
        if (gCardFileName[CARD_PREFIX_LENGTH + i] != ' ') {
            break;
        }
        gCardFileName[CARD_PREFIX_LENGTH + i] = 0;
    }
    if (strcmp(gCardFileName, kCardFilePrefix) == 0) {
        return 0;
    }
    if ((u_short)(escape + 1) >= 2) {
        escapeMask = 0;
        for (k = 0; k < CARD_ESCAPE_LENGTH; k++) {
            escapeMask <<= 1;
            if (gCardFileName[CARD_PREFIX_LENGTH + k] == '*') {
                gCardFileName[CARD_PREFIX_LENGTH + k] = 'a';
                escapeMask |= 1;
            }
            if (gCardFileName[CARD_PREFIX_LENGTH + k] == '?') {
                gCardFileName[CARD_PREFIX_LENGTH + k] = '>';
                escapeMask |= 1;
            }
        }
        if (escapeMask) {
            for (k = 0; k < CARD_ESCAPE_LENGTH; k++) {
                if (gCardFileName[CARD_PREFIX_LENGTH + k] == 0) {
                    gCardFileName[CARD_PREFIX_LENGTH + k] = ' ';
                }
            }
            gCardFileName[CARD_PREFIX_LENGTH + 6] = '0' + ((escapeMask >> 3) & 7);
            gCardFileName[CARD_PREFIX_LENGTH + 7] = '0' + (escapeMask & 7);
            gCardFileName[CARD_PREFIX_LENGTH + 8] = 0;
        }
    }
    return gCardFileName;
}
