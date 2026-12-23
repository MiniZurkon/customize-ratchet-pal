/* The Champion's cape and the plume of its helm.
 *
 * The cape is one mesh on a net of joints, 7 across and 9 down (assets/original/knight-cape.glb), fixed to his chest and
 * bent with prop_set_skin. It moves as the Shade's scarf does (scarf.c): not as loose cloth, which his strides, his legs and
 * his tail can throw anywhere, but row by row. What it is pulled by is its weight and the air he moves through, by his speed
 * over the last ticks; the first row swings to that on a soft spring, and each row follows the one above a little late, so a
 * turn, a start or a stop runs down it as a wave. How far a row may lean is limited (LEAN, ASIDE), whatever he does. Every
 * row keeps the width and the bow it has at rest: it cannot crumple, stretch or fly off. Then it is moved back, a row at a
 * time, from his back and his heels. Nothing of that is remembered as speed.
 * From the middle down the cape is slit, so that the tail goes through it: the joints 63 to 66 are the right half's edge there.
 * The plume is a line of 8 points that are drawn to where the helm has them, late, and later towards the end.
 *
 * Nothing here calls the port: courier_armor.c does (draw_cape, draw_plume). Units are the game's, a tick a time. */
#include "cape.h"
#include "cape_rest.h"

float sine(float x); /* scarf.c's */

#define STEADY 0.13f     /* how soon his speed counts */
#define HALF 0.07f       /* the speed for half of the air's pull (he runs at about 0.12 to 0.15) */
#define LIFT 0.86f       /* the air's pull against the weight's, at any great speed */
#define LEAN 0.72f       /* back from straight down, at most: this to 1, some 36 degrees */
#define ASIDE 0.16f      /* and to a side: 9 degrees */
#define SPRING 0.030f    /* the first row's swing: how hard it is pulled */
#define DAMP 0.24f       /* and how soon it comes to rest */
#define FOLLOW 0.30f     /* how soon a row follows the one above it */
#define JUMP 1.0f        /* he moved this far in a tick: put there by the game, not walked */
enum { ROUND = 480, STILL = 6, WAYS = CAPE_ROWS - 1, MIDDLE = 3 };

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}
static float held(float x, float low, float high) { return !(x > low) ? low : x > high ? high : x; }
static float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static int unit(float* v) {
    float n = dot(v, v);
    if (!(n > 1e-12f)) return 0;
    n = 1 / root(n);
    for (int k = 0; k < 3; k++) v[k] *= n;
    return 1;
}
static void across(const float* a, const float* b, float* out) {
    for (int k = 0; k < 3; k++) out[k] = a[(k + 1) % 3] * b[(k + 2) % 3] - a[(k + 2) % 3] * b[(k + 1) % 3];
}
/* `t` of the way from a to b, kept between them. */
static float from_to(float t, float a, float b) { return a + (b - a) * held(t, 0, 1); }

/* A frame with its axes at length 1; 0 when it has none. */
static int squared(const float* from, float* m) {
    for (int k = 0; k < 16; k++) m[k] = from[k];
    for (int k = 0; k < 3; k++) if (!unit(m + 4 * k)) return 0;
    return 1;
}
static void into(const float* m, const float* p, float* local) { /* the world's into the frame */
    float by[3] = {p[0] - m[12], p[1] - m[13], p[2] - m[14]};
    for (int k = 0; k < 3; k++) local[k] = dot(m + 4 * k, by);
}
static void out_of(const float* m, const float* local, float* p) {
    for (int k = 0; k < 3; k++) p[k] = m[k] * local[0] + m[4 + k] * local[1] + m[8 + k] * local[2] + m[12 + k];
}

/* The joint at row r, column c; `half`: 1 his right half (columns 0 to 3), 0 his left (3 to 6). */
static int knot(int r, int c, int half) { return c == 3 && r > CAPE_SLIT && half ? CAPE_ROWS * CAPE_COLS + r - CAPE_SLIT - 1 : r * CAPE_COLS + c; }

/* How far back his armor reaches at the place `q` of a frame: `deep` in the middle, less to the sides. */
static float wall(float deep, float side, float y) {
    float t = 1 - y * y / (side * side);
    return t > 0 ? -deep * root(t) : 0;
}

/* Which way the net runs at a joint: across it, down it and out of it. */
static int ways(const float (*p)[3], int j, float m[3][3]) {
    int r = j < CAPE_ROWS * CAPE_COLS ? j / CAPE_COLS : j - CAPE_ROWS * CAPE_COLS + CAPE_SLIT + 1, c = j < CAPE_ROWS * CAPE_COLS ? j % CAPE_COLS : 3;
    int own = j >= CAPE_ROWS * CAPE_COLS, half = own || c < 3; /* past the slit's top the middle column is his left half's */
    int c0 = c > 0 ? c - 1 : c, c1 = c < CAPE_COLS - 1 ? c + 1 : c, r0 = r > 0 ? r - 1 : r, r1 = r < CAPE_ROWS - 1 ? r + 1 : r;
    const float *a, *b, *u, *d;
    if (r > CAPE_SLIT && c == 3) {
        if (own) c1 = 3;
        else c0 = 3;
    }
    a = p[knot(r, c0, half)], b = p[knot(r, c1, half)], u = p[knot(r0, c, half)], d = p[knot(r1, c, half)];
    for (int k = 0; k < 3; k++) m[0][k] = b[k] - a[k], m[1][k] = d[k] - u[k];
    if (!unit(m[1])) return 0;
    {
        float along = dot(m[0], m[1]);
        for (int k = 0; k < 3; k++) m[0][k] -= along * m[1][k];
    }
    if (!unit(m[0])) return 0;
    across(m[0], m[1], m[2]);
    return 1;
}

/* The joint that takes the mesh's place `rest`, turned as `was`, to `at`, turned as `is`. */
static void joint_of(const float was[3][3], const float is[3][3], const float* rest, const float* at, float* m) {
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < 3; i++) m[4 * k + i] = is[0][i] * was[0][k] + is[1][i] * was[1][k] + is[2][i] * was[2][k];
    for (int i = 0; i < 3; i++) m[12 + i] = at[i] - m[i] * rest[0] - m[4 + i] * rest[1] - m[8 + i] * rest[2];
    m[3] = m[7] = m[11] = 0;
    m[15] = 1;
}

/* His speed over the last ticks, and whether there is anything new. 1: go on; 0: the same picture; -1: begin again. */
static int followed(const float* frame, float* last, float* speed, int32_t set, int32_t* still) {
    float far = 0, by;
    int same = 0;
    for (int k = 0; k < 16; k++) same += frame[k] == last[k];
    if (set && same == 16 && *still < STILL) {
        ++*still;
        return 0;
    }
    for (int k = 0; k < 3; k++) {
        by = (frame[12 + k] - last[12 + k]) / (float)(*still + 1);
        far += by * by;
        speed[k] = set ? speed[k] + (by - speed[k]) * STEADY : 0;
    }
    for (int k = 0; k < 16; k++) last[k] = frame[k];
    *still = same == 16 ? STILL : 0;
    if (!set || !(far < JUMP * JUMP)) {
        speed[0] = speed[1] = speed[2] = 0;
        return -1;
    }
    return 1;
}

/* A row's way in his own terms: back, aside and up; leaning no further than it may. */
static void bounded(float* way, const float* back, const float* side) {
    float b = dot(way, back), a = dot(way, side), down = -way[2];
    down = down > 0.2f ? down : 0.2f;
    b = held(b / down, 0.02f, LEAN);
    a = held(a / down, -ASIDE, ASIDE);
    for (int k = 0; k < 3; k++) way[k] = back[k] * b + side[k] * a - (float)(k == 2);
    unit(way);
}

int cape_step(cape* c, const float chest[16], const float limb[CAPE_LIMBS][16], int known, int packed, float joints[CAPE_JOINTS][16]) {
    float m[16], next[16], old[16], hips[16], side[3], to[3], spine[3], local[CAPE_JOINTS][3], at[CAPE_JOINTS][3], need[CAPE_ROWS], pace, flow, turn;
    const float* back = c->behind;
    int go;

    for (int k = 0; k < 16; k++) old[k] = c->last[k];
    go = followed(chest, c->last, c->speed, c->set, &c->still);
    if (!go || !squared(chest, m)) return 0;
    /* The mesh is drawn on his chest as it will be in the next picture: about as far on from this one as this one is from
     * the last. */
    for (int k = 0; k < 16; k++) next[k] = m[k];
    if (go > 0 && squared(old, old)) {
        for (int k = 0; k < 12; k++) next[k] += held(m[k] - old[k], -0.2f, 0.2f);
        squared(next, next);
    }
    c->clock = c->clock >= ROUND - 1 ? 0 : c->clock + 1;
    turn = 6.28318531f * (float)c->clock / ROUND;

    /* Behind him, level: slowly, so a twist of his chest is not a turn. */
    to[0] = -m[0], to[1] = -m[1], to[2] = 0;
    if (!unit(to)) for (int k = 0; k < 3; k++) to[k] = c->set ? c->behind[k] : (float)(k == 0);
    for (int k = 0; k < 3; k++) c->behind[k] = go < 0 ? to[k] : c->behind[k] + (to[k] - c->behind[k]) * 0.16f;
    if (!unit(c->behind)) for (int k = 0; k < 3; k++) c->behind[k] = to[k];
    side[0] = back[1], side[1] = -back[0], side[2] = 0; /* his left */

    pace = root(c->speed[0] * c->speed[0] + c->speed[1] * c->speed[1]);
    flow = pace / (pace + HALF);
    /* Where it would point: its weight, the air, and a little off him. It fills as he falls and is pressed down as he rises. */
    for (int k = 0; k < 2; k++) to[k] = (pace > 1e-5f ? -c->speed[k] / pace * LIFT * flow : 0) + back[k] * (0.12f + held(-c->speed[2] * 1.6f, -0.05f, 0.34f));
    to[2] = -1;
    bounded(to, back, side);
    if (go < 0) {
        for (int k = 0; k < 3; k++) {
            c->turn[k] = 0;
            for (int r = 0; r < WAYS; r++) c->way[r][k] = to[k];
        }
        for (int r = 0; r < CAPE_ROWS; r++) c->off[r] = 0;
        c->set = 1;
    }
    for (int r = WAYS - 1; r > 0; r--)
        for (int k = 0; k < 3; k++) c->way[r][k] += (c->way[r - 1][k] - c->way[r][k]) * FOLLOW;
    for (int k = 0; k < 3; k++) {
        c->turn[k] += (to[k] - c->way[0][k]) * SPRING - c->turn[k] * DAMP;
        c->way[0][k] += c->turn[k];
    }
    for (int r = 0; r < WAYS; r++) bounded(c->way[r], back, side);

    /* The rows, each with its width and its bow as at rest: across him as his shoulders are at the top, as he goes further down. */
    out_of(next, CAPE_REST[MIDDLE], spine);
    for (int i = 0; i < CAPE_COLS; i++) out_of(next, CAPE_REST[i], at[i]);
    for (int r = 1; r < CAPE_ROWS; r++) {
        const float *here = CAPE_REST[r * CAPE_COLS + MIDDLE], *above = CAPE_REST[(r - 1) * CAPE_COLS + MIDDLE];
        float by[3] = {here[0] - above[0], here[1] - above[1], here[2] - above[2]}, way[3], wide[3], front[3], down = (float)r / WAYS, along = root(dot(by, by)), t;
        /* The air's own, seen in the picture only: nothing comes of it at the next tick. */
        float wave = down * (0.030f * sine(2 * turn - 0.5f * (float)r) + 0.085f * flow * sine(7 * turn - 0.75f * (float)r));
        float sway = down * (0.022f * sine(turn - 0.3f * (float)r) + 0.030f * flow * sine(5 * turn - 0.5f * (float)r));
        /* Between his back and Clank it goes down his back, and hangs free from there. */
        for (int k = 0; k < 3; k++) way[k] = packed && r < 4 ? -next[8 + k] : c->way[r - 1][k] + back[k] * wave + side[k] * sway;
        unit(way);
        for (int k = 0; k < 3; k++) spine[k] += way[k] * along;
        t = held((float)r / 4, 0, 1);
        for (int k = 0; k < 3; k++) wide[k] = next[4 + k] * (1 - t) + side[k] * t;
        t = dot(wide, way);
        for (int k = 0; k < 3; k++) wide[k] -= t * way[k];
        if (!unit(wide)) for (int k = 0; k < 3; k++) wide[k] = side[k];
        across(way, wide, front); /* down by left: to the back; turned round just below */
        if (dot(front, back) > 0) for (int k = 0; k < 3; k++) front[k] = -front[k];
        for (int half = 1; half >= 0; half--)
            for (int i = half ? 0 : 3; i <= (half ? 3 : 6); i++) {
                int j = knot(r, i, half);
                const float* rest = CAPE_REST[j];
                /* The slit stands open round his tail, and each half flutters for itself. */
                float in = (float)(half ? i : 6 - i) / 3, open = r > CAPE_SLIT ? in * (r == CAPE_ROWS - 1 ? 0.018f : 0.030f) : 0;
                float y = rest[1] + (half ? -open : open), x = rest[0] - here[0], z = rest[2] - here[2];
                x += down * flow * 0.012f * sine(9 * turn - 0.8f * (float)r + 0.9f * (float)i) + (r > CAPE_SLIT ? 0.010f * down * flow * sine(6 * turn + (half ? 1.5f : 0)) : 0);
                for (int k = 0; k < 3; k++) at[j][k] = spine[k] + wide[k] * y + front[k] * x - way[k] * z;
            }
    }

    /* Off his back and his heels, a whole row at a time and straight back. */
    if (!(known & 1 << ON_HIPS) || !squared(limb[ON_HIPS], hips)) known &= ~(1 << ON_HIPS);
    for (int r = 0; r < CAPE_ROWS; r++) need[r] = 0;
    for (int j = CAPE_COLS; j < CAPE_JOINTS; j++) {
        int r = j < CAPE_ROWS * CAPE_COLS ? j / CAPE_COLS : j - CAPE_ROWS * CAPE_COLS + CAPE_SLIT + 1;
        float q[3], most, in, off = 0;
        into(next, at[j], q);
        in = -dot(next, back); /* how much of "back" is his chest's own */
        if (q[2] > -0.19f && in > 0.3f) {
            most = wall(from_to((0.0f - q[2]) / 0.12f, 0.128f, 0.090f), 0.215f, q[1]);
            off = (q[0] - most) / in;
        }
        if (off > need[r]) need[r] = off;
        if (known & 1 << ON_HIPS) {
            into(hips, at[j], q);
            in = -dot(hips, back);
            if (q[2] < 0.12f && q[2] > -0.20f && in > 0.3f) {
                most = q[2] > 0.02f ? from_to((q[2] - 0.02f) / 0.09f, 0.142f, 0.085f) : from_to((-0.07f - q[2]) / 0.10f, 0.142f, 0.090f);
                off = (q[0] - wall(most, 0.215f, q[1])) / in;
                if (off > need[r]) need[r] = off;
            }
        }
        for (int s = 0; s < 2; s++) { /* the thigh, and the shin to its heel */
            if (!(known & 1 << (ON_SHIN_L + s))) continue;
            for (int part = known & 1 << (ON_THIGH_L + s) ? 0 : 1; part < 2; part++) {
                const float *shin = limb[ON_SHIN_L + s], *a = part ? shin + 12 : limb[ON_THIGH_L + s] + 12;
                float b[3], down[3] = {shin[8], shin[9], shin[10]}, by[3], n[3], t, d, deep;
                if (!unit(down)) continue;
                for (int k = 0; k < 3; k++) b[k] = shin[12 + k] - (part ? 0.19f * down[k] : 0);
                for (int k = 0; k < 3; k++) by[k] = b[k] - a[k], n[k] = at[j][k] - a[k];
                t = dot(by, by);
                t = t > 1e-9f ? held(dot(n, by) / t, 0, 1) : 0;
                for (int k = 0; k < 3; k++) n[k] -= by[k] * t;
                d = dot(n, back);
                deep = 0.092f * 0.092f - (dot(n, n) - d * d); /* past its middle line, how far back it is thick */
                if (deep <= 0 || d < -0.30f) continue;
                off = held(root(deep) - d, 0, 0.16f);
                if (off > need[r]) need[r] = off;
            }
        }
    }
    for (int r = 1; r < CAPE_ROWS; r++) { /* no step between rows: what one needs, those beside it have most of */
        float most = need[r];
        for (int i = 1; i < CAPE_ROWS; i++) {
            float gap = 0.035f * (float)(i > r ? i - r : r - i);
            if (need[i] - gap > most && need[i] > 0) most = need[i] - gap;
        }
        c->off[r] += (most - c->off[r]) * (most > c->off[r] ? 0.55f : 0.16f); /* soon there, slowly back */
        c->off[r] = held(c->off[r], c->off[r - 1] - 0.045f, c->off[r - 1] + 0.045f); /* rather a heel through it than a fold in it */
    }
    for (int j = CAPE_COLS; j < CAPE_JOINTS; j++) {
        int r = j < CAPE_ROWS * CAPE_COLS ? j / CAPE_COLS : j - CAPE_ROWS * CAPE_COLS + CAPE_SLIT + 1;
        for (int k = 0; k < 3; k++) at[j][k] += back[k] * c->off[r];
    }

    for (int i = 0; i < CAPE_JOINTS; i++) into(next, at[i], local[i]);
    for (int i = 0; i < CAPE_JOINTS; i++) {
        float was[3][3], is[3][3];
        if (!ways(CAPE_REST, i, was) || !ways((const float (*)[3])local, i, is)) { /* no way to turn it: moved only */
            for (int k = 0; k < 9; k++) was[k / 3][k % 3] = is[k / 3][k % 3] = (float)(k % 4 == 0);
        }
        joint_of((const float (*)[3])was, (const float (*)[3])is, CAPE_REST[i], local[i], joints[i]);
    }
    return 1;
}

int plume_step(plume* s, const float head[16], float joints[PLUME_JOINTS][16]) {
    float m[16], local[PLUME_JOINTS][3], old[3], pace, flow;
    int go;
    for (int k = 0; k < 3; k++) old[k] = s->last[12 + k];
    go = followed(head, s->last, s->speed, s->set, &s->still);
    if (!go || !squared(head, m)) return 0;
    if (go < 0) {
        for (int i = 0; i < PLUME_JOINTS; i++) {
            out_of(m, PLUME_REST[i], s->at[i]);
            for (int k = 0; k < 3; k++) s->was[i][k] = s->at[i][k];
        }
        s->set = 1;
    }
    s->clock = s->clock >= ROUND - 1 ? 0 : s->clock + 1;
    pace = root(dot(s->speed, s->speed));
    flow = pace / (pace + HALF);
    if (go > 0)
        for (int i = 0; i < PLUME_JOINTS; i++)
            for (int k = 0; k < 3; k++) {
                float along = (m[12 + k] - old[k]) * 0.75f;
                s->at[i][k] += along;
                s->was[i][k] += along;
            }
    for (int i = 0; i < PLUME_JOINTS; i++) {
        float to[3], end = (float)i / (PLUME_JOINTS - 1), pull = from_to(end * 1.6f, 0.30f, 0.056f), turn = 6.28318531f * (float)s->clock / ROUND;
        float side = end * (0.00012f * sine(3 * turn - 2 * end) + 0.0011f * flow * sine(19 * turn - 3 * end));
        out_of(m, PLUME_REST[i], to);
        for (int k = 0; k < 3; k++) {
            float at = s->at[i][k], by = held(at - s->was[i][k], -0.45f, 0.45f);
            s->was[i][k] = at;
            if (i < 2) at = to[k];
            else at += by * 0.86f + (to[k] - at) * pull - s->speed[k] * 0.030f * end + m[4 + k] * side;
            s->at[i][k] = at;
        }
    }
    for (int turn = 0; turn < 3; turn++) /* as long as it is, from its foot up */
        for (int i = 2; i < PLUME_JOINTS; i++) {
            float by[3], rest = 0, d;
            for (int k = 0; k < 3; k++) {
                by[k] = s->at[i][k] - s->at[i - 1][k];
                rest += (PLUME_REST[i][k] - PLUME_REST[i - 1][k]) * (PLUME_REST[i][k] - PLUME_REST[i - 1][k]);
            }
            d = root(dot(by, by));
            if (!(d > 1e-6f)) continue;
            for (int k = 0; k < 3; k++) s->at[i][k] = s->at[i - 1][k] + by[k] * root(rest) / d;
        }
    for (int i = 0; i < PLUME_JOINTS; i++) into(m, s->at[i], local[i]);
    for (int i = 0; i < PLUME_JOINTS; i++) {
        float was[3][3], is[3][3];
        int a = i > 0 ? i - 1 : 0, b = i < PLUME_JOINTS - 1 ? i + 1 : i;
        for (int t = 0; t < 2; t++) {
            const float (*p)[3] = t ? (const float (*)[3])local : PLUME_REST;
            float (*w)[3] = t ? is : was, off;
            for (int k = 0; k < 3; k++) w[1][k] = p[b][k] - p[a][k], w[0][k] = (float)(k == 1);
            if (!unit(w[1])) w[1][0] = w[1][1] = 0, w[1][2] = 1;
            off = dot(w[0], w[1]);
            for (int k = 0; k < 3; k++) w[0][k] -= off * w[1][k];
            if (!unit(w[0])) w[0][0] = 1, w[0][1] = w[0][2] = 0;
            across(w[0], w[1], w[2]);
        }
        joint_of((const float (*)[3])was, (const float (*)[3])is, PLUME_REST[i], local[i], joints[i]);
    }
    return 1;
}
