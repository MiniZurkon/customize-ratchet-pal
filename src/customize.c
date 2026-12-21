#define OPENRAC_MOD_TARGET_MINOR 28
#include "openrac/openrac_mod.h"
#include "pal_loader.h"

/* PAL SCES-51607. Stock pack loaders and globals identified by Slim Cognito. */
enum { CURRENT_LEVEL = 0x1A7A78, ARMOR_OWNED = 0x1A7AA0,
       LOADED_LOOK = 0x1A7310, PLAYABLE_CHARACTER = 0x18C154 };
static const openrac_api *api;
static openrac_mod *plugin;
static const char *const bodies[] = {
    "Match purchased armor", "Commando Suit", "Tetrafiber", "Duraplate", "Electrosteel", "Carbonox"
};
static unsigned choice;
static int restore_pending;
static unsigned cooldown;
enum { BODY_ROW = 1, PROTECTION_ROW, HEADGEAR_ROW, MASK_ROW, DRAW_ROW };
static int displayed_tier = -2;

static int equal(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}
static uint32_t word(uint32_t address) {
    const uint8_t *p = api->memory + address;
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
#include "headgear.h"

static unsigned owned(void) {
    const uint8_t *p = api->memory + ARMOR_OWNED;
    return (unsigned)p[0] | (unsigned)p[1] << 8;
}
static void update_menu(void *user, uint32_t tick) {
    (void)user;
    (void)tick;
    uint32_t action;
    while ((action = api->take_developer_menu_action(plugin)) != 0) {
        if (action == HEADGEAR_ROW) {
            int value = api->developer_menu_value(plugin, HEADGEAR_ROW);
            if (value >= 0 && value < 4) headgear = (unsigned)value;
        }
        if (action == MASK_ROW) {
            int value = api->developer_menu_value(plugin, MASK_ROW);
            if (value >= 0 && value < 3) mask = (unsigned)value;
        }
        if (action == BODY_ROW) {
            int value = api->developer_menu_value(plugin, BODY_ROW);
            if (value >= 0 && value < 6) {
                choice = (unsigned)value;
                restore_pending = choice == 0;
                cooldown = 0;
            }
        }
    }
    openrac_play_status status = {.size = sizeof(status)};
    int tier = -1;
    if (api->play_status(&status) == OPENRAC_HOOK_OK &&
        status.phase != OPENRAC_PLAY_NONE && status.phase != OPENRAC_PLAY_FRONT_END &&
        status.phase != OPENRAC_PLAY_LOADING && status.level >= 0) {
        unsigned purchased = owned();
        if (purchased < 5) tier = (int)purchased;
    }
    openrac_developer_menu_look draw={.size=sizeof(draw),.flags=OPENRAC_DEVELOPER_MENU_INFO,
        .value=draw_status,.progress=-1.0f};
    api->developer_menu_look(plugin,DRAW_ROW,&draw);
    if (tier != displayed_tier) {
        openrac_developer_menu_look row = {.size = sizeof(row), .flags = OPENRAC_DEVELOPER_MENU_INFO,
            .value = tier >= 0 ? bodies[tier+1] : "Load a save", .progress = -1.0f};
        if (api->developer_menu_look(plugin, PROTECTION_ROW, &row) == OPENRAC_HOOK_OK)
            displayed_tier = tier;
    }
}
static void frame(void *unused) {
    (void)unused;
    openrac_play_status status = {.size = sizeof(status)};
    if (api->play_status(&status) != OPENRAC_HOOK_OK) return;
    head_visual(&status, word(LOADED_LOOK));
    if (status.phase != OPENRAC_PLAY_PLAYING || (!choice && !restore_pending)) return;
    if (cooldown) { --cooldown; return; }
    int level = status.level;
    if (level < 0 || (unsigned)level >= sizeof(L_LOADPACK_PAL)/sizeof(*L_LOADPACK_PAL) ||
        api->loaded_level() != level || word(CURRENT_LEVEL) != (unsigned)level ||
        api->memory[PLAYABLE_CHARACTER] != 0 || !L_LOADPACK_PAL[level]) return;
    /* Leave cheat skins and models belonging to special scenes alone. */
    unsigned actual = word(LOADED_LOOK), tier = owned();
    if (actual > 4 || tier > 4) return;
    unsigned target = choice ? choice - 1 : tier;
    if (actual != target) {
        typedef void (*load_pack)(int);
        load_pack load = (load_pack)api->function_at(L_LOADPACK_PAL[level]);
        if (load) load((int)target);
        if (!load || word(LOADED_LOOK) != target) {
            cooldown = 120;
            return;
        }
    }
    restore_pending = 0;
    head_visual(&status, target);
}
#include "prepare_assets.h"
OPENRAC_MOD_DEFINE("customize-ratchet-pal", "0.2.7")
OPENRAC_MOD_EXPORT int openrac_mod_load(const openrac_api *host, openrac_mod *mod) {
    api = host;
    plugin = mod;
    if (!equal(api->game,"rac2") || !equal(api->version,"pal") ||
        api->api_major != 1 || api->api_minor < OPENRAC_MOD_TARGET_MINOR) {
        api->fail(mod,"Requires Going Commando PAL and OpenRAC mod interface 1.28 or later.");
        return 1;
    }
    const char *problem=prepare_assets();
    if(problem) { api->fail(mod,problem); return 1; }
    const char *preset = api->setting_string(mod, "body");
    for (unsigned i = 1; i < 6; ++i) {
        if (equal(preset, bodies[i])) choice = i;
    }
    preset = api->setting_string(mod, "headgear");
    for (unsigned i = 1; i < 4; ++i)
        if (equal(preset, headgear_names[i])) headgear = i;
    preset = api->setting_string(mod, "oxygen");
    for (unsigned i = 1; i < 3; ++i)
        if (equal(preset, mask_names[i])) mask = i;
    const openrac_developer_menu_item rows[] = {
        {"Body", 0, BODY_ROW, 0}, {"Headgear", 0, HEADGEAR_ROW, 0}, {"Oxygen mask", 0, MASK_ROW, 0}, {"Purchased protection", 0, PROTECTION_ROW, 0}, {"Headgear draw",0,DRAW_ROW,0}
    };
    if (api->developer_menu(mod, "Customize Ratchet", rows, 5) != OPENRAC_HOOK_OK ||
        api->developer_menu_choice(mod, BODY_ROW, bodies, 6, choice) != OPENRAC_HOOK_OK ||
        api->developer_menu_choice(mod, HEADGEAR_ROW, headgear_names, 4, headgear) != OPENRAC_HOOK_OK ||
        api->developer_menu_choice(mod, MASK_ROW, mask_names, 3, mask) != OPENRAC_HOOK_OK ||
        api->on_tick_boundary(mod, update_menu, 0) != OPENRAC_HOOK_OK) {
        api->log(mod, OPENRAC_LOG_WARN, "In-game selector unavailable. Using the launcher Body setting.");
    }
    if (api->on_frame(mod, frame, 0) != 0) {
        api->fail(mod,"Could not register the appearance update.");
        return 1;
    }
    api->log(mod, OPENRAC_LOG_INFO,"Customize Ratchet PAL headgear test loaded.");
    return 0;
}

