#ifndef WINGS_H
#define WINGS_H
#include <stdint.h>
/* wings.c: the Orrery's ears, a frame with wheels turning in it and a wing folded behind. */
enum { WING_JOINTS = 10 };
typedef struct {
    float spread, push, lean, angle, aim[2][3]; /* spread: 0 folded .. 1 open; angle: the first wheel's; aim: the way each points */
    float phase;
    int32_t set;
} wings;
/* A tick on. `pace`: 0 as he stands .. 1 as he runs; `air`: off the ground; `fright`: just hit; `heat`, `drowse` as clock.c's. */
void wings_step(wings* w, float pace, int air, int fright, float heat, float drowse);
/* The joints of ear `which` (0 his left), in the frame of its root's joint. `tip`: the ear's last joint in there, 0: not known. */
void wings_pose(wings* w, int which, const float* tip, float out[WING_JOINTS][16]);
#endif
