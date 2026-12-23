#ifndef CANE_H
#define CANE_H
#include <stdint.h>
#include "openrac/openrac_mod.h"

enum { CANE_JOINTS = 9, VOID_JOINTS = 23, DUSK_JOINTS = 52, DUSK_CLOTH = 7, VOW_JOINTS = 22, STOKE_JOINTS = 46, STOKE_FIRE = 5, STOKE_SPARKS = 10,
       MONKEY_JOINTS = 43, MONKEY_SPARKS = 26 };
/* What the Wrench row has besides the game's own. */
enum { NO_WEAPON, CANDY_CANE, SINGULARITY, NIGHTFALL, VOWBREAKER, STOKER, MONKEY, WEAPONS };

/* At a new level: what was made went with the last one. */
void cane_level(void);
/* Each frame; `which` is picked; `beat`: the Wraith's heart, 0 to 1. */
void cane_frame(int which, float beat);
/* void.c: the Singularity's joints past the shaft's own nine, a tick further on each call. `to`: the way to
 * the camera, from the grip's place, in the mesh's frame. */
typedef struct {
    float open, speed; /* how far its plates are thrown apart */
    int32_t clock, flash;
    uint32_t seed, sets;
} void_state;
void void_pose(void_state* state, float beat, const float to[3], float joints[VOID_JOINTS][16]);
/* dusk.c: Nightfall's, the same way. `grip`: takes the mesh to the world, as last drawn. */
typedef struct {
    float open, speed; /* its second blade: 0 folded */
    int32_t clock, spun, hung;
    float way[3], cloth[2][DUSK_CLOTH][3], was[2][DUSK_CLOTH][3];
} dusk_state;
void dusk_pose(dusk_state* state, const float grip[16], float joints[DUSK_JOINTS][16]);
/* vow.c: Vowbreaker's, the same way. */
typedef struct {
    float open, speed, way[3], last[3]; /* open: how far its pieces are apart; way: the end's, in the world; last: the head's */
    int32_t spun, set;
} vow_state;
void vow_pose(vow_state* state, const float grip[16], float joints[VOW_JOINTS][16]);
/* stoke.c: the Stoker's, the same way. */
typedef struct {
    float open, door, push, glow, way[3], fire[STOKE_FIRE][3], spark[STOKE_SPARKS][3], fly[STOKE_SPARKS][3]; /* glow: how bright it is to be drawn */
    int32_t clock, spun, set, life[STOKE_SPARKS], last[STOKE_SPARKS];
    uint32_t seed;
} stoke_state;
void stoke_pose(stoke_state* state, const float grip[16], float joints[STOKE_JOINTS][16]);
/* monkey.c: Monkey Business, the same way. `floor`: how high the ground is that he stands on. */
typedef struct {
    float open, best, jaw, push, load, way[3], whistle[3], struck[3], spark[MONKEY_SPARKS][3], fly[MONKEY_SPARKS][3];
    int32_t clock, spun, set, shut, hit, flash, blast, life[MONKEY_SPARKS], last[MONKEY_SPARKS]; /* blast: puffs of steam to come */
    uint32_t seed;
} monkey_state;
void monkey_pose(monkey_state* state, const float grip[16], float floor, float joints[MONKEY_JOINTS][16]);
/* The game has a hit for this moby: sparks, if the wrench made it. */
void cane_struck(uint32_t moby, int swinging);
/* A puff of steam is to leave the wrench now, from `at`. */
int cane_steam(float at[3]);
/* The cane's joints for the wrench's joints 1, 4 and 5 as last drawn. 0: not to be had from these. */
int cane_pose(const float grip[16], const float head[16], const float middle[16], float size, float out[][16]);
#endif
