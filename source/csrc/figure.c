/* The Wardrobe's renderer: textured triangles with a depth buffer, lit from over his shoulder, the way the game's look. */
#include "figure.h"

float sine(float x); /* scarf.c's */

typedef struct { uint32_t width, height, at; } picture;
typedef struct { char name[24]; uint32_t first, count; } mesh;
typedef struct { int32_t picture; uint32_t flags, vertices, triangles, vertex_at, triangle_at; } piece;
typedef struct { float at[3], normal[3], u, v; } vertex;
/* `away`: how far it faces from the viewer; `light_in`, `shine_in`: with its normal the other way about. */
typedef struct { float x, y, z, u, v, light, shine, away, light_in, shine_in; } point;
_Static_assert(sizeof(point) * 65536 == FIGURE_POINTS_BYTES, "the room asked for");
enum { ADDED = 1, METAL = 2, BOTH = 4, CLEAR = 8, POINTS = 65536 };
enum { SOLID, OVER, LIGHTS, PASSES };
#define NEARER 0.004f /* the shine lies on what it covers: the game too pulls it a little nearer */

static point* points; /* POINTS of them */
void figure_room(void* at) { points = at; }

static uint32_t word(const figure_pack* p, uint32_t at) { return *(const uint32_t*)(p->file + at); }
static const picture* pictures(const figure_pack* p) { return (const picture*)(p->file + 16); }
static const mesh* meshes_of(const figure_pack* p) { return (const mesh*)(p->file + 16 + 12 * word(p, 4)); }
static const piece* pieces(const figure_pack* p) { return (const piece*)(p->file + 16 + 12 * word(p, 4) + 32 * word(p, 8)); }

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}

int figure_check(const figure_pack* p) {
    uint32_t np, nm, ns;
    if (!p->file || p->size < 16 || word(p, 0) != 0x32445257u) return 0;
    np = word(p, 4), nm = word(p, 8), ns = word(p, 12);
    if (np > 4096 || nm > 4096 || ns > 65536 || 16 + 12 * np + 32 * nm + 24 * ns > p->size) return 0;
    for (uint32_t i = 0; i < np; i++) {
        const picture* t = pictures(p) + i;
        if (!t->width || !t->height || t->width > 4096 || t->height > 4096) return 0;
        if (t->at > p->size || t->width * t->height * 4 > p->size - t->at) return 0;
    }
    for (uint32_t i = 0; i < nm; i++)
        if (meshes_of(p)[i].first > ns || meshes_of(p)[i].count > ns - meshes_of(p)[i].first) return 0;
    for (uint32_t i = 0; i < ns; i++) {
        const piece* s = pieces(p) + i;
        const uint16_t* t = (const uint16_t*)(p->file + s->triangle_at);
        if (s->picture >= (int32_t)np || s->vertices > POINTS || s->triangles > 65536) return 0;
        if (s->vertex_at > p->size || s->vertices * 32 > p->size - s->vertex_at) return 0;
        if (s->triangle_at > p->size || s->triangles * 6 > p->size - s->triangle_at) return 0;
        for (uint32_t k = 0; k < s->triangles * 3; k++) if (t[k] >= s->vertices) return 0;
    }
    return 1;
}

int figure_find(const figure_pack* p, const char* name) {
    if (!p->file) return -1;
    for (uint32_t i = 0; i < word(p, 8); i++) {
        const char* a = meshes_of(p)[i].name;
        int k = 0;
        while (k < 24 && a[k] && a[k] == name[k]) k++;
        if (k < 24 && a[k] == name[k]) return (int)i;
    }
    return -1;
}

int figure_bounds(const figure_pack* p, const int* list, int count, float middle[3], float half[3]) {
    float low[3] = {1e9f, 1e9f, 1e9f}, high[3] = {-1e9f, -1e9f, -1e9f};
    for (int i = 0; i < count; i++) {
        if (list[i] < 0) continue;
        const mesh* m = meshes_of(p) + list[i];
        for (uint32_t s = m->first; s < m->first + m->count; s++) {
            const vertex* v = (const vertex*)(p->file + pieces(p)[s].vertex_at);
            for (uint32_t n = 0; n < pieces(p)[s].vertices; n++)
                for (int k = 0; k < 3; k++) {
                    if (v[n].at[k] < low[k]) low[k] = v[n].at[k];
                    if (v[n].at[k] > high[k]) high[k] = v[n].at[k];
                }
        }
    }
    if (low[0] > high[0]) return 0;
    for (int k = 0; k < 3; k++) middle[k] = (low[k] + high[k]) / 2, half[k] = (high[k] - low[k]) / 2;
    return 1;
}

static int whole(float x) { int i = (int)x; return i - ((float)i > x); }
static float held(float x, float low, float high) { return !(x > low) ? low : x > high ? high : x; }

static void triangle(const point* a, const point* b, const point* c, const picture* t, const uint8_t* texels, uint32_t flags,
                     int pass, uint32_t* out, float* depth, int width, int height) {
    /* Some of the game's models (the Commando Helmet) have their normals pointing in. */
    int in = a->away + b->away + c->away > 0.75f, clear = pass == OVER;
    float area = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x), over;
    int x0, x1, y0, y1;
    if (area > -1e-6f && area < 1e-6f) return;
    if (area < 0) { /* its back: drawn too, for the game's own models are open here and there */
        const point* k = b;
        b = c, c = k, area = -area;
    }
    over = 1 / area;
#define LEAST(p, q, r) ((p) < (q) ? ((p) < (r) ? (p) : (r)) : ((q) < (r) ? (q) : (r)))
#define MOST(p, q, r) ((p) > (q) ? ((p) > (r) ? (p) : (r)) : ((q) > (r) ? (q) : (r)))
    x0 = whole(LEAST(a->x, b->x, c->x)), x1 = whole(MOST(a->x, b->x, c->x)) + 1;
    y0 = whole(LEAST(a->y, b->y, c->y)), y1 = whole(MOST(a->y, b->y, c->y)) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > width) x1 = width;
    if (y1 > height) y1 = height;
    for (int y = y0; y < y1; y++) {
        float py = (float)y + 0.5f, px = (float)x0 + 0.5f;
        float wa = ((c->x - b->x) * (py - b->y) - (c->y - b->y) * (px - b->x)) * over, da = -(c->y - b->y) * over;
        float wb = ((a->x - c->x) * (py - c->y) - (a->y - c->y) * (px - c->x)) * over, db = -(a->y - c->y) * over;
        for (int x = x0; x < x1; x++, wa += da, wb += db) {
            float wc = 1 - wa - wb, z, light, shine, col[3], alpha = 1;
            int at = y * width + x;
            if (wa < 0 || wb < 0 || wc < 0) continue;
            z = wa * a->z + wb * b->z + wc * c->z;
            if (clear ? z + NEARER <= depth[at] : z <= depth[at]) continue;
            light = in ? wa * a->light_in + wb * b->light_in + wc * c->light_in : wa * a->light + wb * b->light + wc * c->light;
            shine = in ? wa * a->shine_in + wb * b->shine_in + wc * c->shine_in : wa * a->shine + wb * b->shine + wc * c->shine;
            if (texels) {
                float u = wa * a->u + wb * b->u + wc * c->u, v = wa * a->v + wb * b->v + wc * c->v, fu, fv;
                if (in && flags & METAL) u = 1 - u, v = 1 - v;
                int w = (int)t->width, h = (int)t->height, u0, v0, u1, v1;
                u = (u - (float)whole(u)) * (float)w - 0.5f, v = (v - (float)whole(v)) * (float)h - 0.5f;
                u0 = whole(u), v0 = whole(v), fu = u - (float)u0, fv = v - (float)v0;
                u1 = u0 + 1 >= w ? 0 : u0 + 1, v1 = v0 + 1 >= h ? 0 : v0 + 1;
                if (u0 < 0) u0 = w - 1;
                if (v0 < 0) v0 = h - 1;
                {
                    const uint8_t *p = texels + 4 * (v0 * w + u0), *q = texels + 4 * (v0 * w + u1);
                    const uint8_t *r = texels + 4 * (v1 * w + u0), *s = texels + 4 * (v1 * w + u1);
                    float k0 = (1 - fu) * (1 - fv), k1 = fu * (1 - fv), k2 = (1 - fu) * fv, k3 = fu * fv;
                    for (int k = 0; k < 3; k++)
                        col[k] = (float)p[k] * k0 + (float)q[k] * k1 + (float)r[k] * k2 + (float)s[k] * k3;
                    alpha = ((float)p[3] * k0 + (float)q[3] * k1 + (float)r[3] * k2 + (float)s[3] * k3) / 255;
                }
            } else {
                col[0] = 150, col[1] = 156, col[2] = 168;
            }
            if (flags & ADDED) { /* light: over what is there, and it hides nothing */
                uint32_t was = out[at], now = 0;
                float bright = 0;
                for (int k = 0; k < 3; k++) {
                    float sum = (float)(was >> (8 * k) & 255) + col[k] * alpha * 0.9f;
                    now |= (uint32_t)(sum > 255 ? 255 : sum) << (8 * k);
                    if (col[k] * alpha > bright) bright = col[k] * alpha;
                }
                alpha = (float)(was >> 24);
                out[at] = now | (uint32_t)(alpha > bright ? alpha : bright) << 24;
                continue;
            }
            if (clear) { /* the game's chrome and glass, and what is part clear: over what is there, and it hides nothing */
                uint32_t was = out[at], now = 0;
                float under = (float)(was >> 24) / 255, all;
                if (flags & METAL) light = 0.875f;
                else if (alpha >= 0.9f || alpha < 0.02f) continue; /* the first pass had it, or there is nothing */
                all = alpha + under * (1 - alpha);
                for (int k = 0; k < 3; k++) {
                    float to = (held(col[k] * light, 0, 255) * alpha + (float)(was >> (8 * k) & 255) * under * (1 - alpha)) / all;
                    now |= (uint32_t)held(to, 0, 255) << (8 * k);
                }
                out[at] = now | (uint32_t)held(all * 255, 0, 255) << 24;
                continue;
            }
            if (alpha < (flags & CLEAR ? 0.9f : 0.4f)) continue;
            depth[at] = z;
            out[at] = 0xFF000000u;
            for (int k = 0; k < 3; k++) {
                static const float RIM[3] = {26, 60, 84}; /* the screen's own blue at his edges */
                float to = col[k] * light + RIM[k] * held(-shine - 0.15f, 0, 1);
                out[at] |= (uint32_t)held(to, 0, 255) << (8 * k);
            }
        }
    }
}

void figure_draw(const figure_pack* p, const int* list, int count, uint32_t* out, float* depth, int width, int height,
                 const float middle[3], float scale, float yaw, float pitch) {
    float c = sine(yaw + 1.5707963f), s = sine(yaw), cp = sine(pitch + 1.5707963f), sp = sine(pitch);
    for (int i = 0; i < width * height; i++) out[i] = 0, depth[i] = -1e9f;
    /* The solid first, then the shine and glass over it, then the lights. */
    for (int pass = SOLID; pass < PASSES; pass++)
        for (int i = 0; i < count; i++) {
            if (list[i] < 0) continue;
            const mesh* m = meshes_of(p) + list[i];
            for (uint32_t n = m->first; n < m->first + m->count; n++) {
                const piece* e = pieces(p) + n;
                const vertex* v = (const vertex*)(p->file + e->vertex_at);
                const uint16_t* t = (const uint16_t*)(p->file + e->triangle_at);
                const picture* pic = e->picture >= 0 ? pictures(p) + e->picture : 0;
                const uint8_t* texels = pic ? p->file + pic->at : 0;
                if (pass == LIGHTS ? !(e->flags & ADDED) : e->flags & ADDED ? 1 : pass == SOLID ? e->flags & METAL : !(e->flags & (METAL | CLEAR))) continue;
                if (e->flags & METAL && !texels) continue;
                for (uint32_t k = 0; k < e->vertices; k++) {
                    /* He faces x; across the picture is his left hand's side to its right. */
                    float x = v[k].at[0] - middle[0], y = v[k].at[1] - middle[1], z = v[k].at[2] - middle[2];
                    float nx = v[k].normal[0], ny = v[k].normal[1], nz = v[k].normal[2], len = root(nx * nx + ny * ny + nz * nz);
                    float front = x * c - y * s, side = x * s + y * c, nf = nx * c - ny * s, ns = nx * s + ny * c, lit;
                    float deep = front * cp + z * sp, up = z * cp - front * sp, nd = nf * cp + nz * sp, nu = nz * cp - nf * sp;
                    if (len > 1e-6f) nd /= len, nu /= len, ns /= len;
                    points[k].x = (float)width / 2 + side * scale;
                    points[k].y = (float)height / 2 - up * scale;
                    points[k].z = deep;
                    points[k].u = v[k].u, points[k].v = v[k].v;
                    if (e->flags & METAL) points[k].u = ns * 0.5f + 0.5f, points[k].v = 0.5f - nu * 0.5f; /* a picture of what is around */
                    lit = nd * 0.62f + nu * 0.55f - ns * 0.42f; /* a lamp over his right shoulder */
                    points[k].light = 0.50f + 0.72f * (lit > 0 ? lit : 0) + 0.10f * nu;
                    points[k].light_in = 0.50f + 0.72f * (lit < 0 ? -lit : 0) - 0.10f * nu;
                    points[k].shine = nd * 1.3f - 0.45f; /* below 0 near his outline */
                    points[k].shine_in = nd * -1.3f - 0.45f;
                    points[k].away = -nd;
                }
                for (uint32_t k = 0; k < e->triangles; k++, t += 3)
                    triangle(points + t[0], points + t[1], points + t[2], pic, texels, e->flags, pass, out, depth, width, height);
            }
        }
}
