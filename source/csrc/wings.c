/* The Orrery's ears. Each is one mesh on the root of an ear of his, in place of the ear itself, with joints of its own: 0 its
 * frame, 1 to 3 the wheels in it, 4 to 9 the fingers of the wing behind, with leather from each to the next (wings_rest.h).
 * - The frame is stiff, for its wheels to stay in mesh, but it points where his own ear does: from the root's joint to the
 *   last one's, as they were drawn. So it still pricks up and droops with his animations.
 * - The wing is folded behind the frame as he stands. It fans out as he runs, opens at once off the ground, where it beats,
 *   and at a hit; and folds up tight as he falls asleep. */
#include "wings.h"

float sine(float x); /* scarf.c's */
#include "bend.h"
#include "wings_rest.h"

#define ROUND 6.28318531f
#define SMALL 0.76f /* the fingers' length, folded: they run out as they open */

static void turn_about(const float* a, float by, float* m) { /* three columns */
    float s = sine(by), k = sine(by + 1.57079633f);
    for (int c = 0; c < 3; c++) {
        int n = (c + 1) % 3, l = (c + 2) % 3;
        m[3 * c + c] = k + a[c] * a[c] * (1 - k);
        m[3 * c + n] = a[c] * a[n] * (1 - k) + a[l] * s;
        m[3 * c + l] = a[c] * a[l] * (1 - k) - a[n] * s;
    }
}
static void times(const float* a, const float* b, float* out) {
    for (int c = 0; c < 3; c++)
        for (int r = 0; r < 3; r++) out[3 * c + r] = a[r] * b[3 * c] + a[3 + r] * b[3 * c + 1] + a[6 + r] * b[3 * c + 2];
}
/* `turn`, `size` times over, about the place `at`, and all of it then turned by `all`. */
static void write_joint(const float* all, const float* turn, float size, const float* at, float* m) {
    float t[9], to[3], left[3];
    times(all, turn, t);
    for (int r = 0; r < 3; r++) {
        left[r] = at[r];
        for (int c = 0; c < 3; c++) left[r] -= turn[3 * c + r] * size * at[c];
    }
    for (int r = 0; r < 3; r++) to[r] = all[r] * left[0] + all[3 + r] * left[1] + all[6 + r] * left[2];
    for (int c = 0; c < 3; c++) {
        for (int r = 0; r < 3; r++) m[4 * c + r] = t[3 * c + r] * size;
        m[4 * c + 3] = 0;
        m[12 + c] = to[c];
    }
    m[15] = 1;
}

void wings_step(wings* w, float pace, int air, int fright, float heat, float drowse) {
    float want = air || fright ? 1.0f : 0.05f + 0.95f * held(pace, 0, 1) - 0.05f * drowse, stiff = air || fright ? 0.085f : 0.035f;
    pace = held(pace, 0, 1);
    w->push += (want - w->spread) * stiff - w->push * (air || fright ? 0.38f : 0.30f);
    w->spread = held(w->spread + w->push, 0, 1.08f);
    w->phase += air ? 0.46f : 0.10f + 0.24f * held(pace, 0, 1);
    if (w->phase > ROUND) w->phase -= ROUND;
    want = (0.10f * pace + (air ? 0.34f : 0.10f * w->spread + 0.02f) * (0.5f + 0.5f * sine(w->phase))) * (1 - drowse);
    w->lean += (want - w->lean) * 0.35f;
    w->angle += (0.018f + 0.050f * heat) * (1 - 0.93f * drowse);
    if (w->angle > 36 * ROUND) w->angle -= 36 * ROUND; /* every wheel is where it was: 14 teeth over 9 and 8 */
}

void wings_pose(wings* w, int which, const float* tip, float out[WING_JOINTS][16]) {
    static const float NONE[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    float all[9], turn[9], fan[9], lean[9], from[3], to[3], way[3], apart;
    float* aim = w->aim[which];

    for (int k = 0; k < 3; k++) from[k] = EAR[which].tip[k], to[k] = tip ? tip[k] : w->set >> which & 1 ? aim[k] : from[k];
    unit(from);
    if (!unit(to)) for (int k = 0; k < 3; k++) to[k] = from[k];
    for (int k = 0; k < 3; k++) aim[k] = w->set >> which & 1 ? aim[k] + (to[k] - aim[k]) * 0.6f : to[k];
    w->set |= 1 << which;
    if (!unit(aim)) for (int k = 0; k < 3; k++) aim[k] = from[k];
    /* The shortest turn from the one to the other: its axis, and the half of its angle by the way between them. */
    for (int k = 0; k < 9; k++) all[k] = NONE[k];
    for (int k = 0; k < 3; k++) way[k] = from[(k + 1) % 3] * aim[(k + 2) % 3] - from[(k + 2) % 3] * aim[(k + 1) % 3];
    apart = from[0] * aim[0] + from[1] * aim[1] + from[2] * aim[2];
    if (apart > -0.95f) { /* 1 + v + v v / (1 + apart) */
        float v[9] = {0, way[2], -way[1], -way[2], 0, way[0], way[1], -way[0], 0}, vv[9];
        times(v, v, vv);
        for (int k = 0; k < 9; k++) all[k] += v[k] + vv[k] / (1 + apart);
    }

    write_joint(all, NONE, 1, NONE, out[0]);
    for (int i = 0; i < EAR_WHEELS; i++) {
        float by = w->angle * EAR[which].wheel[i].speed;
        by -= ROUND * (float)(int32_t)(by / ROUND);
        turn_about(EAR[which].wheel[i].way, by, turn);
        write_joint(all, turn, 1, EAR[which].wheel[i].at, out[1 + i]);
    }
    turn_about(EAR[which].back, w->lean, lean);
    for (int i = 0; i < FINGERS; i++) {
        /* The outer ones a little late. */
        float open = held(w->spread * 1.12f - 0.024f * (float)(i < 3 ? 2 - i : i - 3) * 2, 0, 1.08f);
        turn_about(EAR[which].fan, FOLD[i] * (1 - open), fan);
        times(lean, fan, turn);
        write_joint(all, turn, SMALL + (1 - SMALL) * open, EAR[which].root, out[4 + i]);
    }
}
