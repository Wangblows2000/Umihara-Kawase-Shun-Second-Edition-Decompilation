/* State changes of the player: hit by an enemy, reset at the start of a stage, stepping off a ladder. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/collision.h"
#include "game/player.h"
#include "game/sound.h"

/* Defined here: reached through $gp */
u16 gPlayerInputHeld;
short gPlayerClutX;
short gPlayerClutY;
short gHookClutX;
short gHookClutY;

/* Throws the player up and sideways and stuns him, unless he is dying, in a door or still protected from the
   last hit. hit: PLAYER_HIT_DAZE or PLAYER_HIT_PANIC (this one also turns him to the side to which he flies),
   with PLAYER_HIT_FROM_LEFT he flies to the right; speed: sideways speed. */
void PlayerKnockOut(Player *o, short hit, short speed) {
    switch (hit & 0xFF) {
    case PLAYER_HIT_DAZE:
        if ((o->flags & PLAYER_ACTIVE) && o->hitCooldown == 0 && o->doorTimer == 0 && o->deathTimer == 0) {
            if (hit & PLAYER_HIT_FROM_LEFT) {
                o->vx = speed;
            } else {
                o->vx = -speed;
            }
            o->vy = -PLAYER_JUMP_SPEED;
            o->hitCooldown = PLAYER_HIT_COOLDOWN;
            o->ropeState |= ROPE_LET_GO;
            if (o->stunTimer == 0) {
                o->stunTimer = PLAYER_STUN_FRAMES;
                o->stunKind = PLAYER_HIT_DAZE;
                SoundPlaySe(SE_STUN);
            }
        } else {
            o->hitCooldown = 2;
        }
        break;
    case PLAYER_HIT_PANIC:
        if ((o->flags & PLAYER_ACTIVE) && o->hitCooldown == 0 && o->doorTimer == 0 && o->deathTimer == 0) {
            if (hit & PLAYER_HIT_FROM_LEFT) {
                o->vx = speed;
            } else {
                o->vx = -speed;
            }
            o->vy = -PLAYER_JUMP_SPEED;
            o->hitCooldown = PLAYER_HIT_COOLDOWN;
            o->ropeState |= ROPE_LET_GO;
            o->flags = (o->flags & (u16)~PLAYER_FACING_LEFT) | ((hit & PLAYER_HIT_FROM_LEFT) == 0);
            if (o->stunTimer == 0) {
                o->stunTimer = PLAYER_STUN_FRAMES;
                o->stunKind = PLAYER_HIT_PANIC;
                SoundPlaySe(SE_STUN);
            }
        } else {
            o->hitCooldown = 2;
        }
        break;
    }
}

/* Resets the movement, stun, death and door state and builds the packets of the player, the lure and the line.
   The line itself is reset by RopeInit. */
void PlayerInit(Player *o) {
    short i;
    short j;

    o->flags = PLAYER_ACTIVE;
    o->x = 0x80 << 8;
    o->halfWidth = 7;
    o->halfHeight = 11;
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
    o->bodyFrame = PLAYER_FRAME_WALK;
    o->animTimer = 0;
    o->crouchTimer = 0;
    o->slopeStickTimer = 0;
    o->slopeStickBits = 0;
    o->walkDelay = 0;
    o->crouchPull = 0;
    o->ledgeTimer = 0;
    o->ropePullX = 0;
    o->ropePullY = 0;
    o->airSpeedLimit = PLAYER_RUN_SPEED;
    o->doorTimer = 0;
    o->deathTimer = 0;
    o->deathMode = DEATH_MODE_FALL_OVER;
    o->deathAnimStep = 0;
    o->hitCooldown = 0;
    o->stunTimer = 0;
    o->stunKind = PLAYER_HIT_DAZE;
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
        for (j = 0; j < ROPE_LINE_MAX; j++) {
            setLineF2(&o->ropeLines[i][j]);
        }
    }
}

/* Lets the player step or drop off the ladder. oldY: y before the climb step of this frame, restored when UP is
   held and there is no floor below. Returns -1 when he left the ladder, 0 when he stays on it. */
int PlayerLeaveLadder(Player *o, int oldY) {
    int savedVy;
    int savedX;
    int savedY;
    int hit;

    if (MapIsBoxBlocked16x32((short)(o->x >> 8), (short)(o->y >> 8))) {
        return 0;
    }
    /* look for a floor one pixel below */
    savedVy = o->vy;
    savedX = o->x;
    savedY = o->y;
    o->vy = 0x100;
    hit = CollideMove16x32(o);
    o->x = savedX;
    o->y = savedY;
    o->vy = savedVy;
    if (hit & HIT_STUCK) {
        return 0;
    }
    if (!(hit & HIT_FLOOR)) {
        if (gPlayerInputHeld & PLAYER_INPUT_UP) {
            o->y = oldY;
            return 0;
        }
        o->flags &= ~(PLAYER_ON_LADDER | PLAYER_ON_GROUND);
        if (o->stunTimer) {
            o->crouchTimer = 6;
            o->crouchPull = 0;
            o->animTimer = 8;
            o->slopeStickTimer = 0;
            return -1;
        }
    } else {
        o->flags = (o->flags & ~PLAYER_ON_LADDER) | PLAYER_ON_GROUND;
    }
    o->walkDelay = 0;
    o->vy = 0;
    o->vx = 0;
    if (gPlayerInputHeld & PLAYER_INPUT_LEFT) {
        o->vx = -0x100;
        o->flags |= PLAYER_FACING_LEFT;
    }
    if (gPlayerInputHeld & PLAYER_INPUT_RIGHT) {
        o->vx = 0x100;
        o->flags &= ~PLAYER_FACING_LEFT;
    }
    o->crouchTimer = 6;
    o->crouchPull = 0;
    o->animTimer = 8;
    o->slopeStickTimer = 0;
    return -1;
}
