#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/input.h"
#include "game/main.h"
#include "game/ranking.h"
#include "game/util.h"

short gDrawBufferIndex;
short gExitPictureStripHeight;
short gExitCaptionLayerHeight;
short gExitCaptionHeight;
short gExitPictureWidth;
short gExitPictureHeight;
short gExitCaptionWidth;

u_int gPadRaw;

void ExitPictureLoad(short i)
{
    int *arc;
    Tim8 *tim;
    RECT r;

    arc = FileLoad(kExitPictures[i].fileName, 0);
    tim = (Tim8 *)DataUnpack((char *)arc + arc[0], 0);
    gExitPictureWidth = tim->imageW;
    gExitPictureHeight = tim->imageH;
    r.x = 0;
    r.y = 0x1F2;
    r.w = 0x100;
    r.h = 1;
    LoadImage(&r, tim->clut);
    r.x = 0x280;
    r.y = 0;
    r.w = gExitPictureWidth;
    r.h = gExitPictureHeight;
    LoadImage(&r, tim->pixels);
    DrawSync(0);
    DataUnpackFree(tim);
    tim = (Tim8 *)DataUnpack((char *)arc + arc[1], 0);
    gExitCaptionWidth = tim->imageW;
    gExitCaptionHeight = tim->imageH;
    r.x = 0;
    r.y = 0x1F3;
    r.w = 0x100;
    r.h = 1;
    LoadImage(&r, tim->clut);
    r.x = 0x340;
    r.y = 0;
    r.w = gExitCaptionWidth;
    r.h = gExitCaptionHeight;
    LoadImage(&r, tim->pixels);
    DrawSync(0);
    DataUnpackFree(tim);
    FileRelease(arc);
}

/* gExitPictureStripHeight/gExitCaptionLayerHeight are two scalar shorts, not an
 * array: a scalar fixed-address load may be scheduled across the sp/sp2
 * struct stores, an array element may not. Odd spot: spd test form
 * `pad & ((pad & 0x4000) | 0x1000)` (orig andi/ori/and). */

int ExitPictureShow(int idx)
{
    DR_MODE dm[2][4];
    SPRT sp[2][4];
    DR_MODE dm2[2][2];
    SPRT sp2[2][2];
    int i;
    int j;
    int spd;
    int t;
    int scroll;
    int wait;
    unsigned int pad;
    unsigned int trg;

    ScreenClear();
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    gDrawBufferIndex = 0;
    ExitPictureLoad(idx);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            SetDrawMode(&dm[i][j], 0, 0, kExitPictureStrips[0][j], 0);
            sp[i][j].tag = 0x04000000;
            sp[i][j].code = 0x65;
            sp[i][j].clut = 0x7C80;
            (&sp[i][j])->x0 = kExitPictureStrips[1][j];
            (&sp[i][j])->y0 = 0;
            (&sp[i][j])->u0 = 0;
            (&sp[i][j])->v0 = 0;
            gExitPictureStripHeight = gExitPictureHeight - kExitPictureStrips[2][j];
            if (gExitPictureStripHeight >= 0x100) {
                gExitPictureStripHeight = 0x100;
            }
            if (gExitPictureStripHeight < 0) {
                gExitPictureStripHeight = 0;
            }
            sp[i][j].w = kExitPictureStrips[3][j];
            sp[i][j].h = gExitPictureStripHeight;
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            gExitCaptionLayerHeight = gExitCaptionHeight >> 1;
            SetDrawMode(&dm2[i][j], 0, 0, kExitPictureCaptionTPages[j], 0);
            sp2[i][j].tag = 0x04000000;
            sp2[i][j].code = 0x67;
            sp2[i][j].clut = 0x7CC0;
            (&sp2[i][j])->x0 = 0x138 - gExitCaptionWidth * 2;
            (&sp2[i][j])->y0 = 0xD8 - gExitCaptionLayerHeight;
            (&sp2[i][j])->u0 = 0;
            (&sp2[i][j])->v0 = j != 0 ? gExitCaptionLayerHeight : 0;
            (&sp2[i][j])->w = gExitCaptionWidth * 2;
            (&sp2[i][j])->h = gExitCaptionLayerHeight;
        }
    }
    SetDispMask(1);
    spd = kExitPictures[idx].scrollSpeed;
    wait = kExitPictures[idx].waitTime;
    t = 0x78;
    if (spd >= 0) {
        scroll = 0;
    } else {
        scroll = gExitPictureHeight - 0xE0;
    }
    pad = 0xFFFF;
    for (;;) {
        DrawSync(0);
        FrameFlipWait();
        gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
        ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
        trg = ((int)gPadRaw) & ~pad;
        pad = ((int)gPadRaw);
        if (trg & 0x8C0) {
            break;
        }
        if (spd != 0 && (pad & ((pad & 0x4000) | 0x1000))) {
            t = 0;
            wait |= -0x100;
        }
        wait--;
        if (wait == 0) {
            wait = 0x40;
        }
        if (wait >= 0) {
            if (t != 0) {
                t--;
            } else {
                scroll += spd;
            }
        } else {
            wait |= -0x100;
            if (pad & 0x1000) {
                scroll--;
            }
            if (pad & 0x4000) {
                scroll++;
            }
        }
        if (scroll < 0) {
            scroll = 0;
        }
        if (scroll >= gExitPictureHeight - 0xE0) {
            scroll = gExitPictureHeight - 0xE0;
        }
        if (wait < 0x41) {
            i = wait & 0x3F;
            if (wait & 0x20) {
                i = 0x40 - i;
            }
            i = i * 8 - 0x40;
            if (i < 0) {
                i = 0;
            }
            if (i >= 0x80) {
                i = 0x80;
            }
            *(int *)&sp2[gDrawBufferIndex][0].r0 = *(int *)&sp2[gDrawBufferIndex][1].r0 = 0x66000000 | (i << 16) | (i << 8) | i;
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &sp2[gDrawBufferIndex][0]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &dm2[gDrawBufferIndex][0]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &sp2[gDrawBufferIndex][1]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &dm2[gDrawBufferIndex][1]);
        }
        for (i = 0; i < 4; i++) {
            sp[gDrawBufferIndex][i].y0 = -scroll + kExitPictureStripY[i];
            if (sp[gDrawBufferIndex][i].y0 < 0xE0 && sp[gDrawBufferIndex][i].y0 + sp[gDrawBufferIndex][i].h >= 0) {
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &sp[gDrawBufferIndex][i]);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &dm[gDrawBufferIndex][i]);
            }
        }
    }
    DrawSync(0);
    SetDispMask(0);
    return 0;
}
