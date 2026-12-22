/* Callbacks of the object types: src/enemy/ and src/boss/. The table
   gObjectDefs in the data section refers to them; the other files do not. */
#ifndef GAME_ENEMY_H
#define GAME_ENEMY_H

#include "game/object.h"

/* ---- Common parts ---- */

void ObjectHitPlayer(Object *obj, Player *player);
void ObjectHitPlayerAndVanish(Object *obj, Player *player);
void ObjectHitPlayerAndTurn(Object *obj, Player *player);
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
void ShooterFishUpdateCommon(Object *obj, ShooterParams *params);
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
void SmallFishBucketUpdateHooked(Object *obj, Player *player);
void FlyingFishBucketUpdate(Object *obj);
void FlyingFishBucketUpdateHooked(Object *obj, Player *player);
void PiranhaBucketUpdate(Object *obj);
void PiranhaBucketUpdateHooked(Object *obj, Player *player);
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

/* Object.state of a snail */
#define SNAIL_SIDE_MASK 0x0003      /* side on which the surface is: 0 below, 1 left, 2 above, 3 right */
#define SNAIL_SENSE 0x0004          /* turning sense, = OBJ_FACING_LEFT << 2 */
#define SNAIL_DIRECTION_MASK 0x0007 /* both: index of the tables below */
#define SNAIL_ATTACHED 0x0008       /* crawls on a surface; without it the snail falls */
#define SNAIL_SAW_SURFACE 0x0010    /* the probe found the surface since the last outer corner */
#define SNAIL_TURN_PICTURE_SET 0x0020 /* which of two sets of pictures shows the turn */
#define SNAIL_NO_TURN_LIMIT 0x0080  /* placed by the map: the turns are not counted */
#define SNAIL_TURN_COUNT_MASK 0xF000 /* signed: turns in one sense minus turns in the other */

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
extern short kPerchOffsetsStand[];  /* [3][2] points on the player in body frame 8: x backwards, y */
extern short kPerchOffsetsCrouch[]; /* [3][2] in body frame 0x14 */

void PerchResetPoints(void);
short PerchAddPoint(short x, short y, short depth, short flags);
void PerchUpdatePlayerPoints(void);
int PerchInitNear(Object *obj);
int PerchInitFar(Object *obj);

/* Object.state of a bird: BIRD_* action in bits 0-2 and */
#define BIRD_ACTION_MASK 0x0007
#define BIRD_NOT_PERCHED 0x0040 /* never set: leaving would not free the perch point */
#define BIRD_MOVES 0x0080       /* sitting: plays the animation */
#define BIRD_PERCH_SHIFT 8      /* bits 8-14: index in gPerchPoints */
#define BIRD_PERCH_MASK 0x7F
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
#define TADPOLE_ACTION_MASK 0x0F
#define TADPOLE_PHASE_MASK 0xF0
#define TADPOLE_PHASE_STEP 0x10 /* one phase = hop, spit, back off, charge */
#define TADPOLE_WAIT 0
#define TADPOLE_HOP 1
#define TADPOLE_SPIT_EGGS 2
#define TADPOLE_BACK_OFF 3
#define TADPOLE_CHARGE_WAIT 4
#define TADPOLE_CHARGE 5
#define TADPOLE_TURN 6
#define TADPOLE_LEAVE 7

/* attribute numbers of floor tiles in the boss stages */
#define FLOOR_ATTR_BOSS 5   /* the tadpole stops hopping here; the squids start when the player stands on it */
#define FLOOR_ATTR_BOSS_2 6 /* the same for the squids */

extern u_short kTadpoleSpitFrames[];  /* [6] length of TADPOLE_SPIT_EGGS by phase, one egg every 32 frames */
extern u_short kTadpoleChargeSpeed[]; /* [6] by phase */
extern short kTadpoleLastPhase[];     /* [2] phase << 4 after which it leaves: single, pair */

int TadpoleInit(Object *obj, short from);
void TadpoleUpdateSingle(Object *obj);
void TadpoleUpdatePair(Object *obj);
void TadpoleUpdateCommon(Object *obj, short isPair);
void TadpoleDraw(Object *obj);

/* Object.state of a frog: frames until the next hop, or as an egg: */
#define FROG_EGG_FLAG 0x8000
#define FROG_EGG (-0x8000)       /* the flag as a short; + frames left */
#define FROG_HATCH_FRAMES 0x10   /* the last frames: the egg opens */

int FrogInit(Object *obj);
void FrogUpdate(Object *obj);
void FrogUpdateStunned(Object *obj);

/* ---- Way to the exit after a boss ---- */

/* 0x30 bytes. Instance: kLadderTilePattern */
typedef struct {
    short kinds[24]; /* tiles down the strip: 1 top, 2 middle, 3 end; + 4 odd row, + 8 terrain above */
} LadderPattern;

extern const LadderPattern kLadderTilePattern;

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

/* Object.work30 of the barrel */
#define BARREL_AIR_COUNT_MASK 0x000F /* BARREL_AIR_FRAMES on the ground, counts down in the air; 0: air picture */
#define BARREL_AIR_FRAMES 7
#define BARREL_HIGH_JUMP 0x8000      /* half gravity while it rises */

extern short kLeggedBarrelScript[];
extern int kBarrelHookTargetOffsetY[]; /* [16] by animation frame of the barrel */

int LeggedBarrelInit(Object *obj);
void LeggedBarrelUpdate(Object *obj);
void LeggedBarrelRunScript(Object *obj);
void LeggedBarrelAnimateWalk(Object *obj);
int BarrelHookTargetInit(void);
void BarrelHookTargetUpdate(Object *obj);
void BarrelHookTargetUpdateHooked(Object *obj, Player *player);
void BarrelHookTargetFollow(Object *obj);

/* ---- Squids ---- */

/* Object.state & SQUID_WAVE_MASK of the swarm and of a squid */
#define SQUID_WAVE_MASK 0xF000
#define SQUID_WAVE_STEP 0x1000
#define SQUID_WAVE_LEADER_TURNS_TO_PLAYER 0x0000
#define SQUID_WAVE_LEADER_CIRCLES 0x1000
#define SQUID_WAVE_INDEPENDENT 0x2000
#define SQUID_WAVE_WAITING 0xF000 /* -0x1000 in a short */

/* other bits. Swarm: number of squids that have been spawned, 0xFFF when all are out */
#define SQUID_COUNT_MASK 0x0FFF
#define SQUIDS_PER_WAVE 6
/* squid: */
#define SQUID_NUMBER_MASK 0x0F00  /* number in the wave, 0 = leader */
#define SQUID_HISTORY_MASK 0x003F /* index in gSquidTurnHistory */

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

/* Object.state: PUFFER_* action in bits 0-3 and */
#define PUFFER_ACTION_MASK 0x000F
#define PUFFER_HITS_MASK 0x03F0 /* hits left */
#define PUFFER_HIT 0x0010
#define PUFFER_FULL_HITS (16 * PUFFER_HIT)
#define PUFFER_SINKS 0x2000     /* PUFFER_RISE_SINK: goes down */
#define PUFFER_ON_LINE 0x4000   /* hooked until now */
#define PUFFER_DRIFT 0
#define PUFFER_PAUSE 1
#define PUFFER_RISE_SINK 2
#define PUFFER_AIM 4
#define PUFFER_RAM 5
#define PUFFER_DEFEATED 15

#define PUFFER_SCALE_NORMAL SPRITE_SCALE_ONE /* Object.work30 */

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
