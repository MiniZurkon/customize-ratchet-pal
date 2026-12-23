/* The Shade's scarf: two tails, each a chain of pieces that trails behind him.
 *
 * It hangs from the turns round his neck (the prop shade-scarf-neck on joint 5). Each tick scarf_step takes
 * where that joint was in the last picture, in the world. What pulls a tail is its weight and the air he moves
 * through, by his speed over the last ticks, not one tick's: a step, a bob of his chest or a picture the port
 * leaves out does not shake it. The first piece swings to that pull on a soft spring, and each piece follows
 * the one before it a little late, so a turn, a start or a stop runs down the tail as a wave. The pieces are
 * only ever turned, so a tail cannot stretch or fly off. Then each gets its place in the joint's own frame, for
 * prop_attach, held off his back: a piece is stiff, and laps a little over the next.
 *
 * Nothing here calls the port: courier_armor.c does (draw_scarf). Units are the game's, a tick a time. */
#include <stdint.h>
#include "scarf.h"

#define STEADY 0.15f      /* how soon his speed counts */
#define LIFT 2.3f         /* the air's pull against the weight's, at any great speed */
#define HALF 0.07f        /* the speed for half of LIFT (he runs at about 0.12 to 0.15) */
#define SPRING 0.032f     /* the first piece's swing: how hard it is pulled */
#define SETTLE 0.20f      /* and how soon it comes to rest */
#define FOLLOW 0.36f      /* how soon a piece follows the one before it */
#define WAVE 0.15f        /* the ripple as he runs, at the end of a tail */
#define SWAY 0.05f        /* the air's as he stands */
#define STILL 6           /* this many ticks with no new picture: he is held still, and the air goes on */
#define JUMP 1.0f         /* the joint moved this far in a tick: put there by the game, not walked */

static const struct { float at[3], aside, size, wall; } TAILS[SCARF_TAILS] = {
    {{-0.1203f, 0.028f, 0.1535f}, 0.06f, 1.0f, -0.158f},
    {{-0.1023f, 0.128f, 0.1455f}, 0.42f, 0.80f, -0.136f},
};

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}
float sine(float x) {
    float y;
    while (x > 3.14159265f) x -= 6.28318531f;
    while (x < -3.14159265f) x += 6.28318531f;
    y = 1.27323954f * x - 0.405284735f * x * (x < 0 ? -x : x);
    return 0.225f * (y * (y < 0 ? -y : y) - y) + y;
}
static float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

/* `v` to length 1; 0 when it has none. */
static int unit(float* v) {
    float n = dot(v, v);
    if (!(n > 1e-10f)) return 0;
    n = 1 / root(n);
    for (int k = 0; k < 3; k++) v[k] *= n;
    return 1;
}

/* How far back his back and shoulders reach at the height `z` of the joint's frame, and the hood above. */
static float wall_at(float wall, float z) {
    if (z > 0.10f) wall -= z - 0.10f < 0.22f ? z - 0.10f : 0.22f;
    if (z < -0.12f) wall -= z > -0.16f ? 0.5f * (-0.12f - z) : 0.02f;
    return wall;
}

int scarf_step(scarf* s, const float frame[16], float pieces[SCARF_TAILS][SCARF_LINKS][16]) {
    float m[16], next[16], moved[3], far = 0, same = 0, pace, flow, back[3], pull;

    /* The same picture as at the last tick: the port left one out, or he is held still. */
    for (int k = 0; k < 16; k++) same += frame[k] == s->last[k];
    if (s->set && same == 16 && s->still < STILL) {
        s->still++;
        return 0;
    }

    /* The joint's three axes at length 1. */
    for (int k = 0; k < 16; k++) m[k] = frame[k];
    for (int k = 0; k < 3; k++)
        if (!unit(m + 4 * k)) return 0;
    for (int k = 0; k < 3; k++) {
        moved[k] = (frame[12 + k] - s->last[12 + k]) / (float)(s->still + 1);
        far += moved[k] * moved[k];
    }
    /* The pieces are drawn on the joint as it will be in the next picture: about as far on from this one as
     * this one is from the last. */
    for (int k = 0; k < 12; k++) next[k] = m[k] + (s->set ? (frame[k] - s->last[k]) / (float)(s->still + 1) : 0);
    for (int k = 0; k < 3; k++) if (!unit(next + 4 * k)) return 0;
    for (int k = 0; k < 16; k++) s->last[k] = frame[k];
    s->still = same == 16 ? STILL : 0;
    if (!(far < JUMP * JUMP)) s->set = 0;

    /* Behind him, level. */
    back[0] = -m[0], back[1] = -m[1], back[2] = 0;
    if (!unit(back)) for (int k = 0; k < 3; k++) back[k] = s->set ? s->behind[k] : (float)(k == 0);
    for (int k = 0; k < 3; k++) {
        if (!s->set) s->speed[k] = 0, s->behind[k] = back[k];
        else s->speed[k] += (moved[k] - s->speed[k]) * STEADY, s->behind[k] += (back[k] - s->behind[k]) * 0.2f;
    }
    pace = root(s->speed[0] * s->speed[0] + s->speed[1] * s->speed[1]);
    flow = pace / (pace + HALF);
    pull = pace > 1e-5f ? LIFT * flow / pace : 0;
    s->clock = s->clock >= SCARF_CLOCK - 1 ? 0 : s->clock + 1;

    for (int t = 0; t < SCARF_TAILS; t++) {
        float (*way)[3] = s->way[t], link = SCARF_LINK * TAILS[t].size, to[3], wide[3], at[3];

        /* Where the tail would point: its weight, the air, and a little off him; up and down, at most level. */
        to[0] = -s->speed[0] * pull + 0.16f * s->behind[0];
        to[1] = -s->speed[1] * pull + 0.16f * s->behind[1];
        to[2] = -1 - 4.5f * s->speed[2];
        to[2] = to[2] > 0.15f ? 0.15f : to[2] < -1.7f ? -1.7f : to[2];
        /* The second one stands a little to his side. */
        to[0] += 0.5f * TAILS[t].aside * s->behind[1];
        to[1] -= 0.5f * TAILS[t].aside * s->behind[0];
        unit(to);

        for (int k = 0; k < 3; k++) {
            if (!s->set) {
                s->turn[t][k] = 0;
                for (int i = 0; i < SCARF_LINKS; i++) way[i][k] = to[k];
                continue;
            }
            for (int i = SCARF_LINKS - 1; i > 0; i--) way[i][k] += (way[i - 1][k] - way[i][k]) * FOLLOW;
            s->turn[t][k] += (to[k] - way[0][k]) * SPRING - s->turn[t][k] * SETTLE;
            way[0][k] += s->turn[t][k];
        }

        /* The pieces: along, their width as level across him as that lets them be. */
        wide[0] = TAILS[t].aside, wide[1] = 1, wide[2] = 0;
        for (int k = 0; k < 3; k++) at[k] = TAILS[t].at[k];
        for (int i = 0; i < SCARF_LINKS; i++) {
            float d[3], g[3], w[3], u[3], *o = pieces[t][i], k0 = TAILS[t].size, slip, room;
            float end = (float)(i + 1) / SCARF_LINKS, turn = 6.28318531f * (float)s->clock / SCARF_CLOCK;
            /* The ripple runs down it, seen in the picture only: nothing comes of it at the next tick. */
            float up = WAVE * flow * end * sine(7 * turn - 0.40f * (float)i + 1.9f * (float)t);
            float side = (0.6f * WAVE * flow) * end * sine(5 * turn - 0.30f * (float)i + 0.8f * (float)t)
                         + SWAY * end * sine(2 * turn - 0.25f * (float)i + 1.3f * (float)t);
            for (int k = 0; k < 3; k++) g[k] = way[i][k];
            if (!unit(g)) g[0] = 0, g[1] = 0, g[2] = -1;
            g[0] += side * -s->behind[1], g[1] += side * s->behind[0], g[2] += up;
            unit(g);
            for (int k = 0; k < 3; k++) d[k] = dot(next + 4 * k, g);
            unit(d);

            /* Not into his back: as far out as the wall there asks, the rest of it as it was. */
            room = (wall_at(TAILS[t].wall, at[2] + d[2] * link) - at[0]) / link;
            if (room < -0.8f) room = -0.8f;
            if (d[0] > room) {
                float rest = root(d[1] * d[1] + d[2] * d[2]), full = root(1 - (room > 0.9f ? 0.81f : room * room));
                d[0] = room > 0.9f ? 0.9f : room;
                if (rest > 0.05f) d[1] *= full / rest, d[2] *= full / rest;
                else d[1] = 0, d[2] = -full;
            }

            slip = dot(d, wide);
            for (int k = 0; k < 3; k++) w[k] = wide[k] - d[k] * slip;
            if (!unit(w)) for (int k = 0; k < 3; k++) w[k] = wide[k];
            for (int k = 0; k < 3; k++) wide[k] = 0.75f * w[k] + 0.25f * (k == 1 ? 1 : k == 0 ? TAILS[t].aside : 0);
            unit(wide);
            u[0] = d[1] * w[2] - d[2] * w[1], u[1] = d[2] * w[0] - d[0] * w[2], u[2] = d[0] * w[1] - d[1] * w[0];
            for (int k = 0; k < 3; k++) o[k] = d[k] * k0, o[4 + k] = w[k] * k0, o[8 + k] = u[k] * k0, o[12 + k] = at[k];
            o[3] = o[7] = o[11] = 0;
            o[15] = 1;
            for (int k = 0; k < 3; k++) at[k] += d[k] * link;
        }
    }
    s->set = 1;
    return 1;
}
