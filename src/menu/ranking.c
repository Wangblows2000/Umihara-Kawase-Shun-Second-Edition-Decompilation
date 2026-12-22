#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/input.h"
#include "game/main.h"
#include "game/movie.h"
#include "game/ranking.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/util.h"

short gDrawBufferIndex;

unsigned int gPadPressed;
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
unsigned short gFontClut;

DR_MODE **gRankingDrawModes;

short gFontTPage;

void RankingInitDefaults(void)
{
    short i;

    for (i = 0; i != 5; i++) {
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

short RankingEnter(unsigned char r, unsigned char g, unsigned char bl, int score)
{
    DR_MODE dm[2][32];
    DR_MODE *dmp[2];
    SPRT sp[2][256];
    SPRT *spp[2];
    RankingTime a;
    RankingTime b;
    RECT rc;
    unsigned short buf[0x200];
    short i;
    short j;
    short k;
    int sc;
    short y;

    SetDispMask(0);
    DrawSync(0);
    ScreenClear();
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    dmp[0] = dm[0];
    dmp[1] = dm[1];
    gRankingDrawModes = dmp;
    spp[0] = sp[0];
    spp[1] = sp[1];
    gRankingSprites = spp;
    gDrawBufferIndex = 0;
    gNameEntryEndTimer = 0;
    sc = gRankingOwnField = (unsigned char)score;
    a.minutes = r;
    a.seconds = g;
    a.frames = bl;
    for (i = 0;; i++) {
        if (i == 5) {
            return 0;
        }
        y = gRanking[i].fieldNumber;
        b.minutes = gRanking[i].minutes;
        b.seconds = gRanking[i].seconds;
        b.frames = gRanking[i].frames;
        if (RankingCompareResult(sc, y, a, b) >= 0) {
            break;
        }
    }
    gRankingOwnIndex = i;
    for (j = 4; j != i; j--) {
        for (k = 0; k != 6; k++) {
            gRanking[j].name[k] = gRanking[j - 1].name[k];
        }
        gRanking[j].fieldNumber = gRanking[j - 1].fieldNumber;
        gRanking[j].minutes = gRanking[j - 1].minutes;
        gRanking[j].seconds = gRanking[j - 1].seconds;
        gRanking[j].frames = gRanking[j - 1].frames;
    }
    gRanking[gRankingOwnIndex].fieldNumber = gRankingOwnField;
    gRanking[gRankingOwnIndex].minutes = r;
    gRanking[gRankingOwnIndex].seconds = g;
    gRanking[gRankingOwnIndex].frames = bl;
    gRankingPlaces[0] = 0;
    for (i = 1; i != 5; i++) {
        a.minutes = gRanking[i].minutes;
        a.seconds = gRanking[i].seconds;
        a.frames = gRanking[i].frames;
        b.minutes = gRanking[i - 1].minutes;
        b.seconds = gRanking[i - 1].seconds;
        b.frames = gRanking[i - 1].frames;
        if (RankingCompareTime(a, b) == 0) {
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
    if (gRankingOwnField == 0xFF) {
        NameEntryRunWithMovie();
        rc.x = 0x200;
        rc.y = 0;
        rc.w = 8;
        rc.h = 0x10;
        LoadImage(&rc, buf);
    } else {
        XaPlayTrack(4);
        SetDispMask(1);
        do {
            XaUpdateLoop();
        } while ((short)RankingUpdate(0) == 0);
        XaPlayTrack(-1);
    }
    DrawSync(0);
    return 0;
}

short RankingShow(void)
{
    DR_MODE dm[2][32];
    DR_MODE *dmp[2];
    SPRT sp[2][256];
    SPRT *spp[2];
    short i;
    short n;
    short r;
    RankingTime a;
    RankingTime b;

    SetDispMask(0);
    DrawSync(0);
    ScreenClear();
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    dmp[0] = dm[0];
    dmp[1] = dm[1];
    gRankingDrawModes = dmp;
    spp[0] = sp[0];
    spp[1] = sp[1];
    gRankingSprites = spp;
    gDrawBufferIndex = 0;
    gNameEntryEndTimer = 0;
    gRankingPlaces[0] = 0;
    for (i = 1; i != 5; i++) {
        a.minutes = gRanking[i].minutes;
        a.seconds = gRanking[i].seconds;
        a.frames = gRanking[i].frames;
        b.minutes = gRanking[i - 1].minutes;
        b.seconds = gRanking[i - 1].seconds;
        b.frames = gRanking[i - 1].frames;
        if (RankingCompareTime(a, b) == 0) {
            gRankingPlaces[i] = gRankingPlaces[i - 1];
        } else {
            gRankingPlaces[i] = i;
        }
    }
    gRankingOwnField = 0;
    gRankingOwnIndex = (u_char)RandomNext() * 5 / 256 + 1;
    RankingLoadBackground();
    gRankingOwnIndex = -1;
    NameEntryReset();
    gPadHeldCopy = 0;
    gPadPressed = 0;
    gPadHeld = 0;
    SetDispMask(1);
    n = 600;
    r = 0;
    do {
        if ((short)RankingUpdate(1)) {
            r = -1;
            break;
        }
    } while (--n >= 0);
    DrawSync(0);
    return r;
}

int RankingUpdate(short mode)
{
    DrawSync(0);
    FrameFlipWait();
    gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
    ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(0x46, 8);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == 0xFF) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].x, kNameEntryGlyphPos[0].y);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].x, kNameEntryGlyphPos[gRankingOwnIndex + 1].y);
        }
    }
    RankingDrawBackground();
    gPadHeldCopy = ((int)gPadRaw);
    gPadPressed = ((int)gPadRaw) & ~((int)gPadHeld);
    gPadHeld = ((int)gPadRaw);
    if (mode == 0) {
        if (!gNameEntryFinished && gPadPressed) {
            NameEntryInput((short)gPadPressed);
        }
        if (gNameEntryFinished == 0xFF) {
            gNameEntryEndTimer++;
        }
        if (gNameEntryEndTimer == 0x78) {
            DrawSync(0);
            return 1;
        }
    } else if (gPadPressed & 0x800) {
        return 1;
    }
    return 0;
}

void RankingUpdateDuringMovie(void)
{
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(0x46, 8);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == 0xFF) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].x, kNameEntryGlyphPos[0].y);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].x, kNameEntryGlyphPos[gRankingOwnIndex + 1].y);
        }
    }
    RankingDrawBackground();
    if (!gNameEntryDone) {
        gPadHeldCopy = ((int)gPadRaw);
        gPadPressed = ((int)gPadRaw) & ~((int)gPadHeld);
        gPadHeld = ((int)gPadRaw);
        if (!gNameEntryFinished && gPadPressed) {
            NameEntryInput((short)gPadPressed);
        }
        if (gNameEntryFinished == 0xFF) {
            gNameEntryEndTimer++;
        }
        if (gNameEntryEndTimer == 0x78) {
            gNameEntryDone = 1;
        }
    }
}

/* 10 insns: index add operand order (F5F2 + E0*12 vs E0*12 + F5F2) and a0/a1 swap in backspace path */
void NameEntryInput(short btn)
{
    if (btn & 0x8000) {
        SoundPlaySe(0x15);
        gNameEntryPrevGlyph = kNameEntryChars[gNameEntryChar];
        if (gNameEntryPos == 6) {
            if (gNameEntryChar == 0x27) {
                gNameEntryChar = 0x28;
            } else {
                gNameEntryChar = 0x27;
            }
        } else if (gNameEntryChar == 0) {
            gNameEntryChar = 0x28;
        } else {
            gNameEntryChar--;
        }
        gNameEntryGlyphAnim = 0x800A;
    } else if (btn & 0x2000) {
        SoundPlaySe(0x15);
        gNameEntryPrevGlyph = kNameEntryChars[gNameEntryChar];
        if (gNameEntryPos == 6) {
            if (gNameEntryChar == 0x27) {
                gNameEntryChar = 0x28;
            } else {
                gNameEntryChar = 0x27;
            }
        } else if (gNameEntryChar == 0x28) {
            gNameEntryChar = 0;
        } else {
            gNameEntryChar++;
        }
        gNameEntryGlyphAnim = 0x800A;
    } else if (btn & 0xF0) {
        if (gNameEntryChar == 0x28) {
            SoundPlaySe(0x14);
            gNameEntryFinished = 0xFF;
            return;
        }
        if ((gNameEntryChar == 0x27) | ((btn & 0x50) != 0)) {
            if (gNameEntryPos != 0) {
                SoundPlaySe(0x15);
                gNameEntryPos--;
                gRanking[gRankingOwnIndex].name[gNameEntryPos] = 0;
                return;
            }
        } else if (gNameEntryPos < 5) {
            gRanking[gRankingOwnIndex].name[gNameEntryPos] = kNameEntryChars[gNameEntryChar];
            gNameEntryPos++;
        } else {
            gRanking[gRankingOwnIndex].name[gNameEntryPos] = kNameEntryChars[gNameEntryChar];
            gNameEntryChar = 0x28;
            gNameEntryPos++;
        }
        SoundPlaySe(0x15);
    }
}

void NameEntryDrawGlyph(short x, short y)
{
    Vec2s v;
    Vec2s r0;
    Vec2s r1;
    Vec2s r2;
    Vec2s r3;
    POLY_FT4 *p0;
    POLY_FT4 *p1;
    short k = 0;
    short c = 0;
    short ang;
    unsigned short u;
    unsigned short w;

    switch (gNameEntryGlyphAnim & 0x8000) {
    case 0:
        if (gNameEntryGlyphAnim != 0) {
            gNameEntryGlyphAnim--;
        }
        k = -(gNameEntryGlyphAnim * 24) / 10 + 24;
        c = kNameEntryChars[gNameEntryChar];
        break;
    case 0x8000:
        if (gNameEntryGlyphAnim & 0xFF) {
            gNameEntryGlyphAnim--;
        }
        k = ((gNameEntryGlyphAnim & 0xFF) * 24) / 10;
        c = gNameEntryPrevGlyph;
        if (!(gNameEntryGlyphAnim & 0xFF)) {
            gNameEntryGlyphAnim = 10;
        }
        break;
    }
    p0 = &gNameEntryGlyph.quads[0];
    p1 = &gNameEntryGlyph.quads[1];
    SetPolyFT4(p0);
    SetPolyFT4(p1);
    p0->r0 = 0x80;
    p0->g0 = 0x80;
    p0->b0 = 0x80;
    p1->r0 = 0;
    p1->g0 = 0;
    p1->b0 = 0;
    p0->tpage = gFontTPage;
    p1->tpage = gFontTPage;
    p0->clut = GetClut(0, 0x1FD);
    p1->clut = GetClut(0, 0x1FD);
    u = (c % 16) * 16;
    w = (c / 16) * 16 + 0xC0;
    p0->u0 = u;
    p0->v0 = w;
    p0->u1 = u | 0xF;
    p0->v1 = w;
    p0->u2 = u;
    p0->v2 = w | 0xF;
    p0->u3 = u | 0xF;
    p0->v3 = w | 0xF;
    p1->u0 = u;
    p1->v0 = w;
    p1->u1 = u | 0xF;
    p1->v1 = w;
    p1->u2 = u;
    p1->v2 = w | 0xF;
    p1->u3 = u | 0xF;
    p1->v3 = w | 0xF;
    gNameEntryGlyph.angle = ang = (gNameEntryGlyph.angle + 12) & 0x3FF;
    v.x = -k;
    v.y = -k;
    r0 = NameEntryRotatePoint(v, ang);
    v.x = k;
    v.y = -k;
    r1 = NameEntryRotatePoint(v, ang);
    v.x = -k;
    v.y = k;
    r2 = NameEntryRotatePoint(v, ang);
    v.x = k;
    v.y = k;
    r3 = NameEntryRotatePoint(v, ang);
    p0->x0 = r0.x + x;
    p0->y0 = r0.y + y;
    p0->x1 = r1.x + x;
    p0->y1 = r1.y + y;
    p0->x2 = r2.x + x;
    p0->y2 = r2.y + y;
    p0->x3 = r3.x + x;
    p0->y3 = r3.y + y;
    p1->x0 = r0.x + x + 3;
    p1->y0 = r0.y + y + 3;
    p1->x1 = r1.x + x + 3;
    p1->y1 = r1.y + y + 3;
    p1->x2 = r2.x + x + 3;
    p1->y2 = r2.y + y + 3;
    p1->x3 = r3.x + x + 3;
    p1->y3 = r3.y + y + 3;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[4], p0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[4], p1);
    gRankingDrawModeCount++;
}

void RankingDrawTable(int x, int y)
{
    unsigned short s;
    int yy;
    RECT r;

    SetTile(&gRankingBoxTiles[gDrawBufferIndex]);
    gRankingBoxTiles[gDrawBufferIndex].r0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].g0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].b0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].x0 = x;
    gRankingBoxTiles[gDrawBufferIndex].y0 = y;
    gRankingBoxTiles[gDrawBufferIndex].w = 0xF0;
    gRankingBoxTiles[gDrawBufferIndex].h = 0x58;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &gRankingBoxTiles[gDrawBufferIndex]);
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, GetTPage(0, 0, 0, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    x += 8;
    yy = y + 0x10;
    gRankingDrawModeCount++;
    gRankingColorPhase++;
    if (gRankingColorPhase == 5) {
        gRankingColorPhase = 0;
    }
    s = (gRankingOwnIndex == 0) ? gRankingColorPhase : 0;
    RankingDrawRow(0, x, yy, s);
    s = (gRankingOwnIndex == 1) ? gRankingColorPhase : 0;
    RankingDrawRow(1, x, y + 0x20, s);
    s = (gRankingOwnIndex == 2) ? gRankingColorPhase : 0;
    RankingDrawRow(2, x, y + 0x30, s);
    s = (gRankingOwnIndex == 3) ? gRankingColorPhase : 0;
    RankingDrawRow(3, x, y + 0x40, s);
    s = (gRankingOwnIndex == 4) ? gRankingColorPhase : 0;
    RankingDrawRow(4, x, y + 0x50, s);
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[10], &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
}

/* 1 insn: loop byte address computed as (idx*12 + k) instead of (k + idx*12) operand order */
void RankingDrawRow(short idx, short x, short y, short col)
{
    short a[3];
    short b[4];
    short c[7];
    short d[3];
    short e[9];
    short k;
    short cc;
    short v;
    short f;
    short sep;

    cc = col + 2;
    if (cc >= 6) {
        cc = col + -3;
    }
    cc <<= 8;
    b[0] = kRankingPlaceNames[gRankingPlaces[idx]].text[0] + cc;
    b[1] = kRankingPlaceNames[gRankingPlaces[idx]].text[1] + cc;
    b[2] = kRankingPlaceNames[gRankingPlaces[idx]].text[2] + cc;
    b[3] = 0;
    RankingDrawText(x, y, b);

    cc = col + 3;
    if (cc >= 6) {
        cc = col + -2;
    }
    cc <<= 8;
    for (k = 0; k != 6; k++) {
        if (gRanking[idx].name[k] == 0) {
            c[k] = 0;
        } else {
            c[k] = gRanking[idx].name[k] + cc;
        }
    }
    c[6] = 0;
    RankingDrawText(x + 0x28, y, c);

    v = gRanking[idx].fieldNumber;
    if (v != 0xFF) {
        cc = col + 2;
    if (cc >= 6) {
        cc = col + -3;
    }
    cc <<= 8;
        if (v >= 10) {
            d[0] = cc | (v / 10 + 0x10);
            d[1] = cc | ((short)gRanking[idx].fieldNumber % 10 + 0x10);
            d[2] = 0;
        } else {
            d[0] = 0;
            d[1] = cc | (gRanking[idx].fieldNumber + 0x10);
            d[2] = 0;
        }
        RankingDrawText(x + 0x6E, y, d);
    } else {
        cc = col + 5;
    if (cc >= 6) {
        cc = col + 0;
    }
    cc <<= 8;
        a[0] = kTextCleared[0] | cc;
        a[1] = kTextCleared[1] | cc;
        a[2] = 0;
        RankingDrawText(x + 0x6E, y, a);
    }

    cc = col + 4;
    if (cc >= 6) {
        cc = col + -1;
    }
    cc <<= 8;
    sep = col + 1;
    if (sep >= 6) {
        sep = col + -4;
    }
    e[0] = cc + ((unsigned char)(gRanking[idx].minutes / 10) + 0x10);
    e[1] = cc + ((unsigned char)(gRanking[idx].minutes % 10) + 0x10);
    e[2] = kRankingColon[0] + (sep << 8);
    e[3] = cc + ((unsigned char)(gRanking[idx].seconds / 10) + 0x10);
    e[4] = cc + ((unsigned char)(gRanking[idx].seconds % 10) + 0x10);
    e[5] = kRankingPeriod[0] + (sep << 8);
    f = gRanking[idx].frames * 100 / 60;
    e[6] = f / 10 + 0x10 + cc;
    e[7] = f % 10 + 0x10 + cc;
    e[8] = 0;
    RankingDrawText(x + 0x8C, y, e);
}

void RankingDrawText(short x, short y, short *str)
{
    int v, h, w;
    int c;
    w = h = v = 0;

    for (; *str != 0; str++, x += w) {
        if (gRankingSpriteCount < 0x100) {
            switch (((unsigned short)*str >> 12) & 7) {
            case 0:
                w = 10;
                h = 8;
                v = 0;
                break;
            case 1:
                w = 12;
                h = 16;
                v = 0x80;
                break;
            case 2:
                w = 16;
                h = 16;
                v = 0xD0;
                break;
            }
            {
                SPRT *p;
                int u, vv;
                c = *str & 0xFF;
                u = w * (c % 16);
                vv = v + h * (c / 16);
                p = &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount];
                SpriteInit(p, x, y - h, u, vv,
                              gFontClut + (((unsigned short)*str >> 8) & 0xF), w, h);
            }
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[10], &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
            gRankingSpriteCount++;
        }
    }
}

void RankingDrawBackground(void)
{
    SpriteInit(&gRankingSprites[gDrawBufferIndex][gRankingSpriteCount], 0, 0, 0, 0, GetClut(0, 0x1FF), 0xFF, 0xE0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
    gRankingSpriteCount++;
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, GetTPage(1, 0, 0x200, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
    SpriteInit(&gRankingSprites[gDrawBufferIndex][gRankingSpriteCount], 0xFF, 0, 0, 0, GetClut(0, 0x1FF), 0x40, 0xE0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
    gRankingSpriteCount++;
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, GetTPage(1, 0, 0x280, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
}

void NameEntryReset(void)
{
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

INCLUDE_RODATA("asm/nonmatchings/menu/ranking", kRankingPictureFile);

void RankingLoadBackground(void)
{
    int *p;
    char *d;
    RECT r;
    short buf[16];

    p = FileLoad(kRankingPictureFile, 0);
    if (gRankingOwnField == 0xFF) {
        d = (char *)p + p[0];
    } else {
        d = (char *)p + p[gRankingOwnIndex + 1];
    }
    TimLoadPacked(d, 0, 0x1FF, 0x200, 0);
    FileRelease(p);
    r.x = 0x20;
    r.y = 0x1E0;
    r.w = 0x10;
    r.h = 1;
    StoreImage(&r, buf);
    buf[1] = 0;
    r.x = 0;
    r.y = 0x1FD;
    r.w = 0x10;
    r.h = 1;
    LoadImage(&r, buf);
}

Vec2s NameEntryRotatePoint(Vec2s v, short ang)
{
    Vec2s r;
    int y = v.y;

    r.x = (kSinTable[ang] * y + kSinTable[(ang + 0x100) & 0x3FF] * v.x) / 1024;
    r.y = (kSinTable[(ang + 0x100) & 0x3FF] * y - kSinTable[ang] * v.x) / 1024;
    return r;
}

short RankingCompareTime(RankingTime a, RankingTime b)
{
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

void RankingDraw(void)
{
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(0x46, 8);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == 0xFF) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].x, kNameEntryGlyphPos[0].y);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].x, kNameEntryGlyphPos[gRankingOwnIndex + 1].y);
        }
    }
    RankingDrawBackground();
}

short RankingCompareResult(short x, short y, RankingTime a, RankingTime b)
{
    if (x != y) {
        return x - y;
    }
    if (a.minutes != b.minutes) {
        return b.minutes - a.minutes;
    }
    if (a.seconds != b.seconds) {
        return b.seconds - a.seconds;
    }
    if (a.frames != b.frames) {
        return b.frames - a.frames;
    }
    return 0;
}

void SpriteInit(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h)
{
    SetSprt(p);
    SetShadeTex(p, 0);
    p->r0 = 0x80;
    p->g0 = 0x80;
    p->b0 = 0x80;
    p->x0 = x;
    p->y0 = y;
    p->u0 = u;
    p->v0 = v;
    p->clut = clut;
    p->w = w;
    p->h = h;
}

void TimLoadPacked(void *data, int cx, int cy, int x, int y)
{
    TimHeader *tim;
    TimBlock *blk;
    RECT r;
    short w;
    short h;
    short iw;
    short ih;
    int sz;

    tim = DataUnpack(data, 0);
    if (tim->flags & 8) {
        data = tim + 1;
        w = tim->w;
        h = tim->h;
        r.x = cx;
        r.y = cy;
        r.w = w;
        r.h = h;
        LoadImage(&r, data);
        DrawSync(0);
        sz = (w * 2) * h;
        blk = (TimBlock *)((char *)data + sz);
        iw = blk->w;
        ih = blk->h;
        r.x = x;
        r.y = y;
        r.w = iw;
        r.h = ih;
        data = blk + 1;
        LoadImage(&r, data);
    } else {
        iw = tim->w;
        ih = tim->h;
        r.x = x;
        r.y = y;
        r.w = iw;
        r.h = ih;
        LoadImage(&r, tim + 1);
    }
    DrawSync(0);
    DataUnpackFree(tim);
}
