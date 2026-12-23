#ifndef SCARF_H
#define SCARF_H
#include <stdint.h>

enum { SCARF_TAILS = 2, SCARF_LINKS = 12, SCARF_CLOCK = 240 };
#define SCARF_LINK 0.044f /* a piece's length */

typedef struct {
    float way[SCARF_TAILS][SCARF_LINKS][3]; /* which way each piece points, in the world */
    float turn[SCARF_TAILS][3];             /* how fast the first one swings */
    float last[16], speed[3], behind[3];
    int32_t set, clock, still; /* set: 0 to begin again, hanging */
} scarf;

/* 0: no new picture since the last call, and `pieces` is untouched. */
int scarf_step(scarf* s, const float frame[16], float pieces[SCARF_TAILS][SCARF_LINKS][16]);
float sine(float x); /* scarf.c's own */
#endif
