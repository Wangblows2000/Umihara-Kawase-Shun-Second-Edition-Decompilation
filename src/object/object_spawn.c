/* Objects: creation and removal, the random appearance of the enemies of a stage,
   behaviour on the line and while caught, loading of the sprite files, draw callbacks. */
#include "common.h"
#include "game/enemy.h"
#include "game/file.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

/* Defined here: reached through $gp */
int gEnemyFileName;
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapWidth;
short gMapHeight;
char gEnemyFileIndex;
short gSpritePacketPos;
short gEnemySpawnWait;
short gBossDefeated;
short gEnemyLoad;

short MathAtan2(short x, short y);
short MathLength2D(short x, short y);

/* Returns the number of a free slot of gObjects, OBJECT_MAX when there is none. */
static inline short ObjectFindFreeSlot(void) {
    short i;

    for (i = 0; i < OBJECT_MAX; i++) {
        if (!(gObjects[i].flags & OBJ_ACTIVE)) {
            break;
        }
    }
    return i;
}

/* The inline functions below repeat functions of object_common.c. */

/* Sets an object up from the definition of its type: the same as ObjectInitFromDef */
static inline void ObjectInitFromDefInline(Object *o, short type) {
    ObjectDef *def = &gObjectDefs[type];

    o->vy = 0;
    o->vx = 0;
    o->halfWidth = def->halfWidth;
    o->halfHeight = def->halfHeight;
    o->boxOffsetY = def->boxOffsetY;
    o->animFrame = 0;
    o->type = type;
    o->def = def;
    o->hookState = 0;
    o->state = o->timer = o->work30 = o->work32 = 0;
}

/* Adds a new enemy to gEnemyLoad: the same as EnemyLoadAdd */
static inline void EnemyLoadAddInline(Object *o) {
    short i;

    for (i = 0; i < STAGE_ENEMY_TYPE_COUNT; i++) {
        if (gStageDefs[gStageIndex].enemyTypes[i] == o->type) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

/* The same for a type */
static inline void EnemyLoadAddTypeInline(short type) {
    short i;

    for (i = 0; i < STAGE_ENEMY_TYPE_COUNT; i++) {
        if (gStageDefs[gStageIndex].enemyTypes[i] == type) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

/* updateCaught of all types: the object swings over the player into the backpack while
   Player.catchProgress runs down from 0x200; then it gives its points or lives and ends. */
void ObjectUpdateCaught(Object *o, Player *player) {
    short step;
    short angle;
    int offsetY;
    int y;

    step = o->def->pullBonus + 8;
    if (step <= 0) {
        step = 1;
    }
    if (step > 0x10) {
        step = 0x10;
    }
    player->catchProgress -= step;
    if (player->catchProgress > 0) {
        angle = player->catchProgress & 0xFF0;
        if (angle >= ANGLE_HALF) {
            angle = ANGLE_HALF;
        }
        /* over the arms, from 12 pixels before to 12 pixels behind them, 32 pixels high */
        if (player->flags & PLAYER_FACING_LEFT) {
            o->x = (player->armX << 8) - ANGLE_VECTOR_Y(angle) * 3;
        } else {
            o->x = (player->armX << 8) + ANGLE_VECTOR_Y(angle) * 3;
        }
        y = player->armY << 8;
        offsetY = kSinTable[angle & 0x3F0] * 8 + 4;
        o->y = y - offsetY;
    } else {
        player->catchProgress = 0;
        if (o->def->score >= 0) {
            PlayerAddScore(&gPlayer, o->def->score);
        } else {
            PlayerAddLives(&gPlayer, -o->def->score);
            gStageRunFlags |= STAGE_RUN_LIFE_TAKEN;
        }
        o->flags = 0;
    }
}

/* Accelerates a hooked object along the line by its tension; then speed limit, friction
   and gravity. Returns the tension: line length - rest length + pullBonus of the type. */
short ObjectPullByRope(Object *o, Player *player) {
    short tension;
    short pull;
    short angle;
    short dx;
    short dy;
    RopeNode *node;

    tension = player->ropeLength - player->ropeRestLength + o->def->pullBonus;
    pull = tension;
    if (pull < 0) {
        pull = 0;
    }
    if (pull > 0x36) {
        pull = 0x36;
    }
    pull >>= 1;
    /* direction of the first segment; without a bend it starts at the hook end of the lure */
    if (player->ropeNodeCount == 1) {
        node = &player->ropeNodes[0];
    } else {
        node = &player->ropeNodes[1];
    }
    angle = MathAtan2(node[1].x - node[0].x, node[1].y - node[0].y);
    dx = kSinTable[angle] * pull / 64;
    dy = ANGLE_VECTOR_Y(angle) * pull / 64;
    o->vx += dx;
    o->vy += dy;
    ObjectClampVelocity(o);
    ObjectApplyFloorFriction(o);
    o->vy += OBJECT_GRAVITY;
    if (o->vy > OBJECT_MAX_SPEED) {
        o->vy = OBJECT_MAX_SPEED;
    }
    return tension;
}

/* Moves a hooked object and sets how much it pulls the player (hookPullScale): the
   further it moved under the tension `pull`, the less. */
void ObjectMoveHooked(Object *o, Player *player, short pull) {
    int oldX;
    int oldY;
    int hit;
    short distance;
    short scale;

    oldX = o->x;
    oldY = o->y;
    hit = o->def->move(o);
    if (hit & HIT_STUCK) {
        ObjectKill(o);
        gPlayer.ropeState &= ~(ROPE_HOOKED | ROPE_FLYING);
        return;
    }
    if ((hit & HIT_FLOOR) && o->vy >= 0) {
        o->vy = OBJECT_GRAVITY;
        o->flags |= OBJ_ON_GROUND;
        o->y = (o->y & ~0xFF) | 0xC0;
    } else {
        o->flags &= ~OBJ_ON_GROUND;
    }
    if ((hit & HIT_CEILING) && o->vy < 0) {
        o->vy = 0;
    }
    if (hit & HIT_WALLS) {
        o->vx = 0;
    }
    distance = MathLength2D(o->x - oldX, o->y - oldY);
    if (distance >= PIXELS(16)) {
        distance = PIXELS(16);
    }
    if (pull < 0) {
        pull = 0;
    }
    if (pull > 0x40) {
        pull = 0x40;
    }
    scale = 0x800 - (distance >> 7) * (pull >> 1);
    if (scale < 0) {
        scale = 0;
    }
    player->hookPullScale = scale;
}

/* Creates the object of a map marker; x, y: map pixels. Its type gets marked as
   needed, so that the sprites are loaded. Parameters in the old style: see object.h. */
void ObjectSpawnFromMap(x, y, facingLeft, type)
    short x;
    short y;
    short facingLeft;
    short type;
{
    short i;
    Object *o;
    ObjectDef *def;

    if (type >= OBJECT_DEF_COUNT) {
        return;
    }
    {
        short *loadFlags = &gObjectDefs[type].loadFlags;

        if (!(*loadFlags & OBJ_DEF_NEEDED)) {
            *loadFlags = OBJ_DEF_NEEDED;
        }
    }
    i = ObjectFindFreeSlot();
    if (i >= OBJECT_MAX) {
        return;
    }
    o = &gObjects[i];
    def = &gObjectDefs[type];
    ObjectInitFromDefInline(o, type);
    o->flags = (def->initFlags | (facingLeft ? OBJ_FACING_LEFT : 0)) & ~OBJ_ACTIVE;
    o->x = x << 8;
    o->y = y << 8;
    if ((short)def->init(o, SPAWN_FROM_MAP)) {
        return;
    }
    o->flags |= OBJ_ACTIVE;
    o->pixelX = (o->x >> 8) - (o->flags & OBJ_FACING_LEFT);
    o->pixelY = o->y >> 8;
    EnemyLoadAddInline(o);
}

/* Body of ObjectSpawn and ObjectSpawnChild. */
static inline Object *ObjectSpawnInline(int x, int y, short type, short flags, short from) {
    short i;
    Object *o;
    ObjectDef *def;

    if (type >= OBJECT_DEF_COUNT) {
        return NULL;
    }
    def = &gObjectDefs[type];
    i = ObjectFindFreeSlot();
    if (i >= OBJECT_MAX) {
        return NULL;
    }
    o = &gObjects[i];
    ObjectInitFromDefInline(o, type);
    o->flags = (flags | def->initFlags) & ~OBJ_ACTIVE;
    o->x = x;
    o->y = y;
    if ((short)def->init(o, from)) {
        return NULL;
    }
    o->flags |= OBJ_ACTIVE;
    o->pixelX = (o->x >> 8) - (o->flags & OBJ_FACING_LEFT);
    o->pixelY = o->y >> 8;
    EnemyLoadAddInline(o);
    return o;
}

/* Creates an object at x, y (24.8). flags: OBJ_* added to those of the type; from:
   SPAWN_*, passed to the init callback. Returns NULL when all slots are in use or init refuses. */
Object *ObjectSpawn(int x, int y, short type, short flags, short from) {
    return ObjectSpawnInline(x, y, type, flags, from);
}

/* ObjectSpawn with SPAWN_CHILD: an object throws out another one.
   Parameters in the old style: see object.h. */
Object *ObjectSpawnChild(x, y, type, flags)
    int x;
    int y;
    short type;
    short flags;
{
    return ObjectSpawnInline(x, y, type, flags, SPAWN_CHILD);
}

/* Creates a puff of smoke at x, y that turns into an object of the type in bits 0-7
   (0: nothing appears). Bit 15: it appears also when the player is next to it (PuffUpdate).
   Returns the puff, or NULL when all slots are in use or the type refuses the place. */
Object *ObjectSpawnInPuff(int x, int y, short typeAndFlag) {
    short i;
    short type;
    Object *o;
    ObjectDef *def;

    type = typeAndFlag & 0xFF;
    if (type >= OBJECT_DEF_COUNT) {
        return NULL;
    }
    def = &gObjectDefs[type];
    i = ObjectFindFreeSlot();
    if (i >= OBJECT_MAX) {
        return NULL;
    }
    o = &gObjects[i];
    ObjectInitFromDefInline(o, type);
    o->flags = def->initFlags & ~OBJ_ACTIVE;
    o->x = x;
    o->y = y;
    if ((short)def->init(o, SPAWN_IN_PUFF)) {
        return NULL;
    }
    o->type = OBJ_TYPE_PUFF;
    o->def = &gObjectDefs[OBJ_TYPE_PUFF];
    if (type) {
        o->work32 = o->flags | OBJ_ACTIVE;
    } else {
        o->work32 = 0;
    }
    o->work30 = typeAndFlag;
    o->flags = OBJ_ACTIVE | OBJ_NO_TOUCH | OBJ_NO_HOOK;
    o->pixelX = o->x >> 8;
    o->pixelY = o->y >> 8;
    EnemyLoadAddTypeInline(type);
    return o;
}

/* Looks for a place for an enemy: starts 128 pixels from the player in the given
   direction and goes down up to 10 tiles to two open tiles on a floor. The place must
   be more than 48 pixels from the player in x or y. Returns 1 and the place in *spotX, *spotY, else 0. */
short ObjectFindSpawnSpot(short angle, int *spotX, int *spotY) {
    Player *player;
    int x;
    int y;
    short tileX;
    short tileY;
    short i;
    short cell;
    u16 index;
    u16 width;
    u16 count;
    u8 *shapes;
    u8 *attrs;
    int px;
    int py;

    player = &gPlayer;
    y = (player->y + kSinTable[(angle + ANGLE_QUARTER) & ANGLE_MASK] * 32 + PIXELS(4)) >> 11;
    x = (player->x + kSinTable[angle & ANGLE_MASK] * 32 + PIXELS(4)) >> 11;
    tileX = x;
    tileY = y;
    /* the casts of gMapWidth and gMapHeight are needed for the code of the original */
    if ((u16)tileX < (u16)gMapWidth) {
        count = (u16)gMapWidth * (u16)gMapHeight;
        index = tileX + (u16)tileY * (u16)gMapWidth;
        width = (u16)gMapWidth;
        shapes = gMapShapes;
        attrs = gMapAttrs;
        for (i = 0; i < 10; i++) {
            if (index < count) {
                cell = index;
                if (!shapes[cell] && !attrs[cell] && !shapes[cell + 1] && !attrs[cell + 1]
                    && shapes[cell + (short)width] && shapes[cell + (short)width + 1]) {
                    break;
                }
            }
            index += width;
            tileY++;
        }
        if (i < 10) {
            px = tileX << 11;
            py = tileY << 11;
            if (!WITHIN(player->x - px, PIXELS(48)) || !WITHIN(player->y - py, PIXELS(48))) {
                *spotX = px;
                *spotY = py;
                return 1;
            }
        }
    }
    return 0;
}

/* Lets the enemies of the stage appear again and again: a type gets a new one near the
   player while a slow noise + gEnemyLoad is below its limit in StageDef.spawnLimits. */
void EnemySpawnUpdate(void) {
    short noiseParams[8] = { 400, 500, 300, 100, 128, 300, 200, 150 };
    short i;
    int x;
    int y;
    u8 *types;
    u8 *limits;

    if (gEnemySpawnWait) {
        gEnemySpawnWait--;
        return;
    }
    types = gStageDefs[gStageIndex].enemyTypes;
    limits = gStageDefs[gStageIndex].spawnLimits;
    for (i = 0; i < STAGE_ENEMY_TYPE_COUNT; i++) {
        if (types[i]) {
            if ((short)(MathNestedSine(gStageFrameCount + (i << 10) + 200, noiseParams)
                    + (short)(gEnemyLoad + 0x80)) < limits[i]) {
                if (ObjectFindSpawnSpot(MathNestedSine(gStageFrameCount, noiseParams) << 2, &x, &y)) {
                    if (ObjectSpawnInPuff(x, y, types[i])) {
                        gEnemySpawnWait = 60;
                        SoundPlaySe(SE_PUFF);
                    }
                }
            }
        }
    }
}

/* Marks a type as used in this stage, so that ObjectLoadGraphics loads its sprites. */
void ObjectDefMarkNeeded(short type) {
    ObjectDef *def = &gObjectDefs[type];

    if (!(def->loadFlags & OBJ_DEF_NEEDED)) {
        def->loadFlags = OBJ_DEF_NEEDED;
    }
}

void EnemySpawnReset(void) {
    gEnemySpawnWait = 0;
    gEnemyLoad = 0;
}

/* Takes the weight of an object that ends out of gEnemyLoad. */
void EnemyLoadRemove(Object *o) {
    short i;

    for (i = 0; i < STAGE_ENEMY_TYPE_COUNT; i++) {
        if (o->type == gStageDefs[gStageIndex].enemyTypes[i]) {
            gEnemyLoad -= gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

/* Start of a stage: no objects, no type needed. */
void ObjectSystemInit(void) {
    short i;

    for (i = 0; i < OBJECT_DEF_COUNT; i++) {
        gObjectDefs[i].loadFlags = 0;
        gObjectDefs[i].spriteBase = 0;
    }
    for (i = 0; i < OBJECT_MAX; i++) {
        gObjects[i].flags = 0;
    }
    gBossDefeated = 0;
    PerchResetPoints();
}

/* Loads sprite set `index` unless bases[] has its first sprite already (-1 = not loaded);
   returns that sprite. Not called: ObjectLoadGraphics has a copy of it. */
short ObjectLoadSpriteFile(short *bases, short index) {
    void *file;

    if (index != 0 && bases[index] == -1) {
        gEnemyFileIndex = index;
        file = FileLoad((char *)&gEnemyFileName, 0);
        bases[index] = SpriteSetLoad(file);
        FileRelease(file);
    }
    EnemySpawnReset();
    return bases[index];
}

/* SpriteDrawPinched without scaling */
void SpriteDrawTaperedFullSize(void *ot, short x, short y, short flags, SpriteDef *sprite, short pinch) {
    SpriteDrawPinched(ot, x, y, flags, sprite, pinch, SPRITE_SCALE_ONE);
}

/* Sound for an object that gets stunned; none for types without stun stars. */
void ObjectPlayStunSound(Object *o) {
    if (!(o->flags & OBJ_NO_CATCH) && (u16)o->def->stunStarY > OBJ_STARS_NORMAL_PICTURE) {
        SoundPlaySe(SE_STUN);
    }
}

void ObjectDrawOt20(Object *o) {
    ObjectDraw(o, 0x20);
}

void ObjectDrawOt21(Object *o) {
    ObjectDraw(o, 0x21);
}

void ObjectDrawOt22(Object *o) {
    ObjectDraw(o, 0x22);
}

void ObjectDrawPlainOt20(Object *o) {
    ObjectDrawUnmirrored(o, 0x20);
}

void ObjectDrawPlainOt21(Object *o) {
    ObjectDrawUnmirrored(o, 0x21);
}

void ObjectDrawPlainOt22(Object *o) {
    ObjectDrawUnmirrored(o, 0x22);
}

/* Draws all objects, and the stars over the player while he is stunned. */
void ObjectDrawAll(void) {
    short i;

    gSpritePacketPos = 0;
    i = gPlayer.stunTimer;
    if (i) {
        if (gPlayer.stunKind) {
            i += 0x100;
        }
        ObjectDrawStunStars((Object *)&gPlayer, -0x18, i);
    }
    for (i = 0; i < OBJECT_MAX; i++) {
        if (gObjects[i].flags & OBJ_ACTIVE) {
            gObjects[i].def->draw(&gObjects[i]);
        }
    }
}

/* Frees the slot of an object. The line is meant to let go of it, but the test never matches (see
   ROPE_TARGET_OBJECT). Not called: ObjectUpdateAll has a copy of it. */
void ObjectRemove(Object *o) {
    if ((gPlayer.hookTarget & 0xF000) == ROPE_TARGET_OBJECT && o == &gObjects[gPlayer.hookTarget]) {
        gPlayer.ropeState &= ~(ROPE_HOOKED | ROPE_FLYING);
    }
    if (o->hookState) {
        SoundPlaySe(SE_STUN_STOP);
    }
    o->flags = 0;
    EnemyLoadRemove(o);
}
