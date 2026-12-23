/* The Santa Hat's floppy end and the lower part of the beard: links that hang, lag and bounce.
 *
 * Each link has a way it would point at rest: the hat's go from up over to hanging down by his left ear, the
 * beard's down. It swings to that on a soft spring, in the world, pushed by the air as he goes and by every start,
 * stop and jump. Links are only ever turned, so nothing stretches. The hat is kept off his head, the beard off his
 * chest. Nothing here calls the port: courier_armor.c does (draw_santa). Units are the game's, a tick a time. */
#include <stdint.h>
#include "sway.h"

#define LINK 0.056f
#define HELD 6 /* as scarf.c's STILL */

static const float HAT_TOP[3] = {0.0091f, 0.0148f, 0.3548f}, CHIN[3] = {0.1549f, 0.0009f, -0.1299f};
static const float SKULL[3] = {0.030f, 0.001f, 0.070f};
static const float THICK[HAT_LINKS + 1] = {0.079f, 0.068f, 0.057f, 0.046f, 0.036f, 0.044f, 0.044f};

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}
static float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static int unit(float* v) {
    float n = dot(v, v);
    if (!(n > 1e-10f)) return 0;
    n = 1 / root(n);
    for (int k = 0; k < 3; k++) v[k] *= n;
    return 1;
}

int sway_step(sway* s, int kind, const float frame[16], const float went[3], float pieces[HAT_LINKS + 1][16]) {
    float m[16], next[16], push[3], at[3], wide[3] = {0, 1, 0};
    int same = 0, links = kind == SWAY_HAT ? HAT_LINKS : 1;

    for (int k = 0; k < 16; k++) same += frame[k] == s->last[k];
    if (s->set && same == 16 && s->still < HELD) {
        s->still++;
        return 0;
    }
    for (int k = 0; k < 16; k++) m[k] = frame[k];
    for (int k = 0; k < 3; k++) if (!unit(m + 4 * k)) return 0;
    /* Drawn on the joint as it will be in the next picture, about as far on again. */
    for (int k = 0; k < 12; k++) next[k] = m[k] + (s->set ? (frame[k] - s->last[k]) / (float)(s->still + 1) : 0);
    for (int k = 0; k < 3; k++) if (!unit(next + 4 * k)) return 0;

    for (int k = 0; k < 3; k++) {
        float v = went[k], was = s->speed[k];
        if (k == 2 && s->set) v = (frame[14] - s->last[14]) / (float)(s->still + 1); /* with the bob of his steps */
        if (!(v < 0.5f && v > -0.5f)) v = 0; /* put there by the game */
        s->speed[k] = s->set ? was + (v - was) * 0.35f : v;
        push[k] = s->set ? s->speed[k] - was : 0;
    }
    for (int k = 0; k < 16; k++) s->last[k] = frame[k];
    s->still = same == 16 ? HELD : 0;

    for (int k = 0; k < 3; k++) at[k] = kind == SWAY_HAT ? HAT_TOP[k] : CHIN[k];
    for (int i = 0; i < links; i++) {
        float t = (float)i / (HAT_LINKS - 1), to[3], d[3], w[3], u[3], end[3], out[3], *o = pieces[i], slip, far;
        float (*way)[3] = s->way, (*turn)[3] = s->turn;

        for (int k = 0; k < 3; k++) {
            if (kind == SWAY_HAT)
                /* His head's up, less and less of it, a little to the left and front, and more and more weight. */
                to[k] = m[8 + k] * (1 - 0.95f * t) + m[4 + k] * (t < 0.4f ? 0.12f + 1.05f * t : 0.54f - 0.45f * (t - 0.4f)) + m[k] * 0.10f
                        - s->speed[k] * (2.5f + 6.5f * t) - (k == 2 ? 1.55f * t : 0);
            else
                to[k] = -0.55f * m[8 + k] + 0.12f * m[k] - 4.0f * s->speed[k] - (k == 2 ? 0.6f : 0);
        }
        unit(to);
        for (int k = 0; k < 3; k++) {
            if (!s->set) {
                way[i][k] = to[k];
                turn[i][k] = 0;
                continue;
            }
            turn[i][k] += (to[k] - way[i][k]) * (kind == SWAY_HAT ? 0.052f - 0.022f * t : 0.060f)
                          - turn[i][k] * (kind == SWAY_HAT ? 0.13f : 0.17f) - push[k] * (kind == SWAY_HAT ? 0.7f + 1.5f * t : 1.2f);
            way[i][k] += turn[i][k];
        }
        if (!unit(way[i])) for (int k = 0; k < 3; k++) way[i][k] = to[k];

        for (int k = 0; k < 3; k++) d[k] = dot(next + 4 * k, way[i]);
        unit(d);
        if (kind == SWAY_HAT) { /* off his head */
            for (int k = 0; k < 3; k++) end[k] = at[k] + d[k] * LINK, out[k] = end[k] - SKULL[k];
            far = root(dot(out, out));
            if (far < 0.185f + THICK[i + 1]) {
                for (int k = 0; k < 3; k++) d[k] = SKULL[k] + out[k] * (0.185f + THICK[i + 1]) / (far > 1e-4f ? far : 1) - at[k];
                unit(d);
            }
        } else if (d[0] < -0.10f) { /* and his chest */
            d[0] = -0.10f;
            unit(d);
        }

        slip = dot(d, wide);
        for (int k = 0; k < 3; k++) w[k] = wide[k] - d[k] * slip;
        if (!unit(w)) w[0] = 1, w[1] = 0, w[2] = 0;
        u[0] = d[1] * w[2] - d[2] * w[1], u[1] = d[2] * w[0] - d[0] * w[2], u[2] = d[0] * w[1] - d[1] * w[0];
        for (int k = 0; k < 3; k++) wide[k] = w[k], o[k] = d[k], o[4 + k] = w[k], o[8 + k] = u[k], o[12 + k] = at[k];
        o[3] = o[7] = o[11] = 0;
        o[15] = 1;
        for (int k = 0; k < 3; k++) at[k] += d[k] * LINK;
    }
    if (kind == SWAY_HAT) {
        for (int k = 0; k < 12; k++) pieces[HAT_LINKS][k] = pieces[HAT_LINKS - 1][k];
        for (int k = 0; k < 3; k++) pieces[HAT_LINKS][12 + k] = at[k];
        pieces[HAT_LINKS][15] = 1;
    }
    s->set = 1;
    return 1;
}
