#ifndef CAPE_H
#define CAPE_H
#include <stdint.h>

enum { CAPE_COLS = 7, CAPE_ROWS = 9, CAPE_SLIT = 4, CAPE_JOINTS = 67, PLUME_JOINTS = 8 };
/* What the cape is told of besides his chest, as last drawn. */
enum { ON_HIPS, ON_THIGH_L, ON_THIGH_R, ON_SHIN_L, ON_SHIN_R, CAPE_LIMBS };

typedef struct {
    float way[CAPE_ROWS - 1][3], turn[3]; /* which way each row hangs from the one above, in the world; how fast the first swings */
    float off[CAPE_ROWS], behind[3];     /* how far each is moved back; behind him */
    float last[16], speed[3];
    int32_t set, clock, still; /* set: 0 to begin again, at rest */
} cape;
typedef struct {
    float at[PLUME_JOINTS][3], was[PLUME_JOINTS][3], last[16], speed[3];
    int32_t set, clock, still;
} plume;

/* `chest`: joint 5's frame in the last picture; `limb`: those of the list above, `known` a bit for each that was drawn;
 * `packed`: something rides on his back. The joints are for prop_set_skin. 0: no new picture, they are untouched. */
int cape_step(cape* c, const float chest[16], const float limb[CAPE_LIMBS][16], int known, int packed, float joints[CAPE_JOINTS][16]);
int plume_step(plume* p, const float head[16], float joints[PLUME_JOINTS][16]);
#endif
