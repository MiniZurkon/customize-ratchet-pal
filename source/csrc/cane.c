/* The Candy Cane: a choice of the Wrench row, drawn over whichever wrench he owns. Only the picture changes: the
 * game's wrench swings, hits and flies as before.
 *
 * The game's wrench (class 71) is a moby of its own on ten joints: 1 the grip, 4 the foot of the head, 5 its middle.
 * Its swings run the joints past 1 out and turn them. The cane is one mesh on nine joints of its own along the shaft
 * (assets/original/candy-cane.glb), in joint 1's frame and in the class's units:
 * - It is fixed to joint 1 with prop_attach, and bent with prop_set_skin.
 * - Two specks on joints 4 and 5 tell where the head was in the last picture (prop_frame).
 * - prop_attach draws nothing on a moby that is hidden, so the wrench's own mesh is not hidden but another speck
 *   takes its place (moby_model_slot). With the wrench put away the game draws no wrench, and so no cane. */
#include "cane.h"

extern const openrac_api* api;
extern openrac_mod* plugin;
int valid_moby(uint32_t moby);

enum { HELD = 0x18B0C0, HERO = 0x18C130, WRENCH = 71, GRIP = 1, HEAD = 4, MIDDLE = 5, RETRY = 120 };
#define FOOT 1.74042f    /* joint 4 over joint 1, in the bind pose */
#define FROM 0.82286f    /* where the shaft may start to bend */
#define NECK 0.36815f    /* joint 5 over joint 4 */

static int32_t cane_id, glow_id, tell_id[2], model, wait, slot_on; /* the ids + 1, 0 for none; slot_on: the wrench's slot + 1 */
static int32_t shown; /* which it is */
static void_state state;
static dusk_state dusk;
static vow_state vow;
static stoke_state stoke;
static monkey_state monkey;
static struct { uint32_t moby; int32_t quiet; } struck[4]; /* what it hit just now: a blow is told over several ticks */

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}
static float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static float held(float x, float low, float high) { return !(x > low) ? low : x > high ? high : x; }

int cane_pose(const float grip[16], const float head[16], const float middle[16], float size, float out[][16]) {
    float g[3][3], x4[3], z4[3], end[3], by[3], far, chord, stretch, thin, grow;

    /* All in the grip's frame, in the mesh's units. */
    for (int k = 0; k < 3; k++) {
        float n = root(dot(grip + 4 * k, grip + 4 * k));
        if (!(n > 1e-6f)) return 0;
        for (int i = 0; i < 3; i++) g[k][i] = grip[4 * k + i] / n;
    }
    for (int i = 0; i < 3; i++) by[i] = head[12 + i] - grip[12 + i];
    for (int k = 0; k < 3; k++) {
        end[k] = dot(by, g[k]) / size;
        x4[k] = dot(head, g[k]);
        z4[k] = dot(head + 8, g[k]);
    }
    for (int i = 0; i < 3; i++) by[i] = middle[12 + i] - head[12 + i];
    grow = held(root(dot(by, by)) / (NECK * size), 0.75f, 1.5f);
    by[0] = end[0], by[1] = end[1], by[2] = end[2] - FROM;
    chord = root(dot(by, by));
    far = root(dot(end, end));
    if (!(chord > 0.05f && far < 60)) return 0; /* not a wrench's pose */
    stretch = chord / (FOOT - FROM);
    thin = held(1 / root(stretch), 0.62f, 1.2f);

    for (int j = 0; j < CANE_JOINTS; j++) {
        float t = (float)j / (CANE_JOINTS - 1), u = 1 - t, *m = out[j], x[3], z[3], at[3], n, wide;
        float a = u * u * (1 + 2 * t), b = u * u * t * chord, c = t * t * (3 - 2 * t), d = -t * t * u * chord;
        float da = 6 * t * u, db = u * (1 - 3 * t) * chord, dd = t * (3 * t - 2) * chord;
        /* A curve that leaves the grip along it and comes to the head along that. */
        for (int k = 0; k < 3; k++) {
            float up = k == 2, from = k == 2 ? FROM : 0;
            at[k] = a * from + b * up + c * end[k] + d * z4[k];
            z[k] = da * (end[k] - from) + db * up + dd * z4[k];
            x[k] = u * (k == 0) + t * x4[k];
        }
        n = root(dot(z, z));
        if (!(n > 1e-4f)) return 0;
        for (int k = 0; k < 3; k++) z[k] /= n;
        n = dot(x, z);
        for (int k = 0; k < 3; k++) x[k] -= n * z[k];
        n = root(dot(x, x));
        if (!(n > 1e-4f)) return 0;
        wide = (1 + (thin - 1) * 4 * t * u) * (1 + (grow - 1) * t * t);
        for (int k = 0; k < 3; k++) {
            int p = (k + 1) % 3, q = (k + 2) % 3;
            float along = j == CANE_JOINTS - 1 ? grow : 1;
            m[k] = x[k] / n * wide;
            m[4 + k] = (z[p] * x[q] - z[q] * x[p]) / n * wide;
            m[8 + k] = z[k] * along;
        }
        /* From where the joint is in the mesh: straight up from the grip. */
        for (int k = 0; k < 3; k++) m[12 + k] = at[k] - m[8 + k] * (FROM + (FOOT - FROM) * t);
        m[3] = m[7] = m[11] = 0;
        m[15] = 1;
    }
    /* The grip's own does not move. */
    for (int i = 0; i < 16; i++) out[0][i] = (float)(i % 5 == 0);
    return 1;
}

/* The wrench gets its own mesh back. */
static void put_back(void) {
    openrac_moby_model none;
    if (!slot_on) return;
    none.size = sizeof none;
    none.flags = 0;
    none.model = -1;
    for (int i = 0; i < 16; i++) none.matrix[i] = (float)(i % 5 == 0);
    api->moby_model_slot(plugin, slot_on - 1, &none);
    slot_on = 0;
}

static void drop(void) {
    if (cane_id) api->prop_remove(plugin, cane_id - 1);
    if (glow_id) api->prop_remove(plugin, glow_id - 1);
    for (int i = 0; i < 2; i++) {
        if (tell_id[i]) api->prop_remove(plugin, tell_id[i] - 1);
        tell_id[i] = 0;
    }
    cane_id = glow_id = 0;
    put_back();
}

void cane_level(void) { cane_id = glow_id = tell_id[0] = tell_id[1] = model = wait = slot_on = dusk.hung = vow.set = stoke.set = monkey.set = monkey.hit = monkey.blast = 0; }

/* As a prop is, or as light of that strength. */
static int posed(int id, float light) {
    openrac_prop_pose pose;
    uint32_t* words = (uint32_t*)&pose;
    for (unsigned k = 0; k < sizeof pose / 4; k++) words[k] = 0;
    pose.size = sizeof pose;
    pose.rotation[3] = pose.scale = 1;
    if (light > 0) {
        pose.flags = OPENRAC_PROP_TINT;
        pose.tint[0] = pose.tint[1] = pose.tint[2] = 1;
        pose.tint[3] = light;
        pose.blend = OPENRAC_PROP_ADD;
    }
    return api->prop_pose(plugin, id, &pose) == 0;
}

/* A new prop, posed once: a prop is drawn from its first pose. */
static int make(const char* path, float light) {
    int id = api->prop_create(plugin, path);
    if (id < 0) return 0;
    if (posed(id, light)) return id + 1;
    api->prop_remove(plugin, id);
    return 0;
}

void cane_struck(uint32_t moby, int swinging) {
    static int32_t told;
    float far = 0;
    int spare = 0;
    if (shown != MONKEY || !cane_id || !monkey.set || !(swinging || monkey.open > 0.10f || monkey.spun > 0)) return;
    for (int k = 0; k < 3; k++) {
        float at = *(const float*)(api->memory + moby + 0x10 + 4 * k), by = at - monkey.whistle[k];
        far += by * by;
        monkey.struck[k] = at;
    }
    if (!(far < 36)) return; /* somebody else's */
    for (int i = 0; i < 4; i++) {
        if (struck[i].quiet > 0 && struck[i].moby == moby) return;
        if (struck[i].quiet < struck[spare].quiet) spare = i;
    }
    struck[spare].moby = moby;
    struck[spare].quiet = 12;
    monkey.hit = 1;
    if (!told) {
        told = 1;
        api->log(plugin, OPENRAC_LOG_INFO, "Monkey Business: the first hit of the wrench was seen, sparks made");
    }
}

int cane_steam(float at[3]) {
    if (shown != MONKEY || !cane_id || !monkey.set) return 0;
    if (monkey.blast > 0) monkey.blast--;
    else if (monkey.clock % 140) return 0; /* and a sigh now and then */
    for (int k = 0; k < 3; k++) at[k] = monkey.whistle[k];
    return 1;
}

void cane_frame(int which, float beat) {
    static const char SPECK[] = "assets/original/candy-speck.glb";
    static float joints[DUSK_JOINTS][16];
    static const char* const SOLID[WEAPONS] = {0, "assets/original/candy-cane.glb", "assets/original/void-armor.glb", "assets/original/dusk-armor.glb",
                                               "assets/original/vow-armor.glb", "assets/original/stoke-armor.glb", "assets/original/monkey-armor.glb"};
    static const char* const GLOW[WEAPONS] = {0, 0, "assets/original/void-glow.glb", "assets/original/dusk-glow.glb", "assets/original/vow-glow.glb",
                                              "assets/original/stoke-glow.glb", "assets/original/monkey-glow.glb"};
    static const int COUNT[WEAPONS] = {0, CANE_JOINTS, VOID_JOINTS, DUSK_JOINTS, VOW_JOINTS, STOKE_JOINTS, MONKEY_JOINTS};
    openrac_moby_model speck;
    float offset[16], grip[16], head[16], middle[16], size;
    uint32_t moby = *(const uint32_t*)(api->memory + HELD);
    int slot = -1, on = which != NO_WEAPON;
    float light = 0.50f + 0.50f * beat + 0.45f * (state.open > 0 ? state.open : 0);

    if (which == NIGHTFALL) light = dusk.open * dusk.open; /* dark till it is swung */
    if (which == VOWBREAKER) light = vow.open * vow.open;
    if (which == MONKEY) light = 1;
    if (which == STOKER) light = stoke.set ? stoke.glow : 0.56f;
    if (light > 1) light = 1;
    if (light < 0.002f) light = 0.002f;
    if (which != shown) {
        if (cane_id) drop();
        shown = which;
        state.open = state.speed = dusk.open = dusk.speed = vow.open = vow.speed = 0;
        dusk.hung = dusk.spun = vow.set = vow.spun = stoke.set = stoke.spun = 0;
        stoke.open = stoke.door = stoke.push = 0;
        monkey.set = monkey.spun = monkey.shut = monkey.hit = monkey.blast = 0;
        monkey.open = monkey.jaw = monkey.push = monkey.best = 0;
        wait = 0;
    }
    if (on && valid_moby(moby) && *(const int16_t*)(api->memory + moby + 0xAA) == WRENCH) slot = api->moby_slot_of(moby);
    size = slot >= 0 ? *(const float*)(api->memory + moby + 0x2C) : 0;
    if (!(size > 0.001f && size < 100)) slot = -1;
    if (slot_on && slot_on != slot + 1) put_back();
    if (!on || slot < 0) { /* another item in his hand: the cane's moby is not drawn, or is another */
        if (cane_id) drop();
        return;
    }
    for (int i = 0; i < 4; i++)
        if (struck[i].quiet > 0) struck[i].quiet--;
    if (wait > 0) {
        wait--;
        return;
    }
    for (int i = 0; i < 16; i++) offset[i] = i % 5 ? 0 : i == 15 ? 1 : size;
    speck.size = sizeof speck;
    speck.flags = 0;
    for (int i = 0; i < 16; i++) speck.matrix[i] = (float)(i % 5 == 0);
    if (!cane_id) cane_id = make(SOLID[which], 0);
    if (!glow_id && GLOW[which]) glow_id = make(GLOW[which], light);
    for (int i = 0; i < 2; i++)
        if (!tell_id[i]) tell_id[i] = make(SPECK, 0);
    if (!model) model = api->model_create(plugin, SPECK) + 1;
    speck.model = model - 1;
    if (!cane_id || (GLOW[which] && !glow_id) || !tell_id[0] || !tell_id[1] || model <= 0
        || api->prop_attach(plugin, cane_id - 1, slot, GRIP, 0, offset) != 0
        || (glow_id && (!posed(glow_id - 1, light) || api->prop_attach(plugin, glow_id - 1, slot, GRIP, 0, offset) != 0))
        || api->prop_attach(plugin, tell_id[0] - 1, slot, HEAD, 0, 0) != 0
        || api->prop_attach(plugin, tell_id[1] - 1, slot, MIDDLE, 0, 0) != 0
        || api->moby_model_slot(plugin, slot, &speck) != 0) { /* his own wrench, and once more later */
        drop();
        if (model < 0) model = 0;
        wait = RETRY;
        return;
    }
    slot_on = slot + 1;
    if (api->prop_frame(plugin, cane_id - 1, grip) == 0 && api->prop_frame(plugin, tell_id[0] - 1, head) == 0
        && api->prop_frame(plugin, tell_id[1] - 1, middle) == 0 && cane_pose(grip, head, middle, size, joints)) {
        if (which == SINGULARITY) {
            float eye[3], to[3] = {0, -30, 0};
            if (api->camera_position(eye) == OPENRAC_HOOK_OK)
                for (int k = 0; k < 3; k++) {
                    const float* g = grip + 4 * k;
                    float n = dot(g, g);
                    to[k] = n > 1e-9f ? ((eye[0] - grip[12]) * g[0] + (eye[1] - grip[13]) * g[1] + (eye[2] - grip[14]) * g[2]) / n : 0;
                }
            void_pose(&state, beat, to, joints);
        } else if (which >= NIGHTFALL) {
            for (int k = 0; k < 3; k++) { /* the mesh's units in the world's, whatever the frame says of them */
                float n = root(dot(grip + 4 * k, grip + 4 * k));
                for (int i = 0; i < 3; i++) grip[4 * k + i] *= size / n; /* cane_pose had none of them nothing */
            }
            if (which == NIGHTFALL) dusk_pose(&dusk, grip, joints);
            else if (which == VOWBREAKER) vow_pose(&vow, grip, joints);
            else if (which == STOKER) stoke_pose(&stoke, grip, joints);
            else {
                uint32_t hero = *(const uint32_t*)(api->memory + HERO);
                monkey_pose(&monkey, grip, valid_moby(hero) ? *(const float*)(api->memory + hero + 0x18) : -1e6f, joints);
            }
        }
        api->prop_set_skin(plugin, cane_id - 1, joints[0], (uint32_t)COUNT[which]);
        if (glow_id) api->prop_set_skin(plugin, glow_id - 1, joints[0], (uint32_t)COUNT[which]);
    } else {
        monkey.hit = 0; /* out of the picture */
    }
}
