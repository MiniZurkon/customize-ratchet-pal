/* The soft sleeves a hood or helm puts over his own ears, on any body but its own (whose look has them on his skeleton).
 *
 * One mesh for both ears (assets/original/<set>-sleeves.glb), fixed to his head (joint 8) and bent with prop_set_skin the way
 * the game bends his ears: its points hang on the same joints by the same weights, his head and the three of each ear. Where
 * those are comes from specks on them, in the last picture; they are drawn where they will be in the next, about as far on.
 * The game's animations make his head, and with it his ears, smaller than his mesh has them, which a frame does not tell: how
 * far apart the joints are drawn does. Nothing here calls the port: courier_armor.c does (draw_sleeves). */
#include "sleeves.h"

/* Joints 41 to 46 from joint 8, in the bind pose. */
static const float EARS[EAR_JOINTS][3] = {{-0.08464f, 0.11497f, 0.11241f},  {-0.19952f, 0.25364f, 0.18929f},  {-0.25731f, 0.35965f, 0.27785f},
                                          {-0.08464f, -0.11497f, 0.11241f}, {-0.19952f, -0.25364f, 0.18929f}, {-0.25731f, -0.35965f, 0.27785f}};

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}
static float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static float held(float x, float low, float high) { return !(x > low) ? low : x > high ? high : x; }
static float apart(const float* a, const float* b) {
    float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return root(dot(d, d));
}

static void joint_at(const float* turn, const float* at, const float* rest, float size, float* m) {
    for (int k = 0; k < 9; k++) m[k / 3 * 4 + k % 3] = turn[k] * size;
    for (int i = 0; i < 3; i++) m[12 + i] = at[i] - m[i] * rest[0] - m[4 + i] * rest[1] - m[8 + i] * rest[2];
    m[3] = m[7] = m[11] = 0;
    m[15] = 1;
}

int sleeves_pose(sleeves* s, const float head[16], const float ear[EAR_JOINTS][16], float joints[SLEEVE_JOINTS][16]) {
    static const float NONE[3], SQUARE[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    float h[3][3], turn[9], at[EAR_JOINTS][3], size, now;
    int same = 0, fresh;

    for (int k = 0; k < 16; k++) same += head[k] == s->last[k] ;
    for (int k = 0; k < 3; k++) {
        float n = root(dot(head + 4 * k, head + 4 * k));
        if (!(n > 1e-5f)) return 0;
        for (int i = 0; i < 3; i++) h[k][i] = head[4 * k + i] / n;
    }
    fresh = !s->set || same != 16;
    for (int j = 0; j < EAR_JOINTS; j++) {
        float by[3] = {ear[j][12] - head[12], ear[j][13] - head[13], ear[j][14] - head[14]};
        for (int k = 0; k < 3; k++) at[j][k] = dot(by, h[k]);
    }
    size = held(apart(at[0], at[3]) / 0.22994f, 0.6f, 1.4f);
    joint_at(SQUARE, NONE, NONE, size, joints[0]);
    for (int j = 0; j < EAR_JOINTS; j++) {
        float next[9], place[3];
        /* A joint is drawn at the size of the way to the one it carries; the last at that of the one before it. */
        int from = j % 3 == 2 ? j - 1 : j;
        now = held(apart(at[from], at[from + 1]) / apart(EARS[from], EARS[from + 1]), 0.6f * size, 1.4f * size);
        for (int k = 0; k < 3; k++) {
            float n = root(dot(ear[j] + 4 * k, ear[j] + 4 * k));
            if (!(n > 1e-5f)) return 0;
            for (int i = 0; i < 3; i++) turn[3 * k + i] = dot(ear[j] + 4 * k, h[i]) / n;
        }
        if (fresh)
            for (int k = 0; k < 12; k++) {
                float* was = k < 9 ? &s->turn[j][k] : &s->at[j][k - 9];
                float is = k < 9 ? turn[k] : at[j][k - 9], most = k < 9 ? 0.10f : 0.02f;
                s->step[j][k] = s->set ? held(is - *was, -most, most) : 0;
                *was = is;
            }
        for (int k = 0; k < 9; k++) next[k] = turn[k] + s->step[j][k];
        for (int k = 0; k < 3; k++) {
            float n = root(dot(next + 3 * k, next + 3 * k));
            if (!(n > 1e-5f)) return 0;
            for (int i = 0; i < 3; i++) next[3 * k + i] /= n;
            place[k] = at[j][k] + s->step[j][9 + k];
        }
        joint_at(next, place, EARS[j], now, joints[1 + j]);
    }
    for (int k = 0; k < 16; k++) s->last[k] = head[k];
    s->set = 1;
    return 1;
}
