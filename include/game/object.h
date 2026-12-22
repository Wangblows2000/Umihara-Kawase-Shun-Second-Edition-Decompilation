/* Objects: enemies, items, splashes and puffs. The table gObjectDefs gives the
   callbacks of each type (enemy.h). Sources: src/object/. */
#ifndef GAME_OBJECT_H
#define GAME_OBJECT_H

#include "psyq/libgpu.h"
#include "game/player.h"
#include "game/sprite.h"

struct ObjectDef;

/* Object, 0x34 bytes. Instances: gObjects[OBJECT_MAX].
   The part up to floorAttr is a BoxBody (player.h). */
typedef struct Object {
    short flags;       /* 0x00 OBJ_* */
#define OBJ_FACING_LEFT 0x0001
#define OBJ_ON_GROUND 0x0002
#define OBJ_NO_UPDATE 0x0080   /* the update callback is skipped */
#define OBJ_SLOPE_MASK 0x0F00  /* HIT_SLOPE_* of the floor */
#define OBJ_NO_HOOK 0x1000     /* the lure does not hook it */
#define OBJ_NO_TOUCH 0x2000    /* no contact with the player */
#define OBJ_NO_CATCH 0x4000    /* touches the player also while hooked or stunned instead of being caught; no stun sound */
#define OBJ_ACTIVE 0x8000      /* slot in use */
    short footSink;    /* 0x02 see Player.footSink */
    int x, y;          /* 0x04 centre in the map, 24.8 fixed point */
    int vx, vy;        /* 0x0C speed per frame, 24.8 */
    short halfWidth;   /* 0x14 contact box, copied from the definition */
    short halfHeight;  /* 0x16 */
    short boxOffsetY;  /* 0x18 */
    short floorAttr;   /* 0x1A attribute of the tile below, from the box move */
    short animFrame;   /* 0x1C 8.8: high byte = frame */
    short pixelX, pixelY; /* 0x1E position in pixels for the contact tests */
    short type;        /* 0x22 OBJ_TYPE_* */
    short hookState;   /* 0x24 0 = free, > 0: stunned, frames left */
#define HOOK_STATE_HOOKED (-1)     /* just hooked, counts down ... */
#define HOOK_STATE_HELD (-0x10)    /* ... to this: hooked and stunned */
#define HOOK_STATE_CAUGHT (-0x20)  /* goes into the backpack */
#define HOOK_STUN_FRAMES 0x78      /* set when the line lets go */
    short pad26;
    struct ObjectDef *def; /* 0x28 */
    /* free for the callbacks of the type (enemy.h) */
    short state;       /* 0x2C */
    short timer;       /* 0x2E mostly a timer */
    short work30;      /* 0x30 air time, sprite scale, child type ...; puff: type to appear, bit 15: also next to the player */
    short work32;      /* 0x32 turn delay, target angle ...; puff: flags of the new object */
} Object;

/* Type of an object, 0x3C bytes. Instances: gObjectDefs[OBJECT_DEF_COUNT] */
typedef struct ObjectDef {
    short loadFlags;   /* 0x00 OBJ_DEF_NEEDED */
#define OBJ_DEF_NEEDED 0x8000      /* used in this stage: its sprites must be loaded */
    short spriteBase;  /* 0x02 first sprite in gSpriteDefs: stunned picture, then the animation */
    short initFlags;   /* 0x04 first Object.flags */
    short pad06;
    void (*update)(Object *obj);        /* 0x08 free object, each frame */
    void (*draw)(Object *obj);          /* 0x0C */
    int (*init)(Object *obj, int from); /* 0x10 from: SPAWN_*; not 0 = do not create */
    int (*move)(Object *obj);           /* 0x14 moves by vx, vy with map collision; HIT_* */
    void (*updateStunned)(Object *obj); /* 0x18 while hookState > 0 */
    void (*updateHooked)(Object *obj, Player *player); /* 0x1C while it hangs on the lure */
    void (*touchPlayer)(Object *obj, Player *player);  /* 0x20 contact */
    void (*updateCaught)(Object *obj, Player *player); /* 0x24 HOOK_STATE_CAUGHT */
    short spriteFile;  /* 0x28 number of the set in U3TEKI.BIN, 0 or -1 = none */
    short score;       /* 0x2A points when caught or defeated; negative: extra lives */
    short pullBonus;   /* 0x2C added to the pull of the line and to the speed of the catch: larger = lighter */
    short halfWidth;   /* 0x2E copied to the object */
    short halfHeight;  /* 0x30 */
    short boxOffsetY;  /* 0x32 */
    short hookMaxX;    /* 0x34 limits of Player.hookOffsetX and hookOffsetY */
    short hookMaxY;    /* 0x36 */
    short stunStarY;   /* 0x38 y of the stun stars (negative) or OBJ_STARS_* */
#define OBJ_STARS_NONE 0
#define OBJ_STARS_NORMAL_PICTURE 1 /* no stars and no stunned picture */
    short splashKind;  /* 0x3A splash at the water surface: 0 = none, else OBJ_TYPE - 2 */
} ObjectDef;

#define OBJECT_MAX 16
#define OBJECT_DEF_COUNT 0x30

extern Object gObjects[];       /* [OBJECT_MAX] */
extern ObjectDef gObjectDefs[]; /* [OBJECT_DEF_COUNT] */
extern ObjectDef gObjectDefPuff; /* gObjectDefs[OBJ_TYPE_PUFF] */

/* Object.type; names of the animals from their pictures */
#define OBJ_TYPE_STUN_STARS 1 /* only its sprites are used */
#define OBJ_TYPE_SPLASH_FIRST 2
#define OBJ_TYPE_SPLASH_SMALL 3
#define OBJ_TYPE_SPLASH_MEDIUM 4
#define OBJ_TYPE_SPLASH_LARGE 5
#define OBJ_TYPE_PUFF 6       /* smoke; an object appears from it or vanishes in it */
#define OBJ_TYPE_BACKPACK 7   /* extra life */
#define OBJ_TYPE_GOLDFISH 8
#define OBJ_TYPE_BLUE_FISH 9
#define OBJ_TYPE_LONGNECK_FISH 10 /* spits pellets */
#define OBJ_TYPE_PELLET 11
#define OBJ_TYPE_SMALL_FISH_BUCKET 12
#define OBJ_TYPE_SMALL_FISH 13
#define OBJ_TYPE_FLYING_FISH_BUCKET 14
#define OBJ_TYPE_FLYING_FISH 15
#define OBJ_TYPE_SNAIL_BROWN 16
#define OBJ_TYPE_SNAIL_BLACK 17
#define OBJ_TYPE_PIRANHA_BUCKET 18
#define OBJ_TYPE_PIRANHA 19
#define OBJ_TYPE_SWORDFISH 20     /* spits drop fish */
#define OBJ_TYPE_DROP_FISH 21
#define OBJ_TYPE_BIRD_NEAR 24
#define OBJ_TYPE_BIRD_FAR 25      /* in the background plane */
#define OBJ_TYPE_PERCH_NEAR 26    /* marker: place for birds */
#define OBJ_TYPE_PERCH_FAR 27
#define OBJ_TYPE_GRAY_BIRD_NEAR 28
#define OBJ_TYPE_GRAY_BIRD_FAR 29
#define OBJ_TYPE_TADPOLE 32       /* boss */
#define OBJ_TYPE_FROG 33          /* boss: what remains of the tadpole */
#define OBJ_TYPE_EXIT_LADDER 34   /* ladder to the exit, appears when the boss is defeated */
#define OBJ_TYPE_LEGGED_BARREL 36
#define OBJ_TYPE_BARREL_HOOK_TARGET 37 /* invisible, belongs to 36 */
#define OBJ_TYPE_SQUID_SWARM 38   /* boss: spawns the squids */
#define OBJ_TYPE_SQUID 39
#define OBJ_TYPE_DOOR_BOARDS 40   /* boards before the exit until the boss is defeated */
#define OBJ_TYPE_PUFFERFISH 42    /* boss */
#define OBJ_TYPE_TADPOLE_PAIR 44
#define OBJ_TYPE_FROG_PAIR 45

/* second argument of ObjectDef.init */
#define SPAWN_FROM_MAP 0
#define SPAWN_IN_PUFF 1
#define SPAWN_CHILD 2
#define SPAWN_ATTACHED 3 /* ObjectSpawn: splashes, hook target of the barrel */

/* ---- object_spawn.c ---- */

void ObjectSystemInit(void);
/* (short x, short y, short facingLeft, short type); no parameters here because callers pass int values: */
void ObjectSpawnFromMap();
Object *ObjectSpawn(int x, int y, short type, short flags, short from);
/* (int x, int y, short type, short flags); no parameters here because callers pass int values: */
Object *ObjectSpawnChild();
Object *ObjectSpawnInPuff(int x, int y, short type);
void ObjectRemove(Object *obj);
void ObjectDrawAll(void);
void ObjectUpdateCaught(Object *obj, Player *player);
short ObjectPullByRope(Object *obj, Player *player);
void ObjectMoveHooked(Object *obj, Player *player, short pull);
void ObjectPlayStunSound(Object *obj);
void ObjectDefMarkNeeded(short type);
short ObjectLoadSpriteFile(short *offsets, short index);

/* random appearance of the types in StageDef.enemyTypes */
void EnemySpawnUpdate(void);
void EnemySpawnReset(void);
short ObjectFindSpawnSpot(short angle, int *x, int *y);
void EnemyLoadRemove(Object *obj);
extern short gEnemyLoad;      /* sum of StageDef.spawnWeights of the living ones */
extern short gEnemySpawnWait; /* frames until the next one may appear */
extern short gBossDefeated;   /* number of bosses defeated in this stage; opens the exit */

/* draw callbacks: layer of the ordering table; Plain: not mirrored */
void ObjectDrawOt20(Object *obj);
void ObjectDrawOt21(Object *obj);
void ObjectDrawOt22(Object *obj);
void ObjectDrawPlainOt20(Object *obj);
void ObjectDrawPlainOt21(Object *obj);
void ObjectDrawPlainOt22(Object *obj);

/* ---- object.c ---- */

void ObjectUpdateAll(void);
void ObjectDraw(Object *obj, short otIndex);
void ObjectDrawUnmirrored(Object *obj, short otIndex);
void ObjectDrawStunStars(Object *obj, short offsetY, short stunTimer);

extern SpriteDef *gStunStarSprites; /* [6] */

/* ---- object_common.c: callbacks and parts of callbacks ---- */

void ObjectIgnoreStun(Object *obj);
void ObjectUpdateStunned(Object *obj);
void ObjectUpdateHooked(int obj, int player);
void ObjectMoveHookedNoPull(int obj, int player);
void ObjectTouchKillPlayer(int obj, int player);
void ObjectUpdateNothing(void);
void ObjectDrawNothing(void);
int ObjectInitNothing(void);
void EnemyLoadAddType(short type);
void EnemyLoadAdd(Object *obj);
void ObjectInitFromDef(Object *obj, short type);
void ObjectVanish(Object *obj);
void ObjectKill(Object *obj);
void ObjectApplyFloorFriction(Object *obj);
void ObjectClampVelocity(Object *obj);
short ObjectFallAndMove(Object *obj);
short ObjectMoveAndLand(Object *obj);
short ObjectWalkTurnAtEdge(Object *obj, short speed, short animStep, short animEnd);
short ObjectWalkTurnAtWall(Object *obj, short speed, short animStep, short animEnd);
void ObjectFacePlayer(Object *obj);
short ObjectNoise(Object *obj, int time);
void ObjectSplashAtWater(Object *obj, int oldY, int splashKind); /* like ObjectDef.splashKind */
void ObjectSplashByDef(Object *obj, int oldY);

/* declared by the callers:
     short ObjectRandom(void);   (object_common.c: RandomNext() for the callbacks)
         boss_update.c needs an int result, enemy_init.c passes the object */

extern short kSlipperySlopeAccel[]; /* [16] by slope bits, on slippery ground */
extern char kObjectNoiseParams[];   /* parameters of MathNestedSine for ObjectNoise */

/* ---- Sprite files of the stage (sprite.c) ---- */

void ObjectLoadGraphics(void);
extern int gEnemyFileName;   /* "TEKI" and gEnemyFileIndex: virtual file name for FileLoad */
extern char gEnemyFileIndex; /* number of the set */

#endif /* GAME_OBJECT_H */
