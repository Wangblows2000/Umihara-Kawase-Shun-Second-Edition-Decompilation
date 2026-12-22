/* Ranking: the table of the five best results, the entry of a name into it and the rotating character of the name
   entry. Also SpriteInit and TimLoadPacked, which the menus and the title use too. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/input.h"
#include "game/main.h"
#include "game/menu.h"
#include "game/movie.h"
#include "game/ranking.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/util.h"

/* Defined here: reached through $gp */
short gDrawBufferIndex;
u_int gPadPressed;
u_int gPadHeld;
u_int gPadRaw;
u_int gPadHeldCopy;
short gRankingOwnIndex;
short gNameEntryFinished;
short gRankingDrawModeCount;
short gNameEntryDone;
short gRankingSpriteCount;
short gNameEntryEndTimer;
short gNameEntryPos;
short gNameEntryGlyphAnim;
short gRankingOwnField;
short gRankingColorPhase;
short gNameEntryChar;
short gNameEntryPrevGlyph;
SPRT **gRankingSprites;
u_short gFontClut;
DR_MODE **gRankingDrawModes;
short gFontTPage;

#define RANKING_SHOW_FRAMES 600   /* RankingShow */
#define NAME_ENTRY_END_FRAMES 120 /* after the end of the name entry */
#define RANKING_TABLE_X 70
#define RANKING_TABLE_Y 8
#define RANKING_ROW_HEIGHT 16
#define RANKING_COLOR_COUNT 5     /* CLUTs of the text, starting with 1 */

#define GLYPH_CLUT_Y 0x1FD   /* row of the CLUT made by RankingLoadBackground */
#define GLYPH_SIZE 24        /* half of the width and height */
#define GLYPH_ANIM_FRAMES 10 /* to grow or to shrink */
#define GLYPH_ANIM_SHRINK 0x8000

/* entries of the ordering table */
#define RANKING_OT_BACKGROUND 1
#define RANKING_OT_BOX 2
#define RANKING_OT_GLYPH 4
#define RANKING_OT_TEXT 10

/* Fills the ranking with the results of the start of the game. */
void RankingInitDefaults(void) {
    short i;

    for (i = 0; i != RANKING_SIZE; i++) {
        gRanking[i].name[0] = kDefaultRanking[i].name[0];
        gRanking[i].name[1] = kDefaultRanking[i].name[1];
        gRanking[i].name[2] = kDefaultRanking[i].name[2];
        gRanking[i].name[3] = kDefaultRanking[i].name[3];
        gRanking[i].name[4] = kDefaultRanking[i].name[4];
        gRanking[i].name[5] = kDefaultRanking[i].name[5];
        gRanking[i].fieldNumber = kDefaultRanking[i].fieldNumber;
        gRanking[i].minutes = kDefaultRanking[i].minutes;
        gRanking[i].seconds = kDefaultRanking[i].seconds;
        gRanking[i].frames = kDefaultRanking[i].frames;
    }
}

/* Enters a result; fieldNumber: field reached or RANKING_FIELD_COMPLETED, only the low byte counts. If the result is
   good enough for the ranking, the player enters a name, for a completed game during the movie of the ending.
   Always returns 0. */
short RankingEnter(u_char minutes, u_char seconds, u_char frames, int fieldNumber) {
    DR_MODE drawModes[2][RANKING_DRAW_MODE_MAX];
    DR_MODE *drawModePtrs[2];
    SPRT sprites[2][RANKING_SPRITE_MAX];
    SPRT *spritePtrs[2];
    RankingTime time;
    RankingTime otherTime;
    RECT rect;
    u_short pixels[0x200]; /* never filled, only 8 x 16 of them are used */
    short i;
    short j;
    short k;
    int ownField;
    short otherField;

    SetDispMask(0);
    DrawSync(0);
    ScreenClear();
    ScreenSetup(SCREEN_WIDTH);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    drawModePtrs[0] = drawModes[0];
    drawModePtrs[1] = drawModes[1];
    gRankingDrawModes = drawModePtrs;
    spritePtrs[0] = sprites[0];
    spritePtrs[1] = sprites[1];
    gRankingSprites = spritePtrs;
    gDrawBufferIndex = 0;
    gNameEntryEndTimer = 0;
    ownField = gRankingOwnField = (u_char)fieldNumber;
    time.minutes = minutes;
    time.seconds = seconds;
    time.frames = frames;
    for (i = 0;; i++) {
        if (i == RANKING_SIZE) {
            return 0;
        }
        otherField = gRanking[i].fieldNumber;
        otherTime.minutes = gRanking[i].minutes;
        otherTime.seconds = gRanking[i].seconds;
        otherTime.frames = gRanking[i].frames;
        if (RankingCompareResult(ownField, otherField, time, otherTime) >= 0) {
            break;
        }
    }
    gRankingOwnIndex = i;
    for (j = RANKING_SIZE - 1; j != i; j--) {
        for (k = 0; k != RANKING_NAME_LENGTH; k++) {
            gRanking[j].name[k] = gRanking[j - 1].name[k];
        }
        gRanking[j].fieldNumber = gRanking[j - 1].fieldNumber;
        gRanking[j].minutes = gRanking[j - 1].minutes;
        gRanking[j].seconds = gRanking[j - 1].seconds;
        gRanking[j].frames = gRanking[j - 1].frames;
    }
    gRanking[gRankingOwnIndex].fieldNumber = gRankingOwnField;
    gRanking[gRankingOwnIndex].minutes = minutes;
    gRanking[gRankingOwnIndex].seconds = seconds;
    gRanking[gRankingOwnIndex].frames = frames;

    /* equal times get the same place; the field is not compared */
    gRankingPlaces[0] = 0;
    for (i = 1; i != RANKING_SIZE; i++) {
        time.minutes = gRanking[i].minutes;
        time.seconds = gRanking[i].seconds;
        time.frames = gRanking[i].frames;
        otherTime.minutes = gRanking[i - 1].minutes;
        otherTime.seconds = gRanking[i - 1].seconds;
        otherTime.frames = gRanking[i - 1].frames;
        if (RankingCompareTime(time, otherTime) == 0) {
            gRankingPlaces[i] = gRankingPlaces[i - 1];
        } else {
            gRankingPlaces[i] = i;
        }
    }
    RankingLoadBackground();
    NameEntryReset();
    gPadHeldCopy = 0;
    gPadPressed = 0;
    gPadHeld = 0;
    if (gRankingOwnField == RANKING_FIELD_COMPLETED) {
        NameEntryRunWithMovie();
        rect.x = 0x200;
        rect.y = 0;
        rect.w = 8;
        rect.h = 16;
        LoadImage(&rect, pixels);
    } else {
        XaPlayTrack(XA_RANKING);
        SetDispMask(1);
        do {
            XaUpdateLoop();
        } while ((short)RankingUpdate(0) == 0);
        XaPlayTrack(XA_NONE);
    }
    DrawSync(0);
    return 0;
}

/* Shows the ranking for about 10 seconds. Returns -1 when START ended it, else 0. */
short RankingShow(void) {
    DR_MODE drawModes[2][RANKING_DRAW_MODE_MAX];
    DR_MODE *drawModePtrs[2];
    SPRT sprites[2][RANKING_SPRITE_MAX];
    SPRT *spritePtrs[2];
    short i;
    short frames;
    short result;
    RankingTime time;
    RankingTime prevTime;

    SetDispMask(0);
    DrawSync(0);
    ScreenClear();
    ScreenSetup(SCREEN_WIDTH);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    drawModePtrs[0] = drawModes[0];
    drawModePtrs[1] = drawModes[1];
    gRankingDrawModes = drawModePtrs;
    spritePtrs[0] = sprites[0];
    spritePtrs[1] = sprites[1];
    gRankingSprites = spritePtrs;
    gDrawBufferIndex = 0;
    gNameEntryEndTimer = 0;
    gRankingPlaces[0] = 0;
    for (i = 1; i != RANKING_SIZE; i++) {
        time.minutes = gRanking[i].minutes;
        time.seconds = gRanking[i].seconds;
        time.frames = gRanking[i].frames;
        prevTime.minutes = gRanking[i - 1].minutes;
        prevTime.seconds = gRanking[i - 1].seconds;
        prevTime.frames = gRanking[i - 1].frames;
        if (RankingCompareTime(time, prevTime) == 0) {
            gRankingPlaces[i] = gRankingPlaces[i - 1];
        } else {
            gRankingPlaces[i] = i;
        }
    }
    gRankingOwnField = 0;
    gRankingOwnIndex = (u_char)RandomNext() * RANKING_SIZE / 256 + 1; /* random picture */
#ifdef DREAMCAST
    if (gRankingOwnIndex == RANKING_SIZE) { /* one more than there are pictures: the original stops here */
        gRankingOwnIndex = 0;
    }
#endif
    RankingLoadBackground();
    gRankingOwnIndex = -1;
    NameEntryReset();
    gPadHeldCopy = 0;
    gPadPressed = 0;
    gPadHeld = 0;
    SetDispMask(1);
    frames = RANKING_SHOW_FRAMES;
    result = 0;
    do {
        if ((short)RankingUpdate(1)) {
            result = -1;
            break;
        }
    } while (--frames >= 0);
    DrawSync(0);
    return result;
}

/* One frame of the ranking and of the name entry (viewOnly 0). Returns 1 at the end: after the name entry, or with
   START if viewOnly is set. */
int RankingUpdate(short viewOnly) {
    DrawSync(0);
    FrameFlipWait();
    gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
    ClearOTag(gOrderingTables[gDrawBufferIndex].ot, OT_LENGTH);
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(RANKING_TABLE_X, RANKING_TABLE_Y);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == RANKING_FIELD_COMPLETED) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].x, kNameEntryGlyphPos[0].y);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].x, kNameEntryGlyphPos[gRankingOwnIndex + 1].y);
        }
    }
    RankingDrawBackground();
    gPadHeldCopy = gPadRaw;
    gPadPressed = gPadRaw & ~gPadHeld;
    gPadHeld = gPadRaw;
    if (viewOnly == 0) {
        if (!gNameEntryFinished && gPadPressed) {
            NameEntryInput((short)gPadPressed);
        }
        if (gNameEntryFinished == NAME_ENTRY_FINISHED) {
            gNameEntryEndTimer++;
        }
        if (gNameEntryEndTimer == NAME_ENTRY_END_FRAMES) {
            DrawSync(0);
            return 1;
        }
    } else if (gPadPressed & PAD_START) {
        return 1;
    }
    return 0;
}

/* The same during the movie of the ending, whose player flips the buffers. Sets gNameEntryDone at the end. */
void RankingUpdateDuringMovie(void) {
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(RANKING_TABLE_X, RANKING_TABLE_Y);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == RANKING_FIELD_COMPLETED) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].x, kNameEntryGlyphPos[0].y);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].x, kNameEntryGlyphPos[gRankingOwnIndex + 1].y);
        }
    }
    RankingDrawBackground();
    if (!gNameEntryDone) {
        gPadHeldCopy = gPadRaw;
        gPadPressed = gPadRaw & ~gPadHeld;
        gPadHeld = gPadRaw;
        if (!gNameEntryFinished && gPadPressed) {
            NameEntryInput((short)gPadPressed);
        }
        if (gNameEntryFinished == NAME_ENTRY_FINISHED) {
            gNameEntryEndTimer++;
        }
        if (gNameEntryEndTimer == NAME_ENTRY_END_FRAMES) {
            gNameEntryDone = 1;
        }
    }
}

/* Left and right choose a character, square or circle enters it, cross or triangle deletes the last one; on
   NAME_ENTRY_END each of them ends the entry. When the name is full only NAME_ENTRY_DELETE and NAME_ENTRY_END can
   be chosen. */
void NameEntryInput(short pressed) {
    if (pressed & PAD_LEFT) {
        SoundPlaySe(SE_CURSOR);
        gNameEntryPrevGlyph = kNameEntryChars[gNameEntryChar];
        if (gNameEntryPos == RANKING_NAME_LENGTH) {
            if (gNameEntryChar == NAME_ENTRY_DELETE) {
                gNameEntryChar = NAME_ENTRY_END;
            } else {
                gNameEntryChar = NAME_ENTRY_DELETE;
            }
        } else if (gNameEntryChar == 0) {
            gNameEntryChar = NAME_ENTRY_END;
        } else {
            gNameEntryChar--;
        }
        gNameEntryGlyphAnim = GLYPH_ANIM_SHRINK | GLYPH_ANIM_FRAMES;
    } else if (pressed & PAD_RIGHT) {
        SoundPlaySe(SE_CURSOR);
        gNameEntryPrevGlyph = kNameEntryChars[gNameEntryChar];
        if (gNameEntryPos == RANKING_NAME_LENGTH) {
            if (gNameEntryChar == NAME_ENTRY_DELETE) {
                gNameEntryChar = NAME_ENTRY_END;
            } else {
                gNameEntryChar = NAME_ENTRY_DELETE;
            }
        } else if (gNameEntryChar == NAME_ENTRY_END) {
            gNameEntryChar = 0;
        } else {
            gNameEntryChar++;
        }
        gNameEntryGlyphAnim = GLYPH_ANIM_SHRINK | GLYPH_ANIM_FRAMES;
    } else if (pressed & (PAD_TRIANGLE | PAD_CIRCLE | PAD_CANCEL | PAD_CONFIRM)) {
        if (gNameEntryChar == NAME_ENTRY_END) {
            SoundPlaySe(SE_CONFIRM);
            gNameEntryFinished = NAME_ENTRY_FINISHED;
            return;
        }
        if ((gNameEntryChar == NAME_ENTRY_DELETE) | ((pressed & (PAD_TRIANGLE | PAD_CANCEL)) != 0)) {
            if (gNameEntryPos != 0) {
                SoundPlaySe(SE_CURSOR);
                gNameEntryPos--;
                gRanking[gRankingOwnIndex].name[gNameEntryPos] = 0;
                return;
            }
        } else if (gNameEntryPos < RANKING_NAME_LENGTH - 1) {
            gRanking[gRankingOwnIndex].name[gNameEntryPos] = kNameEntryChars[gNameEntryChar];
            gNameEntryPos++;
        } else {
            gRanking[gRankingOwnIndex].name[gNameEntryPos] = kNameEntryChars[gNameEntryChar];
            gNameEntryChar = NAME_ENTRY_END;
            gNameEntryPos++;
        }
        SoundPlaySe(SE_CURSOR);
    }
}

/* Draws the selected character of the name entry, rotating, with a black shadow. After a new choice the old
   character shrinks first, then the new one grows. */
void NameEntryDrawGlyph(short x, short y) {
    Vec2s point;
    Vec2s corner0;
    Vec2s corner1;
    Vec2s corner2;
    Vec2s corner3;
    POLY_FT4 *glyph;
    POLY_FT4 *shadow;
    short size = 0;
    short c = 0;
    short angle;
    u_short u;
    u_short v;

    switch (gNameEntryGlyphAnim & GLYPH_ANIM_SHRINK) {
    case 0:
        if (gNameEntryGlyphAnim != 0) {
            gNameEntryGlyphAnim--;
        }
        size = -(gNameEntryGlyphAnim * GLYPH_SIZE) / GLYPH_ANIM_FRAMES + GLYPH_SIZE;
        c = kNameEntryChars[gNameEntryChar];
        break;
    case GLYPH_ANIM_SHRINK:
        if (gNameEntryGlyphAnim & 0xFF) {
            gNameEntryGlyphAnim--;
        }
        size = ((gNameEntryGlyphAnim & 0xFF) * GLYPH_SIZE) / GLYPH_ANIM_FRAMES;
        c = gNameEntryPrevGlyph;
        if (!(gNameEntryGlyphAnim & 0xFF)) {
            gNameEntryGlyphAnim = GLYPH_ANIM_FRAMES;
        }
        break;
    }
    glyph = &gNameEntryGlyph.quads[0];
    shadow = &gNameEntryGlyph.quads[1];
    SetPolyFT4(glyph);
    SetPolyFT4(shadow);
    glyph->r0 = 0x80;
    glyph->g0 = 0x80;
    glyph->b0 = 0x80;
    shadow->r0 = 0;
    shadow->g0 = 0;
    shadow->b0 = 0;
    glyph->tpage = gFontTPage;
    shadow->tpage = gFontTPage;
    glyph->clut = GetClut(0, GLYPH_CLUT_Y);
    shadow->clut = GetClut(0, GLYPH_CLUT_Y);
    u = (c % 16) * 16;
    v = (c / 16) * 16 + 0xC0;
    glyph->u0 = u;
    glyph->v0 = v;
    glyph->u1 = u | 0xF;
    glyph->v1 = v;
    glyph->u2 = u;
    glyph->v2 = v | 0xF;
    glyph->u3 = u | 0xF;
    glyph->v3 = v | 0xF;
    shadow->u0 = u;
    shadow->v0 = v;
    shadow->u1 = u | 0xF;
    shadow->v1 = v;
    shadow->u2 = u;
    shadow->v2 = v | 0xF;
    shadow->u3 = u | 0xF;
    shadow->v3 = v | 0xF;
    gNameEntryGlyph.angle = angle = (gNameEntryGlyph.angle + 12) & ANGLE_MASK;
    point.x = -size;
    point.y = -size;
    corner0 = NameEntryRotatePoint(point, angle);
    point.x = size;
    point.y = -size;
    corner1 = NameEntryRotatePoint(point, angle);
    point.x = -size;
    point.y = size;
    corner2 = NameEntryRotatePoint(point, angle);
    point.x = size;
    point.y = size;
    corner3 = NameEntryRotatePoint(point, angle);
    glyph->x0 = corner0.x + x;
    glyph->y0 = corner0.y + y;
    glyph->x1 = corner1.x + x;
    glyph->y1 = corner1.y + y;
    glyph->x2 = corner2.x + x;
    glyph->y2 = corner2.y + y;
    glyph->x3 = corner3.x + x;
    glyph->y3 = corner3.y + y;
    shadow->x0 = corner0.x + x + 3;
    shadow->y0 = corner0.y + y + 3;
    shadow->x1 = corner1.x + x + 3;
    shadow->y1 = corner1.y + y + 3;
    shadow->x2 = corner2.x + x + 3;
    shadow->y2 = corner2.y + y + 3;
    shadow->x3 = corner3.x + x + 3;
    shadow->y3 = corner3.y + y + 3;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_GLYPH], glyph);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_GLYPH], shadow);
    gRankingDrawModeCount++; /* leaves one draw mode unused */
}

/* Draws the black box and the rows of the table. The own row changes its colors in every frame. */
void RankingDrawTable(int x, int y) {
    u_short colorShift;
    int rowY;    /* of the first row; the code differs without it */
    RECT unused; /* only takes room on the stack, like in the original */

    SetTile(&gRankingBoxTiles[gDrawBufferIndex]);
    gRankingBoxTiles[gDrawBufferIndex].r0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].g0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].b0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].x0 = x;
    gRankingBoxTiles[gDrawBufferIndex].y0 = y;
    gRankingBoxTiles[gDrawBufferIndex].w = 240;
    gRankingBoxTiles[gDrawBufferIndex].h = 88;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_BOX], &gRankingBoxTiles[gDrawBufferIndex]);
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, GetTPage(0, 0, 0, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_BOX],
            &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    x += 8;
    rowY = y + RANKING_ROW_HEIGHT;
    gRankingDrawModeCount++;
    gRankingColorPhase++;
    if (gRankingColorPhase == RANKING_COLOR_COUNT) {
        gRankingColorPhase = 0;
    }
    colorShift = (gRankingOwnIndex == 0) ? gRankingColorPhase : 0;
    RankingDrawRow(0, x, rowY, colorShift);
    colorShift = (gRankingOwnIndex == 1) ? gRankingColorPhase : 0;
    RankingDrawRow(1, x, y + 2 * RANKING_ROW_HEIGHT, colorShift);
    colorShift = (gRankingOwnIndex == 2) ? gRankingColorPhase : 0;
    RankingDrawRow(2, x, y + 3 * RANKING_ROW_HEIGHT, colorShift);
    colorShift = (gRankingOwnIndex == 3) ? gRankingColorPhase : 0;
    RankingDrawRow(3, x, y + 4 * RANKING_ROW_HEIGHT, colorShift);
    colorShift = (gRankingOwnIndex == 4) ? gRankingColorPhase : 0;
    RankingDrawRow(4, x, y + 5 * RANKING_ROW_HEIGHT, colorShift);
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_TEXT],
            &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
}

/* text CLUT (1 to RANKING_COLOR_COUNT) of a column, moved on by shift */
#define ROW_COLOR(color, column, shift) \
    color = shift + (column); \
    if (color >= RANKING_COLOR_COUNT + 1) { \
        color = shift + ((column) - RANKING_COLOR_COUNT); \
    }

/* Draws one row: place, name, field and time, each in its own color. */
void RankingDrawRow(short index, short x, short y, short colorShift) {
    short cleared[3];
    short place[4];
    short name[RANKING_NAME_LENGTH + 1];
    short field[3];
    short time[9];
    short i;
    short color;
    short fieldNumber;
    short hundredths;
    short separatorColor;

    ROW_COLOR(color, 2, colorShift);
    color <<= 8;
    place[0] = kRankingPlaceNames[gRankingPlaces[index]].text[0] + color;
    place[1] = kRankingPlaceNames[gRankingPlaces[index]].text[1] + color;
    place[2] = kRankingPlaceNames[gRankingPlaces[index]].text[2] + color;
    place[3] = 0;
    RankingDrawText(x, y, place);

    ROW_COLOR(color, 3, colorShift);
    color <<= 8;
    for (i = 0; i != RANKING_NAME_LENGTH; i++) {
        if (gRanking[index].name[i] == 0) {
            name[i] = 0;
        } else {
            name[i] = gRanking[index].name[i] + color;
        }
    }
    name[RANKING_NAME_LENGTH] = 0;
    RankingDrawText(x + 40, y, name);

    fieldNumber = gRanking[index].fieldNumber;
    if (fieldNumber != RANKING_FIELD_COMPLETED) {
        ROW_COLOR(color, 2, colorShift);
        color <<= 8;
        if (fieldNumber >= 10) {
            field[0] = color | (fieldNumber / 10 + TEXT_DIGIT);
            field[1] = color | ((short)gRanking[index].fieldNumber % 10 + TEXT_DIGIT);
            field[2] = 0;
        } else {
            field[0] = 0; /* ends the text: a field with one digit is not shown */
            field[1] = color | (gRanking[index].fieldNumber + TEXT_DIGIT);
            field[2] = 0;
        }
        RankingDrawText(x + 110, y, field);
    } else {
        ROW_COLOR(color, 5, colorShift);
        color <<= 8;
        cleared[0] = kTextCleared[0] | color;
        cleared[1] = kTextCleared[1] | color;
        cleared[2] = 0;
        RankingDrawText(x + 110, y, cleared);
    }

    ROW_COLOR(color, 4, colorShift);
    color <<= 8;
    ROW_COLOR(separatorColor, 1, colorShift);
    time[0] = color + ((u_char)(gRanking[index].minutes / 10) + TEXT_DIGIT);
    time[1] = color + ((u_char)(gRanking[index].minutes % 10) + TEXT_DIGIT);
    time[2] = kRankingColon[0] + (separatorColor << 8);
    time[3] = color + ((u_char)(gRanking[index].seconds / 10) + TEXT_DIGIT);
    time[4] = color + ((u_char)(gRanking[index].seconds % 10) + TEXT_DIGIT);
    time[5] = kRankingPeriod[0] + (separatorColor << 8);
    hundredths = gRanking[index].frames * 100 / 60;
    time[6] = hundredths / 10 + TEXT_DIGIT + color;
    time[7] = hundredths % 10 + TEXT_DIGIT + color;
    time[8] = 0;
    RankingDrawText(x + 140, y, time);
}

/* Draws a text with the lower edge at y; format: see TEXT_CLUT in menu.h. */
void RankingDrawText(short x, short y, short *text) {
    int v, h, w;
    int c;
    SPRT *sprt;
    int u, glyphV;

    w = h = v = 0;
    for (; *text != 0; text++, x += w) {
        if (gRankingSpriteCount < RANKING_SPRITE_MAX) {
            switch (((u_short)*text >> 12) & 7) {
            case TEXT_10X8 >> 12:
                w = 10;
                h = 8;
                v = 0;
                break;
            case TEXT_12X16 >> 12:
                w = 12;
                h = 16;
                v = 0x80;
                break;
            case TEXT_16X16 >> 12:
                w = 16;
                h = 16;
                v = 0xD0;
                break;
            }
            c = *text & 0xFF;
            u = w * (c % 16);
            glyphV = v + h * (c / 16);
            sprt = &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount];
            SpriteInit(sprt, x, y - h, u, glyphV, gFontClut + (((u_short)*text >> 8) & 0xF), w, h);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_TEXT],
                    &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
            gRankingSpriteCount++;
        }
    }
}

/* Draws the background picture as two sprites from two texture pages. */
void RankingDrawBackground(void) {
    SpriteInit(&gRankingSprites[gDrawBufferIndex][gRankingSpriteCount], 0, 0, 0, 0,
               GetClut(0, MENU_PICTURE_CLUT_Y), 255, SCREEN_HEIGHT);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_BACKGROUND],
            &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
    gRankingSpriteCount++;
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0,
                GetTPage(1, 0, MENU_PICTURE_X, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_BACKGROUND],
            &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
    SpriteInit(&gRankingSprites[gDrawBufferIndex][gRankingSpriteCount], 255, 0, 0, 0,
               GetClut(0, MENU_PICTURE_CLUT_Y), 64, SCREEN_HEIGHT);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_BACKGROUND],
            &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
    gRankingSpriteCount++;
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0,
                GetTPage(1, 0, MENU_PICTURE_X + 0x80, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[RANKING_OT_BACKGROUND],
            &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
}

/* Starts the name entry and clears the name of the own row. */
void NameEntryReset(void) {
    gRankingColorPhase = 1;
    gNameEntryPos = 0;
    gNameEntryGlyph.angle = 0;
    gNameEntryGlyphAnim = 0;
    gNameEntryFinished = 0;
    gNameEntryEndTimer = 0;
    gNameEntryDone = 0;
    gNameEntryChar = 0;
    if (gRankingOwnIndex >= 0) {
        gRanking[gRankingOwnIndex].name[0] = 0;
        gRanking[gRankingOwnIndex].name[1] = 0;
        gRanking[gRankingOwnIndex].name[2] = 0;
        gRanking[gRankingOwnIndex].name[3] = 0;
        gRanking[gRankingOwnIndex].name[4] = 0;
        gRanking[gRankingOwnIndex].name[5] = 0;
    }
}

const char kRankingPictureFile[] = "\\REG.BIN;1";

/* Files of kExitPictures (exit_picture.c), whose table is still assembler data. They stand here because the original
   has them here; the size of the last one includes the padding of the original. */
const char kExitPictureFileE[] = "\\MUSIC\\EX_E.BIN;1";
const char kExitPictureFileD[] = "\\MUSIC\\EX_D.BIN;1";
const char kExitPictureFileC[] = "\\MUSIC\\EX_C.BIN;1";
const char kExitPictureFileB[] = "\\MUSIC\\EX_B.BIN;1";
const char kExitPictureFileA[20] = "\\MUSIC\\EX_A.BIN;1";

/* Loads the background picture: 0 for a completed game, else gRankingOwnIndex + 1. Also makes the CLUT of the
   rotating character, a copy of a CLUT of the font with color 1 invisible. */
void RankingLoadBackground(void) {
    int *file; /* starts with the offsets of the pictures */
    char *picture;
    RECT rect;
    short clut[16];

    file = FileLoad(kRankingPictureFile, 0);
    if (gRankingOwnField == RANKING_FIELD_COMPLETED) {
        picture = (char *)file + file[0];
    } else {
        picture = (char *)file + file[gRankingOwnIndex + 1];
    }
    TimLoadPacked(picture, 0, MENU_PICTURE_CLUT_Y, MENU_PICTURE_X, 0);
    FileRelease(file);
    rect.x = 2 * 16; /* CLUT 2 of the font */
    rect.y = FONT_CLUT_Y;
    rect.w = 16;
    rect.h = 1;
    StoreImage(&rect, clut);
    clut[1] = 0;
    rect.x = 0;
    rect.y = GLYPH_CLUT_Y;
    rect.w = 16;
    rect.h = 1;
    LoadImage(&rect, clut);
}

/* Rotates a point around 0, 0. */
Vec2s NameEntryRotatePoint(Vec2s point, short angle) {
    Vec2s rotated;
    int y = point.y;

    rotated.x = (kSinTable[angle] * y + kSinTable[(angle + ANGLE_QUARTER) & ANGLE_MASK] * point.x) / 1024;
    rotated.y = (kSinTable[(angle + ANGLE_QUARTER) & ANGLE_MASK] * y - kSinTable[angle] * point.x) / 1024;
    return rotated;
}

/* Returns < 0, 0 or > 0 like strcmp; shorter is less. */
short RankingCompareTime(RankingTime a, RankingTime b) {
    if (a.minutes != b.minutes) {
        return a.minutes - b.minutes;
    }
    if (a.seconds != b.seconds) {
        return a.seconds - b.seconds;
    }
    if (a.frames != b.frames) {
        return a.frames - b.frames;
    }
    return 0;
}

/* Draws one frame without the input. Not called. */
void RankingDraw(void) {
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(RANKING_TABLE_X, RANKING_TABLE_Y);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == RANKING_FIELD_COMPLETED) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].x, kNameEntryGlyphPos[0].y);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].x, kNameEntryGlyphPos[gRankingOwnIndex + 1].y);
        }
    }
    RankingDrawBackground();
}

/* Returns >= 0 if result A is at least as good as B: a higher field, then a shorter time. */
short RankingCompareResult(short fieldA, short fieldB, RankingTime timeA, RankingTime timeB) {
    if (fieldA != fieldB) {
        return fieldA - fieldB;
    }
    if (timeA.minutes != timeB.minutes) {
        return timeB.minutes - timeA.minutes;
    }
    if (timeA.seconds != timeB.seconds) {
        return timeB.seconds - timeA.seconds;
    }
    if (timeA.frames != timeB.frames) {
        return timeB.frames - timeA.frames;
    }
    return 0;
}

/* Sets up a sprite with normal brightness; clut from GetClut. */
void SpriteInit(SPRT *sprt, short x, short y, u_char u, u_char v, short clut, short w, short h) {
    SetSprt(sprt);
    SetShadeTex(sprt, 0);
    sprt->r0 = 128;
    sprt->g0 = 128;
    sprt->b0 = 128;
    sprt->x0 = x;
    sprt->y0 = y;
    sprt->u0 = u;
    sprt->v0 = v;
    sprt->clut = clut;
    sprt->w = w;
    sprt->h = h;
}

/* Unpacks a TIM file and loads its CLUT, if it has one, to clutX, clutY and its picture to x, y. */
void TimLoadPacked(void *data, int clutX, int clutY, int x, int y) {
    TimHeader *tim;
    TimBlock *image;
    RECT rect;
    short clutW;
    short clutH;
    short imageW;
    short imageH;
    int clutSize;

    tim = DataUnpack(data, 0);
    if (tim->flags & TIM_HAS_CLUT) {
        data = tim + 1;
        clutW = tim->w;
        clutH = tim->h;
        rect.x = clutX;
        rect.y = clutY;
        rect.w = clutW;
        rect.h = clutH;
        LoadImage(&rect, data);
        DrawSync(0);
        clutSize = clutW * 2 * clutH;
        image = (TimBlock *)((char *)data + clutSize);
        imageW = image->w;
        imageH = image->h;
        rect.x = x;
        rect.y = y;
        rect.w = imageW;
        rect.h = imageH;
        data = image + 1;
        LoadImage(&rect, data);
    } else {
        imageW = tim->w;
        imageH = tim->h;
        rect.x = x;
        rect.y = y;
        rect.w = imageW;
        rect.h = imageH;
        LoadImage(&rect, tim + 1);
    }
    DrawSync(0);
    DataUnpackFree(tim);
}
