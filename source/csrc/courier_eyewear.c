/* Eyewear: the Storm Goggles and the Holo Visor, a menu row of their own. They go with any body, headgear
 * and oxygen mask.
 *
 * Each is a few props on Ratchet's head joint. The goggles' lenses and the visor's shield are blended
 * props (OPENRAC_PROP_TINT), the shield drawn twice: a light shade, then its glowing lines added. On
 * automatic the shield comes on once he has been moving fast for a moment, running, gliding or falling, and
 * goes when he has stood or walked for a while.
 *
 * openrac_mod_load calls courier_menu() where it called api->developer_menu(). courier_armor.c calls
 * eyewear_level() at a new level and eyewear_frame() each frame. */
#include <stdint.h>
#include "openrac/openrac_mod.h"

/* customize.c's own. */
extern const openrac_api* api;
extern openrac_mod* plugin;
int equal(const char* a, const char* b);
int valid_moby(uint32_t moby);
void courier_load(void); /* courier_armor.c */

enum { EYES_OFF, EYES_GOGGLES, EYES_HOLO, EYES_AUTO, EYES_COUNT };
enum { ROW = 8, ROW_AFTER = 3, CLANK_ROW = 9, MASK_ROW = 4, BELL_ROW = 10, MENU_ROWS = 12 }; /* the row's action, and its place: below Oxygen mask */
enum { HEAD_JOINT = 8, PIECES = 3, HERO_MOBY = 0x18C130, RETRY = 120 };
enum { FULL = 12, FAST_TICKS = 18, CALM_TICKS = 80, PULSE = 96 };

/* In game units a tick, squared. */
#define FAST (0.085f * 0.085f)
#define CALM (0.045f * 0.045f)
#define JUMP (3.0f * 3.0f) /* moved by the game: no speed */

static const char NAMES[EYES_COUNT][28] = {"Off", "Storm Goggles", "Holo Visor", "Holo Visor (automatic)"};

typedef struct {
    char path[32];
    uint32_t blend;
    float tint[4];
    float scale;
} piece_def;

static const piece_def GOGGLES[PIECES] = {
    {"assets/gear/eye-goggles.glb", OPENRAC_PROP_OPAQUE, {1, 1, 1, 1}, 1},
    {"assets/gear/eye-lens.glb", OPENRAC_PROP_ALPHA, {1, 1, 1, 0.50f}, 1},
    {"", 0, {0, 0, 0, 0}, 0},
};
static const piece_def HOLO[PIECES] = {
    {"assets/gear/eye-emitter.glb", OPENRAC_PROP_OPAQUE, {1, 1, 1, 1}, 1},
    {"assets/gear/eye-shield.glb", OPENRAC_PROP_ALPHA, {0.6f, 0.9f, 1, 0.20f}, 1},
    {"assets/gear/eye-shield.glb", OPENRAC_PROP_ADD, {1, 1, 1, 0.85f}, 1.004f},
};

static int32_t eyes;                 /* EYES_* chosen */
static int32_t piece_id[PIECES];     /* the prop's id + 1, 0 for none */
static int32_t worn, worn_slot, wait;
static int32_t power, clock;         /* the shield: 0 off .. FULL on */
static int32_t fast, calm, moving;
static float last_at[3];

/* The mod's tab with the Eyewear row in it, and the Hide Clank switch (hide_clank in courier_armor.c). */
int courier_menu(openrac_mod* mod, const char* title, const openrac_developer_menu_item* items, uint32_t count) {
    openrac_developer_menu_item rows[MENU_ROWS];
    const char* names[EYES_COUNT];
    const char* set = api->setting_string(mod, "eyewear");
    uint32_t n = 0;
    int result;

    for (int i = 0; i < EYES_COUNT; i++) {
        names[i] = NAMES[i];
        if (equal(set, NAMES[i])) eyes = i;
    }
    courier_load();
    if (count + 3 > MENU_ROWS) return api->developer_menu(mod, title, items, count);
    for (uint32_t i = 0; i < count; i++) {
        if (i == ROW_AFTER) {
            rows[n].label = "Eyewear";
            rows[n].shortcut = 0;
            rows[n].action = ROW;
            rows[n++].group = 0;
            rows[n].label = "Hide Clank";
            rows[n].shortcut = 0;
            rows[n].action = CLANK_ROW;
            rows[n++].group = 0;
            rows[n].label = "Santa's bell";
            rows[n].shortcut = 0;
            rows[n].action = BELL_ROW;
            rows[n++].group = 0;
        }
        rows[n] = items[i];
        if (rows[n].action == MASK_ROW) rows[n].label = "Mask"; /* not only for oxygen */
        n++;
    }
    result = api->developer_menu(mod, title, rows, n);
    if (result) return result;
    api->developer_menu_switch(mod, CLANK_ROW, api->setting_bool(mod, "hide_clank"));
    api->developer_menu_switch(mod, BELL_ROW, api->setting_bool(mod, "santa_bell"));
    return api->developer_menu_choice(mod, ROW, names, EYES_COUNT, (uint32_t)eyes);
}

static void take_off(void) {
    for (int i = 0; i < PIECES; i++) {
        if (piece_id[i]) api->prop_remove(plugin, piece_id[i] - 1);
        piece_id[i] = 0;
    }
    worn = EYES_OFF;
    power = 0;
}

void eyewear_level(void) {
    for (int i = 0; i < PIECES; i++) piece_id[i] = 0;
    worn = EYES_OFF;
    power = wait = fast = calm = moving = 0;
}

/* Puts piece `i` on his head as `d` says, a shield at `level` (0 to 1) of its light and height. */
static int place(int i, const piece_def* d, float level) {
    openrac_prop_pose pose;
    float offset[16];
    uint32_t* words = (uint32_t*)&pose;
    int id = piece_id[i] - 1;

    for (unsigned k = 0; k < sizeof pose / 4; k++) words[k] = 0;
    for (int k = 0; k < 16; k++) offset[k] = 0;
    pose.size = sizeof pose;
    pose.flags = OPENRAC_PROP_TINT;
    pose.rotation[3] = 1;
    pose.scale = 1;
    for (int k = 0; k < 4; k++) pose.tint[k] = d->tint[k];
    pose.tint[3] *= level;
    pose.blend = d->blend;
    offset[0] = offset[5] = offset[10] = d->scale;
    offset[15] = 1;
    /* The shield opens from the line of his eyes, 0.09 above the joint. */
    if (level < 1) {
        offset[10] *= level;
        offset[14] = 0.09f * (1 - level);
    }
    return api->prop_pose(plugin, id, &pose) == 0
           && api->prop_attach(plugin, id, worn_slot, HEAD_JOINT, 0, offset) == 0;
}

static int put_on(int kind) {
    const piece_def* set = kind == EYES_GOGGLES ? GOGGLES : HOLO;
    for (int i = 0; i < PIECES; i++) {
        int id;
        if (!set[i].path[0]) continue;
        id = api->prop_create(plugin, set[i].path);
        if (id < 0) return 0;
        piece_id[i] = id + 1;
        if (!place(i, &set[i], 1)) return 0;
        /* A shield starts dark. */
        api->prop_hide(plugin, id, set == HOLO && set[i].blend != OPENRAC_PROP_OPAQUE);
    }
    return 1;
}

/* Whether he has been going fast, from his moby's place. */
static int going_fast(void) {
    uint32_t hero = *(const uint32_t*)(api->memory + HERO_MOBY);
    float moved = 0;

    if (!valid_moby(hero)) return moving;
    for (int k = 0; k < 3; k++) {
        float at = *(const float*)(api->memory + hero + 0x10 + 4 * k), by = at - last_at[k];
        last_at[k] = at;
        moved += by * by;
    }
    if (!(moved < JUMP)) return moving;
    fast = moved > FAST ? fast + 1 : 0;
    calm = moved < CALM ? calm + 1 : 0;
    if (fast >= FAST_TICKS) moving = 1;
    if (calm >= CALM_TICKS) moving = 0;
    return moving;
}

static void run_shield(int on) {
    int was = power, beat;
    float level;

    if (on && power < FULL) power++;
    if (!on && power > 0) power--;
    if (!was && !power) return;
    if (!was || !power)
        for (int i = 1; i < PIECES; i++) api->prop_hide(plugin, piece_id[i] - 1, !power);
    if (!power) return;
    /* A slow breath, its lines between 0.8 and 1 of their light. */
    clock = (clock + 1) % PULSE;
    beat = clock < PULSE / 2 ? clock : PULSE - clock;
    level = (float)power / FULL;
    for (int i = 1; i < PIECES; i++) {
        piece_def d = HOLO[i];
        if (d.blend == OPENRAC_PROP_ADD) d.tint[3] *= 0.8f + 0.2f * (float)beat / (PULSE / 2);
        if (!place(i, &d, level)) {
            take_off();
            wait = RETRY;
            return;
        }
    }
}

void eyewear_frame(int scene, int32_t slot) {
    int value = api->developer_menu_value(plugin, ROW), kind, on;

    if (value >= 0 && value < EYES_COUNT) eyes = value;
    on = eyes == EYES_HOLO || (eyes == EYES_AUTO && going_fast() && !scene);
    kind = eyes == EYES_AUTO ? EYES_HOLO : eyes;
    if (slot < 0 || kind != worn || slot != worn_slot) {
        if (worn != EYES_OFF) take_off();
        if (slot != worn_slot) wait = 0;
        worn_slot = slot;
        if (slot < 0 || kind == EYES_OFF) return;
        if (wait > 0) {
            wait--;
            return;
        }
        if (!put_on(kind)) { /* tried again later, not every frame */
            take_off();
            wait = RETRY;
            return;
        }
        worn = kind;
    }
    if (worn == EYES_HOLO) run_shield(on);
}
