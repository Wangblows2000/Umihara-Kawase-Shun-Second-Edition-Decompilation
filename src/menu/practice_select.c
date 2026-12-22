#include "common.h"
#include "psyq/libgpu.h"
#include "game/input.h"
#include "game/main.h"
#include "game/menu.h"
#include "game/practice.h"
#include "game/sound.h"
#include "game/stage.h"
#include "game/util.h"

/* MDEC movie playback (PsyQ "movie" sample derived) */

char *gPanelDigitBitmaps;
unsigned char *gPanelPictures;

u_int gPadPressed;
u_int gPadHeld;
u_int gPadRaw;
u_int gPadHeldCopy;
short gPracticeField;
short gPracticeOpenMenu;
short gPracticeTransition;
short gDrawBufferIndex;
SPRT **gPracticeSprites;
char *gPanelTimData;
DR_MODE **gPracticeDrawModes;
Panel *gPracticePanels;

/* file-scope consts: emitted at the start of this TU's .rodata, before the
 * jump table of PracticeSelectUpdate (used by PracticeResetPanels / PracticeLoadGraphics) */

const PanelMaterialTable kPanelMaterials = {
    { { 0x100, 0x200, 0x10 }, { 0x100, 0x200, 0xC }, { 0x100, 0x200, 0xC },
      { 0x100, 0x200, 0xC }, { 0, 0, 0 } }
};
const char kPracticeFileName[] = "\\RENSYUU.BIN;1";

int PracticeSelectRun(short arg) {
    char a[0x180];
    char b[0x180];
    char *pa[2];
    char c[0x1400];
    char d[0x1400];
    char *pc[2];
    char e[0x3250];
    DRAWENV *draw;
    DRAWENV *draw2;
    short ret;

    SetDispMask(0);
    DrawSync(0);
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    draw = &gDrawEnvs[0];
    SetDefDrawEnv(draw, 0, 8, 0x140, 0xE0);
    draw2 = &gDrawEnvs[1];
    SetDefDrawEnv(draw2, 0, 0xF8, 0x140, 0xE0);
    draw->r0 = 0;
    draw->g0 = 100;
    draw->b0 = 0x80;
    draw2->r0 = 0;
    draw2->g0 = 100;
    draw2->b0 = 0x80;
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    pa[0] = a;
    pa[1] = b;
    gPracticeDrawModes = pa;
    pc[0] = c;
    pc[1] = d;
    gPracticeSprites = pc;
    gPracticePanels = e;
    gDrawBufferIndex = 0;
    PracticeResetPanels();
    PracticeLoadGraphics();
    gPracticeTransition = 0;
    if (arg == 0) {
        gPracticeOpenMenu = 0;
        PracticeResetPath();
    } else {
        gPracticeOpenMenu = 1;
    }
    SetDispMask(1);
    gPracticeTransition = 0;
    while ((ret = PracticeSelectUpdate()) == -2);
    DrawSync(0);
    DataUnpackFree(gPanelDigitBitmaps);
    DataUnpackFree(gPanelTimData);
    return ret;
}

short PracticeSelectUpdate(void) {
    short ret;
    int t;

    PracticeDrawFrame();
    gPadHeldCopy = ((int)gPadRaw);
    gPadPressed = ((int)gPadRaw) & ~((int)gPadHeld);
    gPadHeld = ((int)gPadRaw);
    if (((int)gPadPressed)) {
        PracticeMoveSelection((short)((int)gPadPressed));
    }
    t = ((int)gPadPressed) & 0x880;
    if ((t != 0) | (gPracticeOpenMenu != 0)) {
        if (t) {
            SoundPlaySe(0x14);
        }
        ret = MenuRunMode(3, PracticeDrawFrame);
        gPracticeOpenMenu = 0;
        switch (ret) {
        case -1:
        case 0:
            break;
        case 1:
            return gPracticeField;
        case 2:
            PracticeResetPanels();
            PracticeResetPath();
            break;
        case 3:
            break;
        case 4:
            return -1;
        }
    }
    if (((int)gPadPressed) & 0x40) {
        return -1;
    }
    return -2;
}

/* loop-invariant constants (-1, -2, &gStageDefs[id]) get hoisted out of the
 * second loop by our build; the original keeps them inside */
int PanelGetTextureSlot(short id) {
    short i;

    for (i = 0; i != 5; i++) {
        if (gPanelSlotFields[i] == id) {
            return i;
        }
    }
    for (i = 0; i != 5; i++) {
        if (gPanelSlotFields[i] == -1) {
            gPanelSlotFields[i] = id;
            if (id != -2) {
                PanelUploadTexture(i, gStageDefs[id].area, gStageDefs[id].fieldNumber);
            } else {
                PanelUploadTexture(i, 4, -2);
            }
            return i;
        }
    }
    return 0;
}

void PanelUploadTexture(idx, n, num)
short idx;
short n;
short num;
{
    RECT rect;
    unsigned char buf[0x1900];
    unsigned char *src;
    RECT *r;
    short i;
    short q;

    src = gPanelPictures + n * 0x1900;
    for (i = 0; i != 0x1900; i++) {
        buf[i] = *src++;
    }
    if (num != -2) {
        if (num < 10) {
            PanelDrawDigit(&buf[0x5BC], gPanelDigitBitmaps + num * 0x90);
        } else {
            q = num / 10;
            PanelDrawDigit(&buf[0x5AE], gPanelDigitBitmaps + q * 0x90);
            q = num % 10;
            PanelDrawDigit(&buf[0x5CA], gPanelDigitBitmaps + q * 0x90);
        }
    }
    rect.x = kPanelTextureSlots[idx].x + kPanelTextureSlots[idx].w / 2;
    rect.y = kPanelTextureSlots[idx].y + kPanelTextureSlots[idx].h;
    rect.w = 40;
    rect.h = 80;
    LoadImage(&rect, buf);
    DrawSync(0);
    rect.x = kPanelTextureSlots[idx].x + kPanelTextureSlots[idx].w / 2 + 40;
    src = gPanelPictures + n * 0x1900;
    rect.y = kPanelTextureSlots[idx].y + kPanelTextureSlots[idx].h;
    rect.w = 40;
    rect.h = 80;
    LoadImage(&rect, src);
    DrawSync(0);
}

void PanelProjectLitQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, Vec3s n, PanelMaterial l, POLY_FT4 *p);

short gPracticeLeftField;
short gPracticePathPos;

#define PN ((Panel *)gPracticePanels)

void PracticeDrawFieldTree(id)
short id;
{
    Vec3s xs;
    Vec3s ys;
    Vec3s zs;
    short x1, y1, z1;
    short x2, y2, z2;
    short sz;
    short s;
    short m;

    xs = kPanelExitOffsetX[0];
    ys = kPanelExitOffsetY[0];
    memset(&zs, 0, 6);
    sz = -60;
    x2 = y2 = z2 = 0;
    switch (gPracticeTransition & 0xF000) {
    case 0x1000:
        x1 = -100;
        y1 = (gPracticeTransition & 0xFF) * 150 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (gPracticeTransition & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x2000:
        x1 = (gPracticeTransition & 0xFF) * 120 / 32 - 100;
        y1 = (gPracticeTransition & 0xFF) * 75 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (gPracticeTransition & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x4000:
        x1 = -((gPracticeTransition & 0xFF) * 120) / 32 - 100;
        y1 = (gPracticeTransition & 0xFF) * 75 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (gPracticeTransition & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x8000:
        x1 = -100;
        y1 = -((gPracticeTransition & 0xFF) * 200) / 32;
        z1 = 200;
        if ((gPracticeTransition & 0xF00) == 0x400) {
            x2 = (gPracticeTransition & 0xFF) * 120 / 32 - 220;
            y2 = -((gPracticeTransition & 0xFF) * 75) / 32 + 75;
            z2 = 200;
        }
        if ((gPracticeTransition & 0xF00) == 0x100) {
            x2 = -100;
            y2 = -((gPracticeTransition & 0xFF) * 150) / 32 + 150;
            z2 = 200;
        }
        if ((gPracticeTransition & 0xF00) == 0x200) {
            x2 = -((gPracticeTransition & 0xFF) * 120) / 32 + 20;
            y2 = -((gPracticeTransition & 0xFF) * 75) / 32 + 75;
            z2 = 200;
        }
        break;
    default:
        x1 = -100;
        y1 = 0;
        z1 = 200;
        break;
    }
    s = kSinTable[PN[0].spinPhase] / 24;
    PN[0].spinPhase = (PN[0].spinPhase + 1) & 0x3FF;
    PN[0].angle = (PN[0].angle + s) & 0x3FF;
    PN[0].material.textureSlot = PanelGetTextureSlot(id);
    PanelDrawRotating(&PN[0], x1, y1, z1, sz * (gPracticeTransition & 0xFF) / 32 + 80);
    if (gPracticeTransition & 0xFF) {
        s = kSinTable[PN[4].spinPhase] / 24;
        PN[4].spinPhase = (PN[4].spinPhase + 1) & 0x3FF;
        PN[4].angle = (PN[4].angle + s) & 0x3FF;
        if ((gPracticeTransition & 0xF000) == 0x8000) {
            PN[4].material.textureSlot = PanelGetTextureSlot(gPracticeLeftField);
        } else {
            PN[4].material.textureSlot = PanelGetTextureSlot(gPracticePath[(gPracticePathPos - 1) & 0xFF]);
        }
        PanelDrawRotating(&PN[4], x2, y2, z2, sz + (short)((gPracticeTransition & 0xFF) * 60 / 32 + 80));
        gPracticeTransition--;
        return;
    }
    gPracticeTransition = 0;
    gPanelSlotFields[PN[4].material.textureSlot] = -1;
    m = -1;
    if ((gStageDefs[id].exits[1] != -1) & (((gStageDefs[id].clearedExits & 2) != 0))) {
        s = kSinTable[PN[1].spinPhase] / 24;
        PN[1].spinPhase = (PN[1].spinPhase + 1) & 0x3FF;
        PN[1].angle = (PN[1].angle + s) & 0x3FF;
        PN[1].material.textureSlot = PanelGetTextureSlot(gStageDefs[id].exits[1]);
        PanelDrawRotating(&PN[1], (short)(xs.x - 100), ys.x, (short)(zs.x + 200), sz + 80);
    }
    if ((gStageDefs[id].exits[0] != m) && (gStageDefs[id].clearedExits & 1)) {
        s = kSinTable[PN[2].spinPhase] / 24;
        PN[2].spinPhase = (PN[2].spinPhase + 1) & 0x3FF;
        PN[2].angle = (PN[2].angle + s) & 0x3FF;
        PN[2].material.textureSlot = PanelGetTextureSlot(gStageDefs[id].exits[0]);
        PanelDrawRotating(&PN[2], (short)(xs.y - 100), ys.y, (short)(zs.y + 200), sz + 80);
    }
    if ((gStageDefs[id].exits[2] != -1) & ((gStageDefs[id].clearedExits & 4) != 0)) {
        s = kSinTable[PN[3].spinPhase] / 24;
        PN[3].spinPhase = (PN[3].spinPhase + 1) & 0x3FF;
        PN[3].angle = (PN[3].angle + s) & 0x3FF;
        PN[3].material.textureSlot = PanelGetTextureSlot(gStageDefs[id].exits[2]);
        PanelDrawRotating(&PN[3], (short)(xs.z - 100), ys.z, (short)(zs.z + 200), sz + 80);
    }
}

void PanelDrawRotating(Panel *o, int x, int y, int z, short size) {
    Vec3s va, vb, vc, vd;
    Vec3s n;
    POLY_FT4 q;
    short bx, by, bz;
    int dz, dx;
    short flag;
    int i, j;
    POLY_FT4 *p;
    POLY_FT4 *p2;
    short u, w;
    short t, h;
    int d;

    n.x = -kSinTable[o->angle];
    n.y = 0;
    n.z = -kSinTable[(o->angle + 0x100) & 0x3FF];
    dx = kSinTable[(o->angle + 0x100) & 0x3FF] * size / 1024;
    dz = kSinTable[o->angle] * size / 2048;
    va.x = vc.x = x - dx;
    va.y = vb.y = y - size;
    va.z = vc.z = z - dz;
    vb.x = vd.x = va.x + dx * 2;
    vb.z = vd.z = va.z + dz * 2;
    vc.y = vd.y = va.y + size * 2;
    bx = va.x;
    by = va.y;
    bz = va.z;
    PanelProjectQuad(va, vb, vc, vd, &q);
    flag = 0;
    if ((q.x1 - q.x0) * (q.y3 - q.y0) - (q.x3 - q.x0) * (q.y1 - q.y0) < 0) {
        flag = -1;
    }
    for (i = 0; i != 4; i++) {
        for (j = 0; j != 4; j++) {
            p = &o->polys[gDrawBufferIndex][0][i * 4 + j];
            va.x = vc.x = bx + dx * (j << 1) / 4;
            va.y = vb.y = by + size * (i << 1) / 4;
            va.z = vc.z = bz + dz * (j << 1) / 4;
            vb.x = vd.x = bx + dx * (j * 2 + 2) / 4;
            vb.z = vd.z = bz + dz * (j * 2 + 2) / 4;
            vc.y = vd.y = by + size * ((i + 1) << 1) / 4;
            SetPolyFT4(p);
            p->tpage = GetTPage(1, 0, kPanelTextureSlots[o->material.textureSlot].x, kPanelTextureSlots[o->material.textureSlot].y);
            SetShadeTex(p, 0);
            PanelProjectLitQuad(va, vb, vc, vd, n, o->material, p);
            t = kSinTable[o->angle] / 512;
            if (flag) {
                u = kPanelTextureSlots[o->material.textureSlot].w + 0x50;
                t = -t;
            } else {
                u = kPanelTextureSlots[o->material.textureSlot].w;
            }
            w = kPanelTextureSlots[o->material.textureSlot].h;
            p->u0 = u + j * 20;
            p->v0 = w + i * 20;
            p->u1 = u + (j + 1) * 20 - 1;
            p->v1 = w + i * 20;
            p->u2 = u + j * 20;
            p->v2 = w + (i + 1) * 20 - 1;
            p->u3 = u + (j + 1) * 20 - 1;
            p->v3 = w + (i + 1) * 20 - 1;
            p2 = &o->polys[gDrawBufferIndex][1][i * 4 + j];
            *p2 = *p;
            h = t / 2;
            d = t - h;
            p->x0 += d;
            p->x1 += d;
            p->x2 += d;
            p->x3 += d;
            p2->x0 -= h;
            p2->x1 -= h;
            p2->x2 -= h;
            p2->x3 -= h;
            p2->clut = GetClut(0x300, 0x1FF);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], p);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], p2);
        }
    }
}
