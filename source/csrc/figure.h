#ifndef FIGURE_H
#define FIGURE_H
#include <stdint.h>

/* The Wardrobe's own small renderer: Ratchet and what he wears, from the file assets/setup/wardrobe.py packs. */
enum { WORN_MAX = 12 };
typedef struct {
    const uint8_t* file; /* wardrobe.bin, whole; 0 for none */
    uint32_t size;
} figure_pack;

/* Memory for it to work in, before figure_draw. */
#define FIGURE_POINTS_BYTES (65536 * 40)
void figure_room(void* at);
/* 1 when the file is one this can read. */
int figure_check(const figure_pack* p);
/* The mesh called `name`, or -1. */
int figure_find(const figure_pack* p, const char* name);
/* How far `mesh` reaches, across and up, in the game's units: its middle and half its size. */
int figure_bounds(const figure_pack* p, const int* meshes, int count, float middle[3], float half[3]);
/* Draws the meshes, seen from the front turned `yaw` and tipped `pitch` (radians), into `out` (RGBA, straight alpha,
 * clear where nothing is), `depth` of the same size. `scale`: pixels to a unit; `middle` is at the picture's middle. */
void figure_draw(const figure_pack* p, const int* meshes, int count, uint32_t* out, float* depth, int width, int height,
                 const float middle[3], float scale, float yaw, float pitch);
#endif
