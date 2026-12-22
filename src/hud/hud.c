/* The display of field number, lives, score and time, the message line, and the score and lives of the player.
   Each text has a place in the font page: changed glyphs are uploaded there, and one sprite shows the whole text. */

#include "common.h"
#include "psyq/libgpu.h"
#include "game/hud.h"
#include "game/main.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"

/* Defined here: reached through $gp */
short gFontTPage;
u_short gFontClut;
short gDrawBufferIndex;
short gHudMessageWidth;
short gHudMessageTimer;
short gHudMessageLength;
u_char gHudLivesCache[4];
u_char gHudScoreCache[8];
u_char gHudTimeCache[8];

/* places of the texts in the font page: 4 bits per pixel, u in pixels */
#define SCORE_LABEL_U 0xB0 /* label of the score, part of the font file */
#define SCORE_U 0xC4
#define TIME_U 0xB0
#define TIME_V 8
#define LIVES_U 0xB0
#define FIELD_U 0xD8
#define LIVES_V 0x18 /* and field number */
#define FONT_PAGE_TO_VRAM_X(u) (FONT_X + (u) / 4)

#define SCORE_LENGTH 6
#define TIME_LENGTH 7
#define LIVES_LENGTH 4
#define FIELD_LENGTH 4

/* Writes the time left as glyph numbers, M:SS.CC (hundredths). The colon and the point blink once per second. */
void HudFormatTime(u_char *dest) {
    short hundredths;

    dest[0] = gTimeLeftMinutes;
    if (gTimerBlinkCount < 30) {
        dest[1] = HUD_GLYPH_BLANK;
    } else {
        dest[1] = HUD_GLYPH_COLON;
    }
    dest[2] = gTimeLeftSeconds / 10;
    dest[3] = gTimeLeftSeconds % 10;
    if (gTimerBlinkCount < 30) {
        dest[4] = HUD_GLYPH_BLANK;
    } else {
        dest[4] = HUD_GLYPH_POINT;
    }
    hundredths = gTimeLeftFrames * 100 / 60;
    dest[5] = hundredths / 10;
    dest[6] = hundredths % 10;
}

/* The bodies of the four functions HudInitSprite, HudReadGlyph, HudDrawFieldNumber and HudFormatLives (see there) as
   inline functions for HudInit and HudDraw. */
static inline void HudInitSpriteInline(SPRT *sprt, short x, short y, short w, short h, u_short u,
                                      u_short v, short clut) {
    setSprt(sprt);
    SetShadeTex(sprt, 1);
    SetSemiTrans(sprt, 0);
    sprt->x0 = x;
    sprt->y0 = y;
    sprt->u0 = u;
    sprt->v0 = v;
    sprt->w = w;
    sprt->h = h;
    sprt->clut = gFontClut + clut;
}

static inline void HudReadGlyphInline(u_char *dest, u_short code) {
    RECT rect;
    u_char buf[6 * HUD_GLYPH_HEIGHT];
    short column;
    short row;
    short odd;

    odd = code & 1;
    rect.x = ((code & 0xF) * HUD_GLYPH_WIDTH) / 4 + FONT_X;
    rect.y = (code & 0xF0) >> 1;
    rect.w = 3;
    rect.h = HUD_GLYPH_HEIGHT;
    StoreImage(&rect, buf);
    DrawSync(0);
    for (row = 0; row < 6 * HUD_GLYPH_HEIGHT; row += 6) {
        for (column = 0; column < HUD_GLYPH_ROW_BYTES; column++) {
            *dest++ = buf[row + column + odd];
        }
    }
}

static inline void HudDrawFieldNumberInline(short number) {
    RECT rect;
    char pixels[FIELD_LENGTH * HUD_GLYPH_BYTES];
    u_char shown[FIELD_LENGTH];
    u_char text[FIELD_LENGTH];

    shown[0] = shown[1] = shown[2] = shown[3] = HUD_GLYPH_UNSET;
    text[0] = text[1] = text[2] = text[3] = HUD_GLYPH_BLANK;
    if (number < 10) {
        text[2] = HUD_GLYPH_FIELD;
        text[3] = number;
    } else {
        text[1] = HUD_GLYPH_FIELD;
        text[2] = number / 10;
        text[3] = number % 10;
    }
    rect.x = FONT_PAGE_TO_VRAM_X(FIELD_U);
    rect.y = LIVES_V;
    rect.w = 0;
    rect.h = HUD_GLYPH_HEIGHT;
    HudUpdateGlyphs(shown, text, FIELD_LENGTH, pixels, &rect);
    DrawSync(0);
}

/* Prepares the display for a stage: sprites and drawing modes of both frame buffers, empty caches, the glyphs from the
   font, and the field number, which does not change during the stage. */
void HudInit(void) {
    short i;
    short j;

    for (i = 0; i < 2; i++) {
        SetDrawMode(&gHudDrawModes[i], 0, 0, gFontTPage, NULL);
        HudInitSpriteInline(&gHudScoreLabelSprites[i], 0x28, 0x40, 0x14, HUD_GLYPH_HEIGHT, SCORE_LABEL_U, 0, 3);
        HudInitSpriteInline(&gHudScoreSprites[i], 0x3C, 0x40, SCORE_LENGTH * HUD_GLYPH_WIDTH, HUD_GLYPH_HEIGHT,
                            SCORE_U, 0, 1);
        HudInitSpriteInline(&gHudTimeSprites[i], 0xD2, 0x40, TIME_LENGTH * HUD_GLYPH_WIDTH, HUD_GLYPH_HEIGHT,
                            TIME_U, TIME_V, 1);
        HudInitSpriteInline(&gHudLivesSprites[i], 0xF0, 0x90, LIVES_LENGTH * HUD_GLYPH_WIDTH, HUD_GLYPH_HEIGHT,
                            LIVES_U, LIVES_V, 1);
        HudInitSpriteInline(&gHudFieldSprites[i], 0xF0, 0x98, FIELD_LENGTH * HUD_GLYPH_WIDTH, HUD_GLYPH_HEIGHT,
                            FIELD_U, LIVES_V, 5);
        for (j = 0; j < HUD_MESSAGE_MAX; j++) {
            setSprt(&gHudMessageSprites[i][j]);
            gHudMessageSprites[i][j].w = 16;
            gHudMessageSprites[i][j].h = 16;
            SetShadeTex(&gHudMessageSprites[i][j], 1);
            SetSemiTrans(&gHudMessageSprites[i][j], 0);
            gHudMessageSprites[i][j].y0 = 0x68;
        }
    }
    for (i = 0; i < 8; i++) {
        gHudScoreCache[i] = HUD_GLYPH_UNSET;
    }
    for (i = 0; i < 8; i++) {
        gHudTimeCache[i] = HUD_GLYPH_UNSET;
    }
    for (i = 0; i < LIVES_LENGTH; i++) {
        gHudLivesCache[i] = HUD_GLYPH_UNSET;
    }
    for (i = 0; i < HUD_GLYPH_COUNT; i++) {
        HudReadGlyphInline(gHudGlyphs[i], kHudGlyphCodes[i]);
    }
    HudDrawFieldNumberInline(gStageDefs[gStageIndex].fieldNumber);
    gHudMessageTimer = 0;
}

static inline void HudFormatLivesInline(u_char *dest, short lives) {
    short i;

    if (lives < 5) {
        for (i = 0; i < LIVES_LENGTH; i++) {
            if (i + lives >= LIVES_LENGTH) {
                dest[i] = HUD_GLYPH_LIFE;
            } else {
                dest[i] = HUD_GLYPH_BLANK;
            }
        }
    } else if (lives < 10) {
        dest[0] = HUD_GLYPH_BLANK;
        dest[1] = HUD_GLYPH_BLANK;
        dest[2] = HUD_GLYPH_LIFE;
        dest[3] = lives;
    } else {
        dest[0] = HUD_GLYPH_BLANK;
        dest[1] = HUD_GLYPH_LIFE;
        dest[2] = lives / 10;
        dest[3] = lives % 10;
    }
}

/* Draws the display for one frame: updates the texts of score, time and lives, colors the time when less than 30
   seconds are left, and shows the message until its timer has run out. */
void HudDraw(void) {
    u_char score[8];
    u_char time[8];
    u_char lives[8];
    RECT rect;
    short i;
    short x;
    short c;

    FormatScoreDigits(score, gPlayer.score);
    HudFormatTime(time);
    HudFormatLivesInline(lives, gPlayer.lives);
    rect.x = FONT_PAGE_TO_VRAM_X(SCORE_U);
    rect.y = 0;
    rect.w = 0;
    rect.h = HUD_GLYPH_HEIGHT;
    HudUpdateGlyphs(gHudScoreCache, score, SCORE_LENGTH, gHudScorePixels, &rect);
    rect.x = FONT_PAGE_TO_VRAM_X(TIME_U);
    rect.y = TIME_V;
    rect.w = 0;
    rect.h = HUD_GLYPH_HEIGHT;
    HudUpdateGlyphs(gHudTimeCache, time, TIME_LENGTH, gHudTimePixels, &rect);
    rect.x = FONT_PAGE_TO_VRAM_X(LIVES_U);
    rect.y = LIVES_V;
    rect.w = 0;
    rect.h = HUD_GLYPH_HEIGHT;
    HudUpdateGlyphs(gHudLivesCache, lives, LIVES_LENGTH, gHudLivesPixels, &rect);
    if (gTimeLeftMinutes == 0 && gTimeLeftSeconds < 30) {
        gHudTimeSprites[gDrawBufferIndex].clut = gFontClut + 2;
    } else {
        gHudTimeSprites[gDrawBufferIndex].clut = gFontClut + 3;
    }
    if (gHudMessageTimer != 0) {
        if ((gHudMessageTimer & (HUD_MESSAGE_BLINK | 0x20)) != (HUD_MESSAGE_BLINK | 0x20)) {
            x = SCREEN_WIDTH / 2 - gHudMessageWidth / 2;
            for (i = 0; i < gHudMessageLength; i++) {
                c = gHudMessageText[i];
                if (c & 0xFF) {
                    if (c & HUD_CHAR_WIDE) {
                        gHudMessageSprites[gDrawBufferIndex][i].w = 16;
                        gHudMessageSprites[gDrawBufferIndex][i].u0 = (c & 0xF) * 16;
                        gHudMessageSprites[gDrawBufferIndex][i].v0 = (c & 0xF0) - 0x40;
                    } else {
                        gHudMessageSprites[gDrawBufferIndex][i].w = 12;
                        gHudMessageSprites[gDrawBufferIndex][i].u0 = (c & 0xF) * 12;
                        gHudMessageSprites[gDrawBufferIndex][i].v0 = (c & 0xF0) - 0x80;
                    }
                    gHudMessageSprites[gDrawBufferIndex][i].x0 = x;
                    gHudMessageSprites[gDrawBufferIndex][i].clut = gFontClut + ((c & 0xF00) >> 8);
                    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudMessageSprites[gDrawBufferIndex][i]);
                }
                if (c & HUD_CHAR_WIDE) {
                    x += 16;
                } else {
                    x += 12;
                }
            }
        }
        if (!(--gHudMessageTimer & HUD_MESSAGE_FRAMES_MASK)) {
            gHudMessageTimer = 0;
        }
    }
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudScoreLabelSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudScoreSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudTimeSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudLivesSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudFieldSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudDrawModes[gDrawBufferIndex]);
}

/* Reads the glyph of a font code (16 in a row, 10 x 8 pixels) from VRAM into 8 rows of 5 bytes. The transfer is in
   units of 4 pixels: the glyphs of odd columns start one byte later. Not called. (A call of the inline copy compiles
   to other code here.) */
void HudReadGlyph(u_char *dest, u_short code) {
    RECT rect;
    u_char buf[6 * HUD_GLYPH_HEIGHT];
    short column;
    short row;
    short odd;

    odd = code & 1;
    rect.x = ((code & 0xF) * HUD_GLYPH_WIDTH) / 4 + FONT_X;
    rect.y = (code & 0xF0) >> 1;
    rect.w = 3;
    rect.h = HUD_GLYPH_HEIGHT;
    StoreImage(&rect, buf);
    DrawSync(0);
    for (row = 0; row < 6 * HUD_GLYPH_HEIGHT; row += 6) {
        for (column = 0; column < HUD_GLYPH_ROW_BYTES; column++) {
            *dest++ = buf[row + column + odd];
        }
    }
}

/* Sets up a sprite of the font page; clut: number from gFontClut on. Not called, like the next three functions. */
void HudInitSprite(SPRT *sprt, short x, short y, short w, short h, u_short u, u_short v, short clut) {
    HudInitSpriteInline(sprt, x, y, w, h, u, v, clut);
}

/* Copies a glyph into a picture whose rows are `stride` bytes long; glyph < 0: clears the place. */
void HudCopyGlyph(short glyph, u_char *dest, short stride) {
    u_char *src;
    short i;

    if (glyph >= 0) {
        src = gHudGlyphs[glyph];
        for (i = 0; i < HUD_GLYPH_HEIGHT; i++) {
            dest[0] = src[0];
            dest[1] = src[1];
            dest[2] = src[2];
            dest[3] = src[3];
            dest[4] = src[4];
            dest += stride;
            src += HUD_GLYPH_ROW_BYTES;
        }
    } else {
        for (i = 0; i < HUD_GLYPH_HEIGHT; i++) {
            dest[0] = dest[1] = dest[2] = dest[3] = dest[4] = 0;
            dest += stride;
        }
    }
}

/* Writes the lives as 4 glyph numbers: up to 4 icons, or an icon and the number. */
void HudFormatLives(u_char *dest, short lives) {
    HudFormatLivesInline(dest, lives);
}

/* Uploads the text of the field number: F and one or two digits. */
void HudDrawFieldNumber(short number) {
    HudDrawFieldNumberInline(number);
}

/* Adds lives, up to LIVES_MAX, with the sound of an extra life. (Old-style parameters: callers pass int values.) */
void PlayerAddLives(player, count)
    Player *player;
    short count;
{
    short lives;

    SoundPlaySe(SE_EXTRA_LIFE);
    lives = count + player->lives;
    if (lives > LIVES_MAX) {
        lives = LIVES_MAX;
    }
    player->lives = lives;
}

/* Adds points to the score, up to SCORE_MAX; not in a lesson replay. */
void PlayerAddScore(Player *player, short points) {
    int score;

    if (!(gStageFlags & STAGE_FLAG_LESSON)) {
        score = points + player->score;
        if (score > SCORE_MAX) {
            score = SCORE_MAX;
        }
        player->score = score;
    }
}

/* Shows a message in the middle of the screen. frames: duration, | HUD_MESSAGE_BLINK. */
void HudSetMessage(u_short *text, short length, short frames) {
    short i;
    short width;
    u_short code;

    width = 0;
    if (length >= HUD_MESSAGE_MAX) {
        length = HUD_MESSAGE_MAX;
    }
    for (i = 0; i < length; i++) {
        code = text[i];
        gHudMessageText[i] = code;
        if (code & HUD_CHAR_WIDE) {
            width += 16;
        } else {
            width += 12;
        }
    }
    gHudMessageLength = length;
    gHudMessageWidth = width;
    gHudMessageTimer = frames;
}
