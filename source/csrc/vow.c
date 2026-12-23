/* Vowbreaker, the Champion's sword: a choice of the Wrench row, drawn in the wrench's place as the Candy Cane is (cane.c,
 * which holds and bends its shaft). Two meshes on the same joints (assets/original/vow-armor.glb and vow-glow.glb, the second
 * drawn as added light, and only while it is swung): 0, the grip and the guard; 9 to 20, the blade's twelve pieces, 21 its
 * point; the cable in them hangs between each two.
 *
 * At rest the pieces stand one in another and it is a sword. The game's swing runs the wrench's shaft out: here that length is
 * shared out between the pieces, each whole, so the blade comes apart evenly along its cable. Up to the wrench's head it
 * bends as the shaft does; past that its rest follows the way the head points a little late, like the end of a whip, no
 * further from it than BEHIND. Thrown, where the game does not run the shaft out, it opens by itself. */
#include "cane.h"
#include "bend.h"

#define FOOT (0.186f * UNIT)   /* where the blade starts, a piece's length, and the point's place, as stored */
#define PIECE (0.052f * UNIT)
#define ENDS (0.985f * UNIT)
#define SPREAD (0.150f * UNIT) /* how much longer it gets of its own, full open */
#define BEHIND 0.80f           /* to 1 ahead */
enum { PIECES = VOW_JOINTS - 9 - 1, STEPS = 10 };

void vow_pose(vow_state* s, const float grip[16], float m[VOW_JOINTS][16]) {
    const float (*shaft)[16] = (const float (*)[16])m;
    float head[3], ahead[3], side[3], way[3], bent[3], place[STEPS + 1][3], course[STEPS + 1][3], turn = 1, far = 0, want, run, past, gap;

    /* The head's place and way, in the mesh; and that way in the world. */
    along(shaft, 1, head, side, ahead);
    for (int k = 0; k < 3; k++) far += (head[k] - (k == 2 ? START : 0)) * (head[k] - (k == 2 ? START : 0));
    run = root(far);
    if (!unit(ahead)) ahead[0] = ahead[1] = 0, ahead[2] = 1;
    for (int i = 0; i < 3; i++) way[i] = grip[i] * ahead[0] + grip[4 + i] * ahead[1] + grip[8 + i] * ahead[2];
    if (!unit(way)) way[0] = way[1] = 0, way[2] = 1;
    if (s->set) {
        turn = way[0] * s->last[0] + way[1] * s->last[1] + way[2] * s->last[2];
        for (int k = 0; k < 3; k++) s->way[k] += (way[k] - s->way[k]) * 0.34f;
    } else
        for (int k = 0; k < 3; k++) s->way[k] = way[k];
    s->set = 1;
    for (int k = 0; k < 3; k++) s->last[k] = way[k];

    /* How far it is open: by the shaft running out, or by the whole of it turning over in the air. Quick to open, slower to
     * close, and it knocks once as the pieces meet. */
    want = held((run / LONG - 1.10f) * 2.2f, 0, 1);
    if (turn < 0.90f) s->spun = 10;
    if (s->spun > 0) {
        s->spun--;
        want = 1;
    }
    s->speed += (want - s->open) * (want > s->open ? 0.34f : 0.070f) - s->speed * (want > s->open ? 0.30f : 0.18f);
    s->open += s->speed;
    if (!(s->open > 0)) {
        s->open = 0;
        s->speed = s->speed < -0.02f ? s->speed * -0.30f : 0;
    }
    if (s->open > 1.10f) s->open = 1.10f, s->speed = 0;

    /* The way its end is behind the head's, in the mesh. */
    for (int k = 0; k < 3; k++) {
        const float* g = grip + 4 * k;
        float n = root(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
        bent[k] = n > 1e-6f ? ((s->way[0] - way[0]) * g[0] + (s->way[1] - way[1]) * g[1] + (s->way[2] - way[2]) * g[2]) / n : 0;
    }
    far = root(bent[0] * bent[0] + bent[1] * bent[1] + bent[2] * bent[2]);
    want = (far > BEHIND ? BEHIND / far : 1) * held(s->open, 0, 1) * 1.6f;
    for (int k = 0; k < 3; k++) bent[k] *= want;

    /* Past the head: a curve from its way to that. */
    gap = held(run - LONG, 0, 60) + SPREAD * s->open;
    past = ENDS - START + gap - run;
    if (past < PIECE) past = PIECE;
    for (int k = 0; k < 3; k++) place[0][k] = head[k], course[0][k] = ahead[k];
    for (int i = 1; i <= STEPS; i++) {
        float t = ((float)i - 0.5f) / STEPS;
        for (int k = 0; k < 3; k++) course[i][k] = ahead[k] + bent[k] * t;
        if (!unit(course[i])) for (int k = 0; k < 3; k++) course[i][k] = ahead[k];
        for (int k = 0; k < 3; k++) place[i][k] = place[i - 1][k] + course[i][k] * past / STEPS;
    }

    for (int i = 0; i <= PIECES; i++) {
        /* Its own place from START, and its share of the gaps before it. */
        float from = FOOT + PIECE * (i < PIECES ? (float)i + 0.5f : (float)i), up = from - START + gap * (float)(i + 1) / (PIECES + 1);
        float at[3], x[3], y[3], z[3], d;
        if (up <= run) {
            along(shaft, up / run, at, x, z);
        } else {
            float q = held((up - run) / past, 0, 1) * STEPS;
            int j = q >= STEPS ? STEPS - 1 : (int)q;
            q -= (float)j;
            for (int k = 0; k < 3; k++) {
                at[k] = place[j][k] * (1 - q) + place[j + 1][k] * q;
                z[k] = course[j][k] * (1 - q) + course[j + 1][k] * q;
                x[k] = side[k];
            }
        }
        if (!unit(z)) z[0] = z[1] = 0, z[2] = 1;
        d = x[0] * z[0] + x[1] * z[1] + x[2] * z[2];
        for (int k = 0; k < 3; k++) x[k] -= d * z[k];
        if (!unit(x)) x[0] = 1, x[1] = x[2] = 0;
        across(z, x, y);
        frame_at(x, y, z, 1, at, from, m[9 + i]);
    }
}
