#include "common.h"
#include "psyq/libgpu.h"
#include "game/collision.h"
#include "game/player.h"
#include "game/sound.h"

u16 gPlayerInputHeld;

short gPlayerClutX;
short gPlayerClutY;
short gHookClutX;
short gHookClutY;

/* case 1 sets unk6C before unk0 (statement order found with decomp-permuter). */
void PlayerKnockOut(Player *o, short a1, short a2) {
    switch (a1 & 0xFF) {
    case 0:
        if ((o->flags & 0x8000) && o->hitCooldown == 0 && o->doorTimer == 0 && o->deathTimer == 0) {
            if (a1 & 0x8000) {
                o->vx = a2;
            } else {
                o->vx = -a2;
            }
            o->vy = -0x400;
            o->hitCooldown = 0x3C;
            o->ropeState |= 0x80;
            if (o->stunTimer == 0) {
                o->stunTimer = 0x78;
                o->stunKind = 0;
                SoundPlaySe(0xC);
            }
        } else {
            o->hitCooldown = 2;
        }
        break;
    case 1:
        if ((o->flags & 0x8000) && o->hitCooldown == 0 && o->doorTimer == 0 && o->deathTimer == 0) {
            if (a1 & 0x8000) {
                o->vx = a2;
            } else {
                o->vx = -a2;
            }
            o->vy = -0x400;
            o->hitCooldown = 0x3C;
            o->ropeState |= 0x80;
            o->flags = (o->flags & 0xFFFE) | ((a1 & 0x8000) == 0);
            if (o->stunTimer == 0) {
                o->stunTimer = 0x78;
                o->stunKind = 1;
                SoundPlaySe(0xC);
            }
        } else {
            o->hitCooldown = 2;
        }
        break;
    }
}

void PlayerInit(Player *o) {
    short i;
    short j;

    o->flags = -0x8000;
    o->x = 0x8000;
    o->halfWidth = 7;
    o->halfHeight = 0xB;
    o->inputHeld = -1;
    o->inputPressed = -1;
    o->loadedArmFrame = -1;
    o->loadedBodyFrame = -1;
    o->y = 0;
    o->footSink = 0;
    o->vy = 0;
    o->vx = 0;
    o->prevVy = 0;
    o->prevVx = 0;
    o->boxOffsetY = 0;
    o->bodyFrame = 0;
    o->animTimer = 0;
    o->crouchTimer = 0;
    o->slopeStickTimer = 0;
    o->slopeStickBits = 0;
    o->walkDelay = 0;
    o->crouchPull = 0;
    o->ledgeTimer = 0;
    o->ropePullX = 0;
    o->ropePullY = 0;
    o->airSpeedLimit = 0x1E0;
    o->doorTimer = 0;
    o->deathTimer = 0;
    o->deathMode = 0;
    o->deathAnimStep = 0;
    o->hitCooldown = 0;
    o->stunTimer = 0;
    o->stunKind = 0;
    o->tumbleDirection = 0;
    o->depthOffset = 0;
    for (i = 0; i < 2; i++) {
        SetPolyFT4(&o->armPolys[i]);
        SetPolyFT4(&o->bodyPolys[i]);
        SetShadeTex(&o->armPolys[i], 1);
        SetShadeTex(&o->bodyPolys[i], 1);
        SetSemiTrans(&o->armPolys[i], 0);
        SetSemiTrans(&o->bodyPolys[i], 0);
        o->bodyPolys[i].clut = o->armPolys[i].clut = GetClut(gPlayerClutX, gPlayerClutY);
        o->bodyPolys[i].tpage = o->armPolys[i].tpage = GetTPage(1, 0, 0x180, 0x100);
        SetDrawMode(&o->lureDrawModes[i], 0, 0, GetTPage(0, 0, 0x180, 0x100), 0);
        SetSprt(&o->lureBodySprites[i]);
        SetSprt(&o->lureHookSprites[i]);
        SetShadeTex(&o->lureBodySprites[i], 1);
        SetShadeTex(&o->lureHookSprites[i], 1);
        SetSemiTrans(&o->lureBodySprites[i], 0);
        SetSemiTrans(&o->lureHookSprites[i], 0);
        o->lureBodySprites[i].clut = o->lureHookSprites[i].clut = GetClut(gHookClutX, gHookClutY);
        for (j = 0; j < 24; j++) {
            ((P_TAG *)&o->ropeLines[i][j])->len = 3;
            ((P_TAG *)&o->ropeLines[i][j])->code = 0x40;
        }
    }
}

int PlayerLeaveLadder(Player *o, int a1) {
    int s10;
    int s4;
    int s8;
    int r;

    if (MapIsBoxBlocked16x32((short)(o->x >> 8), (short)(o->y >> 8))) {
        return 0;
    }
    s10 = o->vy;
    s4 = o->x;
    s8 = o->y;
    o->vy = 0x100;
    r = CollideMove16x32(o);
    o->x = s4;
    o->y = s8;
    o->vy = s10;
    if (r & 1) {
        return 0;
    }
    if (!(r & 0x8000)) {
        if (gPlayerInputHeld & 1) {
            o->y = a1;
            return 0;
        }
        o->flags &= ~0x2002;
        if (o->stunTimer) {
            o->crouchTimer = 6;
            o->crouchPull = 0;
            o->animTimer = 8;
            o->slopeStickTimer = 0;
            return -1;
        }
    } else {
        o->flags = (o->flags & ~0x2000) | 2;
    }
    o->walkDelay = 0;
    o->vy = 0;
    o->vx = 0;
    if (gPlayerInputHeld & 8) {
        o->vx = -0x100;
        o->flags |= 1;
    }
    if (gPlayerInputHeld & 2) {
        o->vx = 0x100;
        o->flags &= ~1;
    }
    o->crouchTimer = 6;
    o->crouchPull = 0;
    o->animTimer = 8;
    o->slopeStickTimer = 0;
    return -1;
}
