// The mouse wheel on the item bar (runtime/hle/itembar.c)
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void itembar_init(void);         // hooks the player's item bar handler
void itembar_scroll(int steps);  // wheel notches: < 0 the item to the left, > 0 to the right (any thread)
void itembar_hold(bool open);    // the bar held open, its neighbouring items shown: asked for again each update (any thread)

// (1.2) The item wheel (runtime/item_wheel.cpp): the hunter's pouch as the bar sees it, and a slot picked on it. The
// pouch's 50 slots (0..23 the items, 24..31 the ammo or coatings, the rest the game's own places; 40 the bar's empty one)
#define ITEMBAR_SLOTS 50
#define ITEMBAR_EMPTY 0x28
typedef struct {
    uint32_t serial;                 // grows at each update the snapshot is taken (0: never)
    uint64_t ns;                     // when
    int selected;                    // the slot the bar shows now
    uint16_t id[ITEMBAR_SLOTS];      // the item in each slot (0: none)
    int16_t count[ITEMBAR_SLOTS];
    uint8_t usable[ITEMBAR_SLOTS];   // the bar stops on it now (the game's own turn visits it)
    int order[ITEMBAR_SLOTS];        // the bar's order from its empty place, turning right (n_order of them)
    int n_order;
    int language;                    // the game's (sGameControl +0xa5: 1 eng, 2 fre, 3 spa, 4 ger, 5 ita)
} ItembarPouch;
void itembar_watch(void);                // (any thread) the wheel is open or opening: the snapshot taken for a while
bool itembar_pouch(ItembarPouch *out);   // (any thread) the last one; false: none lately (no hunter's bar)
void itembar_pick(int slot);             // (any thread) that slot to the bar at the next update the hunter may pick
uint32_t itembar_picked(void);           // (any thread) grows each time a pick was taken
bool itembar_ready(void);                // (any thread) the hunter's item bar is there now (its handler runs: a quest)
int itembar_language(void);              // (game thread) the game's language now (1 eng, 2 fre, 3 spa, 4 ger, 5 ita)

#ifdef __cplusplus
}
#endif
