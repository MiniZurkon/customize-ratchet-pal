/* More looks than OpenRAC's eight.
 *
 * OpenRAC 1.2.0 draws Ratchet as class 6000 + his look for looks 1 to 8 only (port/game/rac2/profile.cpp
 * hero_class: `look > 0 && look <= 8`), whatever classes a mod adds. Until its own change for more is out
 * (OpenRAC pull request 1142), this raises that one number in the running program: in memory only, never in a
 * file, and only where the check is found exactly once. Not found, nothing is touched and the mod keeps to
 * the eight (more_looks returns 0). The player can switch it off (the setting "more_looks"), and the log
 * says what was done.
 *
 * The method, what to look for and how to tell it apart, is Slim Cognito's, from his Model Swap Framework
 * (lift_look_limit, MIT: LICENSE-Slim-Cognito.txt). Both mods can do it: the second finds it done.
 *
 * openrac_mod_load (courier_load) calls it. The library imports VirtualProtect for it, from KERNEL32. */
#include <stdint.h>
#include "openrac/openrac_mod.h"

extern const openrac_api* api;
extern openrac_mod* plugin;

/* The library's import table. */
extern void* (*const imp_GetModuleHandleW)(const uint16_t* name);
extern int (*const imp_VirtualProtect)(void* at, uint64_t size, uint32_t protect, uint32_t* old);
extern int (*const imp_FlushInstructionCache)(void* process, const void* at, uint64_t size);
extern void* (*const imp_GetCurrentProcess)(void);

enum { EXECUTE_READWRITE = 0x40, NEAR = 24 };

static uint32_t word_at(const uint8_t* at) { return *(const uint32_t*)at; }

/* The new number for a compare with 8 (or 7) at `c` whose answer is used as an unsigned one: every look past
 * 0 passes. 0 when `c` is no such compare. One changed already counts too. */
static uint8_t raised(const uint8_t* c, const uint8_t* end) {
    uint8_t is = c[2];
    if (c + 3 > end || c[0] != 0x83 || c[1] < 0xF8 || (is != 7 && is != 8 && is != 0xFE && is != 0xFF)) return 0;
    for (const uint8_t* t = c + 3; t < c + 15 && t + 2 <= end; t++) {
        int far_jump = t[0] == 0x0F; /* cmovcc or jcc, else a short jcc */
        uint8_t op = far_jump ? t[1] : t[0];
        int below = far_jump ? op == 0x42 || op == 0x43 || op == 0x82 || op == 0x83 : op == 0x72 || op == 0x73;
        int above = far_jump ? op == 0x46 || op == 0x47 || op == 0x86 || op == 0x87 : op == 0x76 || op == 0x77;
        if (!below && !above) continue;
        if ((is == 8 || is == 0xFF) != below) return 0;
        return below ? 0xFF : 0xFE;
    }
    return 0;
}

/* 1 when looks past 8 are drawn from now on. */
int more_looks(void) {
    const uint8_t *base, *text = 0, *end = 0, *found = 0;
    uint8_t to = 0;
    uint32_t old;
    int count = 0;

    if (!api->setting_bool(plugin, "more_looks")) {
        api->log(plugin, OPENRAC_LOG_INFO, "more looks: switched off, OpenRAC's eight are kept");
        return 0;
    }
    base = imp_GetModuleHandleW(0); /* the program itself, OpenRAC */
    if (base) {
        const uint8_t* pe = base + word_at(base + 0x3C);
        const uint8_t* section = pe + 24 + *(const uint16_t*)(pe + 20);
        for (int n = *(const uint16_t*)(pe + 6); n > 0; n--, section += 40)
            if (word_at(section) == 0x7865742E && section[4] == 't' && !section[5]) { /* ".text" */
                text = base + word_at(section + 12);
                end = text + word_at(section + 8);
            }
    }
    if (text && end - text > 2 * NEAR)
        for (const uint8_t* c = text + 2; c + 4 <= end && count < 2; c++) {
            const uint8_t* hit = 0;
            int64_t best = 99;
            uint8_t hit_to = 0;
            if (word_at(c) != 6000) continue;
            if (c[-1] == 0x0D || (c[-2] == 0x81 && (c[-1] & 0x38) == 0x08)) continue; /* 6000 | look: up to 8 only */
            for (const uint8_t* a = c - NEAR < text ? text : c - NEAR; a < c + NEAR + 4 && a + 3 <= end; a++) {
                uint8_t value = raised(a, end);
                int64_t far = a > c ? a - c : c - a;
                if (value && far < best) {
                    best = far;
                    hit = a + 2;
                    hit_to = value;
                }
            }
            if (!hit || hit == found) continue;
            found = hit;
            to = hit_to;
            count++;
        }
    if (count != 1) {
        api->log(plugin, OPENRAC_LOG_WARN, "more looks: OpenRAC's check was not found, its eight looks are kept");
        return 0;
    }
    if (*found != to) {
        if (!imp_VirtualProtect((void*)found, 1, EXECUTE_READWRITE, &old)) {
            api->log(plugin, OPENRAC_LOG_WARN, "more looks: could not be changed, OpenRAC's eight are kept");
            return 0;
        }
        *(volatile uint8_t*)found = to;
        imp_VirtualProtect((void*)found, 1, old, &old);
        imp_FlushInstructionCache(imp_GetCurrentProcess(), found, 1);
    }
    api->log(plugin, OPENRAC_LOG_INFO, "more looks: OpenRAC's limit of eight looks raised, in memory only");
    return 1;
}
