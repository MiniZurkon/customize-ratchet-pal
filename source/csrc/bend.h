#ifndef BEND_H
#define BEND_H
/* What the weapons drawn in the wrench's place have in common (dusk.c, vow.c): the shaft's bend, as cane_pose leaves it in the
 * first nine joints, read at any place along it. Units are the mesh's. */
#define UNIT (1 / 0.1458333f)  /* the game's units in the mesh's */
#define START (0.120f * UNIT)  /* cane.c's: the shaft that bends, its length at rest */
#define LONG (0.1338f * UNIT)

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}
static float held(float x, float low, float high) { return !(x > low) ? low : x > high ? high : x; }
static float unit(float* v) {
    float n = root(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (!(n > 1e-6f)) return 0;
    for (int k = 0; k < 3; k++) v[k] /= n;
    return n;
}

/* A joint with those axes that puts the mesh's point (0, 0, from) at `at`. */
__attribute__((unused)) static void frame_at(const float* x, const float* y, const float* z, float size, const float* at, float from, float* m) {
    for (int k = 0; k < 3; k++) {
        m[k] = x[k] * size;
        m[4 + k] = y[k] * size;
        m[8 + k] = z[k] * size;
        m[12 + k] = at[k] - m[8 + k] * from;
    }
    m[3] = m[7] = m[11] = 0;
    m[15] = 1;
}

/* The shaft at `t` of its length: the place, its way, and what is across it. */
__attribute__((unused)) static void along(const float (*m)[16], float t, float* at, float* x, float* z) {
    float q = held(t, 0, 1) * 8, up = START + LONG * held(t, 0, 1);
    int j = q >= 8 ? 7 : (int)q;
    const float *a = m[j], *b = m[j + 1];
    q -= (float)j;
    for (int k = 0; k < 3; k++) {
        at[k] = (a[8 + k] * up + a[12 + k]) * (1 - q) + (b[8 + k] * up + b[12 + k]) * q;
        x[k] = a[k] * (1 - q) + b[k] * q;
        z[k] = a[8 + k] * (1 - q) + b[8 + k] * q;
    }
}
__attribute__((unused)) static void across(const float* z, const float* x, float* y) {
    for (int k = 0; k < 3; k++) y[k] = z[(k + 1) % 3] * x[(k + 2) % 3] - z[(k + 2) % 3] * x[(k + 1) % 3];
}
#endif
