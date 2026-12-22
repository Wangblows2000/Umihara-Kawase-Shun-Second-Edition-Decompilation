/* Display of field number, lives, score, time and messages: src/hud/.
   The texts are drawn into VRAM when they change; each is one sprite. */
#ifndef GAME_HUD_H
#define GAME_HUD_H

#include "psyq/libgpu.h"
#include "game/main.h"
#include "game/player.h"

void HudInit(void);
void HudDraw(void);
void HudSetMessage(u_short *text, short length, short frames);
void HudDrawFieldNumber(short number);
void HudFormatTime(u_char *dest);
void HudFormatLives(u_char *dest, short lives);
void FormatScoreDigits(u_char *dest, int score); /* hud_digits.c */
void HudUpdateGlyphs(char *shown, char *text, short length, u_char *pixels, RECT *rect); /* hud_digits.c */
void HudReadGlyph(u_char *dest, u_short code);
void HudInitSprite(SPRT *sprt, short x, short y, short w, short h, u_short u, u_short v, short clut);
void HudCopyGlyph(short glyph, u_char *dest, short stride);

/* glyph numbers of the HUD texts: 0-9 are the digits */
#define HUD_GLYPH_COLON 10
#define HUD_GLYPH_POINT 11
#define HUD_GLYPH_LIFE 12 /* icon */
#define HUD_GLYPH_FIELD 13 /* F */
#define HUD_GLYPH_BLANK 0xFF
#define HUD_GLYPH_UNSET 0xFE /* only in the caches: differs from every text */
#define HUD_GLYPH_COUNT 14
#define HUD_GLYPH_WIDTH 10
#define HUD_GLYPH_HEIGHT 8
#define HUD_GLYPH_ROW_BYTES 5 /* 4 bits per pixel */
#define HUD_GLYPH_BYTES 40

extern u_char kHudGlyphCodes[];              /* [HUD_GLYPH_COUNT] codes in the font */
extern u_char gHudGlyphs[][HUD_GLYPH_BYTES]; /* [HUD_GLYPH_COUNT] */

/* glyphs that are in VRAM */
extern u_char gHudLivesCache[4];
extern u_char gHudScoreCache[8];
extern u_char gHudTimeCache[8];
/* upload buffers */
extern u_char gHudLivesPixels[];
extern u_char gHudScorePixels[];
extern u_char gHudTimePixels[];

extern SPRT gHudFieldSprites[]; /* [2] */
extern SPRT gHudLivesSprites[]; /* [2] */
extern SPRT gHudScoreLabelSprites[]; /* [2] */
extern SPRT gHudScoreSprites[]; /* [2] */
extern SPRT gHudTimeSprites[];  /* [2] */
extern DR_MODE gHudDrawModes[]; /* [2] */
extern OTBUF gHudOrderTable[];  /* &x[i] = &gOrderingTables[i].ot[OT_HUD] */

/* message in the middle of the screen */
#define HUD_MESSAGE_MAX 12
#define HUD_MESSAGE_BLINK 0x8000 /* bit of the number of frames */
#define HUD_MESSAGE_FRAMES_MASK 0x7FFF
extern u_short gHudMessageText[]; /* [HUD_MESSAGE_MAX] HUD_CHAR_WIDE, bits 8-11: CLUT, low byte: code, 0 = space */
#define HUD_CHAR_WIDE 0x8000 /* 16 pixels wide, otherwise 12 */
/* one character of a message; c: ASCII code, color: number of the CLUT */
#define HUD_CHAR(c, color) (((color) << 8) | ((c) - ' '))
#define HUD_WIDE_CHAR(c, color) (HUD_CHAR_WIDE | HUD_CHAR(c, color))
extern short gHudMessageLength;
extern short gHudMessageWidth; /* pixels */
extern short gHudMessageTimer; /* frames left | HUD_MESSAGE_BLINK */
extern SPRT gHudMessageSprites[][HUD_MESSAGE_MAX]; /* [2] */

#endif /* GAME_HUD_H */
