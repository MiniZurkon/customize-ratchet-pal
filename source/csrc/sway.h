#ifndef SWAY_H
#define SWAY_H
#include <stdint.h>

enum { HAT_LINKS = 6, SWAY_HAT = 0, SWAY_BEARD = 1 };

typedef struct {
    float way[HAT_LINKS][3], turn[HAT_LINKS][3]; /* which way each link points, in the world, and how fast it turns */
    float last[16], speed[3];
    int16_t set, still; /* set: 0 to begin again, at rest */
} sway;

/* Moves the Santa Hat's links (their places, and the pom-pom's after them), or the lower part of the beard (one),
 * and gives each its place in joint 8's frame, for prop_attach. `frame`: that joint in the last picture; `went`: his
 * step this tick. 0: no new picture since the last call, and `pieces` is untouched. */
int sway_step(sway* s, int kind, const float frame[16], const float went[3], float pieces[HAT_LINKS + 1][16]);
#endif
