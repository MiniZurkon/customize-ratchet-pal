/* The Stoker, the Whiteout's stove on a pole: a choice of the Wrench row, drawn in the wrench's place as the Candy Cane is
 * (cane.c, which holds and bends it). Two meshes on the same joints (assets/original/stoke-armor.glb and stoke-glow.glb, the
 * second drawn as added light): 0 to 8 along the shaft, the cane's own, the stove on the last; and from those:
 * - 9 to 12, the shaft's sleeves; the hot rod in them shows as it runs out, and 41 to 45 are the light between them.
 * - 13 and 14, the doors on the stove's two sides. A swing throws them open, and they clap shut.
 * - 15 to 19 the chimney's fire, 20 to 24 its heart: small at rest. It is a row of points in the world, each led by the one
 *   before it, a little late and never far, so it leans away from where he swings.
 * - 25 to 27 and 28 to 30, the fire out of each open door.
 * - 31 to 40, sparks: out of the chimney in a swing, then on their own until they go out. */
#include "cane.h"

float sine(float x); /* scarf.c's */
#include "bend.h"

#define STOVE (0.500f * UNIT)  /* its middle, up from the grip; the rest as in blade/stoke.py */
#define MOUTH_X (-0.2572f * UNIT)
#define MOUTH_Z (0.6268f * UNIT)
#define DOOR_X (0.004f * UNIT)
#define DOOR_Y (0.112f * UNIT)
#define HINGE_X (-0.069f * UNIT)
#define HINGE_Y (0.122f * UNIT)
#define TONGUE (0.075f * UNIT) /* from one joint of a fire to the next, as stored */
#define HEART (0.055f * UNIT)
#define LICK (0.075f * UNIT)
#define WIDE 2.05f             /* how far a door opens */
enum { SLEEVES = 4, FIRE = STOKE_FIRE, SPARKS = STOKE_SPARKS, GAPS = 5 };

static float wave(int32_t clock, int32_t of, float from) { return sine(6.2831853f * (float)(clock % of) / (float)of + from); }
static float chance(stoke_state* s) { /* 0 to 1 */
    s->seed = s->seed * 1664525u + 1013904223u;
    return (float)(s->seed >> 8) * (1.0f / 16777216.0f);
}

/* As frame_at, longer or shorter than wide. `z` to length 1; `x`: about across it. */
static void put(const float* x0, const float* z0, float wide, float tall, const float* at, float from, float* m) {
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
    for (int k = 0; k < 3; k++) {
        m[8 + k] = z[k] * tall;
        m[12 + k] = at[k] - m[8 + k] * from;
    }
}

/* A place or a way of the stove's, taken along by its joint. */
static void there(const float* m, float x, float y, float z, float w, float* to) {
    for (int k = 0; k < 3; k++) to[k] = m[k] * x + m[4 + k] * y + m[8 + k] * z + m[12 + k] * w;
}

void stoke_pose(stoke_state* s, const float grip[16], float m[STOKE_JOINTS][16]) {
    const float* stove = m[8];
    float run = 0, turn = 1, want, way[3], mouth[3], up[3], tip[3], out[3], past[3], each[3], inside[FIRE][3], one, burn, thick, step, far, flick, open;

    for (int k = 0; k < 3; k++) {
        float by = stove[8 + k] * (START + LONG) + stove[12 + k] - (k == 2 ? START : 0);
        run += by * by;
        way[k] = grip[8 + k];
        each[k] = root(grip[4 * k] * grip[4 * k] + grip[4 * k + 1] * grip[4 * k + 1] + grip[4 * k + 2] * grip[4 * k + 2]);
    }
    run = root(run) / LONG;
    if (!unit(way) || !(each[0] > 1e-6f) || !(each[1] > 1e-6f) || !(each[2] > 1e-6f)) return;
    one = each[2] * UNIT; /* one of the game's units, as it is drawn */
    if (s->set) turn = way[0] * s->way[0] + way[1] * s->way[1] + way[2] * s->way[2];
    for (int k = 0; k < 3; k++) s->way[k] = way[k];
    s->clock = s->clock >= 16099 ? 0 : s->clock + 1;

    /* How hard it is driven: the shaft running out, or the whole of it turning over in the air (thrown). */
    want = held((run - 1.10f) * 2.2f, 0, 1);
    if (turn < 0.93f) s->spun = 12;
    if (s->spun > 0) {
        s->spun--;
        want = 1;
    }
    s->open += (want - s->open) * (want > s->open ? 0.42f : 0.085f);
    open = s->open = s->open < 0.002f ? 0 : held(s->open, 0, 1);
    flick = 0.6f * wave(s->clock, 23, 0) + 0.4f * wave(s->clock, 10, 1);
    s->glow = 0.56f + 0.07f * flick + 0.35f * open;

    /* The doors: thrown wide, and back on their own weight, with a knock or two. */
    want = open > 0.40f ? 1 : 0;
    s->push += (want - s->door) * (want > 0 ? 0.26f : 0.075f) - s->push * (want > 0 ? 0.26f : 0.12f);
    s->door += s->push;
    if (!(s->door > 0)) {
        s->door = 0;
        s->push = s->push < -0.02f ? s->push * -0.36f : 0;
    }
    if (s->door > 1.10f) s->door = 1.10f, s->push *= -0.3f;
    for (int d = 0; d < 2; d++) {
        float by = d ? -1 : 1, a = WIDE * s->door, c = sine(a + 1.5707963f), n = sine(a) * by, *o = m[13 + d];
        for (int k = 0; k < 3; k++) {
            float x = stove[k], y = stove[4 + k];
            o[k] = x * c + y * n;
            o[4 + k] = y * c - x * n;
            o[8 + k] = stove[8 + k];
            o[12 + k] = stove[12 + k] + (x - o[k]) * HINGE_X + (y - o[4 + k]) * HINGE_Y * by;
        }
        o[3] = o[7] = o[11] = 0;
        o[15] = 1;
    }

    /* The sleeves, spread along the rod, each whole; and the light where it shows. */
    for (int i = 0; i < SLEEVES; i++) {
        float at[3], x[3], z[3], z0 = (0.1365f + 0.0310f * (float)i) * UNIT;
        along((const float (*)[16])m, (z0 - START) / LONG, at, x, z);
        put(x, z, 1, 1, at, z0, m[9 + i]);
    }
    for (int i = 0; i < GAPS; i++) {
        float at[3], x[3], z[3], big = open * open * (1 + 0.10f * wave(s->clock, 23, (float)i)) + 0.001f;
        along((const float (*)[16])m, 0.0075f + 0.2320f * (float)i, at, x, z);
        put(x, z, big, big * held(0.55f * run, 0.6f, 2.2f), at, 0, m[41 + i]);
    }

    /* The chimney's fire, in the world. */
    there(stove, MOUTH_X, 0, MOUTH_Z, 1, tip);
    there(stove, -0.12f, 0, 1, 0, up);
    for (int k = 0; k < 3; k++) {
        mouth[k] = grip[k] * tip[0] + grip[4 + k] * tip[1] + grip[8 + k] * tip[2] + grip[12 + k];
        out[k] = grip[k] * up[0] + grip[4 + k] * up[1] + grip[8 + k] * up[2];
    }
    if (!unit(out)) out[0] = out[1] = 0, out[2] = 1;
    for (int k = 0; k < 3; k++) out[k] = out[k] * (0.35f + 0.65f * open) + (k == 2 ? 0.65f * (1 - open) : 0); /* idle, it goes up */
    if (!unit(out)) out[0] = out[1] = 0, out[2] = 1;
    burn = (0.30f + 1.20f * open) * (1 + 0.13f * flick);
    thick = (0.44f + 0.86f * open) * (1 + 0.07f * wave(s->clock, 14, 2));
    step = 0.075f * one * burn;
    far = 0;
    for (int k = 0; k < 3; k++) far += (mouth[k] - s->fire[0][k]) * (mouth[k] - s->fire[0][k]);
    if (!s->set || !(far < 9)) { /* new, or he is somewhere else */
        for (int i = 0; i < FIRE; i++)
            for (int k = 0; k < 3; k++) s->fire[i][k] = mouth[k] + out[k] * step * (float)i;
        for (int i = 0; i < SPARKS; i++) s->life[i] = 0;
        if (!s->seed) s->seed = 7;
        s->set = 1;
    }
    for (int k = 0; k < 3; k++) s->fire[0][k] = mouth[k];
    for (int i = 1; i < FIRE; i++) {
        float by[3], d, *p = s->fire[i], *q = s->fire[i - 1];
        for (int k = 0; k < 3; k++) {
            p[k] += (q[k] + out[k] * step - p[k]) * 0.46f;
            by[k] = p[k] - q[k];
        }
        d = unit(by);
        if (!(d > 0))
            for (int k = 0; k < 3; k++) by[k] = out[k];
        { /* no sharper a bend than this from the one before it, so that it never folds */
            const float* led = i == 1 ? out : past;
            float c = by[0] * led[0] + by[1] * led[1] + by[2] * led[2], least = i == 1 ? 0.45f : 0.80f, side[3];
            if (c < least) {
                for (int k = 0; k < 3; k++) side[k] = by[k] - c * led[k];
                if (unit(side))
                    for (int k = 0; k < 3; k++) by[k] = led[k] * least + side[k] * root(1 - least * least);
                else
                    for (int k = 0; k < 3; k++) by[k] = led[k];
            }
        }
        for (int k = 0; k < 3; k++) past[k] = by[k];
        d = held(d, step * 0.80f, step * 1.22f);
        for (int k = 0; k < 3; k++) p[k] = q[k] + by[k] * d;
    }
    for (int i = 0; i < FIRE; i++) /* back in the mesh, and never still */
        for (int k = 0; k < 3; k++) {
            const float *g = grip + 4 * k, *p = s->fire[i];
            inside[i][k] = ((p[0] - grip[12]) * g[0] + (p[1] - grip[13]) * g[1] + (p[2] - grip[14]) * g[2]) / (each[k] * each[k]);
        }
    for (int h = 0; h < 2; h++)
        for (int i = 0; i < FIRE; i++) {
            float at[3], z[3], t = (float)i * (h ? HEART / TONGUE : 1), q, sway = 0.0060f * UNIT * (float)i * (0.45f + 0.55f * open);
            int j = t >= FIRE - 1 ? FIRE - 2 : (int)t, a = j > 0 ? j - 1 : 0, b = j + 2 < FIRE ? j + 2 : FIRE - 1;
            q = t - (float)j;
            for (int k = 0; k < 3; k++) {
                at[k] = inside[j][k] * (1 - q) + inside[j + 1][k] * q;
                z[k] = (inside[j + 1][k] - inside[a][k]) * (1 - q) + (inside[b][k] - inside[j][k]) * q;
            }
            at[0] += sway * wave(s->clock, h ? 17 : 25, -1.35f * (float)i);
            at[1] += sway * wave(s->clock, h ? 14 : 20, 2 - 1.20f * (float)i);
            put(stove + 4, z, thick, burn, at, (h ? HEART : TONGUE) * (float)i, m[(h ? 20 : 15) + i]);
        }

    /* Out of the doors, as far as they are open. */
    for (int d = 0; d < 2; d++)
        for (int i = 0; i < 3; i++) {
            float at[3], z[3], by = d ? -1 : 1, big = held(s->door * open * 1.15f, 0, 1) * (1 + 0.14f * wave(s->clock, 14, (float)(3 * d))) + 0.001f;
            float t = LICK * (float)i * big, sway = 0.007f * UNIT * (float)i * big * wave(s->clock, 20, 2.0f * (float)d - 1.3f * (float)i);
            there(stove, DOOR_X + sway, by * (DOOR_Y + t * 0.86f), STOVE - 0.020f * UNIT + t * 0.5f, 1, at);
            there(stove, 0, by * 0.86f, 0.5f, 0, z);
            put(stove, z, big, big, at, LICK * (float)i, m[25 + 3 * d + i]);
        }

    /* Sparks. */
    for (int i = 0, made = 0; i < SPARKS; i++) {
        float at[3], x[3] = {1, 0, 0}, z[3] = {0, 0, 1}, big;
        if (s->life[i] <= 0 && open > 0.35f && made < 2 && chance(s) < 0.55f) {
            made++;
            s->life[i] = s->last[i] = 12 + (int32_t)(16 * chance(s));
            for (int k = 0; k < 3; k++) {
                s->spark[i][k] = mouth[k];
                s->fly[i][k] = one * (out[k] * (0.022f + 0.030f * chance(s)) + 0.026f * (chance(s) - 0.5f));
            }
        } else if (s->life[i] > 0) {
            s->life[i]--;
            s->fly[i][2] -= 0.0011f * one;
            for (int k = 0; k < 3; k++) s->spark[i][k] += s->fly[i][k];
        }
        big = s->life[i] > 0 ? 0.35f + 0.9f * (float)s->life[i] / (float)s->last[i] : 0.001f;
        for (int k = 0; k < 3; k++) {
            const float *g = grip + 4 * k, *p = s->life[i] > 0 ? s->spark[i] : mouth;
            at[k] = ((p[0] - grip[12]) * g[0] + (p[1] - grip[13]) * g[1] + (p[2] - grip[14]) * g[2]) / (each[k] * each[k]);
        }
        put(x, z, big, big, at, 0, m[31 + i]);
    }
}
