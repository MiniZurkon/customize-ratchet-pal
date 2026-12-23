/* The mod's own armors (OUTFITS): original plates and boots on Ratchet's own joints, each over an undersuit of its own.
 *
 * - The Carbonox armor is the game's own, helmet and all, until other headgear is picked for it: then the look
 *   is 6006, the same armor with his own head.
 * - Where more than OpenRAC's eight looks are to be had (more_looks.c), the Wraith under other headgear, or
 *   none, is 7999, with his own ears. Elsewhere it keeps the metal ones.
 * - The Wraith's tail and ears are skinned to his joints for them, in its class. Over
 *   any other look the helmet has cuffs around his own ears in place of the sockets for the Wraith's.
 * - The Wraith's helmet is props too, drawn here and not by head_visual, which then hides the game's. It is
 *   sealed: no oxygen mask or eyewear goes on with it.
 * - Its lights: the lit lines of its textures are drawn a second time as added light. The core, the chest and
 *   the visor rise and fall (light 1). A beam runs along the ears and down the tail with each beat, and from
 *   side to side of the visor: the lines are cut in pieces (BEAMS), each brightest at its own place and dark
 *   at its neighbours', and lit in turn, so the light moves without a step.
 * - The Shade's hood and mask are drawn as the Wraith's helmet is, with wraps on his ears. Under its hood the
 *   Shade is 7998, where the wraps are part of him and bend as his ears do. On any other suit, and with only
 *   OpenRAC's eight looks, they are one prop bent with his ears (sleeves.c). The Whiteout and the Champion do the same.
 * - The Orrery is worn in place of a head: under it any body is a look without one (HEADLESS), and the Orrery has ears
 *   of its own on his ears' joints (wings.c). Where such a look is not to be had (only OpenRAC's eight, or a look of another mod's), it is not put on.
 * - What turns on the Clockwork Armor and in the Orrery is a mesh a joint of his, with joints of its own (clock.c).
 * - Its scarf's two tails are chains of props that trail behind him (scarf.c).
 * - Both sets' menu entries: the Body and Headgear rows get two more choices each at the first tick boundary
 *   (add_rows), read back in read_rows; update_menu passes over a choice it does not know.
 * - Plates and boots: props fixed to a joint of his skeleton (openrac_api.prop_attach), so they move with
 *   his animations. assets/setup/courier.py writes them in their joints' frames.
 * - Undersuit: a class of the mod's (6008; for the Wraith 6007; for the Shade 6005, in each level's classes.json, assets/setup/prepare.py): his own
 *   body from the player's disc on the mod's texture. The port draws class 6000 + the look the game has
 *   loaded, so the mod shows it COURIER_LOOK between the game's ticks and gives the game's back at the
 *   start of its own tick, before anything else of the mod reads it.
 * - His regular boots (class 2675) are hidden while the Courier boots, or the Carbonox's own feet, are on. A foot gadget is not: it
 *   takes the Courier boots' place.
 *
 * With Slim Cognito's Model Swap Framework on, the suit picked last is the one worn (shared_body, mine):
 * - A Body picked here is shown by its look number alone, no suit loaded. The port draws the picture, then
 *   calls the mods' frames in load order, then their tick boundaries: this mod, loaded first (the manifest's
 *   "load"), puts the other mod's look back in its frame and shows its own at the boundary, so the other
 *   mod never reads it.
 * - A look picked at a Cosmetics Station then takes over: Body goes back to its first choice, or, on the
 *   Courier Armor, its plates stay on over that look. All looks are on the same 111 joint skeleton.
 *
 * openrac_mod_load registers courier_tick() where it registered frame(), courier_boundary() where it registered
 * update_menu(), frame() calls courier_frame() where it called head_visual(), and head_visual() calls courier_visuals() where it
 * called api->moby_visuals(). */
#include <stdint.h>
#include "openrac/openrac_mod.h"
#include "openrac/games/rac2.h"
#include "scarf.h"
#include "sway.h"
#include "cane.h"
#include "cape.h"
#include "clock.h"
#include "wings.h"
#include "sleeves.h"
#include "wardrobe.h"

/* courier_eyewear.c */
void eyewear_level(void);
void eyewear_frame(int scene, int32_t slot);

/* customize.c's own. */
extern const openrac_api* api; /* for a moment a copy of it: courier_boundary */
extern openrac_mod* plugin;
extern int32_t headgear, goggles_off, last_scene_slot, choice, restore_pending, cooldown, mask, wrench_choice;
void head_visual(const int32_t* state, uint32_t tier);
int valid_moby(uint32_t moby);
void update_menu(void* user, uint32_t tick);
extern const char* const body_names[7]; /* the Body row's, before the Wraith and the Shade */
int equal(const char* a, const char* b);

enum { WRENCH_ACTION = 6, CANE_ROW = 4, VOID_ROW = 5, DUSK_ROW = 6, VOW_ROW = 7, STOKE_ROW = 8, MONKEY_ROW = 9, WRENCH_ROWS = 10 };
static int32_t weapon; /* the Candy Cane, the Singularity, Nightfall, Vowbreaker, the Stoker or Monkey Business is picked in the Wrench row (cane.h) */

void frame(void* user);
int more_looks(void); /* more_looks.c */
extern openrac_moby scene_list[2048]; /* head_visual's buffer, free again once it returns */

/* COURIER, WRAITH, SHADE, FROST (the Whiteout Armor), SANTA, KNIGHT (the Champion Armor) or CLOCK (the Clockwork Armor) when Body is that armor: choice stays 1 (Commando Suit) with this set. */
extern int32_t courier_armor;

enum { COURIER = 1, WRAITH = 2, SHADE = 3, FROST = 4, SANTA = 5, KNIGHT = 6, CLOCK = 7 };
enum { PIECES = 20, BOOTS = 2, HAT = 4, FROST_HAT = 9, SANTA_HAT = HAT_LINKS + 2, WRAPS = 6, HAT_MAX = HAT + WRAPS, COLLAR = 2,
       IN_LEVEL = 3, IN_SCENE = 4, IN_MENU = 5, RETRY = 120, SCENE_BOOTS = 4, HEAD_VISUALS = 4, SCENE_MOBYS = 2048 };
#define EARS_APART 0.22995f /* the roots of his ears, in his mesh */
enum { STATE_MODE = 1, STATE_GENERATION = 4 };
enum {
    HERO_MOBY = 0x18C130,    /* PAL: the hero's state, 0x189EA0, + 0x2290 */
    HERO_STATE = 0x18C134,   /* + 0x2294: what he does; 0 stands, 60 stands and fidgets */
    HERO_HIDDEN = 0x18C154,
    HERO_FEET = 0x18B110,    /* the hero's state + 0x1270: the mobys on his feet, two pointers */
    LOOK = 0x1A7310,         /* the look loaded (tex_load_level_pack sets it) */
    MOBY_TABLE = 0x1B1B5C,   /* the first moby, before relocate_data */
    GAME_MODE = 0x1A8C60,    /* before relocate_data; 5 at a vendor, which reads the look */
    MODE_VENDOR = 5,
    REGULAR_BOOTS = 2675,
    COMMANDO_HELMET = 1290,
    CARBONOX = 4,
    COURIER_LOOK = 8,
    WRAITH_LOOK = 7,
    WRAITH_BARE = 1999,      /* with his own ears: past the eight */
    SHADE_LOOK = 5,
    SHADE_HOODED = 1998,     /* under its hood: past the eight */
    FROST_LOOK = 1997,       /* the Whiteout's, and under its helmet; without them, the Courier's */
    FROST_HOODED = 1996,
    SANTA_LOOK = 1995,
    CARBONOX_FACE = 6,       /* the Carbonox armor with his own head */
    EARED = 1994,            /* the game's armors under the Wraith Helmet, with its ears for his: this less the armor's
                              * number, down to 1990 */
    EARED_COURIER = 1989,    /* and the mod's */
    EARED_SHADE = 1988,
    EARED_FROST = 1987,
    EARED_SANTA = 1986,
    EARED_KNIGHT = 1985,
    KNIGHT_LOOK = 1984,
    KNIGHT_HOODED = 1983,
    HEADLESS = 1982,         /* under the Orrery, with no head: the game's armors, this less the armor's number, down to 1978 */
    HEADLESS_COURIER = 1977, /* and the mod's */
    HEADLESS_WRAITH = 1976,
    HEADLESS_SHADE = 1975,
    HEADLESS_FROST = 1974,
    HEADLESS_SANTA = 1973,
    HEADLESS_KNIGHT = 1972,
    CLOCK_HOODED = 1971,
    CLOCK_LOOK = 1970,
    EARED_CLOCK = 1969,
    COMMANDO = 2,            /* the Headgear row's Commando Helmet */
    COURIER_ROW = 6,         /* their places in the Body row */
    WRAITH_ROW = 7,
    SHADE_ROW = 8,
    FROST_ROW = 9,
    SANTA_ROW = 10,
    KNIGHT_ROW = 11,
    CLOCK_ROW = 12,
    BODY_ACTION = 1,
    BODY_ROWS = 13,
    HEAD_ACTION = 3,
    BELL_ACTION = 10,        /* the Jingle bell switch, there too */
    CLANK_ACTION = 9,        /* the Hide Clank switch, courier_eyewear.c's */
    WRAITH_HELMET = 6,       /* its place in the Headgear row */
    SHADE_HOOD = 7,
    FURNACE_HELMET = 8,
    SANTA_HAT_ROW = 9,
    OWNED_HEAD_ROW = 10,
    KNIGHT_HELM = 11,
    ORRERY = 12,
    HEAD_ROWS = 13,
    MASK_ACTION = 4,
    BEARD_ROW = 5,           /* its place in the Mask row */
    MASK_ROWS = 6,
    NO_HEADGEAR = 1,
    NO_MASK = 2,
    PULSE = 150,             /* the lights' beat, in ticks */
    HERO_HELMET = 0x18B160,  /* the hero's state + 0x12C0 */
    ARMOR = 0x1A7AA0,        /* s16, the armor owned */
    STEADY = 10,
    HERO_PACK = 0x18B1B0,    /* the hero's state + 0x1310: the mobys on his back, four pointers: the pack, Clank,
                              * a third, and the light on Clank's antenna */
    PACK_ITEM = 0x18B1D8,    /* the item they are: 2 Heli-Pack, 3 Thruster-Pack, 4 Hydro-Pack */
    ANTENNA_GLOW = 0x18BEB0, /* the hero's state + 0x2010: where the antenna's glow is drawn */
    CLANK = 87,
    ANTENNA_LIGHT = 1204,
    PACK_MOBYS = 4
};

typedef struct {
    char path[40];
    int16_t joint, light; /* light: drawn as added light, on the slow beat (1), the Shade's two thumps (2),
                           * or as fire: flames (3, 4), embers (5) and eyes (6, 7),
                           * or as a string of coloured lights, taking turns (8, 9, 10),
                           * or as the Orrery's two lenses (11) */
} piece_def;
enum { EYE_L = 6, EYE_R = 7, LENSES = 11 };

/* The plates, then the two boots. */
static const piece_def COURIER_SET[] = {
    {"assets/gear/armor-chest.glb", 5, 0},       {"assets/gear/armor-belt.glb", 2, 0},
    {"assets/gear/armor-hips.glb", 1, 0},        {"assets/gear/armor-shoulder-l.glb", 73, 0},
    {"assets/gear/armor-shoulder-r.glb", 53, 0}, {"assets/gear/armor-gauntlet-l.glb", 75, 0},
    {"assets/gear/armor-gauntlet-r.glb", 55, 0}, {"assets/gear/armor-thigh-l.glb", 98, 0},
    {"assets/gear/armor-thigh-r.glb", 92, 0},    {"assets/gear/armor-shin-l.glb", 99, 0},
    {"assets/gear/armor-shin-r.glb", 93, 0},     {"assets/gear/armor-boot-l.glb", 100, 0},
    {"assets/gear/armor-boot-r.glb", 94, 0},
};
static const piece_def WRAITH_SET[] = {
    {"assets/gear/wraith-chest.glb", 5, 0},       {"assets/gear/wraith-belt.glb", 2, 0},
    {"assets/gear/wraith-hips.glb", 1, 0},        {"assets/gear/wraith-shoulder-l.glb", 73, 0},
    {"assets/gear/wraith-shoulder-r.glb", 53, 0}, {"assets/gear/wraith-gauntlet-l.glb", 75, 0},
    {"assets/gear/wraith-gauntlet-r.glb", 55, 0}, {"assets/gear/wraith-thigh-l.glb", 98, 0},
    {"assets/gear/wraith-thigh-r.glb", 92, 0},    {"assets/gear/wraith-shin-l.glb", 99, 0},
    {"assets/gear/wraith-shin-r.glb", 93, 0},     {"assets/gear/wraith-glow-core.glb", 5, 1},
    {"assets/gear/wraith-glow-chest.glb", 5, 1},
    {"assets/gear/wraith-boot-l.glb", 100, 0},    {"assets/gear/wraith-boot-r.glb", 94, 0},
};
static const piece_def SHADE_SET[] = {
    {"assets/gear/shade-chest.glb", 5, 0},       {"assets/gear/shade-belt.glb", 2, 0},
    {"assets/gear/shade-hips.glb", 1, 0},        {"assets/gear/shade-shoulder-l.glb", 73, 0},
    {"assets/gear/shade-shoulder-r.glb", 53, 0}, {"assets/gear/shade-gauntlet-l.glb", 75, 0},
    {"assets/gear/shade-gauntlet-r.glb", 55, 0}, {"assets/gear/shade-thigh-l.glb", 98, 0},
    {"assets/gear/shade-thigh-r.glb", 92, 0},    {"assets/gear/shade-shin-l.glb", 99, 0},
    {"assets/gear/shade-shin-r.glb", 93, 0},     {"assets/gear/shade-scarf-neck.glb", 5, 0}, /* NECK */
    {"assets/gear/shade-glow-chest.glb", 5, 2},  {"assets/gear/shade-glow-gauntlet-l.glb", 75, 2},
    {"assets/gear/shade-glow-gauntlet-r.glb", 55, 2},
    {"assets/gear/shade-boot-l.glb", 100, 0},    {"assets/gear/shade-boot-r.glb", 94, 0},
};
static const piece_def SHADE_HAT[HAT] = {
    {"assets/gear/shade-mask.glb", 8, 0},
    {"assets/gear/shade-hood.glb", 8, 0},
    {"assets/gear/shade-cuffs.glb", 8, 0},
    {"assets/gear/shade-glow-visor.glb", 8, 2},
};
static const piece_def FURNACE[FROST_HAT] = {
    {"assets/gear/frost-furnace.glb", 8, 0},     {"assets/gear/frost-door.glb", 8, 0},
    {"assets/gear/frost-chimney.glb", 8, 0},     {"assets/gear/frost-fire.glb", 8, 0}, /* CHIMNEY is the third */
    {"assets/gear/frost-cuffs.glb", 8, 0},       {"assets/gear/frost-glow-flame0.glb", 8, 3},
    {"assets/gear/frost-glow-flame1.glb", 8, 4}, {"assets/gear/frost-glow-eye-l.glb", 8, EYE_L},
    {"assets/gear/frost-glow-eye-r.glb", 8, EYE_R},
};
static const piece_def FROST_SET[] = {
    {"assets/gear/frost-chest.glb", 5, 0},       {"assets/gear/frost-belt.glb", 2, 0},
    {"assets/gear/frost-hips.glb", 1, 0},        {"assets/gear/frost-shoulder-l.glb", 73, 0},
    {"assets/gear/frost-shoulder-r.glb", 53, 0}, {"assets/gear/frost-gauntlet-l.glb", 75, 0},
    {"assets/gear/frost-gauntlet-r.glb", 55, 0}, {"assets/gear/frost-thigh-l.glb", 98, 0},
    {"assets/gear/frost-thigh-r.glb", 92, 0},    {"assets/gear/frost-shin-l.glb", 99, 0},
    {"assets/gear/frost-shin-r.glb", 93, 0},     {"assets/gear/frost-collar.glb", 5, 0},
    {"assets/gear/frost-lantern.glb", 110, 0},   {"assets/gear/frost-glow-stove.glb", 5, 5},
    {"assets/gear/frost-glow-coil-l.glb", 75, 5}, {"assets/gear/frost-glow-coil-r.glb", 55, 5},
    {"assets/gear/frost-glow-lantern.glb", 110, 5},
    {"assets/gear/frost-boot-l.glb", 100, 0},    {"assets/gear/frost-boot-r.glb", 94, 0},
};
static const piece_def SANTA_SET[] = {
    {"assets/gear/santa-chest.glb", 5, 0},       {"assets/gear/santa-belt.glb", 2, 0},
    {"assets/gear/santa-hips.glb", 1, 0},        {"assets/gear/santa-shoulder-l.glb", 73, 0},
    {"assets/gear/santa-shoulder-r.glb", 53, 0}, {"assets/gear/santa-gauntlet-l.glb", 75, 0},
    {"assets/gear/santa-gauntlet-r.glb", 55, 0}, {"assets/gear/santa-thigh-l.glb", 98, 0},
    {"assets/gear/santa-thigh-r.glb", 92, 0},    {"assets/gear/santa-shin-l.glb", 99, 0},
    {"assets/gear/santa-shin-r.glb", 93, 0},     {"assets/gear/santa-collar.glb", 5, 0},
    {"assets/gear/santa-sack.glb", 5, 0},        {"assets/gear/santa-string.glb", 1, 0}, /* SACK is the first here */
    {"assets/gear/santa-tailbell.glb", 110, 0},  {"assets/gear/santa-glow-light0.glb", 1, 8},
    {"assets/gear/santa-glow-light1.glb", 1, 9}, {"assets/gear/santa-glow-light2.glb", 1, 10},
    {"assets/gear/santa-boot-l.glb", 100, 0},    {"assets/gear/santa-boot-r.glb", 94, 0},
};
enum { SACK = 12 };
/* What the cape is kept out of comes after its chest: LIMBS. */
static const piece_def KNIGHT_SET[] = {
    {"assets/gear/knight-chest.glb", 5, 0},       {"assets/gear/knight-belt.glb", 2, 0},
    {"assets/gear/knight-hips.glb", 1, 0},        {"assets/gear/knight-shoulder-l.glb", 73, 0},
    {"assets/gear/knight-shoulder-r.glb", 53, 0}, {"assets/gear/knight-gauntlet-l.glb", 75, 0},
    {"assets/gear/knight-gauntlet-r.glb", 55, 0}, {"assets/gear/knight-thigh-l.glb", 98, 0},
    {"assets/gear/knight-thigh-r.glb", 92, 0},    {"assets/gear/knight-shin-l.glb", 99, 0},
    {"assets/gear/knight-shin-r.glb", 93, 0},     {"assets/gear/knight-tailband.glb", 107, 0},
    {"assets/gear/knight-mace.glb", 110, 0},
    {"assets/gear/knight-boot-l.glb", 100, 0},    {"assets/gear/knight-boot-r.glb", 94, 0},
};
static const uint8_t LIMBS[CAPE_LIMBS] = {2, 7, 8, 9, 10}; /* as cape.h lists them */
static const piece_def KNIGHT_HAT[HAT] = {
    {"assets/gear/knight-helm.glb", 8, 0},
    {"assets/gear/knight-visor.glb", 8, 0},
    {"assets/gear/knight-helmtrim.glb", 8, 0},
    {"assets/gear/knight-cuffs.glb", 8, 0},
};
static const piece_def CLOCK_SET[] = {
    {"assets/gear/clock-chest.glb", 5, 0},
    {"assets/gear/clock-belt.glb", 2, 0},
    {"assets/gear/clock-hips.glb", 1, 0},
    {"assets/gear/clock-shoulder-l.glb", 73, 0},
    {"assets/gear/clock-shoulder-r.glb", 53, 0},
    {"assets/gear/clock-gauntlet-l.glb", 75, 0},
    {"assets/gear/clock-gauntlet-r.glb", 55, 0},
    {"assets/gear/clock-thigh-l.glb", 98, 0},
    {"assets/gear/clock-thigh-r.glb", 92, 0},
    {"assets/gear/clock-shin-l.glb", 99, 0},
    {"assets/gear/clock-shin-r.glb", 93, 0},
    {"assets/gear/clock-bob.glb", 110, 0},
    {"assets/gear/clock-glow-window.glb", 5, 5},
    {"assets/gear/clock-boot-l.glb", 100, 0},
    {"assets/gear/clock-boot-r.glb", 94, 0},
};
static const piece_def ORRERY_HAT[] = {
    {"assets/gear/clock-orrery.glb", 8, 0},
    {"assets/gear/clock-glow-sun.glb", 8, 5},
    {"assets/gear/clock-glow-eyes.glb", 8, 11},
};
/* The brim and crown, then what sway.c moves. */
static const piece_def SANTA_CAP[SANTA_HAT] = {
    {"assets/gear/santa-hat.glb", 8, 0},         {"assets/gear/santa-hat0.glb", 8, 0},
    {"assets/gear/santa-hat1.glb", 8, 0},        {"assets/gear/santa-hat2.glb", 8, 0},
    {"assets/gear/santa-hat3.glb", 8, 0},        {"assets/gear/santa-hat4.glb", 8, 0},
    {"assets/gear/santa-hat5.glb", 8, 0},        {"assets/gear/santa-pompom.glb", 8, 0},
};
static const piece_def BEARD[2] = {
    {"assets/gear/santa-beard.glb", 8, 0},       {"assets/gear/santa-beard-tip.glb", 8, 0},
};
static const piece_def WRAITH_HAT[HAT + WRAPS] = {
    {"assets/gear/wraith-helmet.glb", 8, 0},
    {"assets/gear/wraith-horns.glb", 8, 0},
    {"assets/gear/wraith-sockets.glb", 8, 0},
    {"assets/gear/wraith-glow-visor.glb", 8, 1},
    {"assets/gear/wraith-ear-l0.glb", 41, 0},     {"assets/gear/wraith-ear-l1.glb", 42, 0},
    {"assets/gear/wraith-ear-l2.glb", 43, 0},     {"assets/gear/wraith-ear-r0.glb", 44, 0},
    {"assets/gear/wraith-ear-r1.glb", 45, 0},     {"assets/gear/wraith-ear-r2.glb", 46, 0},
};

static const piece_def CUFFS = {"assets/gear/wraith-cuffs.glb", 8, 0};

/* The mod's armors, by COURIER to CLOCK. A new one is a line here, its pieces above, its names in SUITS and HEADS, its
 * places in the rows' enum, and its lines in wardrobe.c. */
#define COUNT(a) ((int)(sizeof(a) / sizeof(a)[0]))
static const struct {
    const piece_def *plates, *hat; /* hat: the headgear that belongs to it, 0 for one of head_visual's */
    uint8_t plate_count, hat_count, row, hat_row;
    uint8_t sealed;                /* nothing goes on his face with that headgear */
    int16_t look, hooded, eared, headless; /* its look; that under its own headgear, where it has one; under the Wraith Helmet;
                                            * under the Orrery */
    const char* sleeves;           /* what that headgear puts over his ears on another body */
} OUTFITS[] = {
    {0},
    {COURIER_SET, 0, COUNT(COURIER_SET), 0, COURIER_ROW, 0, 0, COURIER_LOOK, 0, EARED_COURIER, HEADLESS_COURIER, 0},
    {WRAITH_SET, WRAITH_HAT, COUNT(WRAITH_SET), HAT, WRAITH_ROW, WRAITH_HELMET, 1, WRAITH_LOOK, 0, 0, HEADLESS_WRAITH, 0},
    {SHADE_SET, SHADE_HAT, COUNT(SHADE_SET), COUNT(SHADE_HAT), SHADE_ROW, SHADE_HOOD, 1, SHADE_LOOK, SHADE_HOODED, EARED_SHADE, HEADLESS_SHADE,
     "assets/original/shade-sleeves.glb"},
    {FROST_SET, FURNACE, COUNT(FROST_SET), COUNT(FURNACE), FROST_ROW, FURNACE_HELMET, 1, FROST_LOOK, FROST_HOODED, EARED_FROST, HEADLESS_FROST,
     "assets/original/frost-sleeves.glb"},
    {SANTA_SET, SANTA_CAP, COUNT(SANTA_SET), COUNT(SANTA_CAP), SANTA_ROW, SANTA_HAT_ROW, 0, SANTA_LOOK, 0, EARED_SANTA, HEADLESS_SANTA, 0},
    {KNIGHT_SET, KNIGHT_HAT, COUNT(KNIGHT_SET), COUNT(KNIGHT_HAT), KNIGHT_ROW, KNIGHT_HELM, 1, KNIGHT_LOOK, KNIGHT_HOODED, EARED_KNIGHT, HEADLESS_KNIGHT,
     "assets/original/knight-sleeves.glb"},
    {CLOCK_SET, ORRERY_HAT, COUNT(CLOCK_SET), COUNT(ORRERY_HAT), CLOCK_ROW, ORRERY, 1, CLOCK_LOOK, CLOCK_HOODED, EARED_CLOCK, CLOCK_HOODED, 0},
};

/* The armor whose place in the Body row (`hats`: whose headgear's in the Headgear row) is `row`; 0 for none. */
static int outfit_at(int row, int hats) {
    for (int i = 1; i < COUNT(OUTFITS); i++)
        if (row > 0 && (hats ? OUTFITS[i].hat_row : OUTFITS[i].row) == row) return i;
    return 0;
}
/* Mask, beard and eyewear can go on with `kind`'s headgear (0: none of the mod's). */
static int face_free(int kind) { return !OUTFITS[kind].sealed; }

enum { EAR_L, EAR_R, TAIL, VISOR, SHADE_VISOR, BEAM_SETS, PLACES = 13, NEW_A_TICK = 4 };

/* wraith-beam-<stem><place>.glb (the Shade's: shade-beam-), and the joint each place rides on. */
static const struct {
    char stem;
    uint8_t count, joint[PLACES];
} BEAMS[BEAM_SETS] = {
    {'l', 8, {41, 41, 42, 42, 43, 43, 43, 43}},
    {'r', 8, {44, 44, 45, 45, 46, 46, 46, 46}},
    {'t', 13, {104, 104, 105, 105, 105, 106, 106, 106, 107, 107, 109, 110, 110}},
    {'v', 8, {8, 8, 8, 8, 8, 8, 8, 8}},
    {'v', 8, {8, 8, 8, 8, 8, 8, 8, 8}},
};
static int32_t beam_id[BEAM_SETS][PLACES]; /* the prop's id + 1, 0 for none */
static uint8_t beam_lit[BEAM_SETS][PLACES];
static int32_t beam_slot[BEAM_SETS], beam_wait;

enum { NECK = 11 }; /* the scarf's turns round his neck, in SHADE_SET: what its tails hang from */
static int32_t scarf_id[SCARF_TAILS][SCARF_LINKS], scarf_slot, scarf_wait;
static scarf tails;

static sway flop, wag;           /* the Santa Hat's end and the beard's */
static int32_t beard_id[2], beard_slot, beard_wait;
static cape cloak;               /* the Champion's, and its helm's plume: a mesh each, bent by joints of their own */
static plume crest;
static sleeves soft;             /* over his own ears, under a hood or helm */
static int32_t soft_id, soft_kind, soft_slot, soft_wait, tell_id[EAR_JOINTS];
static int32_t cloth_id[2], cloth_slot[2], cloth_wait[2];
static int32_t bearded;          /* the Mask row is on the beard */

static clockwork works;         /* the Clockwork Armor's and the Orrery's wheels */
static int32_t works_id[CLOCK_WORKS], works_slot[2], works_wait;
static wings ears;              /* and its ears */
static int32_t ears_id[2], ears_tip[2], ears_slot, ears_wait;

enum { CHIMNEY = 2, PUFFS = 12, PUFF_LIFE = 96, PUFF_GAP = 8, FURNACE_SMOKE = 0, STEAM = 1, BLAST = 2, STACKS = 3 };
static struct {
    float at[3], go[3];
    int16_t id, age; /* the prop's id + 1; ticks since it left the chimney, PUFF_LIFE when it is gone */
} smoke[STACKS][PUFFS];
static int32_t draught[STACKS], blown; /* ticks to the next puff; the pipe it comes from */
static int32_t awake;            /* the fire's eyes: ticks of their round */
static int16_t idle, startle;    /* ticks he has stood untouched, and that are left of a fright */
static float drowse, faced;      /* 0 awake .. 1 asleep; and the way he stood */
static float heat, stood_at[3], went[3]; /* and his last place and step; heat: how hard the fire burns: 0 as he stands, 1 as he runs */

static int32_t plate_id[PIECES]; /* the prop's id + 1, 0 for none */
static int32_t plate_set;        /* the armor they are of */
static int32_t hat_id[HAT_MAX], hat_slot, hat_wait, hat_fur, hat_kind;
static int32_t hat_picked;       /* the armor whose own headgear is picked in the Headgear row; 0: other headgear, or none */
static int32_t rows_added, breath;
static int32_t plate_slot, plate_generation, plate_wait;
static uint32_t hidden[SCENE_BOOTS]; /* the regular boots hidden, by address */
static uint32_t pack[PACK_MOBYS];    /* Clank and what he carries, hidden, by address */
static openrac_moby_visual head_list[HEAD_VISUALS]; /* what head_visual asked to hide */
static int32_t head_count;
static int32_t shared_body;          /* 1: Model Swap Framework is on; 0 until asked, -1: it is not */
static int32_t loads_first;          /* this mod's frame runs before that one's */
static int32_t mine;                 /* the Body row's suit is shown over that mod's look */
static int32_t body, give_back; /* the Body row; it is to go back to its first choice */
static int32_t his_look, his_known;  /* that mod's look: the one put aside, and whether `seen` is known */
static int32_t seen, next_seen, steady;
static openrac_rac2_Hero_Update hero_update;
static openrac_rac2_Hero_TakeDamage take_damage;
static openrac_rac2_Moby_GetHitMessage get_hit;
static int32_t read_as;              /* the armor owned reads this less 1, for his boots and feet; 0: what it is */
static int32_t owned_real;           /* and is this */
static int32_t spare_hat;            /* the game's helmet is left on: to that mod, or in a scene */
static int32_t looks_raised;         /* looks past 8 are drawn */
static int32_t look_shown;           /* LOOK holds this look + 1, put there by the mod */
static int32_t look_held;            /* the game has its own look on show (a vendor's) */
static int32_t look_drawn;           /* look_shown as the last picture had it */

static uint32_t read_word(uint32_t at) { return *(const uint32_t*)(api->memory + at); }

static uint32_t moby_class(uint32_t moby) {
    return api->memory[moby + 0xAA] | (uint32_t)api->memory[moby + 0xAB] << 8;
}

/* Whether Model Swap Framework is loaded. */
static int body_is_shared(void) {
    if (!shared_body) {
        int count = api->mod_count();
        shared_body = -1;
        for (int i = 0; i < count; i++) {
            openrac_mod_entry entry;
            entry.size = sizeof entry;
            if (api->mod_entry(i, &entry) != OPENRAC_HOOK_OK) continue;
            if (equal(entry.id, "customize-ratchet-pal")) loads_first = 1;
            if (equal(entry.id, "rac2-model-swap-framework")) {
                shared_body = 1;
                if (!loads_first)
                    api->log(plugin, OPENRAC_LOG_WARN,
                             "loaded after Model Swap Framework: Body can only add the Courier plates. Switch this "
                             "mod off and on in the launcher to put it first.");
                break;
            }
        }
    }
    return shared_body > 0;
}

/* A mod has one list of moby_visuals, so what head_visual hides and the boots go in it together.
 * (moby_model_at's OPENRAC_MODEL_HIDE_NATIVE does nothing in Going Commando: its host has no
 * moby_class_at.) */
static int send_visuals(const uint32_t* boots) {
    openrac_moby_visual list[HEAD_VISUALS + SCENE_BOOTS + PACK_MOBYS];
    int n = 0;
    for (int i = 0; i < head_count; i++) {
        if (spare_hat && moby_class(head_list[i].moby) == COMMANDO_HELMET) continue;
        list[n++] = head_list[i];
    }
    for (int i = 0; i < SCENE_BOOTS + PACK_MOBYS; i++) {
        uint32_t moby = i < SCENE_BOOTS ? boots[i] : pack[i - SCENE_BOOTS];
        if (!moby) continue;
        list[n].moby = moby;
        list[n].oclass = -1; /* hidden */
        list[n++].height = 0;
    }
    return api->moby_visuals(plugin, n ? list : 0, n);
}

/* head_visual calls this where it called api->moby_visuals. */
int courier_visuals(openrac_mod* mod, const openrac_moby_visual* visuals, int count) {
    (void)mod;
    head_count = count < HEAD_VISUALS ? count : HEAD_VISUALS;
    for (int i = 0; i < head_count; i++) head_list[i] = visuals[i];
    return send_visuals(hidden);
}

/* Hides exactly the boots in `now` (0 for none). Refused, it is tried again next frame. */
static void hide_boots(const uint32_t* now) {
    int same = 1;
    for (int i = 0; i < SCENE_BOOTS; i++) same &= hidden[i] == now[i];
    if (same || send_visuals(now) != OPENRAC_HOOK_OK) return;
    for (int i = 0; i < SCENE_BOOTS; i++) hidden[i] = now[i];
}

/* 1 while Hide Clank is on and he is on Ratchet's back, not played himself. */
static int clank_hidden(void) { return !api->memory[HERO_HIDDEN] && api->developer_menu_value(plugin, CLANK_ACTION) == 1; }

/* Hide Clank: he, his pack and his antenna's light are left out of the picture. The game has them as before,
 * so the packs work and he talks. A Clank of a scene's own is another moby and is drawn. */
static void hide_clank(void) {
    uint32_t was[PACK_MOBYS];
    int on = clank_hidden(), same = 1, item = (int)read_word(PACK_ITEM), packs = item >= 2 && item <= 4;
    for (int i = 0; i < PACK_MOBYS; i++) {
        uint32_t moby = on ? read_word(HERO_PACK + 4 * i) : 0;
        if (moby && !valid_moby(moby)) moby = 0;
        if (moby && !packs && moby_class(moby) != CLANK && moby_class(moby) != ANTENNA_LIGHT) moby = 0;
        was[i] = pack[i];
        same &= was[i] == moby;
        pack[i] = moby;
    }
    /* Refused, it is tried again next frame. */
    if (!same && send_visuals(hidden) != OPENRAC_HOOK_OK)
        for (int i = 0; i < PACK_MOBYS; i++) pack[i] = was[i];
}

/* The regular boots he has on, into `boots`. Returns 0 when a foot gadget is on his feet instead. */
static int find_boots(int scene, uint32_t* boots) {
    int n = 0, plain = 1;
    for (int k = 0; k < 2; k++) {
        uint32_t moby = read_word(HERO_FEET + 4 * k);
        if (!valid_moby(moby)) continue;
        if (moby_class(moby) == REGULAR_BOOTS) boots[n++] = moby;
        else plain = 0;
    }
    if (scene && plain) { /* a scene's Ratchet can be a moby of its own, with boots of its own */
        uint32_t table = api->relocate_data(MOBY_TABLE);
        int count = api->moby_list(scene_list, SCENE_MOBYS);
        table = table && table < 0x1FFFFFCu ? read_word(table) : 0;
        if (!valid_moby(table)) return plain;
        for (int i = 0; i < count && i < SCENE_MOBYS && n < SCENE_BOOTS; i++) {
            if (scene_list[i].oclass != REGULAR_BOOTS || scene_list[i].slot < 0) continue;
            uint32_t moby = table + ((uint32_t)scene_list[i].slot << 8);
            if (!valid_moby(moby) || moby_class(moby) != REGULAR_BOOTS) continue;
            if (moby != boots[0] && moby != boots[1]) boots[n++] = moby;
        }
    }
    return plain;
}

/* The feet of the Ratchet at `moby` at their full size. The game shrinks a joint by a record on the moby's list (+0x54):
 * the joint, 1, the next record (+8), its three scales (+0x20), which OpenRAC reads as it draws him. 22 and 23 are his
 * feet; the game brings them down again each tick, by steps. */
static void whole_feet(uint32_t moby) {
    uint32_t at = valid_moby(moby) ? read_word(moby + 0x54) : 0;
    for (int i = 0; i < 64 && at && at < 0x1FFFFC0u && !(at & 3); i++, at = read_word(at + 8)) {
        float* scale = (float*)(api->memory + at + 0x20);
        int foot = api->memory[at] == 22 || api->memory[at] == 23;
        if (foot || (scale[0] < 0.02f && scale[1] < 0.02f && scale[2] < 0.02f)) scale[0] = scale[1] = scale[2] = 1;
    }
}

/* The same in a scene, whose code writes a hundredth over the scales every tick, for the boots: there the records of his
 * feet are set to blend (+3, else they compose) by a weight (+12) of nothing. The game clears them with the scene; one
 * that is left goes back to what it was when this is called with 0. */
static uint32_t scene_feet[2];
static void whole_scene_feet(uint32_t moby) {
    uint32_t at = valid_moby(moby) ? read_word(moby + 0x54) : 0;
    int n = 0;
    if (!moby) {
        for (int k = 0; k < 2; k++) {
            uint8_t* was = api->memory + scene_feet[k];
            if (scene_feet[k] && (was[0] == 22 || was[0] == 23) && was[3] == 1) was[3] = 0;
            scene_feet[k] = 0;
        }
        return;
    }
    for (int i = 0; i < 64 && at && at < 0x1FFFFC0u && !(at & 3) && n < 2; i++, at = read_word(at + 8)) {
        uint8_t* foot = api->memory + at;
        if (foot[0] != 22 && foot[0] != 23) continue;
        foot[3] = 1;
        *(float*)(foot + 0xC) = 0;
        scene_feet[n++] = at;
    }
}

/* The moby in `slot`, 0 for none. */
static uint32_t moby_in(int32_t slot) {
    uint32_t table = api->relocate_data(MOBY_TABLE);
    table = table && table < 0x1FFFFFCu ? read_word(table) : 0;
    return valid_moby(table) && slot >= 0 ? table + ((uint32_t)slot << 8) : 0;
}

static void take_off(int first) {
    for (int i = first; i < PIECES; i++) {
        if (plate_id[i]) api->prop_remove(plugin, plate_id[i] - 1);
        plate_id[i] = 0;
    }
}

static void take_hat_off(void) {
    for (int i = 0; i < HAT_MAX; i++) {
        if (hat_id[i]) api->prop_remove(plugin, hat_id[i] - 1);
        hat_id[i] = 0;
    }
}

/* Places the prop on `joint` of `slot`; `light` above 0: as added light, that bright. prop_pose takes a prop
 * off its joint, so the two always go together. */
static int pose_with(int id, int32_t slot, int32_t joint, float light, const float* offset) {
    openrac_prop_pose pose;
    uint32_t* words = (uint32_t*)&pose;
    for (unsigned k = 0; k < sizeof pose / 4; k++) words[k] = 0;
    pose.size = sizeof pose;
    pose.rotation[3] = 1.0f;
    pose.scale = 1.0f;
    if (light > 0) {
        pose.flags = OPENRAC_PROP_TINT;
        pose.blend = OPENRAC_PROP_ADD;
        pose.tint[0] = pose.tint[1] = pose.tint[2] = 1.0f;
        pose.tint[3] = light;
    }
    return api->prop_pose(plugin, id, &pose) == 0 && api->prop_attach(plugin, id, slot, joint, 0, offset) == 0;
}
static int pose_on(int id, int32_t slot, int32_t joint, float light) { return pose_with(id, slot, joint, light, 0); }

/* The beat: a quick rise, a slow fall. */
static float beat(void) {
    float x = (float)breath / PULSE;
    x = x < 0.25f ? x * 4 : (1 - x) / 0.75f;
    return 0.06f + 0.94f * x * x * (3 - 2 * x);
}

/* A heart's two thumps, then dark. */
static float thump(void) {
    float x = (float)(breath % (PULSE / 2)) / (PULSE / 2), y = x < 0.24f ? x / 0.24f : (x - 0.24f) / 0.40f;
    if (y >= 1) return 0.05f;
    y = y < 0.25f ? y * 4 : (1 - y) / 0.75f;
    return 0.05f + (x < 0.24f ? 0.70f : 0.95f) * y * y;
}

/* The fire: two flames that take turns, and a steadier bed of embers. */
static float flicker(int kind) {
    float x = 6.28318531f * (float)breath / PULSE, f;
    if (kind == 5) f = 0.52f + 0.10f * sine(4 * x) + 0.07f * sine(13 * x + 1);
    else f = 0.46f + (kind == 3 ? 0.24f : -0.24f) * sine(7 * x) + 0.12f * sine(17 * x + (float)kind) + 0.08f * sine(29 * x);
    f *= (0.75f + 0.5f * heat) * (1 - 0.45f * drowse); /* it burns low as he sleeps */
    return f < 1 ? f : 1;
}

/* How far the eyes in the fire are open: 1, and up to about 2 for a fright. They blink at uneven times in a round
 * of 30 seconds, narrow as he runs, go wide at a hit, and grow heavy and close when nobody has played for a while. */
enum { ROUND = 1500, IDLE_LIMIT = 2000, STARTLE = 55 };
static float lids(void) {
    static const int16_t BLINKS[] = {190, 560, 985, 1290};
    float open = 1 - 0.28f * heat, x;
    for (unsigned i = 0; i < sizeof BLINKS / sizeof *BLINKS; i++) {
        int t = awake - BLINKS[i]; /* 3 ticks to close, 2 closed, 5 to open */
        if (t < 0 || t >= 10) continue;
        x = t < 3 ? 1 - (float)(t + 1) / 3 : t < 5 ? 0 : (float)(t - 4) / 5;
        open *= 0.15f + 0.85f * x * (2 - x);
    }
    if (drowse > 0) { /* they sink, start up a little, and sink again */
        x = 1 - drowse + 0.55f * drowse * (1 - drowse) * sine(drowse * 21);
        x = x < 0.15f ? 0.15f : x > 1 ? 1 : x;
        open = open < x ? open : x;
    }
    if (startle > 0) {
        x = startle > STARTLE - 4 ? (float)(STARTLE + 1 - startle) / 4 : startle < 20 ? (float)startle / 20 : 1;
        open += (2.0f - open) * x * x * (3 - 2 * x);
    }
    return open;
}

/* An eye, pressed together across itself as far as it is closed, or drawn out. */
static int pose_eye(int id, const piece_def* d, int32_t slot) {
    /* Its middle in joint 8's frame, and the way its lids go. */
    static const float EYES[2][2][3] = {{{0.2711f, 0.0709f, 0.0827f}, {0.0815f, -0.4427f, 0.8930f}},
                                        {{0.2711f, -0.0691f, 0.0827f}, {-0.0815f, -0.4427f, -0.8930f}}};
    const float *c = EYES[d->light - EYE_L][0], *n = EYES[d->light - EYE_L][1];
    float open = lids(), shut = 1 - open, along = c[0] * n[0] + c[1] * n[1] + c[2] * n[2], m[16];
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 3; k++) m[4 * i + k] = (float)(i == k) - shut * n[i] * n[k];
        m[4 * i + 3] = 0;
        m[12 + i] = shut * along * n[i];
    }
    m[15] = 1;
    return pose_with(id, slot, d->joint, (0.92f + 0.08f * sine(6.28318531f * 5 * (float)breath / PULSE)) * (1 - 0.35f * drowse), m);
}

/* A string of lights in three colours: each comes up and goes in turn. */
static float bulbs(int kind) {
    float x = 0.45f + 0.9f * sine(6.28318531f * 2 * (float)breath / PULSE + 2.0943951f * (float)kind);
    return x < 0.10f ? 0.10f : x > 1 ? 1 : x;
}

static int pose_piece(int id, const piece_def* d, int32_t slot) {
    if (d->light == LENSES) {
        float open = lids() * (1 + 0.4f * heat);
        return pose_on(id, slot, d->joint, (open > 1.15f ? 1.15f : open) * 0.86f * (1 - 0.35f * drowse));
    }
    if (d->light > EYE_R) return pose_on(id, slot, d->joint, bulbs(d->light));
    if (d->light >= EYE_L) return pose_eye(id, d, slot);
    return pose_on(id, slot, d->joint, !d->light ? 0 : d->light > 2 ? flicker(d->light) : d->light == 2 ? thump() : beat());
}

/* Puts the piece on `slot`: the prop's id + 1, or 0. */
static int32_t put_on(const piece_def* d, int32_t slot) {
    int id = api->prop_create(plugin, d->path);
    if (id < 0) return 0;
    if (!pose_piece(id, d, slot)) {
        api->prop_remove(plugin, id);
        return 0;
    }
    api->prop_hide(plugin, id, 0);
    return id + 1;
}

static void beam_off(int set) {
    for (int i = 0; i < PLACES; i++) {
        if (beam_id[set][i]) api->prop_remove(plugin, beam_id[set][i] - 1);
        beam_id[set][i] = 0;
    }
}

/* How bright place `i` of a set is now. */
static float beam_light(int set, int i) {
    float t = (float)breath, at, d;
    if (set == VISOR || set == SHADE_VISOR) { /* there and back in one beat */
        at = t < PULSE / 2 ? t : PULSE - t;
        at = at * 2 / PULSE;
        at = at * at * (3 - 2 * at) * 9 - 1;
        d = at - (float)i;
        if (d < 0) d = -d;
        d = 1 - d / 1.7f;
    } else {
        /* It leaves as the chest is at its brightest and gets to both ends together, a tail of light behind. */
        float last = (float)(BEAMS[set].count - 1), tail = set == TAIL ? 4.5f : 3.0f;
        t -= PULSE / 5;
        if (t < 0) return 0;
        at = t / 75 * (last + tail + 2) - 1;
        d = at - (float)i;
        d = d < 0 ? 1 + d / 1.2f : 1 - d / tail;
    }
    return d > 0 ? d : 0;
}

/* A set of places on `slot`, or off with -1. */
static void draw_beam(int set, int32_t slot) {
    int fresh = 0;
    if (slot < 0 || slot != beam_slot[set]) {
        beam_off(set);
        beam_slot[set] = slot;
        if (slot < 0) return;
    }
    for (int i = 0; i < BEAMS[set].count; i++) {
        int32_t* id = &beam_id[set][i];
        float light = beam_light(set, i);
        if (!*id) { /* a few a tick: each is a mesh to read */
            char wraith[] = "assets/gear/wraith-beam-l00.glb", shade[] = "assets/gear/shade-beam-v00.glb";
            char* path = set == SHADE_VISOR ? shade : wraith;
            char* at = set == SHADE_VISOR ? shade + sizeof shade - 8 : wraith + sizeof wraith - 8;
            int made;
            if (beam_wait > 0 || fresh == NEW_A_TICK) continue;
            at[0] = BEAMS[set].stem;
            at[1] = (char)('0' + i / 10);
            at[2] = (char)('0' + i % 10);
            fresh++;
            made = api->prop_create(plugin, path);
            if (made < 0) {
                beam_wait = RETRY;
                continue;
            }
            *id = made + 1;
            beam_lit[set][i] = 1; /* hidden just below if it is dark */
        }
        if (light <= 0) {
            if (beam_lit[set][i]) api->prop_hide(plugin, *id - 1, 1);
            beam_lit[set][i] = 0;
            continue;
        }
        if (!pose_on(*id - 1, slot, BEAMS[set].joint[i], light)) {
            api->prop_remove(plugin, *id - 1);
            *id = 0;
            beam_wait = RETRY;
            continue;
        }
        api->prop_hide(plugin, *id - 1, 0);
        beam_lit[set][i] = 1;
    }
}

/* The moving lights: `suit`, its own look is the Wraith's, `ears` its
 * ears too; `kind`, whose helmet is on. */
static void draw_beams(int32_t slot, int suit, int ears, int kind) {
    int hat = kind == WRAITH;
    if (beam_wait > 0) beam_wait--;
    draw_beam(EAR_L, ears ? slot : -1);
    draw_beam(EAR_R, ears ? slot : -1);
    draw_beam(TAIL, suit ? slot : -1);
    draw_beam(VISOR, hat ? slot : -1);
    draw_beam(SHADE_VISOR, kind == SHADE ? slot : -1);
}

/* The slot of the Ratchet to dress: the player's, or the scene's own; -1 for none. */
static int32_t hero_slot(const int32_t* state) {
    uint32_t hero;
    if (state[STATE_MODE] == IN_SCENE) return last_scene_slot;
    if ((state[STATE_MODE] != IN_LEVEL && state[STATE_MODE] != IN_MENU) || api->memory[HERO_HIDDEN]) return -1;
    hero = read_word(HERO_MOBY);
    return valid_moby(hero) ? api->moby_slot_of(hero) : -1;
}

/* The Wraith without its helmet, and with his own ears for it. */
static int bare_wraith(void) {
    return looks_raised && courier_armor == WRAITH && hat_picked != WRAITH && (hat_picked || headgear != 0);
}

/* The look the game has loaded, whichever of the mod's is shown over it just now (the word holds that one from the end of
 * one picture to the end of the next, so all through the game's update). */
static int32_t look_loaded(void) {
    int32_t look = (int32_t)read_word(LOOK);
    return look_shown && look == look_shown - 1 ? his_look : look;
}

/* The Carbonox under the Commando Helmet. That is the game's own helmet on him, visor and shine and all, which it only
 * makes for a lesser armor: so he has that armor's boots too, which are hidden, and his feet are brought back. */
static int piloted(void) {
    if (headgear != COMMANDO || hat_picked || courier_armor || api->memory[HERO_HIDDEN]) return 0;
    if (body_is_shared()) return mine && body - 1 == CARBONOX;
    return look_loaded() == CARBONOX && (choice <= 0 || choice - 1 == CARBONOX);
}

static int game_helmet(void) {
    uint32_t hat = read_word(HERO_HELMET);
    return valid_moby(hat) && moby_class(hat) == COMMANDO_HELMET;
}

/* In a scene the helmet on his head is still the player's, put on the scene's Ratchet by the game. head_visual only knows
 * the scene's own actors there, and would draw a copy over it. */
static int scene_helmet(const int32_t* state, uint32_t tier) {
    uint32_t hat = read_word(HERO_HELMET), hero;
    float apart = 0;
    /* The Commando Helmet picked, or the armor's own on one of the game's that has it. */
    if (headgear != COMMANDO && (headgear || hat_picked || courier_armor || tier >= CARBONOX)) return 0;
    if (state[STATE_MODE] != IN_SCENE || !game_helmet()) return 0;
    if (*(const uint16_t*)(api->memory + hat + 0x34) & 0x81) return 0; /* hidden */
    hero = moby_in(hero_slot(state));
    if (!valid_moby(hero)) return 0;
    for (int k = 0; k < 3; k++) {
        float by = *(const float*)(api->memory + hat + 0x10 + 4 * k) - *(const float*)(api->memory + hero + 0x10 + 4 * k);
        apart += by * by;
    }
    return apart < 4;
}

/* An armor under its own hood or helmet, whose look then has what is over his ears on his own skeleton. */
static int hooded(void) {
    return looks_raised && OUTFITS[courier_armor].hooded && (hat_picked == courier_armor || (!hat_picked && headgear == 0));
}

/* The Wraith Helmet on another body: that body is drawn with the Wraith's own ears in place of his. */
static int eared(void) { return looks_raised && hat_picked == WRAITH && courier_armor != WRAITH; }
/* The last picture had it so. */
static int eared_drawn(void) { return (look_drawn - 1 >= EARED_KNIGHT && look_drawn - 1 <= EARED) || look_drawn - 1 == EARED_CLOCK; }
/* The same for the Orrery, but on its own armor (hooded). */
static int topless(void) { return looks_raised && hat_picked == CLOCK && courier_armor != CLOCK; }
static int headless_drawn(void) { return look_drawn - 1 >= CLOCK_HOODED && look_drawn - 1 <= HEADLESS; }
/* The game's Carbonox as it is, with its helmet on. */
static int carbonox_whole(void) { return look_drawn != CARBONOX_FACE + 1 && !eared_drawn() && !headless_drawn(); }

static void scarf_off(void) {
    for (int t = 0; t < SCARF_TAILS; t++)
        for (int i = 0; i < SCARF_LINKS; i++) {
            if (scarf_id[t][i]) api->prop_remove(plugin, scarf_id[t][i] - 1);
            scarf_id[t][i] = 0;
        }
    tails.set = 0;
}

/* The scarf's tails on `slot`, or off with -1. They wait for the turns round his neck to have been drawn,
 * whose place in the last picture is joint 5's. */
static void draw_scarf(int32_t slot) {
    float frame_of[16], pieces[SCARF_TAILS][SCARF_LINKS][16];
    int fresh = 0;

    if (slot < 0 || slot != scarf_slot) {
        scarf_off();
        scarf_slot = slot;
        scarf_wait = 0;
        if (slot < 0) return;
    }
    if (scarf_wait > 0) {
        scarf_wait--;
        return;
    }
    if (plate_set != SHADE || !plate_id[NECK]) return;
    /* Not drawn just now (behind the camera): the tails stay as they are on him. */
    if (api->prop_frame(plugin, plate_id[NECK] - 1, frame_of) != 0) return;
    /* No new picture: they keep their places, once all are there. */
    if (!scarf_id[SCARF_TAILS - 1][SCARF_LINKS - 1]) tails.still = SCARF_CLOCK;
    if (!scarf_step(&tails, frame_of, pieces)) return;
    for (int i = 0; i < SCARF_LINKS; i++)
        for (int t = 0; t < SCARF_TAILS; t++) {
            if (!scarf_id[t][i]) {
                char path[] = "assets/gear/shade-scarf00.glb";
                int id;
                if (fresh++ == NEW_A_TICK) return;
                path[sizeof path - 7] = (char)('0' + i / 10);
                path[sizeof path - 6] = (char)('0' + i % 10);
                id = api->prop_create(plugin, path);
                if (id < 0) {
                    scarf_wait = RETRY;
                    return;
                }
                scarf_id[t][i] = id + 1;
                if (!pose_on(id, slot, 5, 0)) {
                    scarf_wait = RETRY;
                    return;
                }
                api->prop_hide(plugin, id, 0);
            }
            api->prop_attach(plugin, scarf_id[t][i] - 1, slot, 5, 0, pieces[t][i]);
        }
}

/* The Champion's cape (0) or plume (1) on `slot`, or off with -1. Each waits for the piece it is fixed to to have been
 * drawn. */
static void draw_cloth(int which, int32_t slot) {
    static const char* const PATHS[2] = {"assets/original/knight-cape.glb", "assets/original/knight-plume.glb"};
    static float joints[CAPE_JOINTS][16], limb[CAPE_LIMBS][16];
    float frame_of[16];
    int fresh, known = 0, joint = which ? 8 : 5;
    int32_t on = which ? hat_kind == KNIGHT ? hat_id[0] : 0 : plate_set == KNIGHT ? plate_id[0] : 0;

    if (slot < 0 || slot != cloth_slot[which]) {
        if (cloth_id[which]) api->prop_remove(plugin, cloth_id[which] - 1);
        cloth_id[which] = 0;
        cloth_slot[which] = slot;
        cloth_wait[which] = 0;
        if (which) crest.set = 0;
        else cloak.set = 0;
        if (slot < 0) return;
    }
    if (cloth_wait[which] > 0) {
        cloth_wait[which]--;
        return;
    }
    if (!on || api->prop_frame(plugin, on - 1, frame_of) != 0) return;
    if (which) {
        fresh = plume_step(&crest, frame_of, joints);
    } else {
        for (int i = 0; i < CAPE_LIMBS; i++)
            if (plate_id[LIMBS[i]] && api->prop_frame(plugin, plate_id[LIMBS[i]] - 1, limb[i]) == 0) known |= 1 << i;
        fresh = cape_step(&cloak, frame_of, (const float (*)[16])limb, known, !clank_hidden() && read_word(HERO_PACK + 4) != 0, joints);
    }
    if (!fresh) return;
    if (!cloth_id[which]) {
        int id = api->prop_create(plugin, PATHS[which]);
        if (id < 0 || !pose_on(id, slot, joint, 0)) {
            if (id >= 0) api->prop_remove(plugin, id);
            cloth_wait[which] = RETRY;
            return;
        }
        cloth_id[which] = id + 1;
        api->prop_hide(plugin, id, 0);
    }
    api->prop_set_skin(plugin, cloth_id[which] - 1, joints[0], which ? PLUME_JOINTS : CAPE_JOINTS);
}

static void draw_armor(const int32_t* state, uint32_t tier, int shared) {
    const piece_def* set = OUTFITS[courier_armor].plates;
    int count = OUTFITS[courier_armor].plate_count;
    int32_t slot = -1;
    uint32_t boots[SCENE_BOOTS] = {0};

    if (courier_armor && (shared || tier == 0)) slot = hero_slot(state);
    if (scene_feet[0] && (tier != CARBONOX || state[STATE_MODE] != IN_SCENE)) whole_scene_feet(0);

    if (slot < 0) {
        draw_scarf(-1);
        draw_cloth(0, -1);
        take_off(0);
        /* The Carbonox has feet of its own. In play Hero_Update sees to them (courier_hero_update); in a scene the
         * game makes the regular boots by the armor owned, and draws his feet at a hundredth inside them. */
        if (tier == CARBONOX && state[STATE_MODE] == IN_SCENE && hero_slot(state) >= 0) {
            find_boots(1, boots);
            whole_scene_feet(moby_in(hero_slot(state)));
        } else if (tier == CARBONOX && piloted()) { /* what the game puts on his feet with its helmet on his head */
            for (int k = 0; k < 2; k++) {
                boots[k] = read_word(HERO_FEET + 4 * k);
                if (!valid_moby(boots[k])) boots[k] = 0;
            }
        }
        hide_boots(boots);
        return;
    }
    if (plate_slot != slot || plate_set != courier_armor) {
        take_off(0);
        plate_slot = slot;
        plate_set = courier_armor;
        plate_wait = 0;
    }
    /* A look of the other mod's with no regular boots on has its own feet. */
    if (!find_boots(state[STATE_MODE] == IN_SCENE, boots) || (shared && !boots[0])) {
        count -= BOOTS;
        take_off(count);
        for (int i = 0; i < SCENE_BOOTS; i++) boots[i] = 0;
    }
    hide_boots(boots);
    draw_scarf(courier_armor == SHADE ? slot : -1);
    draw_cloth(0, courier_armor == KNIGHT ? slot : -1);
    for (int i = 0; i < count; i++)
        if (plate_id[i] && set[i].light) pose_piece(plate_id[i] - 1, &set[i], slot);
    /* The sack goes where Clank rides: only without him. */
    if (courier_armor == SANTA && plate_id[SACK])
        api->prop_hide(plugin, plate_id[SACK] - 1, !clank_hidden() && read_word(HERO_PACK + 4) != 0);
    if (plate_wait > 0) {
        plate_wait--;
        return;
    }
    for (int i = 0; i < count; i++) {
        /* A plate that cannot be drawn is tried again later, not every frame. */
        if (!plate_id[i] && !(plate_id[i] = put_on(&set[i], slot))) plate_wait = RETRY;
    }
}

/* `kind`'s helmet on `slot`, or off with -1; `fur`: FUR, over ears of his own, not the
 * Wraith's; OTHERS, over a look of the other mod's, whose ears may be anything: no wraps go on them. */
enum { FUR = 1, OTHERS = 2 };
static void draw_hat(int32_t slot, int kind, int fur) {
    const piece_def* set = OUTFITS[kind].hat;
    int count = OUTFITS[kind].hat_count + (kind == WRAITH && fur == FUR ? WRAPS : 0);
    if (slot < 0 || slot != hat_slot || kind != hat_kind || fur != hat_fur) {
        hat_kind = kind;
        take_hat_off();
        hat_fur = fur;
        hat_slot = slot;
        hat_wait = 0;
        flop.set = 0;
        if (slot < 0) return;
    }
    for (int i = 0; i < count; i++)
        if (hat_id[i] && set[i].light) pose_piece(hat_id[i] - 1, &set[i], slot);
    if (hat_wait > 0) {
        hat_wait--;
        return;
    }
    for (int i = 0; i < count; i++)
        if (!hat_id[i] && !(hat_id[i] = put_on(i == COLLAR && fur && kind == WRAITH ? &CUFFS : &set[i], slot))) hat_wait = RETRY;
}

/* The hat's soft sleeves over his own ears, or off with -1. They wait for the specks on his ears to have been drawn. */
static void draw_sleeves(int32_t slot) {
    static float joints[SLEEVE_JOINTS][16], ear[EAR_JOINTS][16];
    const char* path = OUTFITS[hat_kind].sleeves;
    float head[16];
    if (!path) slot = -1;
    if (slot < 0 || slot != soft_slot || hat_kind != soft_kind) {
        if (soft_id) api->prop_remove(plugin, soft_id - 1);
        for (int i = 0; i < EAR_JOINTS; i++) {
            if (tell_id[i]) api->prop_remove(plugin, tell_id[i] - 1);
            tell_id[i] = 0;
        }
        soft_id = soft_wait = soft.set = 0;
        soft_slot = slot;
        soft_kind = hat_kind;
        if (slot < 0) return;
    }
    if (soft_wait > 0) {
        soft_wait--;
        return;
    }
    for (int i = 0; i < EAR_JOINTS; i++) {
        piece_def speck = {"assets/gear/santa-speck-l.glb", 0, 0};
        speck.joint = (int16_t)(41 + i);
        if (!tell_id[i] && !(tell_id[i] = put_on(&speck, slot))) {
            soft_wait = RETRY;
            return;
        }
    }
    if (!hat_id[0] || api->prop_frame(plugin, hat_id[0] - 1, head) != 0) return;
    for (int i = 0; i < EAR_JOINTS; i++)
        if (api->prop_frame(plugin, tell_id[i] - 1, ear[i]) != 0) return;
    if (!sleeves_pose(&soft, head, (const float (*)[16])ear, joints)) return;
    if (!soft_id) {
        int id = api->prop_create(plugin, path);
        if (id < 0 || !pose_on(id, slot, 8, 0)) {
            if (id >= 0) api->prop_remove(plugin, id);
            soft_wait = RETRY;
            return;
        }
        soft_id = id + 1;
        api->prop_hide(plugin, id, 0);
    }
    api->prop_set_skin(plugin, soft_id - 1, joints[0], SLEEVE_JOINTS);
}

/* The game's animations draw his head smaller than his mesh has it, by how much is theirs, and prop_attach leaves a
 * joint's scale out. Two specks on the roots of his ears tell: what sits close on his head is drawn at the size of the
 * distance between them. `on`: something does. */
static int32_t speck_id[2], speck_slot, speck_wait;
static float head_size; /* 0 till first measured */
static int32_t head_told;

static void measure_head(int32_t slot) {
    static const piece_def SPECKS[2] = {{"assets/gear/santa-speck-l.glb", 41, 0}, {"assets/gear/santa-speck-r.glb", 44, 0}};
    float a[16], b[16], apart = 0, size;
    if (head_size == 0) head_size = 0.9f; /* what it is as he stands */
    if (slot < 0 || slot != speck_slot) {
        for (int i = 0; i < 2; i++) {
            if (speck_id[i]) api->prop_remove(plugin, speck_id[i] - 1);
            speck_id[i] = 0;
        }
        speck_slot = slot;
        speck_wait = 0;
        if (slot < 0) return;
    }
    if (speck_wait > 0) {
        speck_wait--;
        return;
    }
    for (int i = 0; i < 2; i++)
        if (!speck_id[i] && !(speck_id[i] = put_on(&SPECKS[i], slot))) speck_wait = RETRY;
    if (!speck_id[0] || !speck_id[1] || api->prop_frame(plugin, speck_id[0] - 1, a) != 0
        || api->prop_frame(plugin, speck_id[1] - 1, b) != 0) return;
    for (int k = 12; k < 15; k++) apart += (a[k] - b[k]) * (a[k] - b[k]);
    size = apart / (EARS_APART * EARS_APART); /* its square: near enough to 1 for one step of the root */
    size = 0.5f * (head_size + size / head_size);
    if (!(size > 0.6f && size < 1.4f)) return;
    head_size += (size - head_size) * 0.5f;
    if (!head_told && size - head_size < 0.002f && head_size - size < 0.002f) {
        head_told = 1;
        api->log(plugin, OPENRAC_LOG_INFO, size < 0.93f ? "his head is drawn small (under 0.93): hat and beard with it"
                                                        : size < 0.985f ? "his head is drawn a little small (0.93 to 0.985)"
                                                                        : "his head is drawn at its mesh's size");
    }
}

/* prop_attach to joint 8 at his head's size. */
static void attach_head(int id, int32_t slot, const float* place) {
    float o[16];
    if (head_size == 0) head_size = 0.9f;
    for (int i = 0; i < 16; i++) o[i] = (place ? place[i] : (float)(i % 5 == 0)) * ((i & 3) == 3 ? 1 : head_size);
    api->prop_attach(plugin, id, slot, 8, 0, o);
}

/* The hat's floppy end and pom-pom, after draw_hat. */
static void draw_flop(void) {
    float m[16], pieces[HAT_LINKS + 1][16];
    if (hat_kind != SANTA || hat_slot < 0 || !hat_id[0]) return;
    attach_head(hat_id[0] - 1, hat_slot, 0);
    if (api->prop_frame(plugin, hat_id[0] - 1, m) != 0) return;
    if (!hat_id[SANTA_HAT - 1]) flop.still = 1000; /* none waits for a new picture until all are there */
    if (!sway_step(&flop, SWAY_HAT, m, went, pieces)) return;
    for (int i = 0; i <= HAT_LINKS; i++)
        if (hat_id[i + 1]) attach_head(hat_id[i + 1] - 1, hat_slot, pieces[i]);
}

/* The beard on `slot`, or off with -1. */
static void draw_beard(int32_t slot) {
    float m[16], pieces[HAT_LINKS + 1][16];
    if (slot < 0 || slot != beard_slot) {
        for (int i = 0; i < 2; i++) {
            if (beard_id[i]) api->prop_remove(plugin, beard_id[i] - 1);
            beard_id[i] = 0;
        }
        beard_slot = slot;
        beard_wait = 0;
        wag.set = 0;
        if (slot < 0) return;
    }
    if (beard_wait > 0) {
        beard_wait--;
        return;
    }
    for (int i = 0; i < 2; i++)
        if (!beard_id[i] && !(beard_id[i] = put_on(&BEARD[i], slot))) {
            beard_wait = RETRY;
            return;
        }
    attach_head(beard_id[0] - 1, slot, 0);
    if (api->prop_frame(plugin, beard_id[0] - 1, m) == 0 && sway_step(&wag, SWAY_BEARD, m, went, pieces))
        attach_head(beard_id[1] - 1, slot, pieces[0]);
}

/* The bell on the Santa Suit's tail: it rings softly once a stride, as the left boot comes down, and as he lands from
 * a jump; never in the air. The sounds are made for this mod (assets/original); a boot's height over his feet comes
 * from where it was drawn. */
enum { RINGS = 5, REST = 22, BOOT_L = 18, ON_FOOT = 6, A_JUMP = 14 };
static struct {
    float height, at[2];       /* the left boot's last height and place */
    int16_t sound[RINGS];      /* the sound's id + 1; 0 for none to be had */
    int16_t down, quiet;       /* it is on its way down; ticks since the last ring */
    int16_t air, ground;       /* ticks he has been off the ground, and on it */
    int16_t next, loaded;
} bell;

static void ring(int which, float volume) {
    if (bell.sound[which] > 0) api->sound_play(plugin, bell.sound[which] - 1, volume, 0.97f + 0.015f * (float)(bell.next % 5), 0);
    bell.quiet = 0;
    bell.next = (int16_t)((bell.next + 1) & 0x3FF);
}

static void ring_bell(int on) {
    uint32_t hero = read_word(HERO_MOBY);
    float m[16], pace = went[0] * went[0] + went[1] * went[1], height, by;
    openrac_pose pose;
    uint32_t* words = (uint32_t*)&pose;
    int step = 0, flown;

    if (bell.quiet < 1000) bell.quiet++;
    for (unsigned k = 0; k < sizeof pose / 4; k++) words[k] = 0;
    pose.size = sizeof pose;
    if (!on || !valid_moby(hero) || api->developer_menu_value(plugin, BELL_ACTION) != 1
        || api->hero_pose(&pose) != OPENRAC_HOOK_OK) {
        bell.down = bell.air = bell.ground = 0;
        return;
    }
    if (!bell.loaded) {
        bell.loaded = 1;
        for (int i = 0; i < RINGS; i++) {
            char path[] = "assets/original/santa-jingle0.wav";
            path[sizeof path - 6] = (char)('0' + i);
            bell.sound[i] = (int16_t)(api->sound_load(plugin, path) + 1);
        }
    }
    if (pose.flags & OPENRAC_POSE_AIRBORNE) {
        if (bell.air < 1000) bell.air++;
        bell.ground = 0;
        bell.down = 0;
        return;
    }
    if (bell.ground < 1000) bell.ground++;
    if (bell.ground == ON_FOOT) { /* down for good, and once a jump */
        flown = bell.air;
        bell.air = 0;
        if (flown >= A_JUMP && bell.quiet >= REST) ring(RINGS - 1, 0.17f);
    }
    if (bell.ground < ON_FOOT || !plate_id[BOOT_L] || api->prop_frame(plugin, plate_id[BOOT_L] - 1, m) != 0) return;
    height = m[14] - *(const float*)(api->memory + hero + 0x18);
    by = height - bell.height;
    if (by == 0 && m[12] == bell.at[0] && m[13] == bell.at[1]) return; /* no new picture */
    bell.height = height;
    bell.at[0] = m[12], bell.at[1] = m[13];
    if (by < -0.006f) bell.down = 1;
    else if (by > -0.002f && bell.down) {
        bell.down = 0;
        step = 1;
    }
    if (step && pace > 0.0004f && bell.quiet >= REST) {
        static const uint8_t TURN[] = {0, 2, 1, 3, 1, 0, 3, 2};
        float loud = pace * 60; /* walking is softer than running */
        ring(TURN[bell.next & 7], 0.07f + 0.08f * (loud > 1 ? 1 : loud));
    }
}

/* How fast he goes stokes the fires. */
static void stoke(void) {
    uint32_t hero = read_word(HERO_MOBY);
    float moved = 0, turned;
    if (!valid_moby(hero)) return;
    for (int k = 0; k < 3; k++) {
        float at = *(const float*)(api->memory + hero + 0x10 + 4 * k), by = at - stood_at[k];
        stood_at[k] = at;
        went[k] = by;
        moved += by * by;
    }
    if (!(moved < 1)) { /* put elsewhere by the game */
        went[0] = went[1] = went[2] = 0;
        return;
    }
    /* Whether anyone plays: he stands where he stood, turned as he was. */
    turned = *(const float*)(api->memory + hero + 0xF8);
    if (moved > 1e-7f || turned != faced || (read_word(HERO_STATE) != 0 && read_word(HERO_STATE) != 60)) idle = 0;
    else if (idle < IDLE_LIMIT) idle++;
    faced = turned;
    if (startle > 0) startle--;
    drowse += idle >= IDLE_LIMIT ? 0.004f : -0.10f; /* 5 seconds to fall asleep, at once awake */
    drowse = drowse < 0 ? 0 : drowse > 1 ? 1 : drowse;
    moved = moved * 70;       /* 1 at 0.12 a tick, a run */
    heat += ((moved > 1 ? 1 : moved) - heat) * 0.03f;
}

/* The Furnace Helmet's smoke while `on`: each puff rises from the chimney, drifts, swells and
 * thins out, drawn along behind him as he goes. `stack` STEAM: the Clockwork Armor's, out of its two pipes by turns,
 * quicker up and sooner gone, and in time with his wheels. */
static void draw_smoke(int stack, int on) {
    static const float TOP[3] = {-0.1188f, -0.1077f, 0.4772f}; /* of the chimney, in joint 8's frame */
    static const float NOWHERE[3] = {0, 0, 0};
    const float* top = TOP;
    float m[16], mouth[3];
    int leave = 0, blast = stack == BLAST, steam = stack == STEAM || blast, from = steam ? plate_id[0] : hat_id[CHIMNEY];

    if (!on) {
        for (int i = 0; i < PUFFS; i++) {
            if (smoke[stack][i].id) api->prop_remove(plugin, smoke[stack][i].id - 1);
            smoke[stack][i].id = 0;
            smoke[stack][i].age = PUFF_LIFE;
        }
        return;
    }
    if (blast) leave = cane_steam(mouth);
    else if (draught[stack] > 0) draught[stack]--;
    else if (from && api->prop_frame(plugin, from - 1, m) == 0) leave = 1;
    for (int i = 0; i < PUFFS; i++) {
        openrac_prop_pose pose;
        uint32_t* words = (uint32_t*)&pose;
        float t;
        if (smoke[stack][i].age >= PUFF_LIFE || !smoke[stack][i].id) {
            if (!leave) continue;
            leave = 0;
            if (!smoke[stack][i].id) {
                int id = api->prop_create(plugin, "assets/gear/frost-puff.glb");
                if (id < 0) {
                    draught[stack] = RETRY;
                    return;
                }
                smoke[stack][i].id = (int16_t)(id + 1);
            }
            if (blast) { /* out of the wrench, every way but down */
                for (int k = 0; k < 16; k++) m[k] = (float)(k % 5 == 0);
                for (int k = 0; k < 3; k++) m[12 + k] = mouth[k];
                top = NOWHERE;
            } else if (steam) {
                top = clock_whistle(blown ^= 1);
            }
            for (int k = 0; k < 3; k++) {
                smoke[stack][i].at[k] = m[k] * top[0] + m[4 + k] * top[1] + m[8 + k] * top[2] + m[12 + k];
                smoke[stack][i].go[k] = k == 2 ? 0.0105f + 0.0015f * sine(1.7f * (float)i) : 0.0032f * sine(2.4f * (float)i + 1.9f * (float)k);
            }
            if (steam) /* blown out the way the pipe points */
                for (int k = 0; k < 3; k++) smoke[stack][i].go[k] += 0.012f * m[8 + k] - 0.004f * m[k];
            if (blast) smoke[stack][i].go[0] *= 4, smoke[stack][i].go[1] *= 4;
            smoke[stack][i].age = steam ? PUFF_LIFE / 3 : 0;
            draught[stack] = blast ? 0 : steam ? 15 - (int32_t)(9 * heat) + (int32_t)(40 * drowse) : PUFF_GAP;
        }
        t = (float)++smoke[stack][i].age / PUFF_LIFE;
        for (int k = 0; k < 3; k++) {
            smoke[stack][i].at[k] += smoke[stack][i].go[k] + (k == 2 ? 0.45f : 0.70f) * went[k]; /* drawn along behind him */
            if (k < 2 || steam) smoke[stack][i].go[k] *= steam ? 0.95f : 0.98f;
        }
        for (unsigned k = 0; k < sizeof pose / 4; k++) words[k] = 0;
        pose.size = sizeof pose;
        pose.flags = OPENRAC_PROP_TINT;
        pose.blend = OPENRAC_PROP_ALPHA;
        for (int k = 0; k < 3; k++) pose.position[k] = smoke[stack][i].at[k];
        pose.rotation[2] = sine(t + (float)i);
        pose.rotation[3] = sine(t + (float)i + 1.5707963f);
        if (steam) t = (t - 1 / 3.0f) * 1.5f;
        pose.scale = steam ? (0.42f + 2.3f * t) * (1 + 0.35f * heat) : 0.55f + 2.9f * t;
        pose.tint[0] = pose.tint[1] = pose.tint[2] = 1;
        pose.tint[3] = (t < 0.1f ? t * 10 : (1 - t) / 0.9f) * (steam ? 0.34f + 0.22f * heat : 0.24f + 0.12f * heat) * (1 - 0.4f * drowse);
        if (api->prop_pose(plugin, smoke[stack][i].id - 1, &pose) != 0) { /* gone with its level */
            smoke[stack][i].id = 0;
            continue;
        }
        api->prop_hide(plugin, smoke[stack][i].id - 1, smoke[stack][i].age >= PUFF_LIFE);
    }
}

/* The wheels of the Clockwork Armor on `body` and the Orrery's on `head`, or off with -1. */
static void draw_works(int32_t body_at, int32_t head_at) {
    static float joints[CLOCK_WHEELS][16];
    int fresh = 0;
    for (int part = 0; part < 2; part++) {
        int32_t slot = part ? head_at : body_at;
        if (slot >= 0 && slot == works_slot[part]) continue;
        works_slot[part] = slot;
        for (int w = 0; w < CLOCK_WORKS; w++)
            if ((w == ORRERY_WORKS) == part) {
                if (works_id[w]) api->prop_remove(plugin, works_id[w] - 1);
                works_id[w] = 0;
            }
    }
    if (body_at < 0 && head_at < 0) return;
    if (works_wait > 0) works_wait--;
    clock_step(&works, heat, drowse);
    for (int w = 0; w < CLOCK_WORKS; w++) {
        int32_t slot = w == ORRERY_WORKS ? head_at : body_at;
        if (slot < 0) continue;
        if (!works_id[w]) {
            int id;
            if (works_wait > 0 || fresh++ >= NEW_A_TICK) continue;
            id = api->prop_create(plugin, clock_mesh(w));
            if (id < 0 || !pose_on(id, slot, clock_joint(w), 0)) {
                if (id >= 0) api->prop_remove(plugin, id);
                works_wait = RETRY;
                continue;
            }
            works_id[w] = id + 1;
            api->prop_hide(plugin, id, 0);
        }
        api->prop_set_skin(plugin, works_id[w] - 1, joints[0], (uint32_t)clock_pose(&works, w, joints));
        if (w == ORRERY_WORKS) attach_head(works_id[w] - 1, slot, 0);
    }
    if (head_at >= 0 && hat_kind == CLOCK)
        for (int i = 0; i < COUNT(ORRERY_HAT); i++)
            if (hat_id[i]) attach_head(hat_id[i] - 1, head_at, 0);
}

/* He is off the ground. */
static int in_air(void) {
    openrac_pose pose;
    uint32_t* words = (uint32_t*)&pose;
    for (unsigned k = 0; k < sizeof pose / 4; k++) words[k] = 0;
    pose.size = sizeof pose;
    return api->hero_pose(&pose) == OPENRAC_HOOK_OK && (pose.flags & OPENRAC_POSE_AIRBORNE) != 0;
}

/* The Orrery's ears on `slot`, or off with -1; after draw_works and measure_head, whose specks on the roots of his ears
 * tell with two more, on their last joints, which way each points. */
static void draw_ears(int32_t slot, int scene) {
    static const piece_def TIPS[2] = {{"assets/gear/santa-speck-l.glb", 43, 0}, {"assets/gear/santa-speck-r.glb", 46, 0}};
    static const char* const PATHS[2] = {"assets/original/clock-ear-l.glb", "assets/original/clock-ear-r.glb"};
    static const int32_t ROOTS[2] = {41, 44};
    static float joints[WING_JOINTS][16];
    float pace = (went[0] * went[0] + went[1] * went[1]) * 70, a[16], b[16], size[16];
    if (slot < 0 || slot != ears_slot) {
        for (int i = 0; i < 2; i++) {
            if (ears_id[i]) api->prop_remove(plugin, ears_id[i] - 1);
            if (ears_tip[i]) api->prop_remove(plugin, ears_tip[i] - 1);
            ears_id[i] = ears_tip[i] = 0;
        }
        ears_slot = slot;
        ears_wait = ears.set = 0;
        if (slot < 0) return;
    }
    if (ears_wait > 0) ears_wait--;
    wings_step(&ears, scene ? 0 : pace, !scene && in_air(), startle > 0, heat, drowse);
    if (head_size == 0) head_size = 0.9f;
    for (int i = 0; i < 16; i++) size[i] = i == 15 ? 1 : i % 5 == 0 ? head_size : 0;
    for (int i = 0; i < 2; i++) {
        float tip[3] = {0, 0, 0};
        int known;
        if (!ears_tip[i] && !ears_wait && !(ears_tip[i] = put_on(&TIPS[i], slot))) ears_wait = RETRY;
        if (!ears_id[i] && !ears_wait) {
            int id = api->prop_create(plugin, PATHS[i]);
            if (id < 0 || !pose_with(id, slot, ROOTS[i], 0, size)) {
                if (id >= 0) api->prop_remove(plugin, id);
                ears_wait = RETRY;
                continue;
            }
            ears_id[i] = id + 1;
            api->prop_hide(plugin, id, 0);
        }
        if (!ears_id[i]) continue;
        known = speck_id[i] && ears_tip[i] && api->prop_frame(plugin, speck_id[i] - 1, a) == 0
                && api->prop_frame(plugin, ears_tip[i] - 1, b) == 0;
        if (known) /* the way there, in the root's own frame */
            for (int k = 0; k < 3; k++)
                for (int r = 0; r < 3; r++) tip[k] += a[4 * k + r] * (b[12 + r] - a[12 + r]);
        wings_pose(&ears, i, known ? tip : 0, joints);
        api->prop_set_skin(plugin, ears_id[i] - 1, joints[0], WING_JOINTS);
        api->prop_attach(plugin, ears_id[i] - 1, slot, ROOTS[i], 0, size);
    }
}

/* head_visual with the game's helmets and masks off: a helmet of the mod's own is on and sealed. */
static void bare_head(const int32_t* state, uint32_t tier) {
    int32_t gear = headgear, air = mask;
    headgear = NO_HEADGEAR;
    mask = NO_MASK;
    head_visual(state, tier);
    headgear = gear;
    mask = air;
}

void courier_frame(const int32_t* state, uint32_t tier) {
    int32_t gear = headgear, variant = goggles_off, scene = state[STATE_MODE] == IN_SCENE, hat, worn;

    breath = (breath + 1) % PULSE;
    awake = (awake + 1) % ROUND;

    /* The props and the hidden mobys went with their level. */
    if (plate_generation != state[STATE_GENERATION]) {
        plate_generation = state[STATE_GENERATION];
        for (int i = 0; i < PIECES; i++) plate_id[i] = 0;
        for (int i = 0; i < SCENE_BOOTS; i++) hidden[i] = 0;
        for (int i = 0; i < PACK_MOBYS; i++) pack[i] = 0;
        for (int i = 0; i < HAT_MAX; i++) hat_id[i] = 0;
        for (int i = 0; i < PUFFS; i++) for (int k = 0; k < STACKS; k++) smoke[k][i].id = 0;
        for (int i = 0; i < CLOCK_WORKS; i++) works_id[i] = 0;
        works_wait = 0;
        ears_id[0] = ears_id[1] = ears_tip[0] = ears_tip[1] = ears_wait = ears.set = 0;
        beard_id[0] = beard_id[1] = beard_wait = 0;
        speck_id[0] = speck_id[1] = speck_wait = 0;
        flop.set = wag.set = 0;
        cloth_id[0] = cloth_id[1] = cloth_wait[0] = cloth_wait[1] = cloak.set = crest.set = 0;
        soft_id = soft_wait = soft.set = 0;
        for (int i = 0; i < EAR_JOINTS; i++) tell_id[i] = 0;
        for (int k = 0; k < BEAM_SETS; k++)
            for (int i = 0; i < PLACES; i++) beam_id[k][i] = 0;
        for (int k = 0; k < SCARF_TAILS; k++)
            for (int i = 0; i < SCARF_LINKS; i++) scarf_id[k][i] = 0;
        tails.set = 0;
        beam_wait = scarf_wait = 0;
        head_count = 0;
        plate_wait = hat_wait = 0;
        scene_feet[0] = scene_feet[1] = 0;
        eyewear_level();
        cane_level();
    }
    hide_clank();
    cane_frame(weapon, beat());
    stoke();
    draw_smoke(BLAST, weapon == MONKEY);

    worn = scene_helmet(state, body_is_shared() && mine ? courier_armor ? 0 : (uint32_t)(body - 1) : tier);
    if (body_is_shared() && mine) {
        tier = courier_armor ? 0 : (uint32_t)(body - 1);
    } else if (body_is_shared()) {
        /* Any look but the game's secret skins (5 to 8). The tier only tells head_visual whether to draw,
         * its pieces. The game's Carbonox has its helmet on: nothing goes over it. */
        int shared = tier <= CARBONOX || tier > COURIER_LOOK, helmet = tier == CARBONOX && carbonox_whole();
        int spare = (gear == 0 && !hat_picked) || helmet || worn, kind = helmet || (hat_picked == CLOCK && !headless_drawn()) ? 0 : hat_picked;
        if (spare != spare_hat) {
            spare_hat = spare;
            send_visuals(hidden);
        }
        if (!face_free(kind) && shared) {
            bare_head(state, 0);
        } else {
            if (spare) headgear = NO_HEADGEAR; /* "Match body": the other mod's helmet, and the game's, stay */
            head_visual(state, shared ? 0 : tier);
            headgear = gear;
        }
        draw_hat(kind && shared ? hero_slot(state) : -1, kind, eared_drawn() || kind == CLOCK ? 0 : tier <= CARBONOX ? FUR : OTHERS);
        measure_head((hat_kind == SANTA || hat_kind == CLOCK) && hat_slot >= 0 ? hat_slot : bearded && shared && !helmet && !kind ? hero_slot(state) : -1);
        draw_flop();
        draw_cloth(1, hat_kind == KNIGHT ? hat_slot : -1);
        draw_sleeves(hat_fur == FUR ? hat_slot : -1);
        draw_beard(bearded && shared && !helmet && face_free(kind) ? hero_slot(state) : -1);
        draw_smoke(FURNACE_SMOKE, kind == FROST && shared && hat_slot >= 0);
        draw_beams(shared ? hero_slot(state) : -1, 0, kind == WRAITH && eared_drawn(), kind);
        draw_armor(state, tier, shared);
        draw_works(plate_set == CLOCK && plate_id[0] ? plate_slot : -1, hat_kind == CLOCK ? hat_slot : -1);
        draw_ears(hat_kind == CLOCK ? hat_slot : -1, scene);
        draw_smoke(STEAM, plate_set == CLOCK && plate_slot >= 0 && plate_id[0]);
        ring_bell(plate_set == SANTA && plate_slot >= 0 && plate_id[0]);
        eyewear_frame(scene, shared && face_free(kind) ? hero_slot(state) : -1);
        return;
    }

    if (spare_hat != worn) { /* else the game's helmet is this mod's to hide */
        spare_hat = worn;
        send_visuals(hidden);
    }

    /* "Match body" on the Courier Armor is the Courier Helmet, one of head_visual's; on the others it is their own. */
    hat = tier > CARBONOX ? 0 : hat_picked ? hat_picked : OUTFITS[courier_armor].hat && tier == 0 && gear == 0 ? courier_armor : 0;
    if (hat == CLOCK && !headless_drawn()) hat = 0; /* only on a body without a head */
    if (tier == CARBONOX && carbonox_whole()) { /* the game's, with its helmet on */
        hat = 0;
        headgear = NO_HEADGEAR;
        head_visual(state, tier);
        headgear = gear;
    } else if (!face_free(hat)) {
        bare_head(state, tier);
    } else {
        if (hat || worn) headgear = NO_HEADGEAR;
        if (courier_armor == COURIER && tier == 0 && gear == 0) {
            headgear = 3;
            goggles_off = 2;
        }
        /* On the Carbonox head_visual has a helmet of its own to draw, for want of the game's. */
        head_visual(state, tier == CARBONOX && piloted() && game_helmet() ? 0 : tier);
        headgear = gear;
        goggles_off = variant;
    }
    draw_hat(hat ? hero_slot(state) : -1, hat, (hat == WRAITH && eared_drawn()) || hat == CLOCK ? 0 : courier_armor != WRAITH || tier != 0 || bare_wraith() ? hooded() && tier == 0 && !look_held && hat == courier_armor ? 0 : FUR : 0);
    measure_head((hat_kind == SANTA || hat_kind == CLOCK) && hat_slot >= 0 ? hat_slot : bearded && tier <= CARBONOX && !hat ? hero_slot(state) : -1);
    draw_flop();
    draw_cloth(1, hat_kind == KNIGHT ? hat_slot : -1);
    draw_sleeves(hat_fur == FUR ? hat_slot : -1);
    draw_beard(bearded && tier <= CARBONOX && (tier != CARBONOX || look_drawn == CARBONOX_FACE + 1) && face_free(hat) ? hero_slot(state) : -1);
    draw_smoke(FURNACE_SMOKE, hat == FROST && hat_slot >= 0);
    draw_beams(tier <= CARBONOX ? hero_slot(state) : -1, courier_armor == WRAITH && tier == 0,
               courier_armor == WRAITH && tier == 0 && !bare_wraith(), hat);
    draw_armor(state, tier, 0);
    draw_works(plate_set == CLOCK && plate_id[0] ? plate_slot : -1, hat_kind == CLOCK ? hat_slot : -1);
    draw_ears(hat_kind == CLOCK ? hat_slot : -1, scene);
    draw_smoke(STEAM, plate_set == CLOCK && plate_slot >= 0 && plate_id[0]);
    ring_bell(plate_set == SANTA && plate_slot >= 0 && plate_id[0]);
    eyewear_frame(scene, tier <= CARBONOX && face_free(hat) ? hero_slot(state) : -1);
}

/* Other headgear than the suit's own is picked. */
static int other_head(void) { return hat_picked || headgear != 0; }

/* The suit picked in the Body row: the game's armor, and the look it is drawn as. */
static int32_t my_suit(void) { return courier_armor ? 0 : body - 1; }
static int32_t my_look(void) {
    int32_t look = OUTFITS[courier_armor].look;
    if (eared()) return courier_armor ? OUTFITS[courier_armor].eared : EARED - my_suit();
    if (topless()) return courier_armor ? OUTFITS[courier_armor].headless : HEADLESS - my_suit();
    if (!courier_armor) return my_suit() == CARBONOX && other_head() ? CARBONOX_FACE : my_suit();
    if (courier_armor == WRAITH && bare_wraith()) return WRAITH_BARE;
    if (hooded()) return OUTFITS[courier_armor].hooded;
    return look > COURIER_LOOK && !looks_raised ? COURIER_LOOK : look; /* the Courier's undersuit, for want of its own */
}

/* The rows again, with this file's own choices. */
/* The Headgear row's settings are its names but for the first two's of these. */
static const char* const HEADS[HEAD_ROWS] = {"Match body", "Off", "Commando", "Biker", "Biker (goggles off)", "Courier Helmet",
                                             "Wraith Helmet", "Shade Hood", "Furnace Helmet", "Santa Hat", "Match owned", "Champion Helm",
                                             "Orrery"};
static const char* const MASKS[MASK_ROWS] = {"Automatic", "Always on", "Off", "Courier (automatic)", "Courier (always on)", "Santa Beard"};
static const char* const EYES[] = {"Off", "Storm Goggles", "Holo Visor", "Holo Visor (automatic)"};
static const char* const WRENCHES[WRENCH_ROWS] = {"Match owned wrench", "OmniWrench 8000", "OmniWrench 10000", "OmniWrench 12000", "Candy Cane", "Singularity",
                                                  "Nightfall", "Vowbreaker", "Stoker", "Monkey Business"};
static const char* const SUITS[] = {"Match purchased armor", "Commando Suit", "Tetrafiber", "Duraplate", "Electrosteel", "Carbonox",
                                    "Courier Armor", "Wraith Armor", "Shade Armor", "Whiteout Armor", "Santa Suit", "Champion Armor",
                                    "Clockwork Armor"};

static void body_row(uint32_t start) {
    const char* names[BODY_ROWS];
    for (int i = 0; i < BODY_ROWS; i++) names[i] = i < WRAITH_ROW ? body_names[i] : SUITS[i];
    api->developer_menu_choice(plugin, BODY_ACTION, names, BODY_ROWS, start);
}

static void head_row(uint32_t start) {
    const char* names[HEAD_ROWS];
    for (int i = 0; i < HEAD_ROWS; i++) names[i] = HEADS[i];
    names[3] = "Biker (goggles on)";
    api->developer_menu_choice(plugin, HEAD_ACTION, names, HEAD_ROWS, start);
}

static void mask_row(uint32_t start) {
    const char* names[MASK_ROWS];
    for (int i = 0; i < MASK_ROWS; i++) names[i] = MASKS[i];
    names[0] = "Oxygen (automatic)";
    names[1] = "Oxygen (always on)";
    api->developer_menu_choice(plugin, MASK_ACTION, names, MASK_ROWS, start);
}

/* The row from `first` on that a setting names; 0 for none. */
static int32_t set_to(const char* setting, const char* const* names, int first, int rows) {
    const char* value = api->setting_string(plugin, setting);
    for (int i = first; i < rows; i++)
        if (equal(value, names[i])) return i;
    return 0;
}

static void add_rows(void) {
    int32_t row, head = headgear < 3 ? headgear : 3 + goggles_off, air = api->developer_menu_value(plugin, MASK_ACTION);

    if (equal(api->setting_string(plugin, "headgear"), HEADS[4])) {
        head = 4;
        headgear = 3;
        goggles_off = 1;
    }
    row = set_to("headgear", HEADS, WRAITH_HELMET, HEAD_ROWS);
    head_row((uint32_t)(row ? row : head));
    if (equal(api->setting_string(plugin, "oxygen"), "Santa Beard")) air = BEARD_ROW;
    mask_row(air >= 0 && air < MASK_ROWS ? (uint32_t)air : 0);
    row = set_to("wrench", WRENCHES, CANE_ROW, WRENCH_ROWS);
    api->developer_menu_choice(plugin, WRENCH_ACTION, WRENCHES, WRENCH_ROWS, row ? (uint32_t)row : (uint32_t)wrench_choice);
    row = set_to("body", SUITS, WRAITH_ROW, BODY_ROWS);
    body_row(row ? (uint32_t)row : courier_armor ? COURIER_ROW : (uint32_t)choice);
}

/* ---- the Wardrobe's picks (wardrobe.c), made as if in the rows ---- */

enum { EYES_ACTION = 8, QUEUE = 4 };
static uint8_t queue[QUEUE];
static const openrac_api* given; /* the table as OpenRAC gave it */
static const uint8_t ACTIONS[PICKS] = {BODY_ACTION, HEAD_ACTION, MASK_ACTION, EYES_ACTION, WRENCH_ACTION, CLANK_ACTION, BELL_ACTION};

/* update_menu asks this for what was picked: the Wardrobe's first, then the rows' own. */
static uint32_t next_action(openrac_mod* mod) {
    for (int i = 0; i < QUEUE; i++) {
        uint32_t action = queue[i];
        queue[i] = 0;
        if (action) return action;
    }
    return given->take_developer_menu_action(mod);
}

int outfit_armor(void) {
    int tier = *(const int16_t*)(api->memory + ARMOR);
    return tier < 0 || tier > CARBONOX ? 0 : tier;
}
int outfit_wrench(void) {
    uint32_t pack_of = read_word(0x1A7340); /* the wrench's look loaded: three, and in challenge mode the same three again */
    return pack_of < 6 ? (int)(pack_of % 3) : 0;
}

int outfit_row(int what) { return api->developer_menu_value(plugin, ACTIONS[what]); }

void outfit_pick(int what, int row) {
    switch (what) {
    case PICK_BODY: body_row((uint32_t)row); break;
    case PICK_HEAD: head_row((uint32_t)row); break;
    case PICK_MASK: mask_row((uint32_t)row); break;
    case PICK_EYES: api->developer_menu_choice(plugin, EYES_ACTION, EYES, 4, (uint32_t)row); return;
    case PICK_WRENCH: api->developer_menu_choice(plugin, WRENCH_ACTION, WRENCHES, WRENCH_ROWS, (uint32_t)row); return;
    default: api->developer_menu_switch(plugin, ACTIONS[what], row); return;
    }
    for (int i = 0; i < QUEUE; i++)
        if (!queue[i] || queue[i] == ACTIONS[what]) {
            queue[i] = ACTIONS[what];
            return;
        }
}

void outfit_save(int what) {
    int row = outfit_row(what);
    if (row < 0) return;
    if (what == PICK_CLANK) api->setting_set_bool(plugin, "hide_clank", row);
    if (what == PICK_BELL) api->setting_set_bool(plugin, "santa_bell", row);
    if (what == PICK_BODY && row < BODY_ROWS) api->setting_set_string(plugin, "body", SUITS[row]);
    if (what == PICK_HEAD && row < HEAD_ROWS) api->setting_set_string(plugin, "headgear", HEADS[row]);
    if (what == PICK_MASK && row < MASK_ROWS) api->setting_set_string(plugin, "oxygen", MASKS[row]);
    if (what == PICK_EYES && row < 4) api->setting_set_string(plugin, "eyewear", EYES[row]);
    if (what == PICK_WRENCH && row < WRENCH_ROWS) api->setting_set_string(plugin, "wrench", WRENCHES[row]);
}

static void read_rows(void) {
    int row, armor;
    if (!rows_added) {
        rows_added = 1;
        add_rows();
    }
    row = api->developer_menu_value(plugin, HEAD_ACTION);
    hat_picked = outfit_at(row, 1);
    if (hat_picked) headgear = NO_HEADGEAR;
    if (row == OWNED_HEAD_ROW) /* the Carbonox's is only to be had with it */
        headgear = outfit_armor() == CARBONOX && !courier_armor && (!choice || choice - 1 == CARBONOX) ? 0 : COMMANDO;
    bearded = api->developer_menu_value(plugin, MASK_ACTION) == BEARD_ROW;
    if (bearded) mask = NO_MASK;
    row = api->developer_menu_value(plugin, WRENCH_ACTION);
    weapon = row >= CANE_ROW && row < WRENCH_ROWS ? CANDY_CANE + row - CANE_ROW : NO_WEAPON; /* the rows are in cane.h's order */
    if (weapon) wrench_choice = 0; /* frame() passes over a choice it does not know */
    row = api->developer_menu_value(plugin, BODY_ACTION);
    armor = row == COURIER_ROW ? 0 : outfit_at(row, 0); /* the Courier's row is update_menu's to read */
    if (armor && courier_armor != armor) {
        courier_armor = armor;
        choice = 1;
        restore_pending = cooldown = 0;
    }
}

/* 1 while the look word may hold a look of the mod's: in play, a scene or a menu, as Ratchet, no vendor. */
static int look_is_free(int* playing) {
    openrac_play_status status;
    uint32_t at = api->relocate_data(GAME_MODE), mode;
    *playing = 0;
    status.size = sizeof status;
    if (api->play_status(&status) != OPENRAC_HOOK_OK || status.phase < IN_LEVEL || status.phase > IN_MENU) return 0;
    if (status.phase != IN_SCENE && api->memory[HERO_HIDDEN]) return 0; /* the player is Clank */
    mode = at && at < 0x1FFFFFCu ? read_word(at) : 0;
    if (mode == MODE_VENDOR) return 0;
    *playing = status.phase == IN_LEVEL && mode == 0;
    return 1;
}

static void show_look(int32_t look) {
    his_look = (int32_t)read_word(LOOK);
    *(int32_t*)(api->memory + LOOK) = look;
    look_shown = look + 1;
}

/* One of the game's armors is on: under other headgear than its own it can need another head. */
static void game_look(void) {
    uint32_t look = read_word(LOOK);
    if (look <= CARBONOX && eared()) show_look(EARED - (int32_t)look);
    else if (look <= CARBONOX && topless()) show_look(HEADLESS - (int32_t)look);
    else if (look == CARBONOX && other_head()) show_look(CARBONOX_FACE);
}

/* Another look worn by the other mod for a while (a vendor's previews pass by): the player picked it. */
static void watch_his_look(void) {
    int playing;
    int32_t look = (int32_t)read_word(LOOK);
    if (!look_is_free(&playing) || !playing) {
        steady = 0;
        return;
    }
    steady = look == next_seen ? steady + 1 : 0;
    next_seen = look;
    if (steady < STEADY || (his_known && look == seen)) return;
    if (his_known && mine) {
        mine = 0;
        give_back = !courier_armor;
    }
    seen = look;
    his_known = 1;
}

/* The mod's on_frame call, after each picture: the look that was put aside back in its place, then the
 * mod's frame. */
void courier_tick(void* user) {
    int free;

    if (look_shown && (int32_t)read_word(LOOK) == look_shown - 1) *(int32_t*)(api->memory + LOOK) = his_look;
    look_drawn = look_shown;
    look_shown = 0;

    if (body_is_shared()) {
        int32_t picked = choice;
        if (loads_first) watch_his_look();
        choice = restore_pending = 0; /* no suit is loaded here */
        frame(user);
        choice = picked;
        return;
    }

    frame(user);
    /* The undersuit's look, over the Commando Suit's the game has loaded. */
    look_held = !look_is_free(&free);
    if (look_held) return;
    if (courier_armor && read_word(LOOK) == 0) show_look(my_look());
    else game_look();
}

/* The mod's on_tick_boundary call, after every mod's frame. */
void courier_boundary(void* user, uint32_t tick) {
    int32_t row;
    int playing;

    if (queue[0]) { /* update_menu with this file's own list of what was picked */
        static openrac_api table;
        const openrac_api* own = api;
        uint32_t size = api->size < sizeof table ? api->size : sizeof table;
        for (uint32_t i = 0; i < size / 8; i++) ((uint64_t*)&table)[i] = ((const uint64_t*)api)[i];
        given = own;
        table.take_developer_menu_action = next_action;
        api = &table;
        update_menu(user, tick);
        api = own;
    } else {
        update_menu(user, tick);
    }
    read_rows();
    if (piloted()) whole_feet(read_word(HERO_MOBY));
    wardrobe_tick();
    if (!body_is_shared() || !loads_first) return;

    row = courier_armor ? COURIER_ROW - COURIER + courier_armor : choice;
    if (row != body) { /* picked here */
        body = row;
        mine = row != 0;
        give_back = 0;
    } else if (give_back) {
        give_back = 0;
        body = choice = 0;
        body_row(0);
    }
    look_held = !look_is_free(&playing);
    if (look_held) return;
    if (mine) show_look(my_look());
    else game_look();
    /* That mod hides the game's helmet by its scale under its own: the Commando Helmet picked here, and a
     * suit of this mod on "Match body", wear it. It is hidden again in that mod's next frame, if it still
     * wants it so. */
    if (headgear == COMMANDO || (mine && headgear == 0 && !courier_armor && my_suit() != CARBONOX)) {
        uint32_t hat = read_word(HERO_HELMET);
        if (valid_moby(hat) && moby_class(hat) == COMMANDO_HELMET && read_word(hat + 0x2C) == 0)
            *(uint32_t*)(api->memory + hat + 0x2C) = 0x3E155555u; /* 0.1458, its class's */
    }
}

/* The armor whose feet and head the suit picked in the Body row has: the Carbonox's own, or 3, that wears the game's boots
 * and helmet. -1: nothing is picked, or he owns one that does as well. */
static int stand_in(int owned) {
    int worn;
    if (piloted()) return owned == CARBONOX ? 3 : -1;
    if (body_is_shared() ? !mine : !courier_armor && choice <= 0) return -1;
    worn = body_is_shared() ? my_suit() : courier_armor ? 0 : choice - 1;
    if ((worn == CARBONOX) == (owned == CARBONOX)) return -1;
    if (worn != CARBONOX) return 3;
    /* Not while he is Clank, nor before that armor is on him. */
    return api->memory[HERO_HIDDEN] || (!body_is_shared() && look_loaded() != CARBONOX) ? -1 : CARBONOX;
}

/* Hero_Update: it makes his boots or foot gadget, and his helmet, and shrinks his feet to nothing inside the boots, unless
 * the armor owned reads 4 (Carbonox, which has its own), when it takes them away. A lesser suit picked here is to have
 * them with the Carbonox owned too, and also where Model Swap Framework has the game read 4, under a look with feet of its
 * own; and the Carbonox picked here is not to have them with less owned. */
static void courier_hero_update(void) {
    int16_t* armor = (int16_t*)(api->memory + ARMOR);
    int16_t was = *armor;
    int as = was >= 0 && was <= CARBONOX ? stand_in(was) : -1;
    if (as >= 0) {
        *armor = (int16_t)as;
        owned_real = was;
        read_as = as + 1;
        hero_update();
        read_as = 0;
        if (*armor == as) *armor = was;
    } else {
        hero_update();
    }
    if (piloted()) whole_feet(read_word(HERO_MOBY));
    /* The antenna's glow is drawn after this at the place his update left: out of sight with him. */
    if (pack[1] && clank_hidden()) *(float*)(api->memory + ANTENNA_GLOW + 8) = -1000;
}

/* Hero_TakeDamage, which his update calls for a hit and which scales it by the armor owned: that is the
 * real one again while it runs, so a look never protects him, nor costs him what he bought. */
static void courier_take_damage(int32_t amount) {
    int16_t* armor = (int16_t*)(api->memory + ARMOR);
    int as = read_as - 1;
    openrac_rac2_Hero_TakeDamage whole = 0;
    if (amount > 0) { /* the fire's eyes start, and it flares */
        startle = STARTLE;
        idle = 0;
        drowse = 0;
        if (heat < 0.9f) heat = 0.9f;
    }
    if (as < 0 || *armor != as) {
        take_damage(amount);
        return;
    }
    *armor = (int16_t)owned_real;
    read_as = 0;
    /* Model Swap Framework's own hook has run by now, with the other number: the hit goes in once more from the top,
     * for its protection to be the real one's too. This call comes back here and on to the game's. */
    if (body_is_shared())
        whole = (openrac_rac2_Hero_TakeDamage)api->hook_entry(OPENRAC_RAC2_HOOK_Hero_TakeDamage,
                                                              OPENRAC_RAC2_SIG_Hero_TakeDamage);
    if (whole) whole(amount);
    else take_damage(amount);
    read_as = as + 1;
    *armor = (int16_t)as;
}

/* Moby_GetHitMessage: what is hit asks the game for its hit with it. Only listened to, for the sparks of Monkey Business. */
static uint32_t courier_get_hit(uint32_t moby, uint32_t mask, int32_t keep) {
    uint32_t hit = get_hit(moby, mask, keep), state;
    if (hit && weapon == MONKEY && valid_moby(moby) && moby != read_word(HERO_MOBY)) {
        state = read_word(HERO_STATE);
        cane_struck(moby, (state >= 19 && state <= 21) || state == 44); /* his swings, on the ground, crouched, and the slam */
    }
    return hit;
}

/* From openrac_mod_load. */
void courier_load(void) {
    wardrobe_load();
    looks_raised = more_looks();
    api->hook(plugin, OPENRAC_RAC2_HOOK_Hero_Update, OPENRAC_RAC2_SIG_Hero_Update, (void*)courier_hero_update,
              (void**)&hero_update);
    api->hook(plugin, OPENRAC_RAC2_HOOK_Hero_TakeDamage, OPENRAC_RAC2_SIG_Hero_TakeDamage,
              (void*)courier_take_damage, (void**)&take_damage);
    api->hook(plugin, OPENRAC_RAC2_HOOK_Moby_GetHitMessage, OPENRAC_RAC2_SIG_Moby_GetHitMessage, (void*)courier_get_hit,
              (void**)&get_hit);
}
