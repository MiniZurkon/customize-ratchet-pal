/* Nightfall: the Shade's twin sickle, a choice of the Wrench row, drawn in the wrench's place as the Candy Cane is
 * (cane.c, which holds and bends it). Two meshes on the same joints (assets/original/dusk-armor.glb and dusk-glow.glb,
 * the second drawn as added light, and only while it is swung): 0 to 8 along the shaft, the cane's own; and from those:
 * - 9, the second blade. It lies folded along the shaft, and a swing throws it open.
 * - 10 to 13, the shaft's sleeves, one against another till it runs out.
 * - 14 to 37, the links of the chain that is in them.
 * - 38 to 51, two strips of cloth at the grip's foot, seven each: points in the world that fall, drag and are held to
 *   their distances, so they hang as he stands and trail behind a swing. */
#include "cane.h"

float sine(float x); /* scarf.c's */
#include "bend.h"

#define HUB (0.286f * UNIT)    /* what the second blade turns on, straight up from the grip */
#define FOLDED 0.90757f        /* how far down it lies, as stored */
#define FOOT (-0.148f)         /* where the cloth is tied, in the game's units */
#define FALL 0.0032f           /* a tick */
enum { LINKS = 24, SLEEVES = 4, STRIPS = 2, POINTS = DUSK_CLOTH, TURNS = 6 };
static const float EACH[STRIPS] = {0.0245f, 0.0195f}; /* from one point of a strip to the next */

/* The strips a tick on, in the world: `grip` takes the mesh there. */
static void hang(dusk_state* s, const float grip[16], const float* side) {
    float tie[3], far = 0;
    for (int k = 0; k < 3; k++) {
        tie[k] = grip[8 + k] * (FOOT * UNIT) + grip[12 + k];
        far += (tie[k] - s->cloth[0][0][k]) * (tie[k] - s->cloth[0][0][k]);
    }
    if (!s->hung || !(far < 9)) { /* new, or he is somewhere else: straight down */
        for (int c = 0; c < STRIPS; c++)
            for (int i = 0; i < POINTS; i++)
                for (int k = 0; k < 3; k++) s->cloth[c][i][k] = s->was[c][i][k] = tie[k] - (k == 2 ? EACH[c] * (float)i : 0);
        s->hung = 1;
    }
    for (int c = 0; c < STRIPS; c++) {
        float (*p)[3] = s->cloth[c], (*o)[3] = s->was[c];
        float blow = 0.00035f * sine(6.2831853f * (float)(s->clock % 170) / 170 + 1.9f * (float)c);
        for (int i = 1; i < POINTS; i++)
            for (int k = 0; k < 3; k++) {
                float at = p[i][k], go = (at - o[i][k]) * 0.90f;
                o[i][k] = at;
                p[i][k] = at + held(go, -0.35f, 0.35f) - (k == 2 ? FALL : 0) + side[k] * blow * (float)i;
            }
        for (int k = 0; k < 3; k++) p[0][k] = o[0][k] = tie[k];
        for (int n = 0; n < TURNS; n++) {
            /* Cloth is not string: no point comes nearer to the one past its neighbour than this. */
            for (int i = 2; i < POINTS && n < TURNS - 1; i++) {
                float by[3], d, least = EACH[c] * 1.72f;
                for (int k = 0; k < 3; k++) by[k] = p[i][k] - p[i - 2][k];
                d = root(by[0] * by[0] + by[1] * by[1] + by[2] * by[2]);
                if (!(d > 1e-6f) || d >= least) continue;
                for (int k = 0; k < 3; k++) {
                    float off = by[k] * (least - d) / d * 0.4f;
                    p[i][k] += off;
                    if (i > 2) p[i - 2][k] -= off;
                }
            }
            for (int i = 1; i < POINTS; i++) {
                float by[3], d, off;
                for (int k = 0; k < 3; k++) by[k] = p[i][k] - p[i - 1][k];
                d = root(by[0] * by[0] + by[1] * by[1] + by[2] * by[2]);
                if (!(d > 1e-6f)) continue;
                off = (d - EACH[c]) / d * (i == 1 || n == TURNS - 1 ? 1 : 0.5f);
                for (int k = 0; k < 3; k++) {
                    p[i][k] -= by[k] * off;
                    if (i > 1 && n < TURNS - 1) p[i - 1][k] += by[k] * off;
                }
            }
        }
    }
}

/* `m`: the joints; 0 to 8 are there. `grip`: takes the mesh to the world, as last drawn. */
void dusk_pose(dusk_state* s, const float grip[16], float m[DUSK_JOINTS][16]) {
    const float* head = m[8];
    float far = 0, run, turn = 1, want, way[3], side[3], size;

    for (int k = 0; k < 3; k++) {
        float by = head[8 + k] * (START + LONG) + head[12 + k] - (k == 2 ? START : 0);
        far += by * by;
        way[k] = grip[8 + k];
        side[k] = grip[k];
    }
    run = root(far) / LONG;
    if (!unit(way) || !unit(side)) return;
    if (s->hung) turn = way[0] * s->way[0] + way[1] * s->way[1] + way[2] * s->way[2];
    for (int k = 0; k < 3; k++) s->way[k] = way[k];

    /* Thrown open by the shaft running out, or by the whole of it turning over in the air (thrown). It is quick to open,
     * slower to close, and knocks once as it does. */
    want = held((run - 1.10f) * 2.2f, 0, 1);
    if (turn < 0.93f) s->spun = 12;
    if (s->spun > 0) {
        s->spun--;
        want = 1;
    }
    s->speed += (want - s->open) * (want > s->open ? 0.34f : 0.060f) - s->speed * (want > s->open ? 0.30f : 0.16f);
    s->open += s->speed;
    if (!(s->open > 0)) {
        s->open = 0;
        s->speed = s->speed < -0.02f ? s->speed * -0.32f : 0;
    }
    if (s->open > 1.12f) s->open = 1.12f, s->speed = 0;
    s->clock = s->clock >= 16999 ? 0 : s->clock + 1;

    { /* The second blade, about the hub. */
        float a = FOLDED * s->open, c = sine(a + 1.5707963f), n = sine(a);
        for (int k = 0; k < 3; k++) {
            float x = head[k], z = head[8 + k];
            m[9][k] = x * c - z * n;
            m[9][4 + k] = head[4 + k];
            m[9][8 + k] = x * n + z * c;
            m[9][12 + k] = z * HUB + head[12 + k] - m[9][8 + k] * HUB;
        }
        m[9][3] = m[9][7] = m[9][11] = 0;
        m[9][15] = 1;
    }
    /* The sleeves: spread along the chain, each whole. */
    for (int i = 0; i < SLEEVES; i++) {
        float at[3], x[3], y[3], z[3], z0 = (0.1365f + 0.0310f * (float)i) * UNIT;
        along((const float (*)[16])m, (z0 - START) / LONG, at, x, z);
        unit(z);
        far = x[0] * z[0] + x[1] * z[1] + x[2] * z[2];
        for (int k = 0; k < 3; k++) x[k] -= far * z[k];
        if (!unit(x)) x[0] = 1;
        across(z, x, y);
        frame_at(x, y, z, 1, at, z0, m[10 + i]);
    }
    /* The links: as long as it takes for each to be through the next, every other one a quarter round. */
    size = held(run * (0.1338f / LINKS) * 1.62f / 0.0260f, 0.34f, 1.25f);
    for (int i = 0; i < LINKS; i++) {
        float at[3], x[3], y[3], z[3], t = ((float)i + 0.5f) / LINKS;
        along((const float (*)[16])m, t, at, x, z);
        unit(z);
        far = x[0] * z[0] + x[1] * z[1] + x[2] * z[2];
        for (int k = 0; k < 3; k++) x[k] -= far * z[k];
        if (!unit(x)) x[0] = 1;
        across(z, x, y);
        if (i & 1)
            for (int k = 0; k < 3; k++) {
                float q = x[k];
                x[k] = y[k];
                y[k] = -q;
            }
        frame_at(x, y, z, size, at, START + LONG * t, m[14 + i]);
    }

    hang(s, grip, side);
    for (int c = 0; c < STRIPS; c++) {
        float at[POINTS][3], x[3] = {1, 0, 0};
        for (int i = 0; i < POINTS; i++) /* back in the mesh */
            for (int k = 0; k < 3; k++) {
                const float *g = grip + 4 * k, *p = s->cloth[c][i];
                float n = g[0] * g[0] + g[1] * g[1] + g[2] * g[2];
                at[i][k] = n > 1e-12f ? ((p[0] - grip[12]) * g[0] + (p[1] - grip[13]) * g[1] + (p[2] - grip[14]) * g[2]) / n : 0;
            }
        for (int i = 0; i < POINTS; i++) {
            float y[3], z[3];
            const float *a = at[i > 0 ? i - 1 : 0], *b = at[i < POINTS - 1 ? i + 1 : i];
            for (int k = 0; k < 3; k++) z[k] = a[k] - b[k];
            if (!unit(z)) z[0] = z[1] = 0, z[2] = 1;
            /* Its width: at the knot the grip's own x, or y where it runs along that; then what it was a step before. */
            if (i == 0) x[0] = 1 - z[0] * z[0], x[1] = 0.35f * z[0] * z[0], x[2] = 0;
            far = x[0] * z[0] + x[1] * z[1] + x[2] * z[2];
            for (int k = 0; k < 3; k++) x[k] -= far * z[k];
            if (!unit(x)) x[0] = 0, x[1] = 1, x[2] = 0;
            across(z, x, y);
            frame_at(x, y, z, 1, at[i], (FOOT - EACH[c] * (float)i) * UNIT, m[38 + POINTS * c + i]);
        }
    }
}
