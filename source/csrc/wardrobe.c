/* The Wardrobe: a screen over the pause menu where Ratchet tries on what the mod has.
 *
 * OpenRAC's pause menu has two rows for all mods together, both long taken, so this takes none: it draws a row of its
 * own under the pause menu's last, opened by a click, Select or B, and has the pad to itself while it is open (a mod
 * sees the pad before the menus do).
 *
 * Behind that menu the game shows a picture it took, so the Ratchet here is this file's own drawing (figure.c), made
 * of the player's own files by assets/setup/wardrobe.py. All of the screen is painted into two pictures of the mod's
 * (overlay_image_create, interface 1.41): the page, and Ratchet over it. They are painted at
 * the tick boundary and put on the frame in the overlay's call.
 *
 * What is under the cursor is tried on; Cross or a click wears it (outfit_pick, as the mod's rows in OpenRAC's menu
 * do), and leaving the page saves it to the mod's settings. */
#include "wardrobe.h"
#include "figure.h"
#include "openrac/openrac_mod.h"

extern const openrac_api* api;
extern openrac_mod* plugin;
float sine(float x); /* scarf.c's */

enum { W = 1280, H = 720, FIG_W = 440, FIG_H = 600, FIG_X = 348, FIG_Y = 74, TILE_W = 142, TILE_H = 132, THUMB_W = 126, THUMB_H = 84,
       GRID_X = 806, GRID_Y = 82, GRID_STEP_X = 150, GRID_STEP_Y = 138, COLUMNS = 3, TAB_X = 28, TAB_Y = 96, TAB_W = 306, TAB_H = 62,
       TAB_STEP = 72, INFO_Y = 648 };
enum { TAB_ARMOR, TAB_HEAD, TAB_MASK, TAB_EYES, TAB_WRENCH, TAB_PRESETS, TAB_EXTRAS, TABS };
enum { SELECT = 0x0001, START = 0x0008, UP = 0x0010, RIGHT = 0x0020, DOWN = 0x0040, LEFT = 0x0080, L1 = 0x0400, R1 = 0x0800,
       TRIANGLE = 0x1000, CIRCLE = 0x2000, CROSS = 0x4000 };
enum { GAME_MODE = 0x1A8C60, PAUSED = 3, MENU_BLOCK = 0x1F2840, SHOWN = 0x14, NEXT = 0x18, IN_MENU = 5 }; /* before relocate_data */
enum { ROWS_SEEN = 4, BAR_X = 1252, BAR_Y = 98, BAR_H = 514 }; /* the grid shows so many rows; the bar beside it */
enum { ROW_W = 660, ROW_H = 80, KEY_B = 0x05 }; /* a USB key number: the F keys are OpenRAC's own */
#define ROW_MIDDLE 0.938f /* down the picture: where the pause menu's eighth row would be */
enum { SMALL, TEXT, LARGE, TITLE };
enum { NO_HAT, COMMANDO, BIKER, BIKER_BARE, COURIER, WRAITH, SHADE, FURNACE, SANTA, CARBONOX, KNIGHT, ORRERY };

typedef struct { int row; const char *name, *about; } item;

static const item ARMORS[] = {
    {0, "Match owned", "Whatever armor you bought last. It changes by itself when you buy a new one."},
    {1, "Commando Suit", "The suit Ratchet starts with."},
    {2, "Tetrafiber", "Megacorp's first upgrade."},
    {3, "Duraplate", "Megacorp's second upgrade."},
    {4, "Electrosteel", "Megacorp's third upgrade."},
    {5, "Carbonox", "Megacorp's best, helmet included."},
    {6, "Courier Armor", "Teal and orange plates for a fast delivery."},
    {7, "Wraith Armor", "Black blades over a muscle suit, with a heart that beats."},
    {8, "Shade Armor", "Light plates, knives and a red scarf. Nobody saw you."},
    {9, "Whiteout Armor", "Furs, iron and a small stove, for the worst of winters."},
    {10, "Santa Suit", "Red coat, coloured lights, a bell on the tail. Carries a sack without Clank."},
    {11, "Champion Armor", "Polished plate, red cape, a mace on the tail. Chivalry is optional."},
    {12, "Clockwork Armor", "Brass, copper and steam. Every gear on it turns, faster as he runs."},
};
static const item HEADS[] = {
    {10, "Match owned", "The helmet of the armor you bought last."},
    {0, "Match armor", "The helmet that belongs to the armor you are wearing."},
    {1, "Off", "Nothing on his head but the ears."},
    {2, "Commando", "The game's own helmet."},
    {3, "Biker", "Goggles on."},
    {4, "Biker, goggles off", "The same helmet without its goggles."},
    {5, "Courier Helmet", "Open face, tall crest."},
    {6, "Wraith Helmet", "Sealed. Covers mask and eyewear."},
    {7, "Shade Hood", "Sealed. Covers mask and eyewear."},
    {8, "Furnace Helmet", "Sealed, and on fire. It blinks, it flinches, it falls asleep."},
    {9, "Santa Hat", "Its end flops and swings as he moves."},
    {11, "Champion Helm", "Sealed. The plume makes you two bolts taller."},
    {12, "Orrery", "No head, just a small solar system. Two of the planets are watching you."},
};
static const item MASKS[] = {
    {2, "Off", "Never a mask, not even in space."},
    {0, "Oxygen, automatic", "The game's mask, only where the game would show it."},
    {1, "Oxygen, always", "The game's mask, all the time."},
    {3, "Courier, automatic", "The Courier's mask, only where the game would show one."},
    {4, "Courier, always", "The Courier's mask, all the time."},
    {5, "Santa Beard", "It sways. It is glorious."},
};
static const item EYES[] = {
    {0, "Off", "Just his eyes."},
    {1, "Storm Goggles", "Tinted lenses for sand and speed."},
    {2, "Holo Visor", "A shield of light over his eyes."},
    {3, "Holo, automatic", "The shield opens as he gets going, and closes as he rests."},
};
static const item WRENCHES[] = {
    {0, "Match owned", "The wrench you have now."},
    {1, "OmniWrench 8000", "The look of the first one."},
    {2, "OmniWrench 10000", "The look of the second one."},
    {3, "OmniWrench 12000", "The look of the last one."},
    {4, "Candy Cane", "Stretches with every swing. Hits as hard as the wrench you own."},
    {5, "Singularity", "Four plates round a caged star. Nothing holds it together."},
    {6, "Nightfall", "A sickle on a chain. You will not see the second blade."},
    {7, "Vowbreaker", "A knight's sword, until he swings it. Then it is everywhere."},
    {8, "Stoker", "A stove on a pole. Knock, and all of its doors open."},
    {9, "Monkey Business", "At last, a proper wrench. It bites, it steams, and it throws sparks."},
};
static const item EXTRAS[] = {
    {0, "Hide Clank", "Clank stays on his back and does his job, unseen."},
    {1, "Santa's bell", "The bell on the Santa Suit's tail jingles as he walks."},
};
/* body, head, mask, eyes, wrench; Hide Clank too when `clank`. */
static const struct { item what; int8_t row[5], clank; } PRESETS[] = {
    {{0, "What I own", "The armor, helmet and wrench you bought last."}, {0, 10, 0, 0, 0}, 0},
    {{1, "Commando", "As the game begins."}, {1, 2, 0, 0, 1}, 0},
    {{2, "Courier", "The whole Courier set, mask on."}, {6, 5, 4, 0, 2}, 0},
    {{3, "Dust Runner", "Duraplate, goggles down, mask on. Eats sand for breakfast."}, {3, 3, 1, 0, 3}, 0},
    {{4, "Wraith", "Black, sharp and glowing."}, {7, 6, 2, 0, 5}, 0},
    {{5, "Shade", "Hood up, scarf out."}, {8, 7, 2, 0, 6}, 0},
    {{6, "Whiteout", "The Furnace Helmet and all the furs."}, {9, 8, 2, 0, 8}, 0},
    {{7, "Full Santa", "Suit, hat, beard and Candy Cane. Clank makes room for the sack."}, {10, 9, 5, 0, 4}, 1},
    {{8, "Krampus", "The Wraith Armor in a hat and a beard. He knows what you did."}, {7, 9, 5, 0, 4}, 0},
    {{9, "Champion", "Visor down, cape out. The dragon should be worried."}, {11, 11, 2, 0, 7}, 0},
    {{10, "Clockwork", "Wound up, steam on, head in the stars."}, {12, 12, 2, 0, 9}, 0},
};
#define COUNT(a) ((int)(sizeof(a) / sizeof(a)[0]))
static const struct { const char* name; const item* items; int count, pick; } PAGES[TABS] = {
    {"Armor", ARMORS, COUNT(ARMORS), PICK_BODY},    {"Headgear", HEADS, COUNT(HEADS), PICK_HEAD},
    {"Mask", MASKS, COUNT(MASKS), PICK_MASK},       {"Eyewear", EYES, COUNT(EYES), PICK_EYES},
    {"Wrench", WRENCHES, COUNT(WRENCHES), PICK_WRENCH}, {"Presets", 0, COUNT(PRESETS), -1},
    {"Extras", EXTRAS, COUNT(EXTRAS), -1},
};
static const char* const OWNED[5] = {"Commando Suit", "Tetrafiber", "Duraplate", "Electrosteel", "Carbonox"};

static int32_t open, tab, in_grid, at, hover_close; /* the page's id; the list and the cursor in it */
static int32_t top;               /* the first of the grid's rows that is shown */
static int32_t changed[PICKS], clank_by_preset;
static uint32_t held_pad, held_was;
static int32_t repeat;
static uint32_t *base, *canvas, *figure, *big, *thumbs; /* the still ground, the page, Ratchet, him at twice the size, the tiles' pictures */
static float* depth;
static const uint8_t* font;
static figure_pack pack;
static int32_t wanted;            /* OpenRAC has what it needs */
static int32_t ready;             /* 1: all of the above is there; -1: it cannot be */
static uint8_t thumb_state[64];   /* 0 to be drawn, 1 there, 2 nothing to draw */
static int32_t page_image, figure_image, old_image[4], old_next;
static int32_t repaint, redraw;   /* the page, and Ratchet: 2 quickly, 1 well */
static int32_t outfit_now[5];
static float yaw, yaw_to, pointer[2], fitted; /* fitted: the page's size, 1 on a wide window */
static int32_t dragging, spin;
static int32_t paused, root_page, row_shown, row_lit, row_image[2], swallow; /* the pause menu, and this one's row in it */
static int16_t noise[3];          /* the sounds' ids + 1: the cursor, a pick, in and out */

/* ---- painting ---- */

static int least(int a, int b) { return a < b ? a : b; }
static int most(int a, int b) { return a > b ? a : b; }

static void put(uint32_t* p, uint32_t colour, uint32_t alpha) { /* colour 0xBBGGRR; alpha to 256 */
    uint32_t was = *p, rb = was & 0xFF00FF, g = was & 0x00FF00;
    rb += (((colour & 0xFF00FF) - rb) * alpha) >> 8;
    g += (((colour & 0x00FF00) - g) * alpha) >> 8;
    *p = 0xFF000000u | (rb & 0xFF00FF) | (g & 0x00FF00);
}
#define RGB(r, g, b) ((uint32_t)(r) | (uint32_t)(g) << 8 | (uint32_t)(b) << 16)
static uint32_t between(uint32_t a, uint32_t b, int t, int of) {
    uint32_t out = 0;
    for (int k = 0; k < 24; k += 8) {
        int x = (int)(a >> k & 255), y = (int)(b >> k & 255);
        out |= (uint32_t)(x + (y - x) * t / (of ? of : 1)) << k;
    }
    return out;
}

/* A convex shape with soft edges, from colour `a` at its top to `b` at its foot. */
static void shape(uint32_t* to, const float* xy, int n, uint32_t a, uint32_t b, int alpha) {
    float top = 1e9f, foot = -1e9f, left = 1e9f, right = -1e9f;
    static float cover[W + 2];
    for (int i = 0; i < n; i++) {
        if (xy[2 * i] < left) left = xy[2 * i];
        if (xy[2 * i] > right) right = xy[2 * i];
        if (xy[2 * i + 1] < top) top = xy[2 * i + 1];
        if (xy[2 * i + 1] > foot) foot = xy[2 * i + 1];
    }
    int y0 = most(0, (int)top), y1 = least(H, (int)foot + 1), x0 = most(0, (int)left), x1 = least(W, (int)right + 1);
    for (int y = y0; y < y1; y++) {
        uint32_t c = between(a, b, y - (int)top, (int)(foot - top) + 1);
        for (int x = x0; x < x1; x++) cover[x] = 0;
        for (int s = 0; s < 4; s++) {
            float line = (float)y + 0.125f + 0.25f * (float)s, l = 1e9f, r = -1e9f;
            for (int i = 0; i < n; i++) {
                const float *p = xy + 2 * i, *q = xy + 2 * ((i + 1) % n);
                if ((p[1] <= line) == (q[1] <= line)) continue;
                float x = p[0] + (q[0] - p[0]) * (line - p[1]) / (q[1] - p[1]);
                if (x < l) l = x;
                if (x > r) r = x;
            }
            if (l >= r) continue;
            for (int x = most(x0, (int)l); x < least(x1, (int)r + 1); x++) {
                float from = l > (float)x ? l : (float)x, till = r < (float)(x + 1) ? r : (float)(x + 1);
                if (till > from) cover[x] += (till - from) * 0.25f;
            }
        }
        for (int x = x0; x < x1; x++)
            if (cover[x] > 0.003f) put(to + y * W + x, c, (uint32_t)(cover[x] * (float)alpha));
    }
}

static float root(float x) {
    float y;
    __asm__("sqrtss %1, %0" : "=x"(y) : "x"(x));
    return y;
}

static void stroke(uint32_t* to, float x0, float y0, float x1, float y1, float wide, uint32_t c, int alpha) {
    float dx = x1 - x0, dy = y1 - y0, n = root(dx * dx + dy * dy);
    if (n < 0.01f) return;
    dx *= wide / 2 / n, dy *= wide / 2 / n;
    float q[8] = {x0 - dx * 0.5f + dy, y0 - dy * 0.5f - dx, x1 + dx * 0.5f + dy, y1 + dy * 0.5f - dx,
                  x1 + dx * 0.5f - dy, y1 + dy * 0.5f + dx, x0 - dx * 0.5f - dy, y0 - dy * 0.5f + dx};
    shape(to, q, 4, c, c, alpha);
}
static void outline(uint32_t* to, const float* xy, int n, float wide, uint32_t c, int alpha) {
    for (int i = 0; i < n; i++) stroke(to, xy[2 * i], xy[2 * i + 1], xy[2 * ((i + 1) % n)], xy[2 * ((i + 1) % n) + 1], wide, c, alpha);
}

/* A plate with cut corners. */
static void plate(uint32_t* to, float x, float y, float w, float h, float cut, uint32_t a, uint32_t b, int fill, uint32_t line, float wide) {
    float q[16] = {x + cut, y, x + w - cut, y, x + w, y + cut, x + w, y + h - cut, x + w - cut, y + h, x + cut, y + h, x, y + h - cut, x, y + cut};
    shape(to, q, 8, a, b, fill);
    if (wide > 0) outline(to, q, 8, wide, line, 256);
}
/* A button pointed at both ends. */
static void pointed(uint32_t* to, float x, float y, float w, float h, float tip, uint32_t a, uint32_t b, int fill, uint32_t line, float wide) {
    float q[12] = {x + tip, y, x + w - tip, y, x + w, y + h / 2, x + w - tip, y + h, x + tip, y + h, x, y + h / 2};
    shape(to, q, 6, a, b, fill);
    if (wide > 0) outline(to, q, 6, wide, line, 256);
}

typedef struct { int16_t w, h, x, y; float step; uint32_t at; } glyph;
static const glyph* glyphs(int size) { return (const glyph*)(font + 8 + size * (8 + 96 * 16) + 8); }
static int size_of(int size) { return *(const int32_t*)(font + 8 + size * (8 + 96 * 16)); }
static float wide_as(int size, const char* s, int n) {
    float x = 0;
    for (int i = 0; s[i] && i < n; i++) if ((uint8_t)s[i] >= 32 && (uint8_t)s[i] < 128) x += glyphs(size)[s[i] - 32].step;
    return x;
}
/* `align`: 0 from x on, 1 about it, 2 up to it. y: the letters' top. */
static void write_n(uint32_t* to, int size, float x, float y, int align, uint32_t colour, const char* s, int n) {
    const uint8_t* ink = font + 8 + 4 * (8 + 96 * 16);
    if (align) x -= wide_as(size, s, n) * (align == 1 ? 0.5f : 1);
    for (int i = 0; s[i] && i < n; i++) {
        if ((uint8_t)s[i] < 32 || (uint8_t)s[i] > 127) continue;
        const glyph* g = glyphs(size) + (s[i] - 32);
        int gx = (int)(x + 0.5f) + g->x, gy = (int)y + g->y;
        for (int v = 0; v < g->h; v++)
            for (int u = 0; u < g->w; u++) {
                int px = gx + u, py = gy + v, a = ink[g->at + (uint32_t)(v * g->w + u)];
                if (a && px >= 0 && py >= 0 && px < W && py < H) put(to + py * W + px, colour, (uint32_t)a + (a > 127));
            }
        x += g->step;
    }
}
static void write(uint32_t* to, int size, float x, float y, int align, uint32_t colour, const char* s) { write_n(to, size, x, y, align, colour, s, 999); }

/* In lines no wider than `room_`, broken between words; `middle`: about x and about y, else from both on. */
static void write_lines(uint32_t* to, int size, float x, float y, int middle, float room_, uint32_t colour, const char* s) {
    int from[4], length[4], lines = 0, step = size_of(size) + 4;
    while (*s && lines < 4) {
        int n = 0, fit = 0;
        while (1) {
            while (s[n] && s[n] != ' ') n++;
            if (fit && wide_as(size, s, n) > room_) break;
            fit = n;
            if (!s[n]) break;
            n++;
        }
        from[lines] = 0, length[lines] = fit;
        if (middle) { /* the lines are counted first, for their middle */
            static const char* line[4];
            line[lines++] = s;
            s += fit;
            while (*s == ' ') s++;
            if (!*s || lines == 4)
                for (int i = 0; i < lines; i++)
                    write_n(to, size, x, y - (float)(lines * step) / 2 + (float)(i * step), 1, colour, line[i], length[i]);
        } else {
            write_n(to, size, x, y + (float)(lines * step), 0, colour, s, fit);
            lines++;
            s += fit;
            while (*s == ' ') s++;
        }
    }
    (void)from;
}

/* A picture with alpha over the page. */
static void lay(uint32_t* to, const uint32_t* from, int w, int h, int x, int y, int fade) {
    for (int v = 0; v < h; v++)
        for (int u = 0; u < w; u++) {
            uint32_t p = from[v * w + u], a = p >> 24;
            if (a && x + u >= 0 && x + u < W && y + v >= 0 && y + v < H) put(to + (y + v) * W + x + u, p & 0xFFFFFF, ((a + (a > 127)) * (uint32_t)fade) >> 8);
        }
}

/* ---- what he wears ---- */

static int add(int* list, int n, const char* name) {
    int m = figure_find(&pack, name);
    if (m >= 0 && n < WORN_MAX) list[n++] = m;
    return n;
}

static int hat_of(int head, int body, int tier) {
    static const uint8_t OF_BODY[] = {0, COMMANDO, COMMANDO, COMMANDO, COMMANDO, CARBONOX, COURIER, WRAITH, SHADE, FURNACE, SANTA, KNIGHT, ORRERY};
    static const uint8_t OF_ROW[] = {0, NO_HAT, COMMANDO, BIKER, BIKER_BARE, COURIER, WRAITH, SHADE, FURNACE, SANTA, 0, KNIGHT, ORRERY};
    if (head == 10) return tier < 4 ? COMMANDO : body == 5 ? CARBONOX : COMMANDO;
    return head ? OF_ROW[head] : OF_BODY[body];
}
static const char* const HATS[] = {"", "hat-commando", "hat-biker", "hat-biker-bare", "hat-courier", "hat-wraith", "hat-shade", "hat-frost", "hat-santa", "hat-carbonox", "hat-knight",
                                   "hat-orrery"};

/* What a sealed helmet puts over the ears of a body that is not its own; 0: it is not sealed, or has nothing for them. */
static const char* const EARS[] = {0, 0, 0, 0, 0, "head-wraith", "ears-shade", "ears-frost", 0, 0, "ears-knight", "ears-orrery"};
static const char* const WRENCH[] = {"wrench-0", "wrench-1", "wrench-2", "wrench-cane", "wrench-void", "wrench-dusk", "wrench-vow",
                                     "wrench-stoke", "wrench-monkey"};

/* The meshes of an outfit: body, head, mask, eyes, wrench. `all`: masks that come by themselves are shown too. */
static int dress(const int32_t* row, int all, int* list) {
    static const char* const PLAIN[] = {"body-0", "body-1", "body-2", "body-3", "body-4"};
    static const struct { const char *suit, *hooded, *plates; int32_t hat; } OWN[] = { /* from the Courier's row on */
        {"body-courier", 0, "set-courier", COURIER},
        {"body-wraith-bare", "body-wraith", "set-wraith", WRAITH},
        {"body-shade", "body-shade-hooded", "set-shade", SHADE},
        {"body-frost", "body-frost-hooded", "set-frost", FURNACE},
        {"body-santa", 0, "set-santa", SANTA},
        {"body-knight", "body-knight-hooded", "set-knight", KNIGHT},
        {"body-clock", 0, "set-clock", ORRERY},
    };
    int tier = outfit_armor(), body = row[0] ? row[0] : tier + 1, hat = hat_of(row[1], body, tier), n = 0, wrench = row[4], own = 0;

    if (body < 6) {
        n = add(list, n, PLAIN[body - 1]);
        if (!n) n = add(list, n, "body-0");
        if (hat != CARBONOX && hat != ORRERY) n = add(list, n, hat == WRAITH ? "face-wraith" : "face");
    } else {
        own = EARS[hat] && OWN[body - 6].hooded && OWN[body - 6].hat == hat;
        n = add(list, n, own ? OWN[body - 6].hooded : OWN[body - 6].suit);
        if (hat != ORRERY) n = add(list, n, hat == WRAITH ? "face-wraith" : own ? "face-hooded" : "face"); /* it is worn for a head */
        n = add(list, n, OWN[body - 6].plates);
    }
    if (hat) n = add(list, n, HATS[hat]);
    if (EARS[hat] && !own) n = add(list, n, EARS[hat]);
    if (!EARS[hat] && hat != CARBONOX) { /* not sealed */
        if (row[2] == 5) n = add(list, n, "mask-beard");
        else if (row[2] == 1 || (all && row[2] == 0)) n = add(list, n, "mask-oxygen");
        else if (row[2] == 4 || (all && row[2] == 3)) n = add(list, n, "mask-courier");
        if (row[3]) n = add(list, n, row[3] == 1 ? "eyes-goggles" : "eyes-holo");
    }
    if (!wrench) wrench = outfit_wrench() + 1;
    return add(list, n, WRENCH[wrench - 1]);
}

/* What is worn, with what is under the cursor tried on over it. */
static void trying(int32_t* row) {
    for (int k = 0; k < 5; k++) row[k] = outfit_row(k);
    if (!in_grid) return;
    if (tab == TAB_PRESETS)
        for (int k = 0; k < 5; k++) row[k] = PRESETS[at].row[k];
    else if (PAGES[tab].pick >= 0)
        row[PAGES[tab].pick] = PAGES[tab].items[at].row;
}

/* The rows of this list's grid: past ROWS_SEEN it scrolls. */
static int grid_rows(void) { return tab == TAB_EXTRAS ? 1 : (PAGES[tab].count + COLUMNS - 1) / COLUMNS; }
/* Shows from row `row` on, as far as there are rows. */
static void scroll(int row) {
    int last = grid_rows() - ROWS_SEEN;
    row = row > last ? last : row;
    row = row < 0 ? 0 : row;
    if (row != top) repaint = 1;
    top = row;
}
/* The tile under the cursor is shown. */
static void scroll_to_it(void) {
    int row = at / COLUMNS;
    if (tab == TAB_EXTRAS) top = 0;
    else scroll(row < top ? row : row >= top + ROWS_SEEN ? row - ROWS_SEEN + 1 : top);
}

static const item* the_item(int t, int i) { return t == TAB_PRESETS ? &PRESETS[i].what : PAGES[t].items + i; }

static int is_worn(int t, int i) {
    if (t == TAB_EXTRAS) return outfit_row(i ? PICK_BELL : PICK_CLANK) == 1;
    if (t != TAB_PRESETS) return outfit_row(PAGES[t].pick) == PAGES[t].items[i].row;
    for (int k = 0; k < 5; k++) if (outfit_row(k) != PRESETS[i].row[k]) return 0;
    return 1;
}
/* The one the player bought last. */
static int is_owned(int t, int i) {
    if (t == TAB_ARMOR) return ARMORS[i].row == outfit_armor() + 1;
    return t == TAB_WRENCH && WRENCHES[i].row == outfit_wrench() + 1;
}

/* ---- the tiles' pictures ---- */

static int thumb_first(int t) {
    int n = 0;
    for (int i = 0; i < t; i++) n += PAGES[i].count;
    return n;
}

static void halve(const uint32_t* from, uint32_t* to, int w, int h) { /* to w by h; colour by its alpha */
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const uint32_t* p = from + 4 * y * w + 2 * x;
            uint32_t q[4] = {p[0], p[1], p[2 * w], p[2 * w + 1]}, a = 0, c[3] = {0, 0, 0};
            for (int i = 0; i < 4; i++) {
                uint32_t k = q[i] >> 24;
                a += k;
                for (int n = 0; n < 3; n++) c[n] += (q[i] >> (8 * n) & 255) * k;
            }
            to[y * w + x] = a ? c[0] / a | (c[1] / a) << 8 | (c[2] / a) << 16 | (a / 4) << 24 : 0;
        }
}

static int draw_thumb(int t, int i, uint32_t* to) {
    int list[WORN_MAX], n = 0, tier = outfit_armor(), row = the_item(t, i)->row;
    float middle[3], half[3], turn = -0.55f, tip = 0.12f, scale, wide;
    if (t == TAB_ARMOR || t == TAB_PRESETS) {
        int32_t r[5] = {row, 0, 2, 0, 0};
        if (t == TAB_PRESETS) for (int k = 0; k < 5; k++) r[k] = PRESETS[i].row[k];
        n = dress(r, 0, list);
        if (t == TAB_ARMOR) n--; /* without the wrench */
        /* From the knees up. */
        middle[0] = 0, middle[1] = 0, middle[2] = 0.88f;
        half[0] = 0.4f, half[1] = 0.4f, half[2] = t == TAB_ARMOR ? 0.56f : 0.62f;
        if (t == TAB_PRESETS) middle[2] = 0.92f;
    } else if (t == TAB_HEAD) {
        int body = outfit_row(PICK_BODY), hat;
        if (!body) body = tier + 1;
        hat = hat_of(row, body, tier);
        n = add(list, n, hat ? HATS[hat] : "face");
        if (EARS[hat]) n = add(list, n, EARS[hat]);
    } else if (t == TAB_MASK) {
        n = add(list, n, row == 2 ? "face" : row == 5 ? "mask-beard" : row < 2 ? "mask-oxygen" : "mask-courier");
    } else if (t == TAB_EYES) {
        n = add(list, n, !row ? "face" : row == 1 ? "eyes-goggles" : "eyes-holo");
    } else if (t == TAB_WRENCH) {
        n = add(list, n, WRENCH[row ? row - 1 : outfit_wrench()]);
        turn = -1.35f, tip = 0.35f;
    }
    if (!n) return 0;
    if (t != TAB_ARMOR && t != TAB_PRESETS && !figure_bounds(&pack, list, n, middle, half)) return 0;
    {
        float c = sine(turn + 1.5707963f), s = sine(turn);
        wide = half[0] * (s < 0 ? -s : s) + half[1] * (c < 0 ? -c : c);
    }
    scale = (float)THUMB_H * 0.94f / half[2];
    if (scale > (float)THUMB_W * 0.94f / wide) scale = (float)THUMB_W * 0.94f / wide;
    figure_draw(&pack, list, n, big, depth, 2 * THUMB_W, 2 * THUMB_H, middle, scale, turn, tip);
    halve(big, to, THUMB_W, THUMB_H);
    return 1;
}

/* ---- the page ---- */

#define SKY RGB(116, 200, 255)
#define DIM RGB(70, 124, 168)
#define PALE RGB(214, 238, 255)
#define GOLD RGB(255, 190, 72)

static void paint_base(void) {
    float disc[48];
    for (int y = 0; y < H; y++) {
        uint32_t c = between(RGB(7, 26, 46), RGB(3, 11, 22), y, H);
        for (int x = 0; x < W; x++) {
            int dx = x - (FIG_X + FIG_W / 2), dy = y - 370, r = dx * dx + dy * dy, glow = r < 90000 ? (90000 - r) / 900 : 0;
            base[y * W + x] = 0xFF000000u | c;
            if (glow) put(base + y * W + x, RGB(28, 84, 128), (uint32_t)glow);
            if (x % 40 == 20 || y % 40 == 20) put(base + y * W + x, RGB(60, 130, 190), 16);
        }
    }
    /* What he stands on. */
    for (int k = 0; k < 3; k++) {
        float rx = 178 - 26 * (float)k, ry = 38 - 6 * (float)k;
        for (int i = 0; i < 24; i++) {
            float a = 6.2831853f * (float)i / 24;
            disc[2 * i] = FIG_X + FIG_W / 2 + rx * sine(a + 1.5707963f);
            disc[2 * i + 1] = 612 + (k ? 0 : 5) + ry * sine(a);
        }
        shape(base, disc, 24, RGB(14, 52, 84), RGB(8, 32, 56), k ? 150 : 230);
        outline(base, disc, 24, k == 1 ? 2.5f : 1.5f, k == 1 ? SKY : DIM, k == 1 ? 230 : 160);
    }
    plate(base, 794, 72, 470, 566, 16, RGB(10, 44, 70), RGB(5, 24, 42), 190, DIM, 2);
    plate(base, 16, 72, 324, 566, 16, RGB(10, 44, 70), RGB(5, 24, 42), 190, DIM, 2);
    plate(base, 16, INFO_Y, 1248, 60, 12, RGB(10, 44, 70), RGB(5, 24, 42), 210, DIM, 2);
    write(base, TITLE, 30, 18, 0, PALE, "WARDROBE");
    stroke(base, 270, 46, 1186, 46, 2, DIM, 180);
}

static const char* worn_name(int t) {
    if (t == TAB_PRESETS || t == TAB_EXTRAS) return t == TAB_PRESETS ? "Whole outfits" : "Little switches";
    for (int i = 0; i < PAGES[t].count; i++) if (is_worn(t, i)) return PAGES[t].items[i].name;
    return "";
}

static void paint(void) {
    const item* now = the_item(tab, at);
    int first = thumb_first(tab);
    for (int i = 0; i < W * H; i++) canvas[i] = base[i];
    for (int t = 0; t < TABS; t++) {
        float y = (float)(TAB_Y + t * TAB_STEP);
        int on = t == tab, lit = on && !in_grid;
        pointed(canvas, TAB_X, y, TAB_W - 6, TAB_H, 22, on ? RGB(36, 116, 164) : RGB(12, 58, 90), on ? RGB(18, 74, 116) : RGB(6, 34, 58), 235,
                lit ? PALE : on ? SKY : DIM, lit ? 3.5f : 2);
        write(canvas, LARGE, TAB_X + TAB_W / 2 - 3, y + 9, 1, on ? RGB(255, 255, 255) : PALE, PAGES[t].name);
        write(canvas, SMALL, TAB_X + TAB_W / 2 - 3, y + 38, 1, on ? GOLD : SKY, worn_name(t));
    }
    if (tab == TAB_EXTRAS) {
        for (int i = 0; i < 2; i++) {
            float y = (float)(GRID_Y + 12 + i * 110);
            int on = is_worn(tab, i), lit = in_grid && at == i;
            plate(canvas, GRID_X + 4, y, 438, 92, 12, lit ? RGB(36, 116, 164) : RGB(12, 58, 90), RGB(6, 34, 58), 235, lit ? PALE : DIM, lit ? 3.5f : 2);
            write(canvas, LARGE, GRID_X + 26, y + 32, 0, PALE, EXTRAS[i].name);
            plate(canvas, GRID_X + 330, y + 26, 88, 40, 10, on ? RGB(255, 200, 90) : RGB(20, 46, 66), on ? RGB(206, 130, 30) : RGB(12, 30, 46), 256, on ? GOLD : DIM, 2);
            write(canvas, TEXT, GRID_X + 374, y + 37, 1, on ? RGB(30, 18, 4) : SKY, on ? "ON" : "OFF");
        }
    } else {
        for (int i = top * COLUMNS; i < least(PAGES[tab].count, (top + ROWS_SEEN) * COLUMNS); i++) {
            float x = (float)(GRID_X + i % COLUMNS * GRID_STEP_X), y = (float)(GRID_Y + (i / COLUMNS - top) * GRID_STEP_Y - (PAGES[tab].count > 9 ? 0 : -8));
            int worn = is_worn(tab, i), lit = in_grid && at == i;
            plate(canvas, x, y, TILE_W, TILE_H, 10, lit ? RGB(40, 124, 172) : RGB(14, 62, 94), RGB(6, 32, 54), 235, worn ? GOLD : lit ? PALE : DIM, lit || worn ? 3.5f : 1.5f);
            if (lit && worn) plate(canvas, x + 4, y + 4, TILE_W - 8, TILE_H - 8, 8, 0, 0, 0, PALE, 1.5f);
            if (thumb_state[first + i] == 1) lay(canvas, thumbs + (first + i) * THUMB_W * THUMB_H, THUMB_W, THUMB_H, (int)x + 8, (int)y + 6, 256);
            else if (thumb_state[first + i] == 2) write(canvas, TITLE, x + TILE_W / 2, y + 28, 1, DIM, "?");
            write_lines(canvas, SMALL, x + TILE_W / 2, y + 111, 1, TILE_W - 10, worn ? GOLD : PALE, the_item(tab, i)->name);
            if (is_owned(tab, i)) {
                plate(canvas, x + TILE_W - 66, y - 5, 70, 19, 5, RGB(255, 206, 100), RGB(214, 138, 34), 256, RGB(80, 46, 8), 1);
                write(canvas, SMALL, x + TILE_W - 31, y - 3, 1, RGB(34, 20, 4), "OWNED");
            }
        }
    }
    if (grid_rows() > ROWS_SEEN) { /* there are more: a bar, and an arrow where they are */
        float whole = BAR_H / (float)grid_rows(), mark = BAR_Y + whole * (float)top;
        float up[6] = {BAR_X - 1, BAR_Y - 5, BAR_X + 4, BAR_Y - 13, BAR_X + 9, BAR_Y - 5};
        float down[6] = {BAR_X - 1, BAR_Y + BAR_H + 5, BAR_X + 9, BAR_Y + BAR_H + 5, BAR_X + 4, BAR_Y + BAR_H + 13};
        plate(canvas, BAR_X, BAR_Y, 8, BAR_H, 3, RGB(6, 32, 54), RGB(6, 32, 54), 256, DIM, 1);
        plate(canvas, BAR_X, mark, 8, whole * ROWS_SEEN, 3, PALE, SKY, 256, 0, 0);
        shape(canvas, up, 3, top ? GOLD : DIM, top ? GOLD : DIM, 256);
        shape(canvas, down, 3, top + ROWS_SEEN < grid_rows() ? GOLD : DIM, top + ROWS_SEEN < grid_rows() ? GOLD : DIM, 256);
    }
    /* What it is, what is owned, and the way about. */
    if (in_grid) {
        write(canvas, TEXT, 36, INFO_Y + 10, 0, GOLD, now->name);
        write(canvas, SMALL, 36, INFO_Y + 34, 0, PALE, now->about);
    } else {
        write(canvas, TEXT, 36, INFO_Y + 10, 0, PALE, PAGES[tab].name);
        write(canvas, SMALL, 36, INFO_Y + 34, 0, SKY, "Pick a category, then try things on. Drag Ratchet to turn him.");
    }
    write(canvas, SMALL, 1080, INFO_Y + 11, 2, DIM, in_grid ? "ENTER / CROSS  Wear" : "ENTER / CROSS  Open");
    write(canvas, SMALL, 1080, INFO_Y + 34, 2, DIM, "BACKSPACE / TRIANGLE  Back");
    write(canvas, SMALL, 1246, INFO_Y + 11, 2, SKY, "Bought last");
    write(canvas, TEXT, 1246, INFO_Y + 30, 2, GOLD, OWNED[outfit_armor()]);
    plate(canvas, 1204, 18, 60, 40, 10, hover_close ? RGB(190, 70, 50) : RGB(12, 58, 90), hover_close ? RGB(120, 34, 24) : RGB(6, 34, 58), 240, hover_close ? PALE : DIM, 2);
    write(canvas, LARGE, 1234, 26, 1, PALE, "\x7f");
    for (int i = 0; i < 2; i++) {
        /* An own cursor, for when the system's is taken by the game. */
        const openrac_input* in = api->input();
        if (!in || !in->captured || pointer[0] < 0) break;
        float x = pointer[0], y = pointer[1], q[6] = {x, y, x + 15, y + 13, x + 1, y + 20};
        shape(canvas, q, 3, i ? RGB(255, 255, 255) : 0, i ? SKY : 0, 256);
        if (!i) outline(canvas, q, 3, 3, 0, 256);
    }
}

/* ---- pictures ---- */

static int32_t show_picture(int32_t old, const uint32_t* pixels, int w, int h) {
    openrac_overlay_image image;
    int32_t id;
    image.size = sizeof image;
    image.width = w;
    image.height = h;
    image.rgba = (const uint8_t*)pixels;
    image.flags = OPENRAC_OVERLAY_IMAGE_SMOOTH;
    id = api->overlay_image_create(plugin, &image);
    if (id <= 0) return old;
    /* The last one may still be on its way to the screen: it goes a few pictures later. */
    if (old_image[old_next]) api->overlay_image_destroy(plugin, old_image[old_next]);
    old_image[old_next] = old;
    old_next = (old_next + 1) % 4;
    return id;
}

static void drop_pictures(void) {
    for (int i = 0; i < 4; i++) {
        if (old_image[i]) api->overlay_image_destroy(plugin, old_image[i]);
        old_image[i] = 0;
    }
    if (page_image) api->overlay_image_destroy(plugin, page_image);
    if (figure_image) api->overlay_image_destroy(plugin, figure_image);
    page_image = figure_image = 0;
}

static void get_ready(void) {
    uint32_t size = 0, all = W * H * 4;
    if (ready) return;
    ready = -1;
    font = file_read("assets/original/wardrobe-font.bin", &size);
    if (!font || size < 8 + 4 * (8 + 96 * 16) || *(const uint32_t*)font != 0x31544E46u) return;
    pack.file = file_read("assets/wardrobe/wardrobe.bin", &pack.size);
    if (!figure_check(&pack)) {
        api->log(plugin, OPENRAC_LOG_WARN, "wardrobe: assets/wardrobe/wardrobe.bin is not there or not whole; the screen has no pictures of him");
        pack.file = 0;
    }
    base = room(2 * all + FIG_W * FIG_H * 4 + 2 * (FIG_W * FIG_H * 16) + 64 * THUMB_W * THUMB_H * 4 + FIGURE_POINTS_BYTES);
    if (!base) return;
    canvas = base + W * H;
    figure = canvas + W * H;
    big = figure + FIG_W * FIG_H;
    depth = (float*)(big + 4 * FIG_W * FIG_H);
    thumbs = (uint32_t*)(depth + 4 * FIG_W * FIG_H);
    figure_room(thumbs + 64 * THUMB_W * THUMB_H);
    paint_base();
    ready = 1;
}

/* ---- the cursor ---- */

enum { MOVED, PICKED, TURNED };
static void sound(int which) {
    if (noise[which] > 0) api->sound_play(plugin, noise[which] - 1, which == MOVED ? 0.22f : 0.34f, 1, 0);
}

static void set_tab(int t) {
    tab = (t + TABS) % TABS;
    at = 0;
    for (int i = 0; i < PAGES[tab].count; i++)
        if (tab != TAB_EXTRAS && is_worn(tab, i)) {
            at = i;
            break;
        }
    top = 0;
    scroll_to_it();
    repaint = 1;
}

static void wear(void) {
    if (tab == TAB_EXTRAS) {
        int what = at ? PICK_BELL : PICK_CLANK;
        outfit_pick(what, !outfit_row(what));
        changed[what] = 1;
        if (!at) clank_by_preset = 0;
    } else if (tab == TAB_PRESETS) {
        for (int k = 0; k < 5; k++) {
            if (outfit_row(k) != PRESETS[at].row[k]) changed[k] = 1;
            outfit_pick(k, PRESETS[at].row[k]);
        }
        /* The sack needs Clank's place; the next preset gives it back. */
        if (PRESETS[at].clank ? !outfit_row(PICK_CLANK) : clank_by_preset) {
            clank_by_preset = PRESETS[at].clank;
            outfit_pick(PICK_CLANK, PRESETS[at].clank);
            changed[PICK_CLANK] = 1;
        }
    } else {
        outfit_pick(PAGES[tab].pick, PAGES[tab].items[at].row);
        changed[PAGES[tab].pick] = 1;
        /* The tiles that follow the armor worn. */
        if (tab == TAB_ARMOR) thumb_state[thumb_first(TAB_HEAD) + 1] = 0;
    }
    if (tab != TAB_EXTRAS) spin = 1;
    sound(PICKED);
    repaint = 1;
}

static void leave(void) {
    if (!open) return;
    open = 0;
    swallow = 1;
    sound(TURNED);
    drop_pictures();
    for (int k = 0; k < PICKS; k++) {
        if (changed[k]) outfit_save(k);
        changed[k] = 0;
    }
}

static void enter(void) {
    get_ready();
    if (open || ready != 1) return;
    open = 1;
    if (!(fitted > 0)) fitted = 1;
    in_grid = dragging = hover_close = 0;
    held_was = 0xFFFFF;
    yaw = yaw_to = -0.45f;
    repaint = redraw = 1;
    pointer[0] = -1;
    for (int i = 0; i < 64; i++) /* what follows the armor and wrench owned may have changed */
        if (i == 0 || i == thumb_first(TAB_HEAD) || i == thumb_first(TAB_HEAD) + 1 || i == thumb_first(TAB_WRENCH) || i == thumb_first(TAB_PRESETS)) thumb_state[i] = 0;
    set_tab(tab);
    sound(TURNED);
}

static void back(void) {
    if (!in_grid) {
        leave();
        return;
    }
    in_grid = 0; /* to the list first */
    repaint = 1;
    sound(MOVED);
}

static void move(uint32_t pressed) {
    int columns = tab == TAB_EXTRAS ? 1 : COLUMNS, count = PAGES[tab].count, was = at, was_tab = tab, was_in = in_grid;
    if (pressed & (TRIANGLE | CIRCLE)) {
        back();
        return;
    }
    if (pressed & (START | SELECT)) {
        leave();
        return;
    }
    if (pressed & (L1 | R1)) set_tab(tab + (pressed & R1 ? 1 : -1));
    else if (!in_grid) {
        if (pressed & (UP | DOWN)) set_tab(tab + (pressed & DOWN ? 1 : -1));
        else if (pressed & (RIGHT | CROSS)) in_grid = 1;
    } else {
        if (pressed & LEFT) {
            if (at % columns == 0) in_grid = 0;
            else at--;
        } else if (pressed & RIGHT) {
            if (at % columns < columns - 1 && at + 1 < count) at++;
        } else if (pressed & UP) {
            if (at >= columns) at -= columns;
        } else if (pressed & DOWN) {
            if (at + columns < count) at += columns;
            else if (at / columns < (count - 1) / columns) at = count - 1;
        } else if (pressed & CROSS) {
            wear();
            return;
        }
    }
    scroll_to_it();
    if (was != at || was_tab != tab || was_in != in_grid) {
        sound(MOVED);
        repaint = 1;
    }
}

/* What is under the pointer: a list's row, a tile, the way out, or him. */
static void point_at(float x, float y, int pressed, int down) {
    int i, was = hover_close, columns = tab == TAB_EXTRAS ? 1 : COLUMNS;
    hover_close = x >= 1204 && x < 1264 && y >= 18 && y < 58;
    if (hover_close != was) repaint = 1;
    if (pressed && hover_close) {
        leave();
        return;
    }
    if (x >= TAB_X && x < TAB_X + TAB_W && y >= TAB_Y && y < TAB_Y + TABS * TAB_STEP) {
        i = ((int)y - TAB_Y) / TAB_STEP;
        if (pressed && (i != tab || in_grid)) {
            in_grid = 0;
            set_tab(i);
            sound(MOVED);
        }
        return;
    }
    if (pressed && grid_rows() > ROWS_SEEN && x >= BAR_X - 3 && x < 1266 && y >= BAR_Y - 16 && y < 638) {
        dragging = 2;
        return;
    }
    if (x >= GRID_X && x < GRID_X + 446 && y >= GRID_Y && y < 634) {
        i = tab == TAB_EXTRAS ? ((int)y - GRID_Y - 12) / 110
                              : (((int)y - GRID_Y) / GRID_STEP_Y + top) * columns + ((int)x - GRID_X) / GRID_STEP_X;
        if (i < 0 || i >= PAGES[tab].count) return;
        if (!in_grid || at != i) {
            in_grid = 1;
            at = i;
            sound(MOVED);
            repaint = 1;
        }
        if (pressed) wear();
        return;
    }
    if (pressed && x > 340 && x < 794 && y > 64 && y < 640) dragging = 1;
    (void)down;
}

/* The cursor comes along where the grid is scrolled away from under it. */
static void keep_in_sight(void) {
    int row = at / COLUMNS, to = row < top ? top : row >= top + ROWS_SEEN ? top + ROWS_SEEN - 1 : row;
    if (!in_grid || to == row) return;
    at = least(to * COLUMNS + at % COLUMNS, PAGES[tab].count - 1);
    repaint = 1;
}
static void drag_bar(float y) {
    float row = (y - BAR_Y) / BAR_H * (float)grid_rows() - ROWS_SEEN / 2.0f;
    scroll(row > 0 ? (int)(row + 0.5f) : 0);
    keep_in_sight();
}

static void read_mouse(void) {
    const openrac_input* in = api->input();
    static float last[2];
    float x, y;
    int moved, pressed;
    if (!in || in->size < sizeof *in || !in->focused || in->overlay) return;
    if (in->captured) { /* no system cursor: the mouse moves the page's own */
        if (pointer[0] < 0) pointer[0] = W / 2, pointer[1] = H / 2;
        x = pointer[0] + in->mouse_dx, y = pointer[1] + in->mouse_dy;
        x = x < 0 ? 0 : x > W - 1 ? W - 1 : x, y = y < 0 ? 0 : y > H - 1 ? H - 1 : y;
        if (x != pointer[0] || y != pointer[1]) repaint = 1;
    } else { /* the game's 4:3 picture, as high as the window; the page is 16:9 about the same middle */
        x = W / 2 + (in->pointer_x - 0.5f) * (4.0f / 3) * H / fitted, y = H / 2 + (in->pointer_y - 0.5f) * H / fitted;
    }
    moved = x != last[0] || y != last[1];
    pressed = (in->mouse_pressed & OPENRAC_MOUSE_LEFT) != 0;
    pointer[0] = x, pointer[1] = y;
    if (!(in->mouse_held & OPENRAC_MOUSE_LEFT) && !pressed) dragging = 0;
    if (dragging == 2) {
        drag_bar(y);
    } else if (dragging) {
        yaw_to += (x - last[0]) * 0.011f;
    } else if (moved || pressed) {
        point_at(x, y, pressed, 0);
    }
    if (in->wheel_y != 0) {
        if (x >= 794 && y >= 72 && y < 640 && grid_rows() > ROWS_SEEN) { /* over the grid it scrolls; anywhere else it turns him */
            scroll(top + (in->wheel_y < 0 ? 1 : -1));
            keep_in_sight();
            point_at(x, y, 0, 0);
        } else {
            yaw_to += in->wheel_y * 0.35f;
        }
    }
    last[0] = x, last[1] = y;
}

static uint32_t keys(void) {
    /* The arrows, Enter, Backspace and Escape by themselves, whatever the pad's keys are. */
    static const struct { uint16_t key, pad; } KEYS[] = {{0x52, UP}, {0x51, DOWN}, {0x50, LEFT}, {0x4F, RIGHT}, {0x28, CROSS}, {0x2A, TRIANGLE}, {0x29, TRIANGLE}};
    const openrac_input* in = api->input();
    uint32_t out = 0;
    if (!in || !in->focused || in->overlay) return 0;
    for (int i = 0; i < COUNT(KEYS); i++) if (in->keys[KEYS[i].key]) out |= KEYS[i].pad;
    return out;
}

/* The pointer over the pause menu, for the row there: 1 when it is on it. */
static int over_row(const openrac_input* in) {
    float x, y;
    if (!row_shown || !in || !in->focused || in->overlay || in->captured) return 0;
    x = (in->pointer_x - 0.5f) * 4 / 3, y = in->pointer_y - ROW_MIDDLE; /* parts of the picture's height */
    return x > -0.36f && x < 0.36f && y > -0.043f && y < 0.043f;
}

static float stick; /* the right one, across */
static void on_pad(void* user, int port, uint8_t* report, int size) {
    const openrac_input* in = api->input();
    (void)user;
    if (port || size < 6) return;
    if (!open && row_shown) {
        uint32_t down = ~(uint32_t)(report[0] | report[1] << 8);
        row_lit = over_row(in);
        if ((down & SELECT) || (in && in->focused && !in->overlay && (in->keys[KEY_B] & OPENRAC_KEY_PRESSED))
            || (row_lit && (in->mouse_pressed & OPENRAC_MOUSE_LEFT))) enter();
    }
    if (!open) {
        if (!swallow) return;
        /* What closed the page is not the pause menu's: nothing is, until all is let go. */
        swallow = report[0] != 0xFF || report[1] != 0xFF;
        report[0] = report[1] = 0xFF;
        for (int i = 2; i < size; i++) report[i] = i < 6 ? 0x80 : 0;
        return;
    }
    held_pad = ~(uint32_t)(report[0] | report[1] << 8) & 0xFFFF;
    stick = ((float)report[2] - 128) / 128;
    if (stick < 0.25f && stick > -0.25f) stick = 0;
    /* The left stick moves the cursor as the arrows do. */
    if (report[4] < 48) held_pad |= LEFT;
    if (report[4] > 208) held_pad |= RIGHT;
    if (report[5] < 48) held_pad |= UP;
    if (report[5] > 208) held_pad |= DOWN;
    report[0] = report[1] = 0xFF; /* the menu under the page sees none of it */
    for (int i = 2; i < size; i++) report[i] = i < 6 ? 0x80 : 0;
}

/* ---- a tick of the page ---- */

static void tick(void) {
    uint32_t held = held_pad | keys(), pressed;
    int32_t row[5];
    int same = 1, turning, drawn = 0;

    if (held & (UP | DOWN | LEFT | RIGHT) && held == held_was) {
        if (++repeat >= 18) repeat -= 5, held_was = 0;
    } else repeat = 0;
    pressed = held & ~held_was;
    held_was = held;
    if (open < 3) { /* what opened the page is still held */
        open++;
        pressed = 0;
    }
    read_mouse();
    if (!open) return;
    if (pressed) move(pressed);

    /* The tiles' pictures, a few a tick, this list's first. */
    for (int k = 0; k < TABS && drawn < 2 && pack.file; k++) {
        int t = (tab + k) % TABS, first = thumb_first(t);
        if (t == TAB_EXTRAS) continue;
        for (int i = 0; i < PAGES[t].count && drawn < 2; i++) {
            if (thumb_state[first + i]) continue;
            thumb_state[first + i] = draw_thumb(t, i, thumbs + (first + i) * THUMB_W * THUMB_H) ? 1 : 2;
            drawn++;
            if (t == tab) repaint = 1;
        }
    }

    /* Ratchet. */
    trying(row);
    for (int k = 0; k < 5; k++) {
        same &= row[k] == outfit_now[k];
        outfit_now[k] = row[k];
    }
    if (!same) redraw = 1;
    if (spin) { /* once around, for what he has put on */
        yaw_to += 6.2831853f;
        spin = 0;
    }
    yaw_to += stick * 0.07f;
    turning = yaw_to - yaw > 0.004f || yaw_to - yaw < -0.004f;
    if (turning) {
        yaw += (yaw_to - yaw) * 0.16f;
        redraw = 2;
    } else if (redraw == 2) redraw = 1;
    while (yaw > 6.2831853f) yaw -= 6.2831853f, yaw_to -= 6.2831853f;
    while (yaw < -6.2831853f) yaw += 6.2831853f, yaw_to += 6.2831853f;
    if (redraw && pack.file) {
        static const float MIDDLE[3] = {0, 0, 0.80f};
        int list[WORN_MAX], n = dress(row, in_grid && tab == TAB_MASK, list);
        if (redraw == 2) {
            figure_draw(&pack, list, n, figure, depth, FIG_W, FIG_H, MIDDLE, FIG_H / 1.86f, yaw, 0.10f);
        } else {
            figure_draw(&pack, list, n, big, depth, 2 * FIG_W, 2 * FIG_H, MIDDLE, 2 * FIG_H / 1.86f, yaw, 0.10f);
            halve(big, figure, FIG_W, FIG_H);
        }
        figure_image = show_picture(figure_image, figure, FIG_W, FIG_H);
        if (redraw == 1) redraw = 0;
    }
    if (repaint) {
        repaint = 0;
        paint();
        page_image = show_picture(page_image, canvas, W, H);
    }
}

/* The row in the pause menu, dark and lit, painted once in the page's own room. */
static void paint_row(void) {
    static const char LABEL[] = "Wardrobe";
    for (int lit = 0; lit < 2; lit++) {
        for (int i = 0; i < W * ROW_H; i++) canvas[i] = 0;
        pointed(canvas, 4, 4, ROW_W - 8, ROW_H - 8, 40, RGB(12, 52, 76), RGB(8, 40, 60), 256, lit ? RGB(206, 218, 214) : RGB(96, 160, 204), 6);
        pointed(canvas, 20, 13, ROW_W - 40, ROW_H - 26, 32, 0, 0, 0, lit ? RGB(206, 218, 214) : RGB(72, 136, 182), 2.5f);
        write(canvas, TITLE, ROW_W / 2, 17, 1, RGB(226, 234, 240), LABEL);
        write(canvas, SMALL, ROW_W - 62, 32, 2, RGB(255, 200, 96), "B / SELECT");
        /* The rows come together; what was not painted is clear, and the plate lets a little through. */
        for (int y = 0; y < ROW_H; y++)
            for (int x = 0; x < ROW_W; x++) {
                uint32_t p = canvas[y * W + x];
                big[y * ROW_W + x] = p >> 24 ? (p & 0xFFFFFF) | 0xE8000000u : 0;
            }
        row_image[lit] = show_picture(0, big, ROW_W, ROW_H);
    }
}

/* From the tick boundary: whether the game is paused on the menu's first page, and the Wardrobe's own tick. */
void wardrobe_tick(void) {
    openrac_play_status status;
    uint32_t mode_at = api->relocate_data(GAME_MODE), block = api->relocate_data(MENU_BLOCK), shown, next;
    int now;
    if (!wanted) return;
    status.size = sizeof status;
    now = api->play_status(&status) == OPENRAC_HOOK_OK && status.phase == IN_MENU && mode_at && mode_at < 0x1FFFFFCu
          && *(const uint32_t*)(api->memory + mode_at) == PAUSED;
    if (!now) {
        if (open) leave();
        paused = root_page = row_shown = row_lit = 0;
        return;
    }
    if (open) {
        tick();
        return;
    }
    shown = next = 0;
    if (block && block < 0x1FFFF00u) {
        shown = *(const uint32_t*)(api->memory + block + SHOWN);
        next = *(const uint32_t*)(api->memory + block + NEXT);
    }
    if (++paused < 4) return;
    if (!root_page) root_page = (int32_t)(shown ? shown : 1); /* the page the menu opens on */
    row_shown = root_page == 1 || ((int32_t)shown == root_page && (!next || (int32_t)next == root_page));
    if (row_shown && !row_image[0]) {
        get_ready();
        if (ready == 1) paint_row();
    }
}

static void on_overlay(void* user, const openrac_overlay* o) {
    float size, across;
    (void)user;
    if (!open && row_shown && row_image[row_lit] && o->size >= sizeof *o)
        o->image(o->context, row_image[row_lit], 256, 448 * ROW_MIDDLE, 330, 40, 0, 0xFFFFFFFFu);
    if (!open || !page_image || o->size < sizeof *o || !o->image) return;
    size = o->aspect < 16.0f / 9 ? o->aspect / (16.0f / 9) : 1; /* a page as wide as the window at most */
    fitted = size;
    across = 512 / (448 * o->aspect);                           /* the picture's units across to one down */
    o->rect(o->context, 0, 0, 512, 448, 0x040F1EFFu);
    o->image(o->context, page_image, 256, 224, 448 * 16.0f / 9 * size, 448 * size, 0, 0xFFFFFFFFu);
    if (figure_image) {
        float k = 448.0f / H * size;
        o->image(o->context, figure_image, 256 + (FIG_X + FIG_W / 2 - W / 2) * k * across, 224 + (FIG_Y + FIG_H / 2 - H / 2) * k,
                 FIG_W * k, FIG_H * k, 0, 0xFFFFFFFFu);
    }
}

void wardrobe_load(void) {
    static const char* const SOUNDS[3] = {"assets/original/ui-move.wav", "assets/original/ui-pick.wav", "assets/original/ui-page.wav"};
    if (api->api_minor < 41) {
        api->log(plugin, OPENRAC_LOG_INFO, "wardrobe: it needs a newer OpenRAC (interface 1.41)");
        return;
    }
    wanted = api->on_overlay_phases(plugin, on_overlay, 0, OPENRAC_OVERLAY_MENU) == OPENRAC_HOOK_OK
             && api->on_pad(plugin, on_pad, 0) == OPENRAC_HOOK_OK;
    for (int i = 0; i < 3 && wanted; i++) noise[i] = (int16_t)(api->sound_load(plugin, SOUNDS[i]) + 1);
}
