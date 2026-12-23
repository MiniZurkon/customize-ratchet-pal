/* Monkey Business, the Clockwork's pipe wrench: a choice of the Wrench row, drawn in the wrench's place as the Candy Cane is
 * (cane.c, which holds and bends it). Two meshes on the same joints (assets/original/monkey-armor.glb and monkey-glow.glb, the
 * second drawn as added light): 0 to 8 along the shaft, the cane's own, the head on the last; and from those:
 * - 9 to 11, the shaft's sleeves.
 * - 12, the lower jaw with the rods of its two pistons, and 13, the screw round the shank under it. A swing drives it open;
 *   as the swing goes over its best, or at once where it hits something, it snaps shut, with a blast of steam (`blast`,
 *   which courier_armor.c draws from `whistle`).
 * - 14 and 15, the needles of the two dials.
 * - 16, a flash between the jaws, and 17 to 42 sparks, where it hits: they fly on their own in the world, fall, and hop once
 *   or twice off the ground he stands on. */
#include "cane.h"

float sine(float x); /* scarf.c's */
#include "bend.h"
#include "monkey_rest.h"

enum { SLEEVES = 3, SPARKS = MONKEY_SPARKS, FLASH = 6 };

static float chance(monkey_state* s) { /* 0 to 1 */
    s->seed = s->seed * 1664525u + 1013904223u;
    return (float)(s->seed >> 8) * (1.0f / 16777216.0f);
}

/* A joint about `at` with its z along `z`, `wide` and `tall` times over; `x`: about across it. */
static void put(const float* x0, const float* z0, float wide, float tall, const float* at, float* m) {
    float x[3], y[3], z[3], d;
    for (int k = 0; k < 3; k++) x[k] = x0[k], z[k] = z0[k];
    if (!unit(z)) z[0] = z[1] = 0, z[2] = 1;
    d = x[0] * z[0] + x[1] * z[1] + x[2] * z[2];
    for (int k = 0; k < 3; k++) x[k] -= d * z[k];
    if (!unit(x)) {
        x[0] = z[2], x[1] = 0, x[2] = -z[0];
        if (!unit(x)) x[0] = 1, x[1] = x[2] = 0;
    }
    across(z, x, y);
    frame_at(x, y, z, wide, at, 0, m);
    for (int k = 0; k < 3; k++) m[8 + k] = z[k] * tall;
}

/* A part of the head's: `m` is the head's joint, turned by `by` about the way `a` (length 1) at `at`, and `down` along the shank. */
static void part_of(const float* head, const float* at, const float* a, float by, float down, float* m) {
    float s = sine(by), c = sine(by + 1.57079633f), r[9], to[3];
    for (int i = 0; i < 3; i++) {
        int n = (i + 1) % 3, l = (i + 2) % 3;
        r[3 * i + i] = c + a[i] * a[i] * (1 - c);
        r[3 * i + n] = a[i] * a[n] * (1 - c) + a[l] * s;
        r[3 * i + l] = a[i] * a[l] * (1 - c) - a[n] * s;
    }
    for (int k = 0; k < 3; k++) to[k] = at[k] - r[k] * at[0] - r[3 + k] * at[1] - r[6 + k] * at[2] - (k == 2 ? down : 0);
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i < 3; i++) m[4 * i + k] = head[k] * r[3 * i] + head[4 + k] * r[3 * i + 1] + head[8 + k] * r[3 * i + 2];
        m[12 + k] = head[k] * to[0] + head[4 + k] * to[1] + head[8 + k] * to[2] + head[12 + k];
    }
    m[3] = m[7] = m[11] = 0;
    m[15] = 1;
}

/* A place of the head's in the world. */
static void in_world(const float* grip, const float* head, const float* at, float* to) {
    float p[3];
    for (int k = 0; k < 3; k++) p[k] = head[k] * at[0] + head[4 + k] * at[1] + head[8 + k] * at[2] + head[12 + k];
    for (int k = 0; k < 3; k++) to[k] = grip[k] * p[0] + grip[4 + k] * p[1] + grip[8 + k] * p[2] + grip[12 + k];
}

void monkey_pose(monkey_state* s, const float grip[16], float floor, float m[MONKEY_JOINTS][16]) {
    static const float UP[3] = {0, 0, 1}, NONE[3] = {0, 0, 0};
    const float* head = m[8];
    float run = 0, turn = 1, want, way[3], each[3], bite[3], one, out[3], shake;
    int make = 0;

    for (int k = 0; k < 3; k++) {
        float by = head[8 + k] * (START + LONG) + head[12 + k] - (k == 2 ? START : 0);
        run += by * by;
        way[k] = grip[8 + k];
        each[k] = root(grip[4 * k] * grip[4 * k] + grip[4 * k + 1] * grip[4 * k + 1] + grip[4 * k + 2] * grip[4 * k + 2]);
    }
    run = root(run) / LONG;
    if (!unit(way) || !(each[0] > 1e-6f) || !(each[1] > 1e-6f) || !(each[2] > 1e-6f)) return;
    one = each[2] * UNIT; /* one of the game's units, as it is drawn */
    if (s->set) turn = way[0] * s->way[0] + way[1] * s->way[1] + way[2] * s->way[2];
    for (int k = 0; k < 3; k++) s->way[k] = way[k];
    if (!s->set) {
        for (int i = 0; i < SPARKS; i++) s->life[i] = 0;
        if (!s->seed) s->seed = 11;
        s->flash = s->hit = s->blast = 0;
    }
    s->set = 1;
    s->clock = s->clock >= 12599 ? 0 : s->clock + 1;

    /* How hard it is driven: the shaft running out, or the whole of it turning over in the air (thrown). */
    want = held((run - 1.10f) * 2.2f, 0, 1);
    if (turn < 0.93f) s->spun = 10;
    if (s->spun > 0) {
        s->spun--;
        want = want > 0.7f ? want : 0.7f;
    }
    s->open += (want - s->open) * (want > s->open ? 0.50f : 0.12f);
    s->open = s->open < 0.002f ? 0 : held(s->open, 0, 1);

    /* The jaw: driven open, then let go. */
    if (run > s->best) s->best = run;
    if (s->spun > 0) s->best = run; /* thrown, it stays open till it is back */
    if (!s->shut && s->jaw > 0.55f && (s->hit || s->spun == 1 || run < s->best - 0.16f * (s->best - 1))) s->shut = 1;
    if (s->jaw <= 0 && want < 0.02f) s->best = 0, s->shut = 0; /* ready for the next */
    if (s->shut) {
        s->push -= 0.15f;
        if (s->jaw > 0.45f && s->jaw + s->push <= 0.45f) s->blast = 8;
    } else {
        s->push += (held(want * 1.6f, 0, 1) - s->jaw) * 0.30f - s->push * 0.42f;
    }
    s->jaw += s->push;
    if (s->jaw > 1.04f) s->jaw = 1.04f, s->push = 0;
    if (!(s->jaw > 0)) {
        s->jaw = 0;
        s->push = s->push < -0.12f ? s->push * -0.22f : 0;
    }

    for (int i = 0; i < SLEEVES; i++) {
        float at[3], x[3], z[3];
        along((const float (*)[16])m, (SLEEVE[i] - START) / LONG, at, x, z);
        put(x, z, 1, 1, at, m[9 + i]);
        for (int k = 0; k < 3; k++) m[9 + i][12 + k] = at[k] - m[9 + i][8 + k] * SLEEVE[i];
    }
    part_of(head, NONE, UP, 0, s->jaw * SLIDE, m[12]);
    part_of(head, NONE, UP, -9.0f * s->jaw, s->jaw * SLIDE, m[13]);
    /* The needles: low as it hangs, over to the red as it is driven, and past it at a blow. */
    want = s->flash > 0 ? 1.12f : 0.10f + 0.80f * s->open;
    s->load += (want - s->load) * 0.35f;
    shake = 0.05f * (0.3f + s->load) * sine(6.2831853f * (float)(s->clock % 7) / 7);
    for (int i = 0; i < 2; i++) part_of(head, DIAL[i][0], DIAL[i][1], 1.95f - 3.95f * s->load - shake, 0, m[14 + i]);

    /* Where it hits. */
    in_world(grip, head, BITE, bite);
    in_world(grip, head, WHISTLE, s->whistle);
    if (s->hit) {
        float away = 0;
        for (int k = 0; k < 3; k++) {
            out[k] = bite[k] - s->struck[k]; /* back from what it hit, and up */
            if (k == 2) out[k] = out[k] > 0 ? out[k] * 0.4f : 0;
            away += out[k] * out[k];
        }
        if (!(away > 1e-4f) || !unit(out)) out[0] = out[1] = 0, out[2] = 1;
        s->flash = FLASH;
        s->hit = 0;
        make = 22;
    }
    if (s->flash > 0) s->flash--;
    {
        float at[3], x[3] = {1, 0, 0}, z[3] = {0, 0.3f, 1}, big = (float)s->flash / FLASH;
        for (int k = 0; k < 3; k++) at[k] = head[k] * BITE[0] + head[4 + k] * BITE[1] + head[8 + k] * BITE[2] + head[12 + k];
        big = big > 0 ? 0.55f + 1.15f * big : 0.001f;
        put(x, z, big, big, at, m[16]);
    }
    for (int i = 0; i < SPARKS; i++) {
        float at[3], z[3], x[3] = {1, 0.2f, 0}, fast, size;
        if (make > 0 && (s->life[i] <= 0 || SPARKS - i <= make)) { /* new ones, over the oldest places if need be */
            float hard = 0.045f + 0.085f * chance(s);
            make--;
            s->life[i] = s->last[i] = 13 + (int32_t)(20 * chance(s));
            for (int k = 0; k < 3; k++) {
                s->spark[i][k] = bite[k];
                s->fly[i][k] = one * hard * (0.55f * out[k] + 2.4f * (chance(s) - 0.5f) + (k == 2 ? 0.25f : 0));
            }
        } else if (s->life[i] > 0) {
            s->life[i]--;
            s->fly[i][2] -= 0.0058f * one;
            for (int k = 0; k < 3; k++) {
                s->fly[i][k] *= 0.985f;
                s->spark[i][k] += s->fly[i][k];
            }
            if (s->spark[i][2] < floor + 0.02f * one && s->fly[i][2] < 0) {
                s->spark[i][2] = floor + 0.02f * one;
                s->fly[i][2] *= -0.45f;
                s->fly[i][0] *= 0.7f, s->fly[i][1] *= 0.7f;
            }
        }
        size = 0;
        for (int k = 0; k < 3; k++) { /* back in the mesh, drawn out along its flight */
            const float *g = grip + 4 * k, *p = s->life[i] > 0 ? s->spark[i] : bite, *f = s->fly[i];
            at[k] = ((p[0] - grip[12]) * g[0] + (p[1] - grip[13]) * g[1] + (p[2] - grip[14]) * g[2]) / (each[k] * each[k]);
            z[k] = s->life[i] > 0 ? (f[0] * g[0] + f[1] * g[1] + f[2] * g[2]) / (each[k] * each[k]) : k == 2;
            size += s->fly[i][k] * s->fly[i][k];
        }
        fast = held(root(size) / (0.05f * one), 0.45f, 2.6f);
        size = s->life[i] > 0 ? 0.45f + 0.75f * (float)s->life[i] / (float)s->last[i] : 0.001f;
        put(x, z, size, s->life[i] > 0 ? size * fast : size, at, m[17 + i]);
    }
}
