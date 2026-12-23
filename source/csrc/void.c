/* The Singularity: the Wraith's weapon, a choice of the Wrench row, drawn in the wrench's place as the Candy Cane is
 * (cane.c, which holds and bends both). Two meshes on the same joints (assets/original/void-armor.glb and void-glow.glb,
 * the second drawn as added light): 0 to 8 along the shaft, the cane's own; the rest are worked out from those here:
 * - 9 to 12, four plates that hang round the core. They drift as he stands and are thrown apart by a swing, on a spring.
 * - 13, the core, which beats with the Wraith Armor's heart.
 * - 14 to 16, three sets of lightning from the core to the plates, that flash in turn, more of them in a swing.
 * - 17 to 20, the rings of the shaft. They stay whole while it runs out, and the beam is seen between them.
 * - 21 and 22, a round light on the core and one on the pommel's stone, each turned to the camera and before it. */
#include "cane.h"

float sine(float x); /* scarf.c's */

#define UNIT (1 / 0.1458333f)     /* the game's units in the mesh's */
#define CORE (0.366f * UNIT)      /* its place, straight up from the grip */
#define FROM 0.82286f             /* cane.c's: the shaft that bends, and its length at rest */
#define LONG 0.91756f
#define OUT 0.082f                /* from the core to the inside of the plates */

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}
static float held(float x, float low, float high) { return !(x > low) ? low : x > high ? high : x; }

/* out = a after b: 4 by 4, column by column. */
static void after(const float* a, const float* b, float* out) {
    for (int c = 0; c < 4; c++)
        for (int r = 0; r < 4; r++)
            out[4 * c + r] = a[r] * b[4 * c] + a[4 + r] * b[4 * c + 1] + a[8 + r] * b[4 * c + 2] + a[12 + r] * b[4 * c + 3];
}

/* About a point of the mesh over the grip: `size` times as large, turned by `turn` in the plane of the head, and moved. */
static void about(float x0, float z0, float size, float turn, float x, float y, float z, float* m) {
    float c = sine(turn + 1.5707963f) * size, s = sine(turn) * size;
    for (int i = 0; i < 16; i++) m[i] = 0;
    m[0] = c, m[2] = -s, m[5] = size, m[8] = s, m[10] = c, m[15] = 1;
    m[12] = x0 - (c * x0 + s * z0) + x;
    m[13] = y;
    m[14] = z0 - (-s * x0 + c * z0) + z;
}

/* A round light that lies in the mesh's x and z at (0, 0, z0): put at `at`, `nearer` to the camera at `eye`, facing it. */
static void facing(float z0, const float* at, const float* eye, float nearer, float size, float* m) {
    float n[3], x[3], z[3], far;
    for (int k = 0; k < 3; k++) n[k] = eye[k] - at[k];
    far = root(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (!(far > 0.01f)) n[0] = n[2] = 0, n[1] = -1, far = 1;
    for (int k = 0; k < 3; k++) n[k] /= far;
    /* Across it: square to the way there and to whichever axis is far from that. */
    if (n[2] * n[2] < 0.8f) x[0] = -n[1], x[1] = n[0], x[2] = 0;
    else x[0] = 0, x[1] = -n[2], x[2] = n[1];
    far = root(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
    for (int k = 0; k < 3; k++) x[k] /= far;
    for (int k = 0; k < 3; k++) z[k] = n[(k + 1) % 3] * x[(k + 2) % 3] - n[(k + 2) % 3] * x[(k + 1) % 3];
    for (int k = 0; k < 3; k++) {
        m[k] = x[k] * size;
        m[4 + k] = -n[k] * size;
        m[8 + k] = z[k] * size;
        m[12 + k] = at[k] + n[k] * nearer - m[8 + k] * z0;
    }
    m[3] = m[7] = m[11] = 0;
    m[15] = 1;
}

/* `m`: the joints; 0 to 8 are there. `beat`: the heart, to 1. */
void void_pose(void_state* v, float beat, const float to[3], float m[VOID_JOINTS][16]) {
    static const float ACROSS[4] = {4.97419f, 3.89208f, 2.39110f, 1.30900f}; /* where the plates are: from the top, by the right */
    static const float RING[4] = {0.1367f * UNIT, 0.1702f * UNIT, 0.2036f * UNIT, 0.2371f * UNIT};
    const float* head = m[8];
    float local[16], far = 0, want, open;

    /* How far the shaft has run out: that throws the plates, and a spring brings them back past where they were. */
    for (int k = 0; k < 3; k++) {
        float by = head[8 + k] * (FROM + LONG) + head[12 + k] - (k == 2 ? FROM : 0);
        far += by * by;
    }
    want = held((root(far) / LONG - 1.08f) * 0.55f, 0, 1);
    v->speed += (want - v->open) * (want > v->open ? 0.30f : 0.075f) - v->speed * 0.24f;
    v->open = held(v->open + v->speed, -0.25f, 1.25f);
    open = v->open;
    v->clock++;
    if (v->clock >= 6000) v->clock = 0; /* every drift below comes round in it */

    for (int i = 0; i < 4; i++) {
        float t = 6.2831853f * (float)v->clock / 6000, up = sine(ACROSS[i] + 1.5707963f), over = sine(ACROSS[i]);
        float drift = 0.0028f * sine(t * 40 + 1.7f * (float)i) + 0.0022f * beat, side = (i & 1 ? -1.0f : 1.0f);
        float by = (drift + 0.050f * open) * UNIT, turn = 0.022f * sine(t * 29 + 2.3f * (float)i) + 0.34f * open * (over > 0 ? 1 : -1);
        about(over * 0.100f * UNIT, CORE + up * 0.100f * UNIT, 1 + 0.10f * held(open, 0, 1), turn, over * by,
              side * (0.0024f * sine(t * 23 + 1.1f * (float)i) + 0.012f * open) * UNIT, up * by, local);
        after(head, local, m[9 + i]);
    }
    {
        /* The core: larger with each beat and in a swing, and turning. */
        float size = 0.94f + 0.12f * beat + 0.28f * held(open, 0, 1), t = 6.2831853f * (float)(v->clock % 240) / 240;
        float c = sine(t + 1.5707963f) * size, s = sine(t) * size;
        for (int i = 0; i < 16; i++) local[i] = 0;
        local[0] = c, local[1] = s, local[4] = -s, local[5] = c, local[10] = size, local[15] = 1;
        local[14] = CORE * (1 - size);
        after(head, local, m[13]);
        {
            float at[3], low[3] = {0, 0, -0.152f * UNIT};
            for (int k = 0; k < 3; k++) at[k] = head[8 + k] * CORE + head[12 + k];
            facing(CORE, at, to, 0.043f * UNIT * size, 0.86f + 0.26f * beat + 0.45f * held(open, 0, 1), m[21]);
            facing(low[2], low, to, 0.018f * UNIT, 0.85f + 0.25f * beat, m[22]);
        }
    }
    /* Each set is there for a few pictures, then another: by a seed, as nobody can tell. */
    if (v->flash <= 0) {
        v->seed = v->seed * 1103515245u + 12345u;
        v->flash = 2 + (int)(v->seed >> 16 & 3);
        v->sets = open > 0.12f ? 3u ^ (v->seed >> 20 & 1 ? 6u : 5u) : 1u << (v->seed >> 20) % 3u;
        if (open > 0.45f) v->sets = 7;
        if (open <= 0.12f && (v->seed >> 24 & 3) == 0) v->sets = 0;
    }
    v->flash--;
    for (int i = 0; i < 3; i++) {
        float size = v->sets >> i & 1 ? 1 + (0.050f * open + 0.002f) / OUT : 0.0001f;
        about(0, CORE, size, 0, 0, 0, 0, local);
        after(head, local, m[14 + i]);
    }
    /* The rings: the shaft's place and turn, their own size. */
    for (int i = 0; i < 4; i++) {
        const float* from = m[1 + 2 * i];
        float *to = m[17 + i], size = 1;
        for (int k = 0; k < 3; k++) {
            float n = root(from[4 * k] * from[4 * k] + from[4 * k + 1] * from[4 * k + 1] + from[4 * k + 2] * from[4 * k + 2]);
            if (!(n > 1e-4f)) n = 1;
            for (int r = 0; r < 3; r++) to[4 * k + r] = from[4 * k + r] / n * size;
            to[4 * k + 3] = 0;
        }
        for (int r = 0; r < 3; r++) to[12 + r] = from[8 + r] * RING[i] + from[12 + r] - to[8 + r] * RING[i];
        to[15] = 1;
    }
}
