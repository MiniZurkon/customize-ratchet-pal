#ifndef CLOCK_H
#define CLOCK_H
#include <stdint.h>
/* clock.c: what turns on the Clockwork Armor and in the Orrery. */
enum { CLOCK_WORKS = 9, ORRERY_WORKS = 8, CLOCK_WHEELS = 6, WHISTLE_PIPES = 2 };
typedef struct {
    float angle[CLOCK_WORKS][CLOCK_WHEELS], load; /* load: what the belt's needle shows */
    int32_t tick, tooth, set, shake;              /* the key's: ticks to its next tooth, and the tooth it is at */
} clockwork;
/* A tick on: `heat` 0 as he stands .. 1 as he runs, `drowse` 0 .. 1 asleep. */
void clock_step(clockwork* c, float heat, float drowse);
/* The joints of mesh `which`, in the frame of the joint it hangs on: how many. */
int clock_pose(const clockwork* c, int which, float out[CLOCK_WHEELS][16]);
const char* clock_mesh(int which);
int32_t clock_joint(int which);
const float* clock_whistle(int which); /* the mouth of a steam pipe, from joint 5 */
#endif
