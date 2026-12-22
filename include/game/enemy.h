/* Callbacks of the object types: src/enemy/ and src/boss/. The table
   gObjectDefs in the data section refers to them; the other files do not. */
#ifndef GAME_ENEMY_H
#define GAME_ENEMY_H

#include "game/object.h"

/* ---- Common parts ---- */

void ObjectHitPlayer(Object *obj, Object *player);
void ObjectHitPlayerAndVanish(Object *obj, Object *player);
void ObjectHitPlayerAndTurn(Object *obj, Object *player);
int ObjectNoGroundAhead(Object *obj, short dx);
void ObjectApproachVelX(Object *obj, short limit, short step);

/* ---- Splashes, puff, backpack ---- */

void SplashDraw(Object *obj);
void SplashUpdateFast(Object *obj);
void SplashUpdateSlow(Object *obj);
void PuffUpdate(Object *obj);
int BackpackInit(Object *obj);
void BackpackUpdate(Object *obj);

/* ---- Fish ---- */

/* times of a fish that spits, 6 bytes */
typedef struct {
    short walkFrames;  /* 0x0 frames between two shots */
    short windupStart; /* 0x2 timer value at the start of the wind-up (negative) */
    short shotTime;    /* 0x4 timer value of the shot */
} ShooterParams;

extern ShooterParams kShooterParams[];
extern ShooterParams kShooterParamsUnused[];

int WalkFishInit(Object *obj, short from);
void WalkFishUpdate(Object *obj);
int ShooterFishInit(Object *obj, short from);
void ShooterFishUpdate(Object *obj);
void ShooterFishUpdateUnused(Object *obj);
void ShooterFishUpdateCommon(Object *obj, short *params);
int PelletInit(Object *obj, short from);
void PelletUpdate(Object *obj);
int DropFishInit(Object *obj, short from);
void DropFishUpdate(Object *obj);
void DropFishUpdateStunned(Object *obj);
void DropFishUpdateStunnedUnused(Object *obj);

/* buckets throw small fish, flying fish or piranhas */
int BucketInit(Object *obj, short from);
void BucketUpdateSpawn(Object *obj, short start, short count, short step, short always);
void SmallFishBucketUpdate(Object *obj);
void SmallFishBucketUpdateHooked(Object *obj, int player);
void FlyingFishBucketUpdate(Object *obj);
void FlyingFishBucketUpdateHooked(Object *obj, int player);
void PiranhaBucketUpdate(Object *obj);
void PiranhaBucketUpdateHooked(Object *obj, int player);
int SmallFishInit(Object *obj);
void SmallFishUpdate(Object *obj);
void SmallFishUpdateStunned(Object *obj);
int FlyingFishInit(Object *obj);
void FlyingFishUpdate(Object *obj);
int PiranhaInit(Object *obj, short from);
void PiranhaUpdate(Object *obj);

/* ---- Snails ---- */

int SnailInit(Object *obj, short from);
void SnailUpdate(Object *obj);
void SnailUpdateStunned(Object *obj);
void SnailDraw(Object *obj);
int SnailTurnCorner(Object *obj, int direction);

/* by crawl direction (bits 0-1: side of the surface, bit 2: turning sense) */
extern Vec2s kSnailTurnVelocity[];     /* [8] while it turns a corner */
extern Vec2s kSnailCrawlVelocity[];    /* [8] along the surface and into it */
extern Vec2s kSnailProbeOffset[];      /* [8] start of the surface probe */
extern Vec2s kSnailProbeStep[];        /* [8] */
extern Vec2s kSnailOuterCornerOffset[]; /* [8] move round an outer corner */
extern short kSnailWallFlags[];        /* [8] HIT_* flag that means a wall ahead */
extern u_short kSnailAttachDirection[]; /* [16] direction for the collision flags >> 12 */
extern short kSnailSlopeMasks[4];      /* slope shapes (bit = shape & 0xF) on which the snail tilts */

/* ---- Birds ---- */

/* place where birds sit, 8 bytes. Instances: gPerchPoints[PERCH_POINT_MAX]; 0-2 are on the player */
typedef struct {
    short x, y;  /* 0x0 map pixels */
    short depth; /* 0x4 0 = play plane, -12 = player, -0x20 = background */
    short flags; /* 0x6 PERCH_* */
#define PERCH_OCCUPIED 1
#define PERCH_DISABLED 2 /* the player does not stand still: the birds leave */
} PerchPoint;

#define PERCH_POINT_MAX 0x20
extern PerchPoint gPerchPoints[];
extern short gPerchPointCount;
extern short kPerchOffsetsPose8[];  /* [3][2] points on the player in body frame 8: x forward, y */
extern short kPerchOffsetsPose20[]; /* [3][2] in body frame 0x14 */

void PerchResetPoints(void);
short PerchAddPoint(short x, short y, short depth, short flags);
void PerchUpdatePlayerPoints(void);
int PerchInitNear(Object *obj);
int PerchInitFar(Object *obj);

/* Object.state & 7 of a bird */
#define BIRD_SIT 0
#define BIRD_FLAP 1
#define BIRD_GLIDE 2
#define BIRD_TURN 3
#define BIRD_APPROACH 4 /* flies to a perch point */

int BirdInitNear(Object *obj);
int BirdInitFar(Object *obj);
void BirdUpdate(Object *obj);
void BirdDraw(Object *obj);
int BirdTryApproachPerch(Object *obj);
void BirdStartFlapping(Object *obj);
void BirdStepDepthToZero(Object *obj);

/* ---- Tadpole and frog ---- */

/* Object.state of a tadpole: action in bits 0-3, phase in bits 4-7 */
#define TADPOLE_WAIT 0
#define TADPOLE_HOP 1
#define TADPOLE_SPIT_EGGS 2
#define TADPOLE_BACK_OFF 3
#define TADPOLE_CHARGE_WAIT 4
#define TADPOLE_CHARGE 5
#define TADPOLE_TURN 6
#define TADPOLE_LEAVE 7

extern u_short kTadpoleSpitFrames[];  /* [6] length of TADPOLE_SPIT_EGGS by phase, one egg every 32 frames */
extern u_short kTadpoleChargeSpeed[]; /* [6] by phase */
extern short kTadpoleLastPhase[];     /* [2] phase << 4 after which it leaves: single, pair */

int TadpoleInit(Object *obj, short from);
void TadpoleUpdateSingle(Object *obj);
void TadpoleUpdatePair(Object *obj);
void TadpoleUpdateCommon(Object *obj, short isPair);
void TadpoleDraw(Object *obj);
int FrogInit(Object *obj);
void FrogUpdate(Object *obj);
void FrogUpdateStunned(Object *obj);

/* ---- Way to the exit after a boss ---- */

/* 0x30 bytes. Instance: kLadderTilePattern */
typedef struct {
    short kinds[24]; /* tiles down the strip: 1 top, 2 middle, 3 end; + 4 odd row, + 8 terrain above */
} LadderPattern;

extern LadderPattern kLadderTilePattern;

int ExitLadderInit(Object *obj);
void ExitLadderUpdate(Object *obj);
void ExitLadderDraw(Object *obj);
int DoorBoardsInit(Object *obj);
void DoorBoardsUpdate(Object *obj);
void DoorBoardsDraw(Object *obj);

/* ---- Legged barrel ---- */

/* first value of the pairs (action, frames) in kLeggedBarrelScript */
#define BARREL_IDLE 0
#define BARREL_STAND_UP 1
#define BARREL_SQUAT 2
#define BARREL_THROW_FISH 3
#define BARREL_WALK_LEFT 4
#define BARREL_WALK_RIGHT 5
#define BARREL_HOP_LEFT_LOW 6
#define BARREL_HOP_RIGHT_LOW 7
#define BARREL_HOP_LEFT_MID 8
#define BARREL_HOP_RIGHT_MID 9
#define BARREL_HOP_LEFT_HIGH 10
#define BARREL_HOP_RIGHT_HIGH 11
#define BARREL_JUMP_LOW 12
#define BARREL_JUMP_MID 13
#define BARREL_JUMP_HIGH 14
#define BARREL_SQUAT_UNTIL_CLEAR 15

extern short kLeggedBarrelScript[];
extern int kBarrelHookTargetOffsetY[]; /* [16] by animation frame of the barrel */

int LeggedBarrelInit(Object *obj);
void LeggedBarrelUpdate(Object *obj);
void LeggedBarrelRunScript(Object *obj);
void LeggedBarrelAnimateWalk(Object *obj);
int BarrelHookTargetInit(void);
void BarrelHookTargetUpdate(Object *obj);
void BarrelHookTargetUpdateHooked(Object *obj, int player);
void BarrelHookTargetFollow(Object *obj);

/* ---- Squids ---- */

/* Object.state & 0xF000 of the swarm and of a squid */
#define SQUID_WAVE_LEADER_TURNS_TO_PLAYER 0x0000
#define SQUID_WAVE_LEADER_CIRCLES 0x1000
#define SQUID_WAVE_INDEPENDENT 0x2000
#define SQUID_WAVE_WAITING 0xF000 /* -0x1000 in a short */

extern short kSquidSwimFrames[];  /* [24] animation frame over the swim cycle */
extern short gSquidTurnHistory[]; /* [0x20] turns of the leader, repeated by the others (they index it with & 0x3F) */

int SquidSwarmInit(Object *obj);
void SquidSwarmUpdate(Object *obj);
int SquidInit(Object *obj, short from);
void SquidUpdate(Object *obj);
void SquidUpdateStunned(Object *obj);
void SquidDraw(Object *obj);
void SquidTurnToTarget(Object *obj, short step);

/* ---- Pufferfish ---- */

/* Object.state & 0xF; bits 4-9: hits left; 0x2000: sinks; 0x4000: on the line */
#define PUFFER_DRIFT 0
#define PUFFER_PAUSE 1
#define PUFFER_RISE_SINK 2
#define PUFFER_AIM 4
#define PUFFER_RAM 5
#define PUFFER_DEFEATED 15

int PufferfishInit(Object *obj);
void PufferfishUpdate(Object *obj);
void PufferfishUpdateHooked(Object *obj, Player *player);
void PufferfishUpdateReleased(Object *obj);
short PufferfishUpdateStates(Object *obj);
short PufferfishTakeHit(Object *obj);
void PufferfishAnimate(Object *obj, short step);
void PufferfishTurnUpright(Object *obj, short step);
void PufferfishRestoreScale(Object *obj, short step);
void PufferfishDraw(Object *obj);

#endif /* GAME_ENEMY_H */
