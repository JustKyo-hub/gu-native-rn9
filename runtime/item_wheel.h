// The item wheel (1.2, the suggestion "a radial menu for items, as in Wilds"): in a quest, the hunter's Item Pouch as a
// ring of eight places over the game, page by page as the pouch keeps them; picking one puts it on the game's item bar,
// as turning the bar to it would (runtime/hle/itembar.c writes the selected slot past the bar's own checks), and with
// [Touch] ItemWheelUse it is also used then (Y, as a tap on the bar). Off unless [Touch] ItemWheel is on. Opened by:
// - its button on the screen (touch.cpp's "item_wheel"): held and slid to an item, let go picks it; a tap leaves it open
//   for a tap on an item; and a long press on the item bar does the same as holding the button;
// - a key ([Keybinds] ItemWheel) or a controller's button ([Touch] ItemWheelPad) held: the mouse or the right stick
//   points, letting go picks; the page turns with the mouse's wheel or L / R, B or Esc closes it.
// The panel is runtime/item_wheel_panel.cpp (the same as the other ports'); the game's icons and names come from the
// player's RomFS (table/itemData.itm, <lang>/table/itemData_<lang>.gmd, the icon sheet the weapon tree reads). The game
// library is the same (GAMELIB_ID unchanged: the bar's handler is hooked with fnhook_set).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include <SDL3/SDL_events.h>

#ifdef __cplusplus
extern "C" {
#endif

bool item_wheel_on(void);         // (any thread) [Touch] ItemWheel
bool item_wheel_available(void);  // (any thread) on, and the hunter's item bar is there now (its button shows)
bool item_wheel_is_open(void);    // (any thread)
// (input thread) its button or the item bar: a finger held there, slid to an item and let go (`x`, `y` window parts)
void item_wheel_open_drag(SDL_FingerID finger, float x, float y);
// (input thread, runtime/host_input.c) while it is open: the fingers, the mouse, Esc and Back; true when it took the
// event (a finger that lands off it closes it and is passed on: false)
bool item_wheel_event(const SDL_Event *e);
// (input thread, runtime/host_input.c) each input update: `held` its key or controller button down (by a key: `mouse`),
// the buttons and the right stick for the game (what the wheel takes is left out: the stick while it points, L and R
// and B while open), and the use of the item picked (Y) when [Touch] ItemWheelUse is on
void item_wheel_input(bool held, bool mouse, uint64_t *buttons, int *rx, int *ry);
// (game thread, inside the overlay's ImGui frame: runtime/overlay.cpp) the wheel, over the touch controls
void item_wheel_draw(float display_w, float display_h);
bool item_wheel_drawing(void);  // (any thread) drawn now (open, or fading out)

#ifdef __cplusplus
}
#endif
