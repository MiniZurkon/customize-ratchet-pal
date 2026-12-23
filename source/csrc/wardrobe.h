#ifndef WARDROBE_H
#define WARDROBE_H
#include <stdint.h>

/* What the Wardrobe picks, by the rows of the mod's menu (courier_armor.c). */
enum { PICK_BODY, PICK_HEAD, PICK_MASK, PICK_EYES, PICK_WRENCH, PICK_CLANK, PICK_BELL, PICKS };

/* From openrac_mod_load: its drawing and its share of the pad. */
void wardrobe_load(void);
/* From the tick boundary. */
void wardrobe_tick(void);

/* courier_armor.c's: the row now picked, and to pick one as the menu does; and what the player owns:
 * the armor (0 to 4) and the wrench (0 to 2). */
int outfit_row(int what);
void outfit_pick(int what, int row);
void outfit_save(int what); /* keeps the pick for the next start */
int outfit_armor(void);
int outfit_wrench(void);

/* files.c's: a file of the mod's folder, whole, in memory of its own (0 for none), and cleared memory. */
void* file_read(const char* path, uint32_t* size);
void* room(uint32_t size);
#endif
