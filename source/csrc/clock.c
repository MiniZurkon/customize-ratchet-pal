/* The Clockwork Armor's wheels, its key and its needle, and the rings and planets of the Orrery. Each mesh hangs on one of
 * his joints and has a joint of its own to every wheel (clock_rest.h: where it turns, about what and how fast; the gears of
 * a train turn by their teeth, so they stay in mesh). All of it goes faster as he runs, and runs down as he falls asleep. */
#include "clock.h"

float sine(float x); /* scarf.c's */
#include "clock_rest.h"

enum { TURNS, TICKS, NEEDLE, STARS };
enum { TEETH = 16, SNAP = 5 };
#define WHOLE 6.28318531f

const char* clock_mesh(int which) { return WORKS[which].path; }
int32_t clock_joint(int which) { return WORKS[which].joint; }
const float* clock_whistle(int which) { return WHISTLES[which]; }

void clock_step(clockwork* c, float heat, float drowse) {
    float slow = 1 - 0.93f * drowse, turn = (0.018f + 0.050f * heat) * slow, drift = (0.011f + 0.017f * heat) * slow, want;
    int32_t gap = 30 - (int32_t)(14 * heat) + (int32_t)(90 * drowse);

    for (int w = 0; w < CLOCK_WORKS; w++)
        for (int i = 0; i < WORKS[w].count; i++) {
            const wheel* on = &WORKS[w].wheels[i];
            float* at = &c->angle[w][i];
            if (on->kind != TURNS && on->kind != STARS) continue;
            *at += on->speed * (on->kind == STARS ? drift : turn);
            if (*at > WHOLE) *at -= WHOLE;
            if (*at < -WHOLE) *at += WHOLE;
        }
    /* The key goes back a tooth at a time, each let go with a click. */
    if (++c->tick >= gap) {
        c->tick = 0;
        c->tooth = (c->tooth + 1) % TEETH;
    }
    c->shake = c->shake >= 1259 ? 0 : c->shake + 1;
    want = 0.10f + 0.86f * heat - 0.10f * drowse;
    c->load += (want - c->load) * 0.10f;
}

/* How far a wheel is round. */
static float round_by(const clockwork* c, int which, int i) {
    const wheel* on = &WORKS[which].wheels[i];
    float x;
    switch (on->kind) {
    case TICKS: /* over in SNAP ticks, a little too far, and back */
        x = c->tick < SNAP ? (float)(c->tick + 1) / SNAP : 1;
        x = x * x * (3 - 2 * x) + 0.22f * sine(x * 3.14159265f) * x;
        return -((float)c->tooth + x) * (WHOLE / TEETH);
    case NEEDLE: /* from low on the left over the top to the red */
        return 1.95f - 3.95f * c->load - (0.030f + 0.060f * c->load) * sine(WHOLE * (float)(c->shake % 9) / 9) - 0.035f * sine(WHOLE * (float)(c->shake % 70) / 70);
    default: return c->angle[which][i];
    }
}

int clock_pose(const clockwork* c, int which, float out[CLOCK_WHEELS][16]) {
    for (int i = 0; i < WORKS[which].count; i++) {
        const wheel* on = &WORKS[which].wheels[i];
        const float *a = on->way, by = round_by(c, which, i), s = sine(by), k = sine(by + 1.57079633f);
        float* m = out[i];
        for (int col = 0; col < 3; col++) {
            int next = (col + 1) % 3, last = (col + 2) % 3;
            m[4 * col + col] = k + a[col] * a[col] * (1 - k);
            m[4 * col + next] = a[col] * a[next] * (1 - k) + a[last] * s;
            m[4 * col + last] = a[col] * a[last] * (1 - k) - a[next] * s;
            m[4 * col + 3] = 0;
        }
        for (int row = 0; row < 3; row++)
            m[12 + row] = on->at[row] - m[row] * on->at[0] - m[4 + row] * on->at[1] - m[8 + row] * on->at[2];
        m[15] = 1;
    }
    return WORKS[which].count;
}
