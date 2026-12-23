#ifndef SLEEVES_H
#define SLEEVES_H
#include <stdint.h>

enum { SLEEVE_JOINTS = 7, EAR_JOINTS = 6 };
typedef struct {
    float turn[EAR_JOINTS][9], at[EAR_JOINTS][3], step[EAR_JOINTS][12]; /* in his head's frame: the last picture's, and what changed in it */
    float last[16];
    int32_t set;
} sleeves;

/* `head`: joint 8's frame in the last picture, `ear`: joints 41 to 46's. The joints are for prop_set_skin, for a mesh fixed to
 * joint 8. 0: not to be had from these. */
int sleeves_pose(sleeves* s, const float head[16], const float ear[EAR_JOINTS][16], float joints[SLEEVE_JOINTS][16]);
#endif
