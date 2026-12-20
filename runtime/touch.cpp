// Touch controls for phones, in the Monster Hunter style: bronze-rimmed dark discs with cream glyphs and the game's
// button letter on a small badge.
//   - left thumb: a stick fixed at its place (the knob follows the thumb inside the rim); a light tilt walks, a full
//     one runs ([Touch] StickRun: the thumb well past the rim holds R, the dash, with the weapon sheathed); lifted inside
//     the small circle with a padlock that shows above the stick (lit while the thumb is on it), the run locks (Call of
//     Duty's sprint lock) and goes on forward until the stick or the circle is touched again, the weapon comes out or a
//     menu opens. With StickRun Off a Run button above the attacks runs while held
//   - right thumb: the attack pill (the heavy attack A on its upper half, the light one X on the lower, both on its
//     seam), R guard / dash beside its lower end, B dodge below it, ZR, the target (the game's change target, by its
//     Control Type: hle/mousecam.c), L centre the camera, and the Lock-on button; Plus (the game's menu), the map (the
//     left stick's click: the minimap) and the port's settings at the left edge
//   - the lock-on, as in the newer games and the MH4U port: the camera keeps turning to the monster the game's Target
//     Cam has chosen (the target button moves it to the other), else the one it followed, else the nearest
//     (hle/mousecam.c). The Lock-on button, the port's own (it presses none of the game's buttons: a long press on L
//     turned it up to 0.1.9.2, and L held lost its own uses, the item bar's L + Y / A), turns it on and off with a tap;
//     a controller's right stick click too (runtime/host_input.c; held, in the Control Type where that click changes the
//     target). The button is ringed while it is on, the ring pulsing while the camera follows. A turn by hand or by the
//     game (L) pauses it
//   - while a menu of the game's is open (the pause menu, the item pouch, a shop, a yes / no: its windows are drawn
//     on layer 97, nvn/vulkan/exec.c touch_hud_menu), nothing of the layout changes: a small pad shows besides, the
//     menu pad, which presses the d-pad (the game's menus move their cursor with it, a step and then its own repeat),
//     with the page tabs above it (L and R, or ZL and ZR by the game's option) and a small Minus below it. The stick
//     keeps walking where the game lets the hunter walk (it moves the cursor where the hunter isn't played: the title,
//     the main menu); A, B and the rest stay what they are. A drag anywhere else moves the cursor, a step every so far
//   - the game's own HUD, moved out of the thumbs' way (nvn/vulkan/exec.c): a tap on the item bar (bottom middle)
//     uses the item, a swipe on it turns the bar, a long press holds it open with its neighbouring items (as L held,
//     with no L: hle/itembar.c); a tap on a Hunter Art's panel (top right) performs it. The target camera's icons take
//     no taps (a drag there turns the camera); with the controls hidden (a controller, a keyboard) a lit padlock by them
//     shows while the lock-on is on
//   - with a bow or a bowgun in hand, in a hunt, a layout of their own: a large button under the thumb that fires
//     (a drag on it, held, aims: the right thumb can't be on the screen and on a button at once), a smaller one that
//     reloads (a bow: its melee attack), aim, crouching fire (a bow: its coating), dodge, sheathe, and arrows for the
//     ammo; a swipe up or down on the item bar changes the ammo too. Laid out on its own in the editor
//   - anywhere else: dragging turns the camera by the angle moved, as in a phone game (the hunt camera's own angles,
//     runtime/hle/mousecam.c; elsewhere as the right stick). No double tap does anything there (up to 0.1.9.3 one
//     centred the camera, L: pressed by accident in a fight it turned the camera away, gu-native #130, #132); the camera
//     button does it
// Every control can be moved and resized (the layout editor: a long press on the settings button, or the settings
// menu's Controls page), kept in touch_layout.txt beside mhgurecomp.ini.
// The same editor moves, sizes and hides each part of the game's HUD (runtime/hud_parts.h: the item bar, the Hunter Arts,
// the target camera, the clock, health and stamina, the sharpness and gauges, the party, the minimap), in the HUD of
// the touch controls or, with its switch, the one without them (a controller), live on the game.
// On a desktop the HUD editor (the settings menu's Display page: Move the HUD) moves, sizes and hides the same eight
// parts with the mouse, in the HUD shown with the touch controls hidden (a keyboard, a controller: HUD_PLAIN, the touch
// editor's HUD: controller), the touch editor's frames, names and estimates; kept in the same file.
// Fingers come from the host's main thread (touch_event, touch_input: runtime/host_input.c); the game thread draws
// (touch_draw, from runtime/overlay.cpp's frame); the render thread says where the moved HUD parts are
// (touch_hud_piece / touch_hud_frame). While the port's settings menu is open, fingers are its mouse.
// Shown while no controller is connected ([Touch] Controls = Auto), always (On) or never (Off).
#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include <dirent.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>  // (_mkdir)
#endif

#include "imgui.h"
#include "imgui_internal.h"  // (ImGui::RegisterUserTexture: the players' pictures on the buttons)

#include "chat_port.h"  // (the chat button: a finger on it is its own)
#include "config.h"
extern "C" {
uint64_t plat_now_ns(void);
extern volatile uint64_t g_town_ns;  // (hle/quickhunt.c: a town's walking-around update)
extern volatile uint64_t g_present_count;  // (frames presented: the log's lines of the menu pad)
extern volatile uint32_t g_place_quest;    // (fix1208, hle/presence.c: the quest the hunter is in, 0 none)
int weapon_drawn(void);  // (hle/weapon.c: 1 the weapon out, 0 sheathed, -1 not known)
#include "hle/input.h"
#include "hle/itembar.h"
#include "hle/mousecam.h"
#include "hle/mousemenu.h"  // (menu_pages_zl: the pair the game turns its pages with; menu_cursor_age: a menu takes input)
SDL_Window *ui_window(void);
bool plat_path_from_utf8(const char *utf8, char *out, size_t size);  // (platform.h: the save folder's path, as fopen takes it)
bool plat_path_to_utf8(const char *native, char *out, size_t size);    // (...and back: SDL's file functions, a profile's .zip)
const char *host_input_real_pad_name(void);  // (runtime/host_input.c: the controller that hides the controls, T10)
}
#include "app_actions.h"  // (ui_request_pictures: the layout editor's Add pictures)
#include "haptics.h"  // (a short tick on the phone when a control is pressed)
#include "logwriter.h"  // (rt_logf: Windows queues the line, the log's own thread writes it)
#include "overlay.h"
#include "perfstats.h"  // (perfstats_rect: the FPS counter's plate, which the editor moves)
#include "hunt_aids.h"  // (hunt_bars_rect: the monster health bars, which the editors move and size)
#include "savefolder.h"  // (savefolder_chosen: the layout profiles' folder)
#include "unzip.h"       // (a profile's .zip: Import, S3)
#include "zipw.h"        // (...and Export)
#include <ctime>
#ifdef __ANDROID__
#include <unistd.h>  // (getcwd: utf8_of)
#endif
#include "settings_locale.h"
#include "settings_panel.h"  // (SETTINGS_VIEW_GAME_TEXT: the keyboard plate's)
#include "textinput.h"
#include "touch.h"
#include "weapon_tree.h"  // (1.0.2: the Smithy's weapon tree, its button)
#include "item_wheel.h"   // (1.2: the item wheel, its button and the long press on the item bar)
#include "item_wheel_panel.h"  // (1.2.1: its stand-in in the editors, where it opens and at its size)
#include "profile_port.h" // (1.2: another port's control profile, converted)
#include <functional>

volatile int g_touch_hud;
// (runtime/hud_parts.h: the HUD's parts in both arrangements, for the render thread; sizes and opacities start at 1, so
// that nothing is drawn at no size before the layout is read)
#define HUD_ONES {1, 1, 1, 1, 1, 1, 1, 1}
static_assert(HP_COUNT == 8, "HUD_ONES: one 1 for each part");
volatile float g_hud_dx[HUD_PROFILES][HP_COUNT], g_hud_dy[HUD_PROFILES][HP_COUNT];
volatile float g_hud_k[HUD_PROFILES][HP_COUNT] = {HUD_ONES, HUD_ONES}, g_hud_alpha[HUD_PROFILES][HP_COUNT] = {HUD_ONES, HUD_ONES};
volatile int g_hud_hidden[HUD_PROFILES][HP_COUNT];
volatile float g_hud_shift_dx[HP_COUNT], g_hud_shift_dy[HP_COUNT];
volatile int g_hud_edit_prof = -1;
volatile int g_hud_prof_now;
volatile float g_hud_arts_top = HUD_ARTS_TOP_GAME;

// (1.2) the visible folder's copy of the profiles for the other ports (further down, after Export): a slot's file just
// written (its path), slot n, every slot
void profile_mirror_path(const char *path);
void profile_mirror(int n);
void profile_mirror_all();

namespace {

const float PI = 3.14159265f;
#define B(x) (1ull << (x))
// (1.0.2) A bit for each control (Layout.off and hold, State.latched, DrawKey.modes): the 15 combined buttons and the Map
// button took C_COUNT past 64 (the weapon tree's is 65). Read as one word was, "bits >> c & 1"; ctl_bit(c) for the bit of control c
struct CtlBits {
    uint64_t w[2];
    explicit operator bool() const { return (w[0] | w[1]) != 0; }
    uint64_t operator>>(int c) const { return c >= 0 && c < 128 ? w[c >> 6] >> (c & 63) : 0; }
    CtlBits operator~() const { return {{~w[0], ~w[1]}}; }
    CtlBits operator&(const CtlBits &o) const { return {{w[0] & o.w[0], w[1] & o.w[1]}}; }
    CtlBits &operator|=(const CtlBits &o) { w[0] |= o.w[0], w[1] |= o.w[1]; return *this; }
    CtlBits &operator&=(const CtlBits &o) { w[0] &= o.w[0], w[1] &= o.w[1]; return *this; }
    CtlBits &operator^=(const CtlBits &o) { w[0] ^= o.w[0], w[1] ^= o.w[1]; return *this; }
    bool operator==(const CtlBits &o) const { return w[0] == o.w[0] && w[1] == o.w[1]; }
    bool operator!=(const CtlBits &o) const { return !(*this == o); }
};
CtlBits ctl_bit(int c) {
    CtlBits b = {{0, 0}};
    if (c >= 0 && c < 128) b.w[c >> 6] = 1ull << (c & 63);
    return b;
}

// ------------------------------------------------------------------ the controls and their default places
enum Ctl {
    C_ATTACK, C_DODGE, C_R, C_ZR, C_ZL, C_L, C_MENU, C_MAP, C_SETTINGS, C_SHEATHE, C_RUN, C_HEAVY, C_LIGHT, C_CORNER,
    C_HMINUS, C_R3, C_HDPAD, C_COMBO, C_COMBO_END = C_COMBO + TOUCH_COMBOS - 1,
    C_RFIRE, C_RSECOND, C_RAIM, C_RSPECIAL, C_RDODGE, C_RSHEATHE, C_AMMO_UP, C_AMMO_DOWN,  // (a bow's or a bowgun's)
    C_MPAD,                                                                                // (the menu pad, in menus)
    C_ITEML, C_ITEMR,                                                                      // (the item bar's arrows)
    C_RUNLOCK,                                                                             // (the sprint lock's circle)
    C_LOCKON,                                                                              // (the port's Lock-on button)
    C_MAPTOG,                                                                              // (1.0.2: the minimap's button)
    // the emulator-style layout's (a profile of that kind, Layout.kind: every one presses its button of the game's and
    // nothing else, as an emulator's pad on the screen; the stick, the settings and Lock-on buttons, the item bar's
    // arrows and the combined buttons are the same controls in both kinds)
    C_EA, C_EB, C_EX, C_EY, C_EL, C_ER, C_EZL, C_EZR, C_EPLUS, C_EMINUS, C_EDPAD, C_EL3, C_ER3,
    C_STICK,                                                                               // (laid out: touch_layout.txt)
    C_ML, C_MR,          // (the menu pad's: its page tabs above it, as a controller's shoulders, placed from it;
    C_MZL, C_MZR,        // the other pair above them, when [Touch] ShowMenuZL / ZR say so; Minus below it, with the
    C_MMINUS,            // hunt's own Minus hidden)
    C_TREE,              // (1.0.2: the Smithy's weapon tree, runtime/weapon_tree.h; last, so the layouts' bits stay)
    C_CHAT,              // (1.0.2: the chat's button, drawn and tapped by the chat: chat_port.cpp, at this place and size)
    C_ART1, C_ART2, C_ART3,  // (1.1, A13: the Hunter Arts' own buttons, [Touch] ShowArtButtons; last, so the bits stay)
    C_WHEEL,             // (1.2: the item wheel's button, [Touch] ItemWheel: runtime/item_wheel.h; last, so the bits stay)
    C_COUNT
};
const int C_LAID = C_STICK + 1;
bool is_art(int i) { return i >= C_ART1 && i <= C_ART3; }
// The controls the editor places, kept in touch_layout.txt by their keys: those up to the stick, and the weapon tree's
// button (1.0.2: last in the list, so the layouts' bits of the others stay)
bool laid(int i) { return (i >= 0 && i < C_LAID) || i == C_TREE || i == C_CHAT || is_art(i) || i == C_WHEEL; }
enum Icon { I_ATTACK, I_DODGE, I_SHIELD, I_BURST, I_TARGET_SELECT, I_CAMERA, I_MENU, I_MAP, I_GEAR, I_SHEATHE, I_RUN, I_STICK, I_DPAD,
            I_LETTER, I_MINUS, I_COMBO, I_SHOT, I_BOW, I_RELOAD, I_SCOPE, I_CROUCH, I_COATING, I_MELEE, I_GATHER, I_UP, I_DOWN,
            I_LEFT, I_RIGHT, I_LOCKON, I_MAPTOG, I_TREE, I_CHAT, I_WHEEL, I_ART };
// The menu pad (C_MPAD), in its base's radius: a thumb within MPAD_GRAB is its, before anything else (a tap on its
// edge is a step that way, never a tab); a direction comes on past MPAD_ON and stays down to MPAD_OFF
const float MPAD_GRAB = 1.35f, MPAD_ON = .35f, MPAD_OFF = .25f;
// its group, in screen heights at its size 1, from its centre (y up): the tabs' centres (the page pair, then the other
// pair above it), Minus's; how far the group reaches each side, below and above (the other pair shown: higher), so
// that it stays on the screen whole. The tabs' boxes (TAB_W x TAB_H, a thumb's slop more) stay outside the grab ring
const float MPAD_TAB_X = .085f, MPAD_TAB_Y = .165f, MPAD_TAB2_Y = .25f, MPAD_MINUS_X = -.125f, MPAD_MINUS_Y = -.075f;
const float MPAD_HALF_W = .155f, MPAD_BELOW = .105f, MPAD_ABOVE = .199f, MPAD_ABOVE2 = .284f;

struct Def {
    const char *key, *name;  // in touch_layout.txt; in the layout editor
    Icon icon;
    const char *letter;      // the game's button, on the badge
    uint64_t buttons;
    bool right;              // placed from the screen's right edge (else from the left)
    float x, y, r;           // the default centre (screen heights from that edge and from the bottom) and radius (the
                             // attack pill: half its thickness; the stick: its base)
};
// The attack pill lies along the right thumb's arc (rising to the right, 40 degrees), both halves as far from the
// screen's corner; R (guard) by its lower end, beside the light attack; B (dodge) below it, in the corner; the small
// buttons on an arc above it; the menus in a column at the left edge, below the status
const Def DEFS[C_COUNT] = {
    {"attack", "Attack  A / X", I_ATTACK, "", 0, true, .255f, .27f, .085f},
    {"dodge", "Evade  B", I_DODGE, "B", B(BTN_B), true, .10f, .12f, .056f},
    {"guard", "Guard / dash  R", I_SHIELD, "R", B(BTN_R), true, .505f, .095f, .058f},
    {"zr", "Special  ZR", I_BURST, "ZR", B(BTN_ZR), true, .075f, .68f, .045f},
    {"target", "Target  ZL", I_TARGET_SELECT, "ZL", B(BTN_ZL), true, .19f, .70f, .045f},
    {"camera", "Camera  L", I_CAMERA, "L", B(BTN_L), true, .31f, .64f, .045f},
    {"menu", "Menu  +", I_MENU, "+", B(BTN_PLUS), false, .065f, .55f, .046f},
    {"map", "Left stick click", I_MAP, "L3", B(BTN_LSTICK), false, .065f, .43f, .046f},  // (the minimap on / off; the whole map:
                                                                                  // the game's menu, Y)
    {"settings", "Settings", I_GEAR, "", 0, false, .065f, .67f, .040f},
    // sheathe: Y with the weapon out (sheathed, Y uses the item: the item bar's tap); left of the pill's upper half
    {"sheathe", "Sheathe  Y", I_SHEATHE, "Y", B(BTN_Y), true, .44f, .44f, .046f},
    // run: R while held, with the weapon sheathed ([Touch] StickRun Off: the stick only walks then), above the attacks at
    // the edge (clear of the menu pad, which the editor shows with it; R3's place, off by default). Its key changed with
    // its side (a left one, never shown, was in every layout saved before: those lines are dropped)
    {"run_button", "Run  R", I_RUN, "R", 0, true, .075f, .56f, .05f},
    // the attack buttons as three of their own (STYLE_SEPARATE), and as one band round the screen's corner (STYLE_CORNER:
    // x, y the band's outer edge from the screen's edges, r the radius of its middle line at the bend)
    {"heavy", "Heavy attack  A", I_ATTACK, "A", B(BTN_A), true, .16f, .33f, .078f},
    {"light", "Light attack  X", I_ATTACK, "X", B(BTN_X), true, .34f, .17f, .078f},
    {"corner", "Attack and guard", I_ATTACK, "", 0, true, .03f, .03f, .26f},
    // off by default, like ZL, ZR, L and L3 ([Touch] Show*): the game's buttons a hunt can do without
    {"minus_hunt", "Minus  -", I_MINUS, "-", B(BTN_MINUS), false, .18f, .67f, .046f},
    {"r3", "Right stick click", I_LETTER, "R3", B(BTN_RSTICK), true, .075f, .56f, .045f},
    {"dpad_hunt", "D-pad", I_DPAD, "", 0, false, .33f, .60f, .105f},
    // the player's own (the layout's combo <n> lines; 1.0.1.1's [Touch] Combo1..6): what they press and their label are in
    // the settings. 7 to 15 (1.0.2) further in, shown once they have buttons
    {"combo1", "", I_COMBO, "", 0, true, .60f, .30f, .052f},
    {"combo2", "", I_COMBO, "", 0, true, .60f, .44f, .052f},
    {"combo3", "", I_COMBO, "", 0, true, .60f, .58f, .052f},
    {"combo4", "", I_COMBO, "", 0, true, .73f, .30f, .052f},
    {"combo5", "", I_COMBO, "", 0, true, .73f, .44f, .052f},
    {"combo6", "", I_COMBO, "", 0, true, .73f, .58f, .052f},
    {"combo7", "", I_COMBO, "", 0, true, .86f, .30f, .052f},
    {"combo8", "", I_COMBO, "", 0, true, .86f, .44f, .052f},
    {"combo9", "", I_COMBO, "", 0, true, .86f, .58f, .052f},
    {"combo10", "", I_COMBO, "", 0, true, .60f, .72f, .052f},
    {"combo11", "", I_COMBO, "", 0, true, .73f, .72f, .052f},
    {"combo12", "", I_COMBO, "", 0, true, .86f, .72f, .052f},
    {"combo13", "", I_COMBO, "", 0, true, .99f, .30f, .052f},
    {"combo14", "", I_COMBO, "", 0, true, .99f, .44f, .052f},
    {"combo15", "", I_COMBO, "", 0, true, .99f, .58f, .052f},
    // a bow's or a bowgun's (their buttons: ranged_buttons): the shot large under the thumb, the rest in an arc round it,
    // the dodge in the corner, the ammo arrows beside the item bar
    {"fire", "Fire / shoot", I_SHOT, "", 0, true, .215f, .26f, .115f},
    {"second", "Reload / melee", I_RELOAD, "", 0, true, .365f, .13f, .07f},
    {"aim", "Aim", I_SCOPE, "", 0, true, .415f, .29f, .07f},
    {"rspecial", "Crouching fire / coating", I_CROUCH, "", 0, true, .33f, .445f, .058f},
    {"rdodge", "Evade  B", I_DODGE, "B", B(BTN_B), true, .085f, .10f, .056f},
    {"rsheathe", "Sheathe  Y", I_SHEATHE, "Y", B(BTN_Y), true, .175f, .47f, .046f},
    {"ammo_up", "Next ammo", I_UP, "", 0, true, .56f, .30f, .05f},
    {"ammo_down", "Previous ammo", I_DOWN, "", 0, true, .56f, .13f, .05f},
    // the menu pad, under the right thumb: above the attack pill's upper end (A) and right of Y, its tabs above it and
    // Minus at its lower left clear of both, from the screen's right edge like them (on a phone wider than 16:9 with the
    // HUD in the middle, mostly in the strip right of the game's windows). Its key changed with that place (it was
    // placed from the HUD's right edge, in the middle of the screen): a layout saved before keeps it at the default
    {"menupad", "Menu pad", I_DPAD, "", 0, true, .21f, .55f, .08f},
    // the item bar's arrows ([Touch] ShowItemArrows), one each side of the bar: these places only mark them as not placed
    // by the player (they follow the bar then, or show by its usual place while none is known: arrow_follow), as the MH4U
    // port's; the editor moves them as the other controls, and their places are kept in touch_layout.txt
    {"item_left", "Item bar: previous", I_LEFT, "", 0, true, .64f, .085f, .052f},
    {"item_right", "Item bar: next", I_RIGHT, "", 0, true, .565f, .085f, .052f},
    // the sprint lock's circle ([Touch] StickRun): this place only marks it as not placed by the player (it is then
    // LOCK_AT above the stick, wherever the stick is: lock_spot); placed in the editor it stays where it was put. Its
    // size: LOCK_R of the stick's radius, times its own
    {"run_lock", "Sprint lock", I_RUN, "", 0, false, .29f, .546f, .0483f},
    // the lock-on ([Touch] ShowLockOn, with [Controls] LockOn): the port's own, it presses none of the game's buttons; a
    // tap turns the lock-on (lock_set). On the right thumb's arc above Y and left of L, as far from both as they are from
    // each other (the MH4U port's place, from its arc). Hunts only: in a town it is in the editor alone
    {"lock_on", "Lock-on", I_LOCKON, "", 0, true, .43f, .58f, .045f},
    // (1.0.2, the owner's) the minimap's button ([Touch] ShowMapButton, on): a tap hides the minimap, another shows it (the
    // HUD's Map part hidden in the arrangement in use, as the editor's Hide; kept in touch_layout.txt). Hunts only; in the
    // left edge's column, below Left stick click's place (off by default). The MH4U port's the same, with its own icon
    {"map_toggle", "Map: show / hide", I_MAPTOG, "", 0, false, .065f, .31f, .046f},
    // the emulator-style layout: A, B, X and Y in a diamond under the right thumb, the d-pad below the stick on the left,
    // the shoulders by the screen's edges (as tabs, the inner pair above and inward), Minus and Plus inward of them, the
    // sticks' clicks by the stick and below the diamond (the place of an emulator's right stick: a drag anywhere turns
    // the camera). The shoulders clear the HUD at any shape of screen: the right pair under the minimap (on a 4:3 screen
    // the minimap reaches .37 of the height down the right edge), ZL right of the party's names
    {"emu_a", "A", I_LETTER, "A", B(BTN_A), true, .14f, .34f, .058f},
    {"emu_b", "B", I_LETTER, "B", B(BTN_B), true, .26f, .22f, .058f},
    {"emu_x", "X", I_LETTER, "X", B(BTN_X), true, .26f, .46f, .058f},
    {"emu_y", "Y", I_LETTER, "Y", B(BTN_Y), true, .38f, .34f, .058f},
    {"emu_l", "L", I_LETTER, "L", B(BTN_L), false, .17f, .62f, .05f},
    {"emu_r", "R", I_LETTER, "R", B(BTN_R), true, .075f, .53f, .05f},
    {"emu_zl", "ZL", I_LETTER, "ZL", B(BTN_ZL), false, .29f, .66f, .05f},
    {"emu_zr", "ZR", I_LETTER, "ZR", B(BTN_ZR), true, .19f, .57f, .05f},
    {"emu_plus", "Plus  +", I_LETTER, "+", B(BTN_PLUS), true, .42f, .66f, .042f},
    {"emu_minus", "Minus  -", I_LETTER, "-", B(BTN_MINUS), false, .42f, .66f, .042f},
    {"emu_dpad", "D-pad", I_DPAD, "", 0, false, .50f, .17f, .105f},
    {"emu_l3", "Left stick click", I_LETTER, "L3", B(BTN_LSTICK), false, .50f, .40f, .042f},
    {"emu_r3", "Right stick click", I_LETTER, "R3", B(BTN_RSTICK), true, .40f, .12f, .042f},
    {"stick", "Movement", I_STICK, "", 0, false, .29f, .27f, .115f},
    // the menu pad's (x, y unused: place(); what the tabs press: the game's option, mpad_buttons)
    {"ml", "L", I_LETTER, "L", B(BTN_L), true, 0, 0, .040f},  // (the shoulders: tabs in the item box, the shops)
    {"mr", "R", I_LETTER, "R", B(BTN_R), true, 0, 0, .040f},
    {"mzl", "ZL", I_LETTER, "ZL", B(BTN_ZL), true, 0, 0, .040f},  // (sections and more information: the item box, the smithy)
    {"mzr", "ZR", I_LETTER, "ZR", B(BTN_ZR), true, 0, 0, .040f},
    {"mminus", "Minus  -", I_MINUS, "-", B(BTN_MINUS), true, 0, 0, .030f},  // (the item box: its other sections)
    // (1.0.2) the Smithy's weapon tree (runtime/weapon_tree.h): only while the Smithy shows a weapon, a menu of the game's;
    // in the left column under the menu's, the map's and the settings' places, clear of the stick, one place below the
    // map's button (which shows in a quest only), so the two never sit on each other in the editor. It presses none of
    // the game's buttons: a tap opens the tree
    {"weapon_tree", "Weapon tree", I_TREE, "", 0, false, .065f, .19f, .046f},
    // (1.0.2) the chat's button: where it was as it came (a ninth of a 16:9 screen's width in, 30 % down), its size
    {"chat_button", "Chat button", I_CHAT, "", 0, false, .196f, .70f, .048f},
    // (1.1, A13) the Hunter Arts' own buttons ([Touch] ShowArtButtons, off): a tap performs the art as a tap on its row of
    // the HUD's panel does (art_tap: the player's Control Type). A row left of the minimap, above the right thumb's arc
    // (the arc itself and the minimap's corner are taken). (1.2) Each with its gauge's ring, as the MHXX port's (art_ring)
    {"art1", "Hunter Art 1", I_ART, "1", 0, true, .72f, .74f, .045f},
    {"art2", "Hunter Art 2", I_ART, "2", 0, true, .61f, .74f, .045f},
    {"art3", "Hunter Art 3", I_ART, "3", 0, true, .50f, .74f, .045f},
    // (1.2) the item wheel's button ([Touch] ItemWheel, off): held and slid to an item, or tapped and an item tapped
    // (runtime/item_wheel.h). This place only marks it as not placed by the player: it then follows the item bar, left of
    // its left arrow (wheel_follow), as the arrows do; the editor moves it as the other controls
    {"item_wheel", "Item wheel", I_WHEEL, "", 0, false, .54f, .09f, .05f},
};
// which layout a control belongs to: the hunt's (the pill, B, the map, the stick), the menus' (the d-pad, the diamond,
// Minus), or both
enum { STYLE_PILL, STYLE_SEPARATE, STYLE_CORNER, STYLE_COUNT };  // how the attacks and the guard are laid out
std::atomic<int> g_style{STYLE_PILL};                            // (Layout.style, for every thread)
// A layout's kind (Layout.kind, layout_kind in the file): the port's own (the attack pill, the menu pad, the layout for
// bows and bowguns, the buttons the settings' Show* put on the screen) or the emulator-style one (A, B, X, Y in a diamond,
// the shoulders, Plus, Minus and the d-pad, each the game's button alone, each shown or hidden in the editor). Any of the
// ten profiles holds either (the profiles, below)
enum { KIND_OURS, KIND_EMU, KIND_COUNT };
std::atomic<int> g_kind{KIND_OURS};   // (Layout.kind, for every thread)
std::atomic<uint64_t> g_off[2];       // (Layout.off's two words: the emulator-style controls hidden in its editor, a bit each)
bool emu_ctl(int i) { return i >= C_EA && i <= C_ER3; }
std::atomic<int> g_ranged{0};     // WEAPON_* of the hunter while the layout for it applies (touch_input), else 0
std::atomic<int> g_bow_type{0};   // the game's Bow Controls: 0 X draws, 1 R draws
std::atomic<int> g_edit_set{-1};  // the editor's: which layout it shows, 0 the usual one, 1 the ranged one; -1 not open
bool ranged_layout() {
    if (g_kind.load() == KIND_EMU) return false;  // (the emulator-style layout: the same for every weapon)
    int set = g_edit_set.load();
    return set >= 0 ? set == 1 : g_ranged.load() != 0;
}
bool is_ranged(int i) { return i >= C_RFIRE && i <= C_AMMO_DOWN; }
int show_setting(int i) {  // the [Touch] Show* a control follows (the settings button has none: it is the way back to them)
    switch (i) {
    case C_ATTACK: case C_HEAVY: case C_LIGHT: case C_CORNER: return TB_ATTACKS;
    case C_DODGE: case C_RDODGE: return TB_DODGE;
    case C_RFIRE: return TB_FIRE;
    case C_RSECOND: return TB_SECOND;
    case C_RAIM: return TB_AIM;
    case C_RSPECIAL: return TB_RSPECIAL;
    case C_AMMO_UP: case C_AMMO_DOWN: return TB_AMMO;
    case C_RSHEATHE: return TB_SHEATHE;
    case C_R: return TB_GUARD;
    case C_SHEATHE: return TB_SHEATHE;
    case C_MENU: return TB_PLUS;
    case C_HMINUS: return TB_MINUS;
    case C_HDPAD: return TB_DPAD;
    case C_L: return TB_L;
    case C_ZL: return TB_ZL;
    case C_ZR: return TB_ZR;
    case C_MZL: return TB_MENU_ZL;
    case C_MZR: return TB_MENU_ZR;
    case C_MPAD: case C_ML: case C_MR: case C_MMINUS: return TB_MENU_PAD;
    case C_MAP: return TB_L3;
    case C_R3: return TB_R3;
    case C_STICK: return TB_STICK;
    case C_ITEML: case C_ITEMR: return TB_ITEM_ARROWS;
    case C_RUNLOCK: return TB_STICK_RUN;
    case C_LOCKON: return TB_LOCKON;
    case C_MAPTOG: return TB_MAP_BUTTON;
    case C_TREE: return TB_WEAPON_TREE;
    case C_ART1: case C_ART2: case C_ART3: return TB_ART_BUTTONS;
    case C_WHEEL: return TB_ITEM_WHEEL;
    default: return -1;
    }
}
bool is_combo(int i) { return i >= C_COMBO && i <= C_COMBO_END; }
// (S2) The layout in use's combined buttons, for every thread: what each presses (config_combo_mask's bits; publish_hud)
std::atomic<uint32_t> g_combo[TOUCH_COMBOS];
bool is_tab(int i) { return i == C_ML || i == C_MR || i == C_MZL || i == C_MZR; }  // (the menu pad's shoulders, as tabs)
bool is_dpad(int i) { return i == C_HDPAD || i == C_EDPAD; }
bool dpad_in_menus(void) { return config_live_touch_show(TB_DPAD_MENUS) != 0; }  // ([Touch] DpadInMenus: hit, under_mpad)
bool of_mpad(int i) { return i == C_MPAD || is_tab(i) || i == C_MMINUS; }  // (the menu pad's group)
bool mpad_shown(void);  // (a menu window drawn lately, the pad's fade not over: below, with the menu's test)
bool mpad_ready(void);  // (and it has come in enough to take a finger)
bool mpad_member(int i) {  // (which of its tabs show with the menu pad: the page pair, unless [Touch] ShowMenuLR is off;
    if (i == C_ML || i == C_MR) return config_live_touch_show(TB_MENU_LR) != 0;  // the other pair asked for only; Minus
                                                                                 // while the hunt's own is hidden)
    if (i == C_MZL || i == C_MZR) return config_live_touch_show(show_setting(i)) != 0;
    return i == C_MMINUS && !config_live_touch_show(TB_MINUS);
}
std::atomic<bool> g_menu_town;  // (the menu opened in a town: its ZL stays while the menu is open, touch_input)
std::atomic<bool> g_in_quest;   // (a hunter of a quest is there, weapon_hunter: touch_input, each update)
// (the Lock-on button: with the lock-on allowed, in a quest - not in a town, nor on the title, the intro or the character's
// making, where nothing is locked on; the MH4U port's the same)
bool lockon_here(bool menu) {
    return config_live_lock_on() && g_in_quest.load() && plat_now_ns() - g_town_ns >= 500 * 1000000ull &&
           !(menu && g_menu_town.load());
}
// (1.0.2: the minimap's button, in a quest as the Lock-on button, with ShowMapButton)
bool map_here(bool menu) {
    return config_live_touch_show(TB_MAP_BUTTON) && g_in_quest.load() && plat_now_ns() - g_town_ns >= 500 * 1000000ull &&
           !(menu && g_menu_town.load());
}
// (1.1, A13) the Hunter Arts' buttons: in a quest, a hunter's (a Prowler's Support Moves are on its item bar), outside the
// game's menus; as many as the arts' panel showed in this quest (all three while it isn't known)
std::atomic<int> g_art_rows{0};    // (touch_input: the rows the arts' panel showed lately in this quest, 0 not known)
std::atomic<bool> g_prowler_now;   // (touch_input: the player is a Prowler)
std::atomic<int> g_weapon_now{-1}; // (touch_input: the weapon in hand, the game's number, -1 none: its pictures, 1.1 A7)
// (1.2) the Hunter Arts' gauges, art 1 to 3, as the game has them (hle/weapon.c weapon_arts: touch_input), for their
// buttons' rings (art_ring): how full, the full value (0 none known), and until when one just spent shows as used
std::atomic<int> g_art_gauge[3], g_art_full[3];
std::atomic<uint64_t> g_art_used_until[3];
// (1.2) the item wheel's button: while the hunter's item bar is there (a quest, a hunter: runtime/item_wheel.h), outside
// the game's menus
bool wheel_here(bool menu) { return !menu && item_wheel_available(); }
bool dbg_arts() {  // (MHGU_TOUCH_LOG)
    static int dbg = -1;
    if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
    return dbg != 0;
}
// (1.2) A Hunter Art's state for its button (art_ring): 0 charging (fill: how full), 1 ready, 2 just spent, -1 not known
// (no gauge read: the ring's track alone); in the editor, ready
int art_state(int k, bool edit, float *fill = nullptr) {
    if (fill) *fill = 0;
    if (edit) return 1;
    if (k < 0 || k > 2) return -1;
    if (SDL_GetTicksNS() < g_art_used_until[k].load()) return 2;
    int f = g_art_full[k].load(), g = g_art_gauge[k].load();
    if (f <= 0) return -1;
    if (g >= f) return 1;
    if (fill) *fill = (float)g / (float)f;
    return 0;
}
// (1.2, the owner's design) A Hunter Art's button is off until its art is ready (charging, just spent): faded, a tap does
// nothing (control_face, art_ring). In the editor, and while no gauge is read, on
bool art_off(int k, bool edit) {
    int st = art_state(k, edit);
    return st == 0 || st == 2;
}
bool arts_here(int i, bool menu) {
    if (menu || !config_live_touch_show(TB_ART_BUTTONS) || !g_in_quest.load() || g_prowler_now.load()) return false;
    // (1.2) the arts the game's gauges show (a full value of their own): one of a style with one art, none past them
    int known = 0;
    for (int k = 0; k < 3; k++) known |= (g_art_full[k].load() > 0) << k;
    if (known) return (known >> (i - C_ART1)) & 1;
    int n = g_art_rows.load();
    return n <= 0 || i - C_ART1 < n;
}
// A control the emulator-style layout's editor can hide (Layout.off): any of its own but the settings button, the way back
// to the settings ([Touch] Show* hide the port's own layout's, in the settings: its editor has no Hide for those)
bool hideable(int i) {
    return g_kind.load() == KIND_EMU && i != C_SETTINGS &&
           (emu_ctl(i) || i == C_STICK || i == C_LOCKON || i == C_MAPTOG || i == C_TREE || is_combo(i) || is_art(i) ||
            i == C_WHEEL);
}
// The emulator-style layout: its own buttons, the stick, the settings and Lock-on buttons, the combined buttons, each but
// the settings button unless its editor hid it; in a menu of the game's nothing changes (its d-pad is always there: no
// menu pad, no layout for bows and bowguns)
bool emu_mode(int i, bool menu) {
    if (i != C_SETTINGS && (g_off[i >> 6].load() >> (i & 63) & 1)) return false;
    if (emu_ctl(i) || i == C_SETTINGS || i == C_STICK) return true;
    if (is_combo(i)) return g_combo[i - C_COMBO].load() != 0;
    if (i == C_LOCKON) return lockon_here(menu) && config_live_touch_show(TB_LOCKON);
    if (i == C_MAPTOG) return map_here(menu);
    return false;
}
// (1.0.2) the weapon tree's button: in the Smithy with a weapon shown, either layout, unless [Touch] ShowWeaponTree is
// off or the emulator-style layout's editor hid it
bool tree_here() {
    if (!weapon_tree_available() || !config_live_touch_show(TB_WEAPON_TREE)) return false;
    return g_kind.load() != KIND_EMU || !(g_off[C_TREE >> 6].load() >> (C_TREE & 63) & 1);
}
bool in_mode(int i, bool menu) {
    if (i == C_CHAT) return false;  // (the chat draws it and takes its finger: chat_port.cpp, at its place - touch_chat_place)
    if (i == C_TREE) return tree_here();
    if (is_art(i)) return arts_here(i, menu) && !(g_kind.load() == KIND_EMU && (g_off[i >> 6].load() >> (i & 63) & 1));
    if (i == C_WHEEL) return wheel_here(menu) && !(g_kind.load() == KIND_EMU && (g_off[i >> 6].load() >> (i & 63) & 1));
    if (g_kind.load() == KIND_EMU) return emu_mode(i, menu);
    if (emu_ctl(i)) return false;  // (the emulator-style layout's alone)
    // (the run button: with StickRun Off, in a hunt and in towns, either layout, never in a menu - R turns its pages;
    // what a hunt can do without is off until asked for: [Touch] Show*)
    if (i == C_RUN) return !menu && !config_live_touch_show(TB_STICK_RUN);
    if (i == C_ITEML || i == C_ITEMR) return false;  // (drawn and pressed with the item bar, where it shows: touch_draw)
    if (i == C_RUNLOCK) return false;                // (drawn and armed with the stick: control, on_lock_circle)
    if (i == C_LOCKON && !lockon_here(menu)) return false;
    if (i == C_MAPTOG) return map_here(menu);
    // a menu of the game's open: the menu pad besides, nothing else changes (Plus shows whatever ShowPlus says: the
    // game's menus use it, as the way out of the pause menu)
    if (i == C_MPAD) return menu && mpad_shown();
    if (of_mpad(i)) return menu && mpad_shown() && mpad_member(i);
    if (menu && i == C_MENU) return true;
    if (is_ranged(i) ? !ranged_layout() : ranged_layout() && (i == C_ATTACK || i == C_HEAVY || i == C_LIGHT || i == C_CORNER ||
                                                              i == C_R || i == C_DODGE || i == C_SHEATHE))
        return false;
    if (is_combo(i)) return g_combo[i - C_COMBO].load() != 0;
    // (ZL in a town, whatever the settings say: it is the way to the multiplayer menu; in a hunt it is the target button,
    // ShowZL. It stays while a menu opened in the town is open, whether the town's update runs under it or not)
    if (i == C_ZL && (plat_now_ns() - g_town_ns < 500 * 1000000ull || (menu && g_menu_town.load()))) return true;
    int show = show_setting(i);
    if (show >= 0 && !config_live_touch_show(show)) return false;
    int style = g_style.load();
    if (i == C_ATTACK) return style == STYLE_PILL;
    if (i == C_HEAVY || i == C_LIGHT) return style == STYLE_SEPARATE;
    if (i == C_CORNER) return style == STYLE_CORNER;
    if (i == C_R) return style != STYLE_CORNER;
    return true;
}
// in the layout editor: what shows in a hunt or in a menu (Plus with ShowPlus off too, and the menu pad: placed there,
// whether a menu is open or not; its tabs and Minus go with it)
bool in_editor(int i) {
    if (i == C_TREE) return config_live_touch_show(TB_WEAPON_TREE) != 0;  // (1.0.2: placed in either layout's editor)
    if (i == C_CHAT) return chat_bubble_on();  // (1.0.2: the chat's button, while Chat > Options > Chat button is on)
    if (is_art(i)) return config_live_touch_show(TB_ART_BUTTONS) != 0;  // (1.1: either layout's editor)
    if (i == C_WHEEL) return config_live_touch_show(TB_ITEM_WHEEL) != 0;  // (1.2: either layout's editor)
    if (g_kind.load() == KIND_EMU) {  // (the emulator-style layout's: the hidden ones too, faded, for its Show)
        if (emu_ctl(i) || i == C_STICK || i == C_SETTINGS) return true;
        if (i == C_ITEML || i == C_ITEMR) return config_live_touch_show(TB_ITEM_ARROWS) != 0;
        if (i == C_RUNLOCK) return config_live_touch_show(TB_STICK_RUN) != 0;
        if (i == C_LOCKON) return config_live_lock_on() && config_live_touch_show(TB_LOCKON);
        if (i == C_MAPTOG) return config_live_touch_show(TB_MAP_BUTTON) != 0;
        return is_combo(i) && g_combo[i - C_COMBO].load() != 0;
    }
    if (i == C_MPAD) return config_live_touch_show(TB_MENU_PAD);
    if (i == C_ITEML || i == C_ITEMR) return config_live_touch_show(TB_ITEM_ARROWS) != 0;
    if (i == C_RUNLOCK) return config_live_touch_show(TB_STICK_RUN) != 0;
    if (i == C_LOCKON) return config_live_lock_on() && config_live_touch_show(TB_LOCKON);  // (a town's editor too)
    if (i == C_MAPTOG) return config_live_touch_show(TB_MAP_BUTTON) != 0;
    return i < C_LAID && (in_mode(i, false) || in_mode(i, true));
}
const ImVec2 PILL_U(.766f, -.643f);  // the pill's axis on the screen (y down): up and to the right
const float PILL_HALF = 1.9f;        // its half length, in its radii
const float PILL_SEAM = .17f;        // the seam's half width (both buttons), in half lengths
const float TAB_W = 1.75f, TAB_H = .85f;  // the menu's L and R tabs: half their width and height, in their radius
const uint64_t PILL_BUTTONS[4] = {B(BTN_A), B(BTN_X), B(BTN_X) | B(BTN_A), B(BTN_R)};  // the upper half (heavy), the
                                                                 // lower (light), the seam (both); the corner's guard
// The corner band, from its left end along the bottom, round the bend, up the right edge; in its bend's radius r:
const float BAND_T = .365f;     // its half thickness
const float BAND_LEFT = 1.15f;  // the straight part along the bottom
const float BAND_UP = .96f;     // the straight part up the side
const float BAND_LEN = BAND_LEFT + PI * .5f + BAND_UP;
// where its buttons end, in parts of its length: the guard, the light attack, the seam (both attacks), the heavy attack
const float BAND_GUARD = .30f, BAND_SEAM0 = .63f, BAND_SEAM1 = .69f;
const float KNOB = .45f;             // the stick's knob, in its base's radius
// Running with the stick ([Touch] StickRun), in the stick base's radius r, as before: the thumb past RUN_ON runs (R held:
// the dash, with the weapon sheathed) and lets go under RUN_OFF. And Call of Duty Mobile's sprint lock: a small circle
// LOCK_AT above the stick (LOCK_EDGE below the screen's top at least), shown as the thumb pushes up past the rim. The thumb
// on it (within LOCK_GRAB of its middle) arms it, lit; slid out again it is only the rim's run, so passing over it does
// nothing. Lifted there, the run locks and goes on forward (the stick held full up: where the camera looks, the right
// thumb steering) until the stick or the circle is touched again, or a run can't go on (run_end). The same in the MH4U
// port's touch.cpp
const float RUN_ON = 1.6f, RUN_OFF = 1.45f, LOCK_AT = 2.4f, LOCK_R = .42f, LOCK_GRAB = .55f, LOCK_EDGE = .02f;
const float LOCK_UP = .7f;  // (the thumb's way within about 45 degrees of straight up: the circle shows)
// (fix1208) A control's R pressed while the run holds R (the stick's rim, its lock, the Run button) is a press of its own
// for the game: R lets go for RUN_R_GAP and two of the game's frames (at most RUN_R_GAP_MAX), then comes back with the
// control's. The run's R held through it was no new press: the Long Sword's Valor Sheathe slashes with R from its stance,
// which the game counts as sheathed, so a thumb past the stick's rim kept R down and R did nothing (gu-native's Discord,
// "Joystick (auto run) related bug": spamming R did nothing either). Sprinting, it is a short step of the run
const uint64_t RUN_R_GAP = 50 * 1000000ull, RUN_R_GAP_MAX = 250 * 1000000ull;
const uint64_t RUN_X_WAIT = 400 * 1000000ull;  // (X pressed: no run's R until this long after, but for X + A in a run
                                               // whose R was held this long already: touch_input)
// The lock circle's middle, for a stick at (bx, by) of radius r on a screen h high
ImVec2 lock_spot(float bx, float by, float r, float h) { return ImVec2(bx, std::max(by - LOCK_AT * r, LOCK_R * r + LOCK_EDGE * h)); }
const float CAMERA_COUNTS = 1150.0f; // mouse counts for a drag the screen's height (hle/mousecam.c: 0.08 degrees each)
const uint64_t MS = 1000000ull;

// What a control of the ranged layout presses. Out, a bowgun: A fires, X reloads, R aims (a tap the scope, held the quick
// aim), X + A crouching fire; a bow: the game's Bow Controls say which of X and R draws (held, let go it shoots) and which
// enters the aiming mode; A its melee attack, X + A its coating. Sheathed the large button brings the weapon out (X: R
// would run) and the smaller one does what A does then: gather, carve, talk. In a menu of the game's the same ones
// whatever is in hand: the shot confirms (A), the smaller one is X, aim R; crouching fire and the ammo do nothing
uint64_t ranged_buttons(int c, int drawn, bool menu = false) {
    if (menu) {
        switch (c) {
        case C_RFIRE: return B(BTN_A);
        case C_RSECOND: return B(BTN_X);
        case C_RAIM: return B(BTN_R);
        case C_RSPECIAL: case C_AMMO_UP: case C_AMMO_DOWN: return 0;
        default: return DEFS[c].buttons;
        }
    }
    bool bow = g_ranged.load() == WEAPON_BOW, type2 = g_bow_type.load() != 0, out = drawn == 1;
    switch (c) {
    case C_RFIRE: return !out ? B(BTN_X) : !bow ? B(BTN_A) : type2 ? B(BTN_R) : B(BTN_X);
    case C_RSECOND: return !out || bow ? B(BTN_A) : B(BTN_X);
    case C_RAIM: return !out || (bow && type2) ? B(BTN_X) : B(BTN_R);
    case C_RSPECIAL: return B(BTN_X) | B(BTN_A);
    default: return DEFS[c].buttons;
    }
}

// A part of the game's HUD in one arrangement (runtime/hud_parts.h): its offset from its default place (canvas units),
// its size about its middle, its opacity (1: kept for when it is offered), hidden
struct HudVals {
    float dx, dy, k, alpha;
    bool hidden;
};
const int IMAGE_NAME = 48;  // (a picture's file name, Layout.image)
const int PROFILES_N = 10;  // the layout profiles (below)
const int PROFILE_NAME = 32;  // (1.1, A10: a profile's name, Layout.name)
const int WPIC_MAX = 96;      // (1.1, A7: the pictures for a weapon a layout holds, Layout.wpic)
const int PIC_KNOB = C_COUNT; // (the stick's knob, in a weapon's pictures and by name: stick_knob)
struct WeaponPic {
    int weapon, ctl;          // the game's weapon number (hle/weapon.c weapon_class); the control (PIC_KNOB: the knob)
    char file[IMAGE_NAME];
};
struct Layout {
    float x[C_COUNT], y[C_COUNT], scale[C_COUNT];
    int style;                               // STYLE_*
    HudVals hud[HUD_PROFILES][HP_COUNT];     // (HUD_TOUCH: hud_<key> in the file; HUD_PLAIN: pc_hud_<key>)
    int kind;                                // KIND_*: layout_kind in the file (none: the port's own)
    int profile;                             // the profile it is, 1..PROFILES_N (profile in touch_layout.txt; none: 1)
    bool profile_line;                       // (the file named it: one without was made before the profiles)
    CtlBits off;                             // the emulator-style layout's controls hidden in its editor (hidden <key>)
    CtlBits hold;                            // controls that stay pressed: a tap presses, the next lets go (hold <key>)
    float fps_x, fps_y;                      // the FPS counter's middle, in the screen's width and height; < 0 its own
                                             // place, at the top (fps_counter in the file)
    float bars_x, bars_y, bars_k;            // the monster health bars' (1.0.1, [Hunting Aids] MonsterHealthBars,
                                             // runtime/hunt_overlay.cpp): their top middle, in the screen's width and
                                             // height (< 0 their own place: the top, under the game's), their size
                                             // (BARS_K_MIN..MAX) (monster_bars in the file)
    float wheel_x, wheel_y, wheel_k;         // (1.2.1) the item wheel (item_wheel_panel.h State's at_x, at_y, size): where
                                             // it opens, its middle's way across and down the game's picture (0 to 1; -1
                                             // -1 its usual place, the middle) and its size (item_wheel_place,
                                             // item_wheel_size in the file)
    char image[C_COUNT][IMAGE_NAME];         // the player's own picture on a control: a file in the profiles' images
                                             // folder (image <key> <file>); "" none. The stick's: its base. Drawn in
                                             // place of the control's whole look (pic_only)
    char knob[IMAGE_NAME];                   // the stick's knob's (image_knob <file>)
    char combo[TOUCH_COMBOS][32];            // (1.0.2, S2) its combined buttons: the game's buttons each presses together
                                             // ("A+X", config_combo_text; "" none: combo <n> <buttons>, - for none). A
                                             // file with no such line (a layout or a profile from before) takes 1.0.1.1's
                                             // [Touch] Combo1..6, the rest none; a new layout has none
    CtlBits letters;                         // (1.1, A8) controls whose picture shows their button's letters over it
                                             // (letters <key>: the pictures' window's Letters)
    char name[PROFILE_NAME];                 // (1.1, A10) the profile's name, the player's ("" none: name <text>)
    WeaponPic wpic[WPIC_MAX];                // (1.1, A7) a control's picture with one weapon in hand only, over its own
    int wpic_n;                              // (image_weapon <weapon> <key> <file>: WEAPON_CODE)
};
// (1.1, A7, A9) The weapons' short names in a picture's file name (<weapon>-<button>.png) and the layout's lines, by the
// game's weapon number (no 5; 15 a Prowler)
const char *const WEAPON_CODE[16] = {"gs", "sns", "hammer", "lance", "hbg", "", "lbg", "ls",
                                     "sa", "gl", "bow", "db", "hh", "ig", "cb", "prowler"};
int weapon_by_code(const char *c, size_t n) {
    for (int w = 0; w < 16; w++)
        if (WEAPON_CODE[w][0] && strlen(WEAPON_CODE[w]) == n && !SDL_strncasecmp(c, WEAPON_CODE[w], n)) return w;
    return -1;
}
void wpic_set(Layout &l, int weapon, int ctl, const char *file) {  // ("" takes it off)
    for (int k = 0; k < l.wpic_n; k++)
        if (l.wpic[k].weapon == weapon && l.wpic[k].ctl == ctl) {
            if (*file) snprintf(l.wpic[k].file, IMAGE_NAME, "%s", file);
            else l.wpic[k] = l.wpic[--l.wpic_n], l.wpic[l.wpic_n] = WeaponPic{};
            return;
        }
    if (*file && l.wpic_n < WPIC_MAX) {
        WeaponPic &p = l.wpic[l.wpic_n++];
        p.weapon = weapon, p.ctl = ctl;
        snprintf(p.file, IMAGE_NAME, "%s", file);
    }
}
// The layout editor's panel: its middle where the player dragged it (fractions of the screen's width from the left and
// of its height from the top; below 0 its usual place, a little above the middle) and its size (EPANEL_MIN to 100 %).
// Kept in the file however the editor closes, Save or Cancel (editor_panel in touch_layout.txt: the MH4U port's the same)
struct EditPanel {
    float x = -1.0f, y = -1.0f, k = 1.0f;
    bool operator!=(const EditPanel &o) const { return x != o.x || y != o.y || k != o.k; }
};
const float EPANEL_MIN = .6f;
// (its line in the file, save_layout's and save_panel's, under this note)
const char *const EPANEL_NOTE = "# the layout editor's panel: its middle (the screen's width from the left, its height from "
                                "the top; -1 -1 its usual place), size\n";
void epanel_line(char out[80], const EditPanel &ep) { snprintf(out, 80, "editor_panel %.4f %.4f %.2f\n", ep.x, ep.y, ep.k); }
const char *const HUD_NAME[HP_COUNT] = {"Item bar", "Hunter Arts", "Target camera", "Clock", "Health and stamina",
                                        "Sharpness and gauges", "Party", "Map"};
HudVals hud_default(void) { return {0.0f, 0.0f, 1.0f, 1.0f, false}; }
// (any part can be hidden, the item bar with the touch controls too: 1.0.2, the owner's "everything can be hidden". Up to
// 1.0.1.1 never there, since a finger picks and uses the items on it and swipes it; hidden it takes no finger, zone_rect,
// and the editor says so)
bool hud_hide_ok(int prof, int part) { (void)prof, (void)part; return true; }
// The emulator-style layout's own places for the controls both kinds have (DEFS has the port's): the stick a little
// higher, over the d-pad; the settings button between the stick and the shoulders; the Lock-on button above the diamond
const struct { int c; float x, y; } EMU_PLACES[] = {{C_STICK, .27f, .42f}, {C_SETTINGS, .065f, .50f}, {C_LOCKON, .45f, .54f}};
void def_place(int kind, int i, float *x, float *y) {
    *x = DEFS[i].x, *y = DEFS[i].y;
    if (kind == KIND_EMU)
        for (const auto &e : EMU_PLACES)
            if (e.c == i) *x = e.x, *y = e.y;
}
Layout defaults(int kind = KIND_OURS) {
    Layout l = {};
    for (int i = 0; i < C_COUNT; i++) def_place(kind, i, &l.x[i], &l.y[i]), l.scale[i] = 1.0f;  // (the pad's group: unused)
    for (auto &prof : l.hud)
        for (HudVals &v : prof) v = hud_default();
    l.kind = kind, l.profile = 1, l.fps_x = l.fps_y = -1.0f;
    l.bars_x = l.bars_y = -1.0f, l.bars_k = 1.0f;
    l.wheel_x = l.wheel_y = -1.0f, l.wheel_k = 1.0f;
    return l;
}
const float BARS_K_MIN = .5f, BARS_K_MAX = 2.0f;  // (MH4U's: half to twice the size they come with)
std::atomic<float> g_fps_x{-1.0f}, g_fps_y{-1.0f};  // (Layout.fps_x / fps_y, for the game thread: touch_fps_place)
std::atomic<float> g_bars_x{-1.0f}, g_bars_y{-1.0f}, g_bars_k{1.0f};  // (Layout.bars_*: touch_bars_place)
std::atomic<float> g_wheel_x{-1.0f}, g_wheel_y{-1.0f}, g_wheel_k{1.0f};  // (1.2.1, Layout.wheel_*: touch_item_wheel_spot)
void publish_hud(const Layout &l) {  // (to the render thread; the kind and what it hides, the FPS counter's place, to all)
    g_kind = l.kind, g_off[0] = l.off.w[0], g_off[1] = l.off.w[1], g_fps_x = l.fps_x, g_fps_y = l.fps_y;
    for (int k = 0; k < TOUCH_COMBOS; k++) g_combo[k] = config_combo_mask(l.combo[k]);  // (the combined buttons: S2)
    g_bars_x = l.bars_x, g_bars_y = l.bars_y, g_bars_k = l.bars_k;
    g_wheel_x = l.wheel_x, g_wheel_y = l.wheel_y, g_wheel_k = l.wheel_k;
    for (int p = 0; p < HUD_PROFILES; p++)
        for (int k = 0; k < HP_COUNT; k++) {
            const HudVals &v = l.hud[p][k];
            g_hud_dx[p][k] = v.dx, g_hud_dy[p][k] = v.dy, g_hud_k[p][k] = v.k, g_hud_alpha[p][k] = v.alpha;
            g_hud_hidden[p][k] = v.hidden;
        }
}
const char *LAYOUT_FILE = "touch_layout.txt";  // (the working folder: the app's, beside mhgurecomp.ini)
// A control by its key in the file (C_LAID: the laid-out ones); -1 none
int ctl_by_key(const char *key) {
    for (int i = 0; i < C_COUNT; i++)
        if (laid(i) && !strcmp(key, DEFS[i].key)) return i;
    return -1;
}
// (1.1, A6) The menu pad's tabs and Minus by their keys (their pictures, places, letters); -1 none
int member_by_key(const char *key) {
    for (int i = C_ML; i <= C_MMINUS; i++)
        if (!strcmp(key, DEFS[i].key)) return i;
    return -1;
}
bool image_ok(int i);
// (1.1, A7, A9) A control that takes a picture by its key, the stick's knob as stick_knob (PIC_KNOB); -1 none
int pic_key(const char *key) {
    if (!strcmp(key, "stick_knob")) return PIC_KNOB;
    for (int i = 0; i < C_COUNT; i++)
        if (image_ok(i) && !strcmp(key, DEFS[i].key)) return i;
    return -1;
}
const char *pic_key_name(int c) { return c == PIC_KNOB ? "stick_knob" : DEFS[c].key; }
// A file's text, whole (false: it can't be read)
bool read_text(const char *path, std::string *out) {
    out->clear();
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    char buf[1024];
    for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) out->append(buf, n);
    fclose(f);
    return true;
}

// A layout from its text (touch_layout.txt's, or a profile's: the same lines). Its kind first, whose defaults the lines
// then change; the editor's panel only where ep is given (a profile's file has none: loading one leaves it where it is)
void parse_layout(const std::string &text, Layout *l, EditPanel *ep) {
    int kind = KIND_OURS;
    for (size_t at = text.find("layout_kind "); at != std::string::npos; at = text.find("layout_kind ", at + 1))
        if (at == 0 || text[at - 1] == '\n') kind = std::clamp(atoi(text.c_str() + at + 12), 0, KIND_COUNT - 1);
    *l = defaults(kind);
    if (ep) *ep = EditPanel{};
    char key[32], name[64];
    float x, y, s, alpha;
    int hidden;
    bool combos = false;  // (a combo line: the file has its own combined buttons)
    for (size_t at = 0, end; at < text.size(); at = end + 1) {
        end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string ls = text.substr(at, end - at);
        if (!ls.empty() && ls.back() == '\r') ls.pop_back();
        const char *line = ls.c_str();
        // (the lines of 1.0's profiles with a control's key as their word: a file read by an older version skips them)
        if (sscanf(line, "%31s %63s", key, name) == 2) {
            int c = ctl_by_key(name);
            if (!strcmp(key, "hidden") && c >= 0) { l->off |= ctl_bit(c); continue; }
            if (!strcmp(key, "hold") && c >= 0) { l->hold |= ctl_bit(c); continue; }
            if (c < 0) c = member_by_key(name);  // (the menu pad's tabs and Minus: their pictures, 1.0.2 and 1.1)
            if (!strcmp(key, "letters") && c >= 0) { l->letters |= ctl_bit(c); continue; }  // (1.1, A8)
            if (!strcmp(key, "name")) {  // (name <text>: the profile's, to the line's end; 1.1, A10)
                const char *f = strstr(line, key) + strlen(key);
                while (*f == ' ' || *f == '\t') f++;
                snprintf(l->name, PROFILE_NAME, "%s", f);
                continue;
            }
            if (!strcmp(key, "image_weapon")) {  // (image_weapon <weapon> <key> <file>, the file to the line's end: 1.1, A7)
                char wk[32], ck[64];
                int at2 = 0;
                if (sscanf(line, "%*s %31s %63s %n", wk, ck, &at2) == 2 && at2 > 0) {
                    int w = weapon_by_code(wk, strlen(wk)), cc = pic_key(ck);
                    const char *f = line + at2;
                    if (w >= 0 && cc >= 0 && *f && !strchr(f, '/') && !strchr(f, '\\')) wpic_set(*l, w, cc, f);
                }
                continue;
            }
            if (!strcmp(key, "bare")) continue;  // (1.0.1's first test builds: a picture without the button's frame.
                                                 // Every picture is drawn alone now: the line is read and left out)
            if (!strcmp(key, "image") && c >= 0) {  // (image <key> <file>: the name, to the line's end)
                const char *f = strstr(line, name) + strlen(name);
                while (*f == ' ' || *f == '\t') f++;
                if (*f && !strchr(f, '/') && !strchr(f, '\\')) snprintf(l->image[c], IMAGE_NAME, "%s", f);
                continue;
            }
            if (!strcmp(key, "image_knob")) {  // (image_knob <file>: the stick's knob, 1.0.1; an older version skips it)
                const char *f = strstr(line, key) + strlen(key);
                while (*f == ' ' || *f == '\t') f++;
                if (*f && !strchr(f, '/') && !strchr(f, '\\')) snprintf(l->knob, IMAGE_NAME, "%s", f);
                continue;
            }
            // (combo <n> <buttons>: a combined button, 1.0.2. An older version skips the line: its second word is no
            // control's, and the line has too few numbers for a control's or the HUD's)
            if (!strcmp(key, "combo")) {
                int k = atoi(name) - 1;
                const char *f = strstr(line, name) + strlen(name);
                while (*f == ' ' || *f == '\t') f++;
                if (k >= 0 && k < TOUCH_COMBOS) config_combo_text(config_combo_mask(f), l->combo[k], sizeof l->combo[k]);
                combos = true;
                continue;
            }
        }
        if (sscanf(line, "%31s %f", key, &x) == 2 && !strcmp(key, "profile")) {
            if (x >= 1 && x <= PROFILES_N) l->profile = (int)x, l->profile_line = true;
            continue;
        }
        if (sscanf(line, "%31s %f %f", key, &x, &y) == 3 && !strcmp(key, "fps_counter")) {
            bool ok = x >= 0 && x <= 1 && y >= 0 && y <= 1;
            l->fps_x = ok ? x : -1.0f, l->fps_y = ok ? y : -1.0f;
            continue;
        }
        if (sscanf(line, "%31s %f %f %f", key, &x, &y, &s) == 4 && !strcmp(key, "monster_bars")) {
            bool ok = x >= 0 && x <= 1 && y >= 0 && y <= 1;
            l->bars_x = ok ? x : -1.0f, l->bars_y = ok ? y : -1.0f;
            l->bars_k = s >= BARS_K_MIN && s <= BARS_K_MAX ? s : 1.0f;
            continue;
        }
        if (sscanf(line, "%31s %f %f", key, &x, &y) == 3 && !strcmp(key, "item_wheel_place")) {  // (1.2.1; an older
            bool ok = x >= 0 && x <= 1 && y >= 0 && y <= 1;                                       // version skips it)
            l->wheel_x = ok ? x : -1.0f, l->wheel_y = ok ? y : -1.0f;
            continue;
        }
        if (sscanf(line, "%31s %f", key, &x) == 2 && !strcmp(key, "item_wheel_size")) {  // (1.2.1)
            l->wheel_k = x > 0 ? std::clamp(x, item_wheel::kSizeMin, item_wheel::kSizeMax) : 1.0f;
            continue;
        }
        // (a HUD part's line: offset, size, then opacity and hidden, which files older than them lack: hud_<key> dx dy 1
        // with the touch controls, pc_hud_<key> dx dy size without)
        int n = sscanf(line, "%31s %f %f %f %f %d", key, &x, &y, &s, &alpha, &hidden);
        if (n < 4) continue;
        for (int i = 0; i < C_COUNT; i++)
            if (laid(i) && !strcmp(key, DEFS[i].key) && x > 0 && x < 4 && y > 0 && y < 1 && s >= .4f && s <= 2.5f)
                l->x[i] = x, l->y[i] = y, l->scale[i] = s;
        for (int i = C_ML; i <= C_MMINUS; i++)  // (1.1, A6: the menu pad's tabs and Minus moved from their places by it and
            if (!strcmp(key, DEFS[i].key) && fabsf(x) < 1.5f && fabsf(y) < 1.5f && s >= .4f && s <= 2.5f)  // sized alone)
                l->x[i] = x, l->y[i] = y, l->scale[i] = s;
        for (int p = 0; p < HUD_PROFILES; p++)
            for (int k = 0; k < HP_COUNT; k++) {
                char hname[32];
                snprintf(hname, sizeof hname, "%shud_%s", p == HUD_PLAIN ? "pc_" : "", HUD_KEY[k]);
                if (strcmp(key, hname) || fabsf(x) > HUD_DX_MAX || fabsf(y) > HUD_DY_MAX || s < HUD_SIZE_MIN || s > HUD_SIZE_MAX) continue;
                HudVals &v = l->hud[p][k];
                v.dx = x, v.dy = y, v.k = s;
                v.alpha = n >= 5 && alpha >= .2f && alpha <= 1.0f ? alpha : 1.0f;
                v.hidden = n >= 6 && hidden == 1 && hud_hide_ok(p, k);
            }
        if (!strcmp(key, "attack_style") && x >= 0 && x < STYLE_COUNT) l->style = (int)x;
        bool usual = x < 0 && y < 0, placed = x >= 0 && x <= 1 && y >= 0 && y <= 1;
        if (ep && !strcmp(key, "editor_panel") && (usual || placed) && s >= EPANEL_MIN && s <= 1.0f)
            ep->x = usual ? -1.0f : x, ep->y = usual ? -1.0f : y, ep->k = s;
    }
    if (l->kind != KIND_EMU) l->off = CtlBits();  // (the port's own layout hides by the settings' Show*)
    if (!combos)  // (a layout from before 1.0.2: the combined buttons every layout had, [Touch] Combo1..6)
        for (int k = 0; k < INI_COMBOS; k++) config_combo_text(config_live_touch_combo(k), l->combo[k], sizeof l->combo[k]);
}
bool load_layout_file(const char *path, Layout *l, EditPanel *ep) {
    std::string text;
    bool ok = read_text(path, &text);
    parse_layout(ok ? text : std::string(), l, ep);
    return ok;
}
bool load_layout(Layout *l, EditPanel *ep) { return load_layout_file(LAYOUT_FILE, l, ep); }

// A layout into a file (touch_layout.txt, with the editor's panel; a profile's, without: ep null). false: it couldn't be
// written
bool save_layout_file(const char *path, const Layout &l, const EditPanel *ep) {
    FILE *f = fopen(path, "w");
    if (!f) { rt_logf("[touch] could not save %s\n", path); return false; }
    fprintf(f, "# touch controls: name, centre (screen heights from its edge and the bottom), size\n");
    for (int i = 0; i < C_COUNT; i++)
        if (laid(i)) fprintf(f, "%s %.4f %.4f %.3f\n", DEFS[i].key, l.x[i], l.y[i], l.scale[i]);
    fprintf(f, "# the menu pad's tabs and Minus: moved from their places by it (screen heights, right and up), size\n");
    for (int i = C_ML; i <= C_MMINUS; i++) fprintf(f, "%s %.4f %.4f %.3f\n", DEFS[i].key, l.x[i], l.y[i], l.scale[i]);
    fprintf(f, "# the game's HUD parts with the touch controls: name, offset from their place (the game's 1280x720 units), size, "
               "opacity, hidden\n");
    for (int k = 0; k < HP_COUNT; k++) {
        const HudVals &v = l.hud[HUD_TOUCH][k];
        fprintf(f, "hud_%s %.1f %.1f %.2f %.2f %d\n", HUD_KEY[k], v.dx, v.dy, v.k, v.alpha, (int)v.hidden);
    }
    fprintf(f, "attack_style %d 0 1\n", l.style);
    fprintf(f, "# the game's HUD parts without them (a controller, a keyboard): the same\n");
    for (int k = 0; k < HP_COUNT; k++) {
        const HudVals &v = l.hud[HUD_PLAIN][k];
        fprintf(f, "pc_hud_%s %.1f %.1f %.2f %.2f %d\n", HUD_KEY[k], v.dx, v.dy, v.k, v.alpha, (int)v.hidden);
    }
    fprintf(f, "# the layout's kind (0 the port's own, 1 emulator-style), its profile (1 to %d), the FPS counter's middle (in "
               "the screen's width and height; -1 -1 its own place)\n", PROFILES_N);
    fprintf(f, "layout_kind %d\nprofile %d\nfps_counter %.4f %.4f\n", l.kind, l.profile, l.fps_x, l.fps_y);
    fprintf(f, "# the monster health bars' top middle (in the screen's width and height; -1 -1 their own place), size\n");
    fprintf(f, "monster_bars %.4f %.4f %.2f\n", l.bars_x, l.bars_y, l.bars_k);
    fprintf(f, "# (1.2.1) the item wheel: where it opens (its middle's way across and down the game's picture, 0 to 1; -1 -1 "
               "its usual place, the middle) and its size\nitem_wheel_place %.4f %.4f\nitem_wheel_size %.2f\n", l.wheel_x,
            l.wheel_y, l.wheel_k);
    fprintf(f, "# controls hidden (emulator-style), held by a tap (hold), with the player's own picture (image <key> <file>;\n"
               "# the stick's knob: image_knob <file>)\n");
    for (int i = 0; i < C_COUNT; i++) {
        if (!laid(i)) continue;
        if (l.kind == KIND_EMU && (l.off >> i & 1)) fprintf(f, "hidden %s\n", DEFS[i].key);
        if (l.hold >> i & 1) fprintf(f, "hold %s\n", DEFS[i].key);
        if (l.image[i][0]) fprintf(f, "image %s %s\n", DEFS[i].key, l.image[i]);
    }
    if (l.knob[0]) fprintf(f, "image_knob %s\n", l.knob);
    for (int i = C_ML; i <= C_MMINUS; i++)
        if (l.image[i][0]) fprintf(f, "image %s %s\n", DEFS[i].key, l.image[i]);
    fprintf(f, "# (1.1) the buttons' letters over their pictures (letters <key>), the pictures with one weapon only\n"
               "# (image_weapon <weapon> <key> <file>), the profile's name (name <text>)\n");
    for (int i = 0; i < C_COUNT; i++)
        if ((l.letters >> i & 1) && image_ok(i)) fprintf(f, "letters %s\n", DEFS[i].key);
    for (int k = 0; k < l.wpic_n; k++)
        fprintf(f, "image_weapon %s %s %s\n", WEAPON_CODE[l.wpic[k].weapon], pic_key_name(l.wpic[k].ctl), l.wpic[k].file);
    if (l.name[0]) fprintf(f, "name %s\n", l.name);
    fprintf(f, "# the combined buttons: the game's buttons each presses together (- none)\n");
    for (int k = 0; k < TOUCH_COMBOS; k++) fprintf(f, "combo %d %s\n", k + 1, l.combo[k][0] ? l.combo[k] : "-");
    if (ep) {
        char line[80];
        epanel_line(line, *ep);
        fprintf(f, "%s%s", EPANEL_NOTE, line);
    }
    bool ok = !ferror(f);
    ok = fclose(f) == 0 && ok;
    if (!ok) rt_logf("[touch] could not save %s\n", path);
    if (ok) profile_mirror_path(path);  // (1.2: a slot's file: its copy for the other ports)
    return ok;
}
void save_layout(const Layout &l, const EditPanel &ep) {
    if (save_layout_file(LAYOUT_FILE, l, &ep)) rt_logf("[touch] layout saved (%s, profile %d)\n", LAYOUT_FILE, l.profile);
}

// The panel's line alone into the file, the rest of it as it is: Cancel keeps where the panel was put but not the
// controls' or the HUD's places, so that a player who never saved a layout still has none (a file with the panel only:
// the loader takes the defaults for the rest, a later version's new ones too)
void save_panel(const EditPanel &ep) {
    std::string was, now;
    if (FILE *f = fopen(LAYOUT_FILE, "r")) {
        char buf[512];
        for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) was.append(buf, n);
        fclose(f);
    }
    char line[80], key[32];
    epanel_line(line, ep);
    bool put = false;
    for (size_t at = 0, end; at < was.size(); at = end) {
        end = was.find('\n', at);
        end = end == std::string::npos ? was.size() : end + 1;
        std::string l = was.substr(at, end - at);
        if (sscanf(l.c_str(), "%31s", key) != 1 || strcmp(key, "editor_panel")) now += l;
        else if (!put) now += line, put = true;  // (in its place; a second one dropped)
    }
    if (!put) {  // (none yet: at the end, under its note)
        if (!now.empty() && now.back() != '\n') now += '\n';
        now += EPANEL_NOTE, now += line;
    }
    FILE *f = fopen(LAYOUT_FILE, "w");
    if (!f) { rt_logf("[touch] could not save %s\n", LAYOUT_FILE); return; }
    fputs(now.c_str(), f);
    fclose(f);
    rt_logf("[touch] layout editor: its panel saved alone (%s%s)\n", LAYOUT_FILE, was.empty() ? ", the rest the defaults" : "");
}

// ---- the layout profiles: ten numbered slots, each a whole layout of either kind (the port's own or the emulator-style
// one: the controls, the HUD's parts in both arrangements, the FPS counter's place, the buttons held by a tap, the
// pictures), after tabarong's design for MHGU (Control and HUD layout presets: numbered slots in the editor, kept in the
// save folder, an overwrite asked for twice). The same in the MH4U port's touch.cpp: names, files, texts.
// Kept as profile_01.txt .. profile_10.txt, in touch_layout.txt's lines, in the "layout profiles" folder of the save
// folder the player chose (Settings -> Save folder: they go with the saves to the player's other devices and stay when
// the app is uninstalled), else of the app's folder; the players' pictures in its images folder. touch_layout.txt stays
// the layout in use, with the profile it is ("profile <n>"); the editor's Save writes both. A touch_layout.txt from before
// the profiles (no profile line) is copied into profile 1 as it is, byte for byte, the first time
const char *const PROFILES_FOLDER = "layout profiles";
// (1.2) khorne-ports: a folder every device of the player syncs, but each device's screen is its own (a 4:3 handheld, a
// 20:9 phone, a PC): with the save folder in it, the profiles stay in the app's folder, each device's. Those that were
// in the shared folder (1.1 kept them there) are copied here once, none lost: one here already and different first goes
// to "before khorne-ports" (profiles_from_shared). The shared folder's stay as they are, for the devices still on 1.1.
bool in_khorne_ports(std::string p);
void profiles_from_shared(const std::string &from, const std::string &to);
// The profiles' folder, in the runtime's spelling; chosen: it is the save folder's (false: the app's)
std::string profiles_dir(bool *chosen = nullptr) {
    const char *c = savefolder_chosen();
    char native[1024];
    bool in_save = c && *c && plat_path_from_utf8(c, native, sizeof native);
    if (in_save && in_khorne_ports(c)) {  // (1.2: each device's own, above)
        profiles_from_shared(std::string(native) + "/" + PROFILES_FOLDER, PROFILES_FOLDER);
        in_save = false;
    }
    if (chosen) *chosen = in_save;
    return in_save ? std::string(native) + "/" + PROFILES_FOLDER : std::string(PROFILES_FOLDER);
}
std::string profile_path(int n) {
    char name[32];
    snprintf(name, sizeof name, "/profile_%02d.txt", n);
    return profiles_dir() + name;
}
std::string images_dir() { return profiles_dir() + "/images"; }
bool is_file(const std::string &p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}
bool is_folder(const std::string &p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}
bool make_folder(const std::string &p) {
    if (is_folder(p)) return true;
#ifdef _WIN32
    return _mkdir(p.c_str()) == 0 || is_folder(p);
#else
    return mkdir(p.c_str(), 0775) == 0 || is_folder(p);
#endif
}
bool write_text(const std::string &path, const std::string &text) {
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    ok = fclose(f) == 0 && ok;
    return ok;
}
bool copy_file(const std::string &from, const std::string &to) {
    std::string t;
    return read_text(from.c_str(), &t) && write_text(to, t);
}
// (1.2) the save folder is in khorne-ports (a test's khorne-ports-test too)
bool in_khorne_ports(std::string p) {
    for (char &ch : p) if (ch == '\\') ch = '/';
    p = "/" + p + "/";
    return p.find("/khorne-ports/") != std::string::npos || p.find("/khorne-ports-test/") != std::string::npos;
}
bool make_folders(const std::string &p) {
    for (size_t at = p.find('/', 1); at != std::string::npos; at = p.find('/', at + 1)) make_folder(p.substr(0, at));
    return make_folder(p);
}
// Every file of `from` (recursively) into `to`: one missing there copied; one there already and different moved first
// to the same place in `aside`
void copy_in(const std::string &from, const std::string &to, const std::string &aside, int *n) {
    DIR *d = opendir(from.c_str());
    if (!d) return;
    make_folders(to);
    while (dirent *e = readdir(d)) {
        const std::string name = e->d_name;
        if (name == "." || name == "..") continue;
        const std::string a = from + "/" + name, b = to + "/" + name;
        if (is_folder(a)) { copy_in(a, b, aside + "/" + name, n); continue; }
        std::string x, y;
        if (!read_text(a.c_str(), &x)) continue;
        if (is_file(b)) {
            if (read_text(b.c_str(), &y) && x == y) continue;
            make_folders(aside);
            rename(b.c_str(), (aside + "/" + name).c_str());
        }
        if (write_text(b, x)) (*n)++;
    }
    closedir(d);
}
void profiles_from_shared(const std::string &from, const std::string &to) {
    static bool done;
    if (done) return;
    done = true;
    if (!is_folder(from) || is_file(to + "/.from khorne-ports")) return;
    int n = 0;
    copy_in(from, to, to + "/before khorne-ports", &n);
    write_text(to + "/.from khorne-ports", from + "\n");
    rt_logf("[touch] profiles: khorne-ports keeps them on each device: %d files copied here from %s\n", n, from.c_str());
}
// What a profile holds: nothing (false), else its kind
bool profile_info(int n, int *kind) {
    std::string t;
    if (!read_text(profile_path(n).c_str(), &t)) return false;
    Layout l;
    parse_layout(t, &l, nullptr);
    *kind = l.kind;
    return true;
}
// (the start) A save folder chosen after the profiles were made in the app's folder: they go with it, the first time
// (copied: the app's stay as they were)
void profiles_adopt(void) {
    bool chosen;
    std::string dir = profiles_dir(&chosen);
    if (!chosen || is_folder(dir) || !is_folder(PROFILES_FOLDER)) return;
    if (!make_folder(dir)) { rt_logf("[touch] profiles: the save folder's %s can't be made\n", dir.c_str()); return; }
    int n = 0;
    for (int i = 1; i <= PROFILES_N; i++) {
        char name[32];
        snprintf(name, sizeof name, "/profile_%02d.txt", i);
        if (is_file(std::string(PROFILES_FOLDER) + name)) n += copy_file(std::string(PROFILES_FOLDER) + name, dir + name);
    }
    if (DIR *d = opendir((std::string(PROFILES_FOLDER) + "/images").c_str())) {
        make_folder(dir + "/images");
        while (dirent *e = readdir(d))
            if (e->d_name[0] != '.') copy_file(std::string(PROFILES_FOLDER) + "/images/" + e->d_name, dir + "/images/" + e->d_name);
        closedir(d);
    }
    rt_logf("[touch] profiles: %d copied from the app's folder into the save folder's\n", n);
}
// (the start) A touch_layout.txt made before the profiles (no profile line): copied as it is into profile 1 - into the
// first empty one where profile 1 holds another layout already (a save folder another device shares) -, and the profile
// line added at its end, the rest of it untouched. Not reachable now: the next start tries again
void profiles_migrate(Layout &l) {
    if (l.profile_line) return;
    std::string dir = profiles_dir(), text, other;
    if (!read_text(LAYOUT_FILE, &text)) return;
    if (!make_folder(dir)) { rt_logf("[touch] profiles: %s can't be made: the layout stays as it is for now\n", dir.c_str()); return; }
    int n = 1;
    if (read_text(profile_path(1).c_str(), &other) && other != text) {
        n = 0;
        for (int i = 2; i <= PROFILES_N && !n; i++)
            if (!is_file(profile_path(i))) n = i;
        if (!n) { rt_logf("[touch] profiles: all ten hold a layout: the one in use stays out of them\n"); return; }
    }
    if (!is_file(profile_path(n)) && !write_text(profile_path(n), text)) {
        rt_logf("[touch] profiles: %s can't be written\n", profile_path(n).c_str());
        return;
    }
    char line[32];
    snprintf(line, sizeof line, "%sprofile %d\n", !text.empty() && text.back() != '\n' ? "\n" : "", n);
    if (FILE *f = fopen(LAYOUT_FILE, "ab")) fputs(line, f), fclose(f);
    l.profile = n, l.profile_line = true;
    rt_logf("[touch] profiles: the layout in use copied as it is into profile %d (%s)\n", n, dir.c_str());
}

struct Geo {
    ImVec2 c;
    float r;
};
float mpad_above(void) {  // (how far the menu pad's group reaches above it: the other pair of tabs shown, higher)
    return config_live_touch_show(TB_MENU_ZL) || config_live_touch_show(TB_MENU_ZR) ? MPAD_ABOVE2 : MPAD_ABOVE;
}
// an arrow of the item bar's, or the sprint lock's circle, the player has placed (else it follows the bar, the stick)
bool arrow_placed(const Layout &l, int i) { return fabsf(l.x[i] - DEFS[i].x) > 1e-4f || fabsf(l.y[i] - DEFS[i].y) > 1e-4f; }
Geo arrow_follow(const Layout &l, int i, float w, float h);
Geo place(const Layout &l, int i, float w, float h) {
    const Def &d = DEFS[i];
    if ((i == C_ITEML || i == C_ITEMR) && !arrow_placed(l, i)) return arrow_follow(l, i, w, h);
    if (i == C_WHEEL && !arrow_placed(l, i)) {  // (1.2: not placed: left of the item bar's left arrow, wherever the bar is)
        Geo a = arrow_follow(l, C_ITEML, w, h);
        float r = d.r * l.scale[i] * h;
        return {ImVec2(std::max(r, a.c.x - a.r - r * 1.35f), a.c.y), r};
    }
    if (i == C_RUNLOCK && !arrow_placed(l, i)) {  // (not placed: above the stick, with it)
        Geo s = place(l, C_STICK, w, h);
        return {lock_spot(s.c.x, s.c.y, s.r, h), LOCK_R * s.r * l.scale[i]};
    }
    if (i == C_CORNER) {  // (c: the centre of its bend; a larger band stays against the edges)
        float r = d.r * l.scale[i] * h, in = r * (1 + BAND_T);
        return {ImVec2(w - l.x[i] * h - in, h - l.y[i] * h - in), r};
    }
    if (i == C_MPAD) {  // (its whole group on the screen: the tabs above it, Minus below)
        float k = l.scale[i], hw = MPAD_HALF_W * k * h, up = mpad_above() * k * h, down = MPAD_BELOW * k * h;
        float x = w - l.x[i] * h, y = h - l.y[i] * h;
        return {ImVec2(std::clamp(x, hw, std::max(hw, w - hw)), std::clamp(y, up, std::max(up, h - down))), d.r * k * h};
    }
    if (of_mpad(i)) {  // above the menu pad, as a controller's shoulders: the page pair left and right, the other pair
        Geo g = place(l, C_MPAD, w, h);  // above them; Minus below it, at the left. Outside its grab ring at any size
        float k = l.scale[C_MPAD];
        int n = i == C_ML ? 0 : i == C_MR ? 1 : i == C_MZL ? 2 : i == C_MZR ? 3 : 4;
        static const float ox[5] = {-MPAD_TAB_X, MPAD_TAB_X, -MPAD_TAB_X, MPAD_TAB_X, MPAD_MINUS_X},
                           oy[5] = {MPAD_TAB_Y, MPAD_TAB_Y, MPAD_TAB2_Y, MPAD_TAB2_Y, MPAD_MINUS_Y};
        // (1.1, A6: each moved from there and sized on its own in the editor: x, y its offset, right and up, in screen
        // heights; scale its own size times the pad's)
        return {ImVec2(g.c.x + ox[n] * k * h + l.x[i] * h, g.c.y - oy[n] * k * h - l.y[i] * h), d.r * k * h * l.scale[i]};
    }
    return {ImVec2(d.right ? w - l.x[i] * h : l.x[i] * h, h - l.y[i] * h), d.r * l.scale[i] * h};
}

// the d-pad's direction under a finger, from its centre: one at a time (a menu's cursor goes one way: a thumb between
// two arms pressing both makes it jump), and the one held stays until the thumb is clearly nearer another
const uint64_t DPAD_UP = B(BTN_UP), DPAD_DOWN = B(BTN_DOWN), DPAD_LEFT = B(BTN_LEFT), DPAD_RIGHT = B(BTN_RIGHT);
int dpad_part(Geo g, float x, float y, int held = 0, float on = .17f, float off = .12f) {
    float dx = x - g.c.x, dy = y - g.c.y, ax = fabsf(dx), ay = fabsf(dy);
    if (hypotf(dx, dy) < g.r * (held ? off : on)) return 0;  // (the middle: none)
    const float STICKY = 1.35f;
    bool across = held & 3 ? ax * STICKY >= ay : held & 12 ? ax >= ay * STICKY : ax >= ay;
    return across ? (dx > 0 ? 1 : 2) : (dy < 0 ? 4 : 8);  // (right, left; up, down)
}
// the menu pad's: a wider middle (a thumb resting on it presses nothing until it leans), the same arms
int mpad_part(Geo g, float x, float y, int held = 0) { return dpad_part(g, x, y, held, MPAD_ON, MPAD_OFF); }
uint64_t dpad_buttons(int part) {
    return (part & 1 ? DPAD_RIGHT : 0) | (part & 2 ? DPAD_LEFT : 0) | (part & 4 ? DPAD_UP : 0) | (part & 8 ? DPAD_DOWN : 0);
}

// A Hunter Art's row (top to bottom: the game's art 1, 2, 3): what performs it, by the player's own controls in the
// game's Options (hle/mousemenu.c game_control_type), as the game shows beside each art. Type 1 the d-pad up, right, down
// (a d-pad with that arm marked); Type 2 R + A + B (all three at once: the game takes them in a short window), ZL, ZR;
// Type 3 ZL with X, A, B ("at the same time"); Type 4 the right stick up, right, down. R Stick Controls swaps the right
// stick and the d-pad, L/R Button Controls L / R and ZL / ZR. (A tap pressed Type 1's d-pad whatever the type: with Type
// 3 it only turned the camera, #125)
const int ART_DIR[3] = {4, 1, 8};  // (dpad_part's bits: up, right, down)
struct ArtPress {
    uint64_t buttons;  // pressed together
    int stick;         // or the right stick tilted all the way that way (dpad_part's bits)
};
uint64_t lr_swapped(uint64_t b) {  // (L/R Button Controls Type 2: L <-> ZL, R <-> ZR)
    const uint64_t SHOULDERS = B(BTN_L) | B(BTN_R) | B(BTN_ZL) | B(BTN_ZR);
    return (b & ~SHOULDERS) | (b & B(BTN_L) ? B(BTN_ZL) : 0) | (b & B(BTN_ZL) ? B(BTN_L) : 0) |
           (b & B(BTN_R) ? B(BTN_ZR) : 0) | (b & B(BTN_ZR) ? B(BTN_R) : 0);
}
ArtPress art_press(int row, int type, bool rstick_swap, bool lr_swap) {
    if (row < 0 || row > 2) return {0, 0};
    if (type == 0 || type == 3) {  // (Type 1 the d-pad, Type 4 the right stick: the option swaps them)
        if ((type == 3) != rstick_swap) return {0, ART_DIR[row]};
        return {dpad_buttons(ART_DIR[row]), 0};
    }
    static const uint64_t TYPE2[3] = {B(BTN_R) | B(BTN_A) | B(BTN_B), B(BTN_ZL), B(BTN_ZR)};
    static const uint64_t TYPE3[3] = {B(BTN_ZL) | B(BTN_X), B(BTN_ZL) | B(BTN_A), B(BTN_ZL) | B(BTN_B)};
    uint64_t b = (type == 1 ? TYPE2 : TYPE3)[row];
    return {lr_swap ? lr_swapped(b) : b, 0};
}

// The band's middle line: the point s along it (0 its left end, BAND_LEN * r its top), off it by e (> 0 toward the outside)
ImVec2 band_point(Geo g, float s, float e) {
    float r = g.r, left = BAND_LEFT * r, bend = PI * .5f * r;
    if (s <= left) return ImVec2(g.c.x - left + s, g.c.y + r + e);
    if (s >= left + bend) return ImVec2(g.c.x + r + e, g.c.y - (s - left - bend));
    float an = PI * .5f - (s - left) / r;
    return ImVec2(g.c.x + cosf(an) * (r + e), g.c.y + sinf(an) * (r + e));
}
// How far a point is from the middle line, and how far along it (ends included: their round caps)
float band_distance(Geo g, float x, float y, float *along) {
    float r = g.r, left = BAND_LEFT * r, bend = PI * .5f * r, up = BAND_UP * r, px = x - g.c.x, py = y - g.c.y, s, d;
    if (px <= 0 && py >= 0) {  // (the straight part along the bottom)
        float t = std::clamp(px + left, 0.0f, left);
        s = t, d = hypotf(px + left - t, py - r);
    } else if (px >= 0 && py <= 0) {  // (the one up the side)
        float t = std::clamp(-py, 0.0f, up);
        s = left + bend + t, d = hypotf(px - r, -py - t);
    } else if (px > 0 && py > 0) {  // (the bend)
        float an = atan2f(py, px);
        s = left + (PI * .5f - an) * r, d = fabsf(hypotf(px, py) - r);
    } else {  // (inside the band's open side: the nearer end of the two straight parts)
        float a = hypotf(px + std::min(left, -px), py - r), b = hypotf(px - r, py + std::min(up, -py));
        s = a < b ? left + std::max(px, -left) : left + bend + std::min(up, -py), d = std::min(a, b);
    }
    if (along) *along = s;
    return d;
}
int band_part(Geo g, float x, float y) {  // PILL_BUTTONS' index
    float s = 0;
    band_distance(g, x, y, &s);
    s /= g.r * BAND_LEN;
    return s < BAND_GUARD ? 3 : s < BAND_SEAM0 ? 1 : s < BAND_SEAM1 ? 2 : 0;
}

float pill_distance(Geo g, float x, float y) {  // from the pill's axis
    float half = g.r * PILL_HALF, px = x - g.c.x, py = y - g.c.y;
    float t = std::clamp(px * PILL_U.x + py * PILL_U.y, -half, half);
    float qx = px - PILL_U.x * t, qy = py - PILL_U.y * t;
    return sqrtf(qx * qx + qy * qy);
}
int pill_part(Geo g, float x, float y) {  // 0 the upper half (A, heavy), 1 the lower (X, light), 2 the seam (both)
    float t = ((x - g.c.x) * PILL_U.x + (y - g.c.y) * PILL_U.y) / (g.r * PILL_HALF);
    return t > PILL_SEAM ? 0 : t < -PILL_SEAM ? 1 : 2;
}

// the point between the separate attack buttons that presses both (not when they are moved far apart)
bool separate_seam(const Layout &l, float w, float h, ImVec2 *at, float *size) {
    Geo a = place(l, C_HEAVY, w, h), b = place(l, C_LIGHT, w, h);
    float gap = hypotf(a.c.x - b.c.x, a.c.y - b.c.y) - a.r - b.r;
    if (gap > a.r * 2) return false;
    *at = ImVec2((a.c.x + b.c.x) * .5f, (a.c.y + b.c.y) * .5f);
    *size = a.r * .3f;
    return true;
}

// the control under a finger (a little larger than its art: a thumb is wider), and the attack pill's part. In a menu of
// the game's the menu pad first: a thumb within its ring is its (the tabs and the rest after), and no seam presses two
// attacks at once (no menu wants X + A); in the editor, what it shows (in_editor)
int hit(const Layout &l, float x, float y, float w, float h, int *part, float slop = 1.22f, bool stick = false,
        bool menu = false, bool editor = false) {
    bool pad_ready = !menu || editor || mpad_ready();  // (just opened: not yet)
    if (menu && !editor && pad_ready && in_mode(C_MPAD, true)) {
        Geo g = place(l, C_MPAD, w, h);
        if (hypotf(x - g.c.x, y - g.c.y) < g.r * MPAD_GRAB) {
            if (part) *part = mpad_part(g, x, y);
            return C_MPAD;
        }
    }
    int best = -1;
    float bd = 1e30f;
    for (int i = 0; i < C_COUNT; i++) {
        if (!(editor ? in_editor(i) : in_mode(i, menu)) || (i == C_STICK && !stick) || (of_mpad(i) && !pad_ready)) continue;
        if (!editor && i == C_HDPAD && in_mode(C_MPAD, menu) && !dpad_in_menus()) continue;  // (the menu pad in its place)
        Geo g = place(l, i, w, h);
        float d = i == C_ATTACK ? pill_distance(g, x, y) / (g.r * (slop - .07f))
                : i == C_CORNER ? band_distance(g, x, y, nullptr) / (g.r * BAND_T * (slop - .07f))
                : is_tab(i) ? std::max(fabsf(x - g.c.x) / (g.r * TAB_W * slop), fabsf(y - g.c.y) / (g.r * TAB_H * slop))
                                : hypotf(x - g.c.x, y - g.c.y) / (g.r * slop);
        if (d < 1 && of_mpad(i) && !editor) d *= .01f;  // (the menu pad's tabs over a button placed under them: theirs)
        if (d < 1 && d < bd) bd = d, best = i;
    }
    if (editor && in_editor(C_MPAD))  // (the editor: a tab or Minus picks itself, moved and sized on its own: 1.1, A6)
        for (int i = C_ML; i <= C_MMINUS; i++) {
            Geo g = place(l, i, w, h);
            float d = is_tab(i) ? std::max(fabsf(x - g.c.x) / (g.r * TAB_W * slop), fabsf(y - g.c.y) / (g.r * TAB_H * slop))
                                : hypotf(x - g.c.x, y - g.c.y) / (g.r * slop);
            if (mpad_member(i) && d < 1 && d < bd) bd = d, best = i;
        }
    if (best == C_ATTACK && part) {
        Geo g = place(l, C_ATTACK, w, h);
        *part = !menu ? pill_part(g, x, y) : (x - g.c.x) * PILL_U.x + (y - g.c.y) * PILL_U.y > 0 ? 0 : 1;  // (a menu: no seam)
    }
    if (best == C_CORNER && part) {
        Geo g = place(l, C_CORNER, w, h);
        *part = band_part(g, x, y);
        if (menu && *part == 2) {  // (the seam: the nearer attack)
            float s = 0;
            band_distance(g, x, y, &s);
            *part = s / (g.r * BAND_LEN) < (BAND_SEAM0 + BAND_SEAM1) * .5f ? 1 : 0;
        }
    }
    // (between the two attack buttons: both, as the pill's seam; only where they are: in the ranged layout the seam's
    // place, under the fire button in a layout where the two sit round it, pressed X + A for a tap on the shot - crouching
    // fire, no locked shot: the owner's Galaxy, 2026-11-10)
    if (part && !menu && g_style.load() == STYLE_SEPARATE && in_mode(C_LIGHT, menu) && in_mode(C_HEAVY, menu)) {
        ImVec2 at;
        float size;
        if (separate_seam(l, w, h, &at, &size) && hypotf(x - at.x, y - at.y) < size * 1.5f) best = C_LIGHT, *part = 1;
    }
    if (best >= 0 && is_dpad(best) && part) *part = dpad_part(place(l, best, w, h), x, y);
    return best;
}

// ------------------------------------------------------------------ the moved HUD parts (render thread -> others)
// Each part as the last frame that drew any drew it: how many pieces, their places on the canvas (all of them, and those
// a finger works: the item bar without its ammo list), its size, hidden; the Hunter Arts' pieces (the game's y and the
// canvas', for their rows)
struct Zones {
    int n[HP_COUNT], nt[HP_COUNT];
    float x0[HP_COUNT], y0[HP_COUNT], x1[HP_COUNT], y1[HP_COUNT];
    float tx0[HP_COUNT], ty0[HP_COUNT], tx1[HP_COUNT], ty1[HP_COUNT];
    float k[HP_COUNT];
    bool hidden[HP_COUNT];
    int na;
    float agx[64], agy[64], acy[64];
    uint64_t ns;
};
std::mutex g_zone_lock;
Zones g_zones, g_build;  // (g_build: the render thread's alone)
// Each part as last drawn this session, on the canvas: its frame (its pieces' places and HUD_PAD; the minimap: its box),
// where its default box went then (hud_box), in which arrangement and when: the editor frames a part from it, moved and
// sized as the box is since (immediately as it is dragged, and where it would be when it isn't drawn)
struct Seen {
    float r[4], e[4];
    int prof;
    uint64_t ns;
};
Seen g_seen[HP_COUNT];  // (under g_zone_lock)
bool g_build_menu;       // (render thread) a menu window of the game's in this frame
std::atomic<uint64_t> g_menu_ns;  // when one was last drawn

// The parts are gone (a menu over the hunt, a cutscene) once no frame has drawn them for three frames' time (at
// least 250 ms, at most 1.5 s: a slow frame now and then must not take them away under a finger)
std::atomic<uint64_t> g_frame_ns{16 * 1000000ull};  // the time between presented frames, smoothed
uint64_t stale_limit(void) { return std::clamp<uint64_t>(3 * g_frame_ns.load(), 250 * 1000000ull, 1500 * 1000000ull); }
// (while the game is held - the settings menu, the layout editor, playing alone: overlay.cpp - its last picture stays on
// the screen, and what it drew counts as just drawn: the editor's frames stay live)
std::atomic<uint64_t> g_held_ns;
std::atomic<uint64_t> g_part_moved_ns, g_step_ns;  // (a part of the HUD moved in the editor, the game's last step: touch_editor_step)
std::atomic<float> g_aim_pitch_deg;  // (the aim's slide up or down, degrees not yet given to the aim: touch_aim_pitch)
std::atomic<float> g_aim_yaw_deg;    // (a bow's or a bowgun's aim turned right, degrees not yet given: touch_aim_yaw)
uint64_t hud_now(void) {
    uint64_t held = g_held_ns.load();
    return held ? held : SDL_GetTicksNS();
}
bool stale(const Zones &z) { return hud_now() - z.ns > stale_limit(); }
// Menu detection: a menu of the game's is open while one of its windows is drawn (just now: within stale_limit, or with
// no frame presented since - a long update in a menu, a model loading for 300 ms on a slow phone, keeps it open), and
// while the hunter is not being played (the title, the main menu, the character creation, a cutscene: no hunt camera and
// no town walked for a few seconds - a few, so carving or a short animation in a hunt, when the camera handler does not
// run, is no menu). Then the menu pad shows; nothing else changes.
// A window on that layer that comes up by itself while the hunter is being played, a chat bubble, is no menu: the game's
// menus open at a press. Nothing shows which of the two it is: not the hunter, not the game's globals, and the hunt camera
// runs under a menu too. A real one taken for a bubble can still be answered: A and B are where they always are
std::atomic<uint64_t> g_play_ns;   // (plat_now_ns) when the hunter was last played
std::atomic<uint32_t> g_play_upd;  // (menu_updates) and in which of the game's updates
std::atomic<uint64_t> g_press_ns;  // (SDL_GetTicksNS) when a button that can open a menu was last pressed
bool g_window_open, g_window_asked;
const uint64_t PLAY_HOLD = 4000 * 1000000ull, WINDOW_PRESS = 1500 * 1000000ull, PLAY_NOW = 400 * 1000000ull;
std::atomic<int> g_frames_since_menu{1000};  // (touch_hud_frame: 0 when the frame presented had a menu window)
std::atomic<uint64_t> g_menu_gone_ns;        // (SDL ticks) when the second frame without one came (0: one since)
// ...but a window whose cursor runs is a menu, however it came: the full pouch's after a gathering (it comes as the
// gathering ends, longer than WINDOW_PRESS after the A on a mining spot), or the pause menu opened while a bubble was up.
// Taken for a bubble, they had no menu pad and their cursor could not be moved (#74, #107). Only a menu runs one (a list,
// a box, a quantity, a choice of two: hle/mousemenu.c)
// Without a window, a while without the hunter played is a menu (the title, the main menu, a talk in a town), but never
// with a hunter in a quest (weapon_hunter): a ballista's or a cannon's own aim runs no hunt camera, and four seconds on
// one made a menu of it - the stick turned into the d-pad, a drag into a cursor's steps, and nothing aimed (#169). A
// cutscene there reads no stick either way.
// A bow or a gun out in a quest: its aims and the scope draw on that layer, and what they draw outlasts them (the action
// stays 0001:046 after an aim or the scope, with the hunt camera back, which weapon_aiming no longer counts since #177),
// while the lock-on's target button (ZL) is pressed all the time. There only Plus or Minus (the pause menu, the map) make
// a window a menu, and a cursor running one only after them: a heavy bowgun's hunt went to the menu layout, its shot
// taken by the menu pad, no locked shot, no item bar arrows, no crouching fire
// A dialog of the game's - the talk window shown (a person's lines and their yes / no), the message window waiting for a
// button - is a menu too, whatever is drawn (hle/mousemenu.c menu_dialog_age): the talk window sits where the chat's log
// does, which is no menu window here, so a talk's yes / no in a quest (the Transpurrter's "cancel the delivery?") had no
// menu pad and its cursor could not move (#210). A town's "choose a destination" is no dialog: town_cursor_menu below
std::atomic<uint64_t> g_menu_press_ns;  // (SDL_GetTicksNS) when Plus or Minus was last pressed
// A town's screen that only a cursor of the game's runs, with no window the HUD's layers tell: the world map (X) and the
// "Choose a destination" list that follows it, in the village or in the hunter's house (#163, #216). The hunt's controls
// stayed there with no menu pad, the stick walked nobody and moved no cursor, so only the highlighted place could be
// taken. In a town no Hunter Art comes of the d-pad, and no cursor runs but a menu's (RG406V, Bherna and its house: none
// while walking about, one in every update with the map or the list up)
std::atomic<int> g_frames_since_advice{1000};  // (fix1208, touch_hud_frame: 0 when the frame had the hidden advice's guide)
// The training's advice hidden with X, the hunter held (its guide's Toggle Display row without Close, no menu window), in
// a Village training quest (30000-39999: hle/villagehub.c's groups; hle/presence.c g_place_quest), the only place it is
bool advice_hidden() {
    const uint32_t q = g_place_quest;
    return g_frames_since_advice.load() <= 3 && q >= 30000 && q < 40000;
}
bool town_cursor_menu(bool quest) {
    return !quest && menu_cursor_age() <= 1 && plat_now_ns() - g_town_ns < 500 * 1000000ull;
}
bool game_menu(uint32_t hunter) {
    {
        static bool was;  // (MHGU_TOUCH_LOG: as it changes)
        static int dbg = -1;
        if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
        bool dialog = menu_dialog_age() <= 2;
        if (dialog != was && dbg)
            rt_logf("[touch] a dialog of the game's %s (frame %llu)\n", dialog ? "up: a menu" : "gone", (unsigned long long)g_present_count);
        was = dialog;
        if (dialog) return true;
    }
    {
        static bool was;  // (MHGU_TOUCH_LOG: as it changes)
        static int dbg = -1;
        if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
        bool town = town_cursor_menu(hunter != 0);
        if (town != was && dbg)
            rt_logf("[touch] a town's cursor with no window %s (frame %llu)\n", town ? "runs: a menu" : "stopped", (unsigned long long)g_present_count);
        was = town;
        if (town) return true;
    }
    uint64_t m = g_menu_ns.load(), p = g_play_ns.load(), now = plat_now_ns(), ticks = SDL_GetTicksNS();
    if (m && (ticks - m < stale_limit() || g_frames_since_menu.load() < 3)) {
        bool gun = hunter && weapon_ranged(hunter) && weapon_drawn() == 1;
        bool pressed = ticks - (gun ? g_menu_press_ns.load() : g_press_ns.load()) < WINDOW_PRESS;
        if (!g_window_open) g_window_asked = !p || now - p > PLAY_NOW || pressed;
        if (!g_window_asked && menu_cursor_age() <= 1 && (!gun || pressed)) {
            g_window_asked = true;
            static int dbg = -1;
            if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
            if (dbg) rt_logf("[touch] a window that came by itself runs a menu's cursor: a menu\n");
        }
        g_window_open = true;
        if (g_window_asked) return true;
    } else {
        g_window_open = false;
    }
    return (!p || now - p > PLAY_HOLD) && !hunter;
}
// A bow or a gun aimed in a way weapon_aiming doesn't know (a style's aim): the weapon out, its own camera up (the hunt
// camera's handler stopped) and the player's A, R or X down just now (touch_lock_shot, every input's buttons). Not a
// cutscene, a carve or a window that comes with the weapon out: the hunt camera stops there too, without those (#177)
std::atomic<uint64_t> g_ranged_press_ns;  // (plat_now_ns: the last update with A, R or X down and a bow or a gun out)
bool ranged_aim(uint32_t hunter) {
    uint64_t p = g_ranged_press_ns.load();
    return p && plat_now_ns() - p < 1500 * 1000000ull && weapon_ranged(hunter) && weapon_drawn() == 1 && !mousecam_hunt_camera();
}
// (a bow drawn or a gun aimed has a camera of its own: the hunt camera's handler doesn't run then)
void play_seen(uint32_t hunter) {  // (the SDL main thread, each input update)
    uint64_t now = plat_now_ns(), town = g_town_ns;
    if (mousecam_active() || (town && now - town < 400 * 1000000ull) || weapon_moving(hunter) || weapon_aiming(hunter) ||
        ranged_aim(hunter))
        g_play_ns = now, g_play_upd = menu_updates();
}
// The hunter is being played just now: the hunt camera, a town walked (both run under the game's menus too: the pause
// menu, the pouch, a town's item box), the weapon. Not: the title, the main menu, a cutscene, a talk. (Within PLAY_NOW,
// or within the game's last three updates for up to 2 s: a long update, a stall, is no time without the hunter)
bool playable(void) {
    uint64_t p = g_play_ns.load(), t = plat_now_ns() - p;
    return p && (t < PLAY_NOW || (t < 2000 * 1000000ull && menu_updates() - g_play_upd.load() < 3));
}
// The menu pad's presses are the d-pad's - in the field a Hunter Art. They are the menu's alone (input_stage_menu_only):
// the game's thread gives them to the game as the d-pad only while a menu takes input - a cursor of its (a list, a box, a
// quantity, a choice of two) ran in the game's last update (counted, not timed: a long update in a menu keeps it;
// hle/mousemenu.c menu_cursor_age), or the hunter isn't played (the title, a talk: no Art can come of it) - and otherwise
// writes them into the menu's half of the game's pad alone, which the hunter never reads (hle/mousemenu.c pad_update): a
// hunt's menu closing still draws its windows for 100 ms and more, running no cursor, and the hunter may be played again
// by then. Up to 0.1.9.2 the pad pressed nothing then, and the menus that run none of those cursors took nothing from it:
// the Options' value being changed (its row's arrows), a talk's yes / no in a quest (#210, #215: players stuck there)
// The pad comes in as the menu opens (MPAD_IN) and goes as its windows go: from the later of the second frame without
// one and the last frame with one and MPAD_HOLD (a submenu's first frames without a window: measured one frame, 30 ms),
// in MPAD_OUT; gone within 180 ms of the last window (a frame's time to draw it included), not when the menu mode ends
// (stale_limit, 250 ms and more). It stays while a menu's cursor runs, windows or not (a model shown alone)
const uint64_t MPAD_IN = 120 * 1000000ull, MPAD_HOLD = 90 * 1000000ull, MPAD_OUT = 80 * 1000000ull;
// Not on the title, the main menu, the character's choice and making (the front end: its backdrop drawn just now): their
// lists lie across the middle of the screen, under it, and nobody walks there - the stick moves their cursor (with the
// stick hidden, ShowStick Off, the pad shows there too: nothing else on the screen would move it)
std::atomic<int> g_frames_since_front{1000};  // (touch_hud_frame: 0 when the frame presented had the front end's backdrop)
// A model shown in a window of the game's (the smithy's weapon, the item box's hunter: touch_hud_preview), which the game
// turns with the sticks, as frames presented since the last one that drew it
std::atomic<int> g_frames_since_preview{1000};
float mpad_fade(uint64_t ticks) {  // (1 while a menu window shows, down to 0 after it is gone)
    if (!config_live_touch_show(TB_MENU_PAD)) return 0.0f;
    if (g_frames_since_front.load() <= 2 && config_live_touch_show(TB_STICK)) return 0.0f;
    if (menu_dialog_age() <= 2 || town_cursor_menu(g_in_quest.load())) return 1.0f;  // (a dialog, a town's map: game_menu)
    uint64_t m = g_menu_ns.load();
    if (!m) return 0.0f;
    if (g_frames_since_menu.load() <= 1 || menu_cursor_age() <= 1) return 1.0f;
    uint64_t start = std::max(g_menu_gone_ns.load(), m + MPAD_HOLD);
    if (ticks <= start) return 1.0f;
    return std::max(0.0f, 1.0f - (float)(ticks - start) / (float)MPAD_OUT);
}
bool mpad_shown(void) { return mpad_fade(SDL_GetTicksNS()) > 0.0f; }
// A finger takes the pad once it has come in a little (MPAD_TAKE after the menu opened): not one that landed there as it
// opened, when nothing showed yet
const uint64_t MPAD_TAKE = 30 * 1000000ull;
std::atomic<uint64_t> g_menu_on_ns;  // (SDL ticks: s.menu_on_ns, for hit)
bool mpad_ready(void) { return SDL_GetTicksNS() - g_menu_on_ns.load() >= MPAD_TAKE; }

// The game's picture in the window: as wide as it fits in its own shape (g_render_aspect), centred (device.c
// backend_present), with bars when the shapes differ; the HUD's 1280x720 canvas covers the picture
struct Pic {
    float x0, y0, w, h;
};
Pic picture(float w, float h) {
    float a = g_render_aspect > 0 ? g_render_aspect : w / h, pw = w, ph = w / a;
    if (ph > h) ph = h, pw = h * a;
    return {(w - pw) * .5f, (h - ph) * .5f, pw, ph};
}

struct Rect {
    float x0, y0, x1, y1;
    bool ok;
    bool in(float x, float y) const { return ok && x >= x0 && x <= x1 && y >= y0 && y <= y1; }
};
// A part where it was drawn last, in display pixels: its pieces' places and how far its art reaches past them (HUD_PAD,
// sized with it), a little more for a finger. For a finger (touch), the pieces a finger works and not while hidden; for
// a frame, all of them
Rect zone_rect(const Zones &z, int k, float w, float h, bool touch = true) {
    Rect r = {1e30f, 1e30f, -1e30f, -1e30f, false};
    if (!(touch ? z.nt[k] : z.n[k]) || stale(z) || (touch && z.hidden[k])) return r;
    if (touch) r.x0 = z.tx0[k], r.y0 = z.ty0[k], r.x1 = z.tx1[k], r.y1 = z.ty1[k];
    else r.x0 = z.x0[k], r.y0 = z.y0[k], r.x1 = z.x1[k], r.y1 = z.y1[k];
    float s = hud_squeeze(), m = z.k[k];  // (a part sized: its art reaches as much farther)
    Pic p = picture(w, h);
    r.x0 = p.x0 + (r.x0 - (HUD_PAD[k][0] * m + HUD_SLOP) * s) * p.w / 1280.0f, r.x1 = p.x0 + (r.x1 + (HUD_PAD[k][2] * m + HUD_SLOP) * s) * p.w / 1280.0f;
    r.y0 = p.y0 + (r.y0 - HUD_PAD[k][1] * m - HUD_SLOP) * p.h / 720.0f, r.y1 = p.y0 + (r.y1 + HUD_PAD[k][3] * m + HUD_SLOP) * p.h / 720.0f;
    r.ok = true;
    return r;
}
// The Hunter Arts' rows, top to bottom (the game's art 1, 2, 3): screen y ranges. A row is told by its art's name, the
// piece at x 746 on the row's y (or its button at 726, 15 lower): one for each art equipped, an empty slot's being below
// the canvas (one art: rows at 681, 731, 781). Each of the part's pieces goes with the row nearest it by the game's y,
// and two rows meet halfway between their buttons, the middle of the art's plate (with the HUD at 100 and 150 %, PC).
// Until 1.0.1 the pieces were grouped by gaps of more than 22 in y, and a
// ready art's glow, 17 above its row (a hudtrace on the PC: 842, 664 over a row at 681), closed the gap to the row above:
// a tap on the second of three arts (Striker) performed the first, the frame round both (gu-native #231). With neither
// piece (a screen of the game's this doesn't know), by those gaps as before
const float ART_NAME_X = 746.0f, ART_BUTTON_X = 726.0f, ART_BUTTON_DY = 15.0f;
int arts_rows(const Zones &z, float w, float h, float rows[3][2]) {
    int k = HP_ARTS, n = z.na, nr = 0;
    if (!n || !z.nt[k] || stale(z)) return 0;
    float ry[3], lo[3], hi[3], mid[3];
    for (int pass = 0; pass < 2 && !nr; pass++) {  // (the names; else the buttons)
        float ax = pass ? ART_BUTTON_X : ART_NAME_X, dy = pass ? ART_BUTTON_DY : 0.0f;
        for (int i = 0; i < n; i++) {
            if (fabsf(z.agx[i] - ax) > 1.5f) continue;
            float y = z.agy[i] - dy;
            bool seen = false;
            for (int r = 0; r < nr; r++) seen |= fabsf(ry[r] - y) < 8.0f;
            if (!seen && nr < 3) ry[nr++] = y;
        }
    }
    if (nr) {
        std::sort(ry, ry + nr);
        for (int r = 0; r < nr; r++) lo[r] = 1e30f, hi[r] = -1e30f, mid[r] = -1e30f;
        for (int i = 0; i < n; i++) {
            int r = 0;
            for (int j = 1; j < nr; j++)
                if (fabsf(z.agy[i] - ry[j]) < fabsf(z.agy[i] - ry[r])) r = j;
            if (fabsf(z.agy[i] - ry[r]) > 40.0f) continue;  // (near no row)
            lo[r] = std::min(lo[r], z.acy[i]), hi[r] = std::max(hi[r], z.acy[i]);
            if (fabsf(z.agx[i] - ART_BUTTON_X) <= 1.5f) mid[r] = z.acy[i];
        }
        for (int r = 0; r < nr; r++)
            if (mid[r] < -1e29f) mid[r] = (lo[r] + hi[r]) * .5f;  // (no button drawn: its pieces' middle)
    } else {
        int idx[64];
        for (int i = 0; i < n; i++) idx[i] = i;
        std::sort(idx, idx + n, [&](int a, int b) { return z.agy[a] < z.agy[b]; });
        float last = -1e9f;
        for (int j = 0; j < n; j++) {
            int i = idx[j];
            if (z.agy[i] - last > 22.0f) {
                if (nr == 3) break;
                lo[nr] = hi[nr] = z.acy[i], nr++;
            }
            lo[nr - 1] = std::min(lo[nr - 1], z.acy[i]), hi[nr - 1] = std::max(hi[nr - 1], z.acy[i]);
            last = z.agy[i];
        }
        for (int r = 0; r < nr; r++) mid[r] = (lo[r] + hi[r]) * .5f;
    }
    Pic p = picture(w, h);
    float m = z.k[k];
    for (int r = 0; r < nr; r++) {
        float top = lo[r] - HUD_PAD[k][1] * m - 4, bottom = hi[r] + HUD_PAD[k][3] * m + 4;
        if (r > 0) top = (mid[r - 1] + mid[r]) * .5f;  // (the rows meet halfway)
        if (r + 1 < nr) bottom = (mid[r] + mid[r + 1]) * .5f;
        rows[r][0] = p.y0 + top * p.h / 720.0f, rows[r][1] = p.y0 + bottom * p.h / 720.0f;
    }
    return nr;
}
int art_row_at(const Zones &z, float w, float h, float y) {  // (the row under a finger at y, or the nearest one; -1 none)
    float rows[3][2];
    int nr = arts_rows(z, w, h, rows), row = -1;
    float best = 1e30f;
    for (int i = 0; i < nr; i++) {
        float d = y < rows[i][0] ? rows[i][0] - y : y > rows[i][1] ? y - rows[i][1] : 0;
        if (d < best) best = d, row = i;
    }
    return row;
}
Zones zones(void) {
    std::lock_guard<std::mutex> l(g_zone_lock);
    return g_zones;
}
// A part's frame in the editor, in display pixels, a little larger than its art: where it is drawn now (live), or where
// it would be (as last drawn, moved and sized as its box is since; never drawn this session: its box placed). With at:
// where it would be with those values (the factory's: the editor's warnings)
Rect part_frame(int k, int prof, float w, float h, bool *live, const float *at = nullptr) {
    Seen sn;
    {
        std::lock_guard<std::mutex> l(g_zone_lock);
        sn = g_seen[k];
    }
    float e[4], r[4];
    if (at) hud_box_with(k, prof, g_hud_arts_top, at[0], at[1], at[2], e);
    else hud_box(k, prof, g_hud_arts_top, e);
    memcpy(r, e, sizeof r);
    bool same = sn.ns && sn.prof == prof;
    if (same && !HUD_FRAME_BOX(k)) {
        float kx = (e[2] - e[0]) / std::max(.001f, sn.e[2] - sn.e[0]), ky = (e[3] - e[1]) / std::max(.001f, sn.e[3] - sn.e[1]);
        r[0] = e[0] + (sn.r[0] - sn.e[0]) * kx, r[2] = e[0] + (sn.r[2] - sn.e[0]) * kx;
        r[1] = e[1] + (sn.r[1] - sn.e[1]) * ky, r[3] = e[1] + (sn.r[3] - sn.e[1]) * ky;
    }
    *live = same && hud_now() - sn.ns <= stale_limit();
    float s = hud_squeeze();
    Pic p = picture(w, h);
    return {p.x0 + (r[0] - HUD_SLOP * s) * p.w / 1280.0f, p.y0 + (r[1] - HUD_SLOP) * p.h / 720.0f,
            p.x0 + (r[2] + HUD_SLOP * s) * p.w / 1280.0f, p.y0 + (r[3] + HUD_SLOP) * p.h / 720.0f, true};
}
bool target_seen(void) {  // (the target camera's icon was drawn just now: the lock-on's padlock goes by it)
    std::lock_guard<std::mutex> l(g_zone_lock);
    return g_zones.nt[HP_TARGET] && !stale(g_zones);
}

// ------------------------------------------------------------------ fingers (host main thread)
enum Kind { F_NONE, F_BUTTON, F_STICK, F_CAMERA, F_MENU, F_ITEM, F_ARTS, F_EDIT, F_CHAT };  // (F_CHAT: the chat button's)
struct Finger {
    SDL_FingerID id;
    Kind kind;
    int ctl, part;       // the control (F_BUTTON, F_EDIT), the pill's part
    float x, y, x0, y0;  // pixels: now, where it landed
    uint64_t t0;
    float swipe, swipe_y;  // the item bar, a menu's cursor: pixels swiped since the last step
    bool moved, done;
    uint64_t repeat_ns;    // an ammo arrow held: its next step then
    uint64_t btn;          // a control of the ranged layout: what it pressed when it landed (the weapon may go out under it)
    int sent;              // the menu pad's: the direction it presses now (dpad_part's; a tab, Minus: 1 pressed), which
                           // follows part
    uint64_t keep;         // a thumb slid from a button onto another ([Touch] SlideBoth; GuardSlide: Guard onto the
                           // attacks): the first one's kept with it
    bool on_bar;           // ...or one on Guard slid onto the item bar: R + Y while it is there
    int home;              // the control it landed on (a slide back onto it: that one alone again)...
    uint64_t home_keep;    // ...and what it pressed there as it slid off it ([Touch] SlideBoth: kept with the next ones)
    bool hold_ok;          // it landed where no control is, the only finger: held still, it hides or shows the controls
                           // ([Touch] HoldToHide, touch_input); moved or joined by another finger, no longer
    bool cam_off;          // ...on the screen's left half with [Touch] CameraRightHalf (1.0.2): its drag turns nothing
};
struct Pulse {
    uint64_t buttons, from, until;  // (held from .. until: a sequence starts some later)
    bool menu;                      // the menu's (the menu pad's, a drag's step): dropped as the menu closes...
    bool fresh;                     // ...its first update not yet come (logged)
    bool checked;
    int ctl, part;                  // a tap of the menu pad's group: which one, its direction (-1: no such tap)
};
const int IMG_MAX = 60;  // (the pictures the editor's window lists)
struct ImgName { char n[IMAGE_NAME]; };
struct State {
    Finger f[10];
    uint64_t bow_leave, bow_leave_until;  // a bow's aim held and let go: its button pressed again to leave the aiming
                                          // mode once the hunter is in it (touch_input), until then at most
    bool stick_on;
    float bx, by, kx, ky;    // the stick's base and knob, pixels
    float cam_dx, cam_dy;    // pixels dragged since the last touch_input
    uint64_t held;           // buttons held by fingers
    uint64_t tapped;         // and those held at any moment since the game last read them (touch_input): a quick tap
                             // between two reads still reaches the game, as mashing to break free of a grab needs (#150)
    uint64_t last_ns;        // the last touch
    uint64_t cam_ns;         // the last camera drag
    uint64_t step_ns;        // when a drag may move a menu's cursor again
    Pulse pulse[6];
    bool run;                // running: R held (the stick's locked run, or the Run button held)
    bool run_lock;           // the stick's run locked ([Touch] StickRun): the thumb lifted on the lock circle, the
    bool run_free;           // stick stays pushed full forward (both: a lock is only ever a lifted thumb's)
    bool run_armed;          // the thumb landed, or came back inside the rim since the last lock ended (it may lock)
    bool run_over;           // the thumb on the lock circle, past the rim, a lock possible: lifted there it locks (lit)
    bool run_can;            // a lock could start now (StickRun, sheathed, no menu, the hunter played: the circle shows)
    // (v12) A locked run a menu cut - one of the game's the player opened (START, a list...: within RESUME_INPUT of a press
    // or a finger of theirs), or the port's settings: it goes on as the menu closes, the player's own close too, once the
    // hunter is played again where the run was (in a quest or a town as it was, the weapon away, the stick untouched;
    // RESUME_SETTLE of it, within RESUME_WAIT of the close). Never after a window the game opened by itself (the quest's
    // end, a cutscene's), nor once a cutscene, a cart or a zone's loading took the hunter (resume_run_step). The MHXX, MH4U
    // and MH3U ports' the same
    bool resume_run;
    bool resume_quest;       // the run was in a quest (a hunter of the quest's lately), not in a town
    bool resume_port;        // cut by the port's settings (no press is asked of their close)
    uint64_t resume_close_ns, resume_play_ns;  // the menu closed then (0: still open); the hunter played since then
    uint64_t input_ns;       // the player's last press or finger, anywhere (a control, a controller, a key)
    bool rim;                // the thumb past the rim runs (RUN_ON, down to RUN_OFF)
    uint64_t run_x_until;    // an attack that draws the weapon (X) was pressed: no run's R until then (#151)
    uint64_t run_t0;         // when the run's R began (held since: a sprint going on, which X + A doesn't stop)
    bool r_own;              // (fix1208) a control's R in the last update (the run's apart)
    uint64_t r_gap_until;    // (fix1208) a control's R came while the run held R: no R at all until then and two of the
    uint64_t r_gap_frame;    // game's frames after r_gap_frame (g_present_count), RUN_R_GAP_MAX at most (r_gap_max),
    uint64_t r_gap_max;      // so that it comes to the game anew; a tap let go meanwhile is owed (r_gap_owed): given
    bool r_gap_owed;         // as the gap ends, if neither the run nor a control holds R then
    bool advice_a;           // (fix1208) A in the last update (touch_input: the training's hidden advice)
    uint64_t advice_seq;     // (fix1208) X then A sent for it: the fingers' own A left out until then
    uint64_t advice_stick;   // (fix1208) when the stick may show it again
    float fx, fy;            // the stick's thumb where it is (the knob stops at the rim)
    bool lock;               // the lock-on is on (hle/mousecam.c turns the hunt camera to the monster)
    uint64_t hunt_ns;        // when the hunt camera last ran (away 10 s: the lock-on goes off)
    uint64_t item_flash, art_flash;
    bool bar_open;           // a long press on the item bar holds it open (hle/itembar.c itembar_hold)...
    SDL_FingerID bar_finger; // ...that finger's
    int item_dir, art_row;
    int drawn;               // weapon_drawn, at the last touch_input
    int weapon;              // WEAPON_* in hand, whatever the layout, at the last touch_input (the lock-on's)
    int stick_part;          // where the hunter isn't played, in a menu: the direction the stick is pressing (dpad_part)
    bool stick_menu_ok;      // ...which it may: the thumb landed or came back to the middle since the hunter was played
    bool stick_cursor;       // a town's menu where the hunter doesn't walk: the stick moves the cursor there too
    uint64_t stuck_ns;       // ...found by the stick tilted since then and the player's place not changed (0: not tilted)
    float stuck_x, stuck_z;
    int stuck_heading;       // ...and its heading then (player_heading)
    bool turns;              // a town's menu where the stick tilted turns the hunter in place: the game's stick there
    uint64_t pad_held;       // the menu pad's buttons down (its fingers' sent)
    uint64_t menu_on_ns;     // when the menu opened (the pad comes in)
    int lit_ctl, lit_part;   // a quick tap of the menu pad's group pressing now (lit until lit_until)
    uint64_t lit_until;
    uint64_t ammo_ready, ammo_hold;  // the next press of the ammo may start then; L held for it until then
    uint64_t assist_until, assist_fire;  // a locked shot: R held so far (the aim), A until then
    uint64_t assist_t0;                  // (when its R began: it waits for the aim from then)
    uint64_t combo_t0;                   // (its press of A, held back for the game's two-button window: 0 none)
    uint64_t keep_r;                     // (it ended by B, X or Y: its R kept down until then, so it is no tap: the scope)
    uint64_t keep_buttons, replay_until; // (...those B, X, Y, held back meanwhile and pressed for the game until then)
    bool assist_wait, fired;             // it waits for the aim; the fire button was down
    bool assist_off;                     // a dodge, a reload or a sheathe pressed since the fire button: no aim until it is up
    bool still_wait;                     // the aim waited for is a shot's standing still: 0.1.8's (touch_lock_shot)
    uint64_t still_until;                // (a shot standing still: the hunter turned to the monster until then, hle/mousecam.c)
    uint64_t help_r0;                    // (the help's R pressed since then: never let go as a tap, touch_lock_shot)
    uint64_t menu_seen_ns;               // (a window taken for a menu in a hunt since then: MENU_SETTLE)
    uint64_t shot_others, others_ns;     // (B, X, Y at the last locked-shot update: their presses; the last one's time)
    int drawn_known, weapon_known;       // the last weapon_drawn that was known (0 / 1), the last weapon in hand...
    uint64_t hunter_ns;                  // ...and when the hunter was last found (SDL ticks)
    bool prowler;                        // the player is a Prowler (its item bar: Support Moves), at the last touch_input
    int rs_dir;                          // a Hunter Art on the right stick (Type 4): its direction (dpad_part's bits)...
    uint64_t rs_until;                   // ...tilted until then (touch_right_stick)
    bool preview;                        // a model in a menu of the game's turns with the sticks: they are the game's there
    float w, h;              // the screen, pixels
    Layout layout, saved;
    Layout base;  // (an editor: its layout as it was last loaded, saved or made new - what differs is not saved yet)
    bool loaded, touched, auto_wait;
    float smooth_x, smooth_y;  // a drag's turn not given to the camera yet, counts ([Touch] CameraSmoothing: touch_input)
    uint64_t smooth_ns;        // ...and the pass that gave the last of it
    bool pad_hidden;         // (1.0.2, T10) the controls hidden by a controller ([Touch] Controls Auto, one connected)...
    int pad_taps;            // ...the taps on the game since then, a few seconds apart at most, and the notice said once
    uint64_t pad_tap_ns;
    bool pad_said;
    bool user_hidden;        // the controls hidden by a long press where no control is ([Touch] HoldToHide), until another
    uint64_t hint_until;     // ...the line that says how to show them again, until then (the first time in a session)
    bool hint_said, hint_first;  // (the first time in a session: the line also says where to turn it off)
    bool menu;  // a menu of the game's is open (game_menu, at the last touch_input)  // (auto_wait: a desktop's Auto, waiting for the first finger)
    bool edit, edit_request;  // the layout editor
    int edit_prof;            // ...the HUD it shows and edits (HUD_*: the switch)
    int sel;
    bool pinch;
    float pinch_d0, pinch_s0;
    EditPanel epanel, epanel_open;  // the editor's panel: where it is and how big, and as the editor opened
    int rep_btn;                    // ...its - or + that sized it last (-1 none), when, and where it was then
    uint64_t rep_ns;
    Rect rep_at;
    // the buttons held by a tap (Layout.hold): those down now, a bit each, and what each presses (as its tap had it)
    CtlBits latched;
    uint64_t latch_btn[C_COUNT];
    int open_slot;                  // the profile in use as the editor opened (Layout.profile: the one it edits)
    // the profiles' window over the editor (its Profile button): the slot picked, an action asked to be tapped again
    // (PA_*, -1 none), the window's button held down (lit), what each slot holds, the line that says what happened
    bool prof_open;
    int prof_pick, prof_arm, prof_btn;
    bool prof_used[PROFILES_N];
    int prof_kind[PROFILES_N];
    char prof_say[200];
    // the pictures' window (its Image button): the files of the images folder, the page shown, its button held down
    bool img_open, img_knob;  // (img_knob: the stick's window picks its knob's picture, not its base's)
    bool img_minus;           // (the menu pad's window picks its Minus's picture, not the pad's: 1.0.2)
    bool sel_knob, sel_minus;  // (the editor's pick was a tap on the stick's knob, on the menu pad's Minus: 1.0.2)
    int img_n, img_page, img_btn;
    ImgName img_names[IMG_MAX];
    uint64_t img_scan_ns;
    char note[200];                 // a line under the editor's panel until note_until (a profile's action)
    uint64_t note_until;
#ifndef __ANDROID__
    // The HUD editor: open, asked for; the panel's button held down, the part being dragged (HP_*; -1 none); the
    // pointer (window pixels); the drag's start: the pointer, the part's offset and its frame; the finger that is the
    // pointer on a touch screen, and one it let go of (the editor closed or the port's menu came over it while it was
    // down: the rest of it is nobody's, and no touch for the touch controls)
    bool hud_edit, hud_request;
    int hud_btn, hud_drag;
    float hud_px, hud_py, hud_x0, hud_y0, hud_ox, hud_oy;
    Rect hud_fr;
    bool hud_fingered, hud_lifting;
    SDL_FingerID hud_finger, hud_lift;
#endif
};
std::mutex g_lock;
State g_s;
void map_toggle(State &s) {
    int prof = g_hud_prof_now;
    if (prof < 0 || prof >= HUD_PROFILES) prof = config_live_touch_hud() ? HUD_TOUCH : HUD_PLAIN;
    bool hide = !s.layout.hud[prof][HP_MAP].hidden;
    s.layout.hud[prof][HP_MAP].hidden = hide;
    s.saved.hud[prof][HP_MAP].hidden = hide;  // (the layout in use as saved: not an edit the editor would cancel)
    publish_hud(s.layout);
    save_layout(s.layout, s.epanel);
    rt_logf("[touch] the map's button: the minimap %s\n", hide ? "hidden" : "shown");
}
std::atomic<bool> g_lock_follow;  // (touch_lock_buttons -> the hunt camera: follow the monster now)
std::atomic<bool> g_lock_shots;   // (the lock-on is on, in a hunt: hle/mousecam.c turns a bow's or a gun's shots)
std::atomic<bool> g_lock_mark;    // (the lock-on is on, no menu of the game's open: its padlock shows, the controls
                                  // hidden too; touch_lock_buttons -> touch_drawn)
std::atomic<bool> g_lock_engaged; // (the lock-on is on, whatever else: hle/mousecam.c keeps its monster while it is)
std::atomic<bool> g_game_menu;    // (s.menu, for the keys: touch_game_menu)
uint64_t g_menu_buttons;          // (the SDL main thread's: what the menu pad presses, touch_menu_buttons)
std::atomic<uint64_t> g_assist_until;  // (a locked shot holds R for its aim until then: SDL_GetTicksNS)
// a click on the phone's vibrator, asked for under g_lock and made once it is released (a JNI / binder call: the
// game thread's touch_draw waits on that lock); the SDL main thread's alone
bool g_tap_due;
void tap_due(void) { g_tap_due = true; }
struct TapAfterUnlock {
    ~TapAfterUnlock() {
        if (g_tap_due) g_tap_due = false, haptics_tap();
    }
};
// (1.0.2) the weapon tree's button tapped: the tree opens after the lock is let go, and the fingers are let go (the
// panel has them now: touch_reset takes the lock)
bool g_tree_tap;
struct TreeAfterUnlock {
    ~TreeAfterUnlock();
};
std::atomic<bool> g_visible;
std::atomic<bool> g_gear_only;  // (the controls hidden: only the settings button shows, and answers)
std::atomic<bool> g_hold_hint;  // (hidden by a long press, the first time: the line that says how to show them, State::hint_until)
std::atomic<bool> g_hold_hidden;  // (hidden by the player's long press where they would show: the HUD stays as with them)
std::atomic<bool> g_hold_ring;    // (a finger held still where no control is, past HOLD_RING: its ring fills, touch_draw)
// (a long press where no control is, [Touch] HoldToHide: held this long it hides or shows the controls; its ring shows from
// HOLD_RING. The MH4U port's the same)
const uint64_t HOLD_HIDE = 750 * 1000000ull, HOLD_RING = 250 * 1000000ull;
// (Android) a text entry of the game's open (the hunter's name at character creation...), the port's menu closed: the
// controls hide for the phone's keyboard, and a Keyboard plate at the top shows. A tap on it opens the menu's keyboard
// view for the entry (SETTINGS_VIEW_GAME_TEXT): the phone's keyboard comes up there, and its own keys type where the
// phone's doesn't show (a player had no keyboard at all at character creation)
std::atomic<bool> g_text_plate;
#ifndef __ANDROID__
std::atomic<bool> g_hud_edit;   // (s.hud_edit, for the game thread: touch_drawn, touch_draw)
std::atomic<bool> g_hud_hold;   // (the left button that closed it is still down: the rest of that press is its own)
std::atomic<bool> g_hud_asked;  // (s.hud_edit, s.hud_request or g_hud_hold: touch_hud_editing, the mouse kept free)
void hud_asked(const State &s) { g_hud_asked = s.hud_edit || s.hud_request || g_hud_hold; }
std::atomic<bool> g_hud_pad;    // (a controller is read: its B, which cancels the editor, shows on Cancel once used)
#endif
// (the lock-on waits so long after a turn by hand or an L, as the MH4U port's)
const uint64_t LOCK_AFTER_TURN = 600 * MS, MIN_PRESS_NS = 70 * MS;
// (a quick tap's press: 70 ms, or a game frame and a bit at a frame rate under 16 a second - the FPS limit goes down to
// 15 since 1.0.1 -, as the game reads its buttons once a frame)
uint64_t min_press(void) {
    float fps = config_live_fps();
    return fps > 0 && fps < 16.0f ? std::max<uint64_t>(MIN_PRESS_NS, (uint64_t)(1.15e9f / fps)) : MIN_PRESS_NS;
}
#define MIN_PRESS min_press()
// (the aim's tap: let go within this, the game's own tap of R, under its 14 frames at 60 FPS with an update to spare)
const uint64_t AIM_TAP = 180 * MS;
// (v12) the locked run taken up after a menu (State.resume_run): a menu the player opened and closed (a press or a finger
// within RESUME_INPUT before), the hunter played again RESUME_SETTLE in a row, within RESUME_WAIT of the close
const uint64_t RESUME_INPUT = 1000 * MS, RESUME_SETTLE = 150 * MS, RESUME_WAIT = 2500 * MS;
const uint64_t BAR_HOLD = 400 * MS;  // (a finger kept this long on the item bar, unmoved, holds it open: as the MH4U port)

// The Run button at its default place in a layout of the corner style (saved before the button was there): inside the
// band's hollow, where next_style puts it, when the band would cover it (both are placed from the same corner: any
// screen's shape tells)
void run_clear_of_band(Layout &l) {
    if (l.style != STYLE_CORNER || l.x[C_RUN] != DEFS[C_RUN].x || l.y[C_RUN] != DEFS[C_RUN].y) return;
    Geo band = place(l, C_CORNER, 2.0f, 1.0f), o = place(l, C_RUN, 2.0f, 1.0f);
    if (band_distance(band, o.c.x, o.c.y, nullptr) < band.r * BAND_T + o.r) l.x[C_RUN] = .325f, l.y[C_RUN] = .455f;
}

void ensure_loaded(State &s) {
    if (s.loaded) return;
    s.loaded = true, s.sel = -1;
    profiles_adopt();
    bool had = load_layout(&s.layout, &s.epanel);
    const char *from = had ? LAYOUT_FILE : "the defaults";
    if (had) profiles_migrate(s.layout);  // (made before the profiles: into profile 1, as it is)
    // (none in use here, and a profile 1 in the save folder: the app installed again, or another device's; played with)
    else if (is_file(profile_path(1)) && load_layout_file(profile_path(1).c_str(), &s.layout, nullptr))
        s.layout.profile = 1, from = "profile 1 (the profiles' folder)";
    run_clear_of_band(s.layout);
    s.saved = s.layout;
    publish_hud(s.layout);
    g_style = s.layout.style;
    rt_logf("[touch] layout: %s, profile %d, %s\n", from, s.layout.profile,
            s.layout.kind == KIND_EMU ? "emulator-style" : "the port's own");
    profile_mirror_all();  // (1.2: the profiles' copies for the other ports, as they are)
}

// (menu: the menu's own, dropped as it closes; fresh: a press that starts (logged at its first update); ctl, part:
// a tap of the menu pad's group, lit while it presses)
void pulse(State &s, uint64_t buttons, uint64_t ns, uint64_t after = 0, bool menu = false, bool fresh = false, int ctl = -1,
           int part = 0) {
    uint64_t now = SDL_GetTicksNS();
    for (Pulse &p : s.pulse)
        if (p.until <= now) {
            p.buttons = buttons, p.from = now + after, p.until = now + after + ns;
            p.menu = menu, p.fresh = fresh, p.checked = false, p.ctl = ctl, p.part = part;
            return;
        }
}
// A step of the ammo or the coating: L held, X the next one, B the one before, and L let go confirms it (the game's own).
// The game takes L only after a while: X 220 ms after it reloaded or did nothing, 310 ms after it changed the ammo (a
// Motorola g06). More steps while L is held need no wait
void l_step(State &s, uint64_t button) {
    uint64_t now = SDL_GetTicksNS();
    uint64_t at = now < s.ammo_hold ? std::max(now + 20 * MS, s.ammo_ready) : now + 380 * MS;
    pulse(s, button, 80 * MS, at - now);
    s.ammo_ready = at + 170 * MS;
    s.ammo_hold = at + 320 * MS;
}
void ammo_step(State &s, int dir) { l_step(s, dir > 0 ? B(BTN_X) : B(BTN_B)); }
// A step of a Prowler's Support Moves, which its item bar shows: L held, Y the one to the left, A the one to the right (the
// game's L + Y / A). The hunter's item bar is turned directly instead (hle/itembar.c), which a Prowler's is not (#126)
void support_step(State &s, int dir) { l_step(s, dir > 0 ? B(BTN_A) : B(BTN_Y)); }
// The item bar turned a step by the arrows or a swipe (dir < 0 left): the hunter's items, a Prowler's Support Moves
void item_step(State &s, int dir, uint64_t now) {
    if (s.prowler) support_step(s, dir);
    else itembar_scroll(dir);
    s.item_dir = dir, s.item_flash = now + 200 * MS;
    tap_due();
}
// A tap on a Hunter Art's row: what the player's controls perform it with (art_press), pressed as a tap
void art_tap(State &s, int row, uint64_t now) {
    int type = game_control_type();
    bool rswap = game_rstick_swapped(), lrswap = game_lr_swapped();
    ArtPress p = art_press(row, type, rswap, lrswap);
    if (p.stick) s.rs_dir = p.stick, s.rs_until = now + 120 * MS;
    else if (p.buttons) pulse(s, p.buttons, 120 * MS);
    s.art_row = row, s.art_flash = now + 250 * MS;
    tap_due();
    static int dbg = -1;
    if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
    if (dbg)
        rt_logf("[touch] Hunter Art %d: Control Type %d%s%s, %s %llx\n", row + 1, type + 1, rswap ? ", R Stick swapped" : "",
                lrswap ? ", L/R swapped" : "", p.stick ? "the right stick" : "buttons",
                (unsigned long long)(p.stick ? (uint64_t)p.stick : p.buttons));
}
// The item bar's arrows ([Touch] ShowItemArrows): beside the bar, wherever it has been moved to
// The item bar's arrows, one each side of the bar at its middle: ITEM_ARROW screen heights in radius, smaller where the
// screen's edge leaves less room beside the bar (both the same size, at least ITEM_ARROW_MIN). The MH4U port's touch.cpp
// places its own by the same rule
const float ITEM_ARROW = .052f, ITEM_ARROW_MIN = .03f;
Geo item_arrow(const Rect &item, int d, float w, float h, float k = 1.0f) {
    float room = std::min(item.x0, w - item.x1) / 2.2f;  // (a radius and a little gap each side)
    float r = std::max(std::min(ITEM_ARROW * k * h, room), ITEM_ARROW_MIN * h);
    float x = d < 0 ? item.x0 - r * 1.15f : item.x1 + r * 1.15f;
    return {ImVec2(std::clamp(x, r, std::max(r, w - r)), (item.y0 + item.y1) * .5f), r};
}
// The item bar its arrows go by while the player hasn't placed them: the hunt's; in the layout editor, the game paused
// under it, the bar as last drawn, moved and sized as the editor has its box since (part_frame's way)
Rect arrow_bar(float w, float h) {
    Rect r = zone_rect(zones(), HP_ITEMS, w, h);
    int prof = g_hud_edit_prof;
    if (prof < 0 || g_edit_set.load() < 0 || !r.ok) return r;
    Seen sn;
    {
        std::lock_guard<std::mutex> l(g_zone_lock);
        sn = g_seen[HP_ITEMS];
    }
    if (!sn.ns || sn.prof != prof) return r;
    float e[4];
    hud_box(HP_ITEMS, prof, g_hud_arts_top, e);
    float kx = (e[2] - e[0]) / std::max(.001f, sn.e[2] - sn.e[0]), ky = (e[3] - e[1]) / std::max(.001f, sn.e[3] - sn.e[1]);
    Pic p = picture(w, h);
    auto mx = [&](float x) { return p.x0 + (e[0] + ((x - p.x0) * 1280.0f / p.w - sn.e[0]) * kx) * p.w / 1280.0f; };
    auto my = [&](float y) { return p.y0 + (e[1] + ((y - p.y0) * 720.0f / p.h - sn.e[1]) * ky) * p.h / 720.0f; };
    return {mx(r.x0), my(r.y0), mx(r.x1), my(r.y1), true};
}
// An arrow not placed by the player: beside the bar (its size the layout's, as a placed one's), or while no bar is known
// where they are beside the bar's usual place, at the bottom in the middle
Geo arrow_follow(const Layout &l, int i, float w, float h) {
    Rect bar = arrow_bar(w, h);
    if (bar.ok) return item_arrow(bar, i == C_ITEML ? -1 : 1, w, h, l.scale[i]);
    return {ImVec2(w * .5f + (i == C_ITEML ? -.34f : .34f) * h, h * .85f), ITEM_ARROW * l.scale[i] * h};
}
// (the editor: an arrow that follows the bar, or the sprint lock's circle that follows the stick, dragged, keeps the place
// it had as its own, then moves from there)
void pin_arrow(State &s, int i) {
    Geo g = place(s.layout, i, s.w, s.h);
    s.layout.x[i] = (DEFS[i].right ? s.w - g.c.x : g.c.x) / s.h, s.layout.y[i] = (s.h - g.c.y) / s.h;
    s.layout.scale[i] = std::clamp(g.r / (DEFS[i].r * s.h), .5f, 2.2f);
}

// The stick is fixed at its place (the layout's: the editor moves it); a thumb on its base or a little past its rim
// takes it, not on the item bar. The floating stick ([Touch] FloatingStick, off by default): a thumb that lands near it,
// within FLOAT_REACH of its place (a circle round it, never the whole left half of the screen: the owner's call), brings
// the stick there, its base under the thumb; lifted, it goes back to its place. The rim's run and the sprint lock's
// circle go with it (lock_geo). The same in the MH4U port's touch.cpp
const float FLOAT_REACH = 2.6f, FLOAT_MIN = .3f;  // (the stick's radii from its place, and at least so many screen heights)
bool floating_stick(void) { return config_live_touch_show(TB_FLOAT_STICK) != 0; }
float stick_reach(const Geo &g, float h) {
    return floating_stick() ? std::max(FLOAT_REACH * g.r, FLOAT_MIN * h) : std::max(1.45f * g.r, .17f * h);
}
bool in_stick_zone(const State &s, float x, float y, const Rect &item) {
    Geo g = place(s.layout, C_STICK, s.w, s.h);
    if (item.in(x, y)) return false;
    return hypotf(x - g.c.x, y - g.c.y) < stick_reach(g, s.h);
}
// The sprint lock's circle where it is now: placed in the editor, where it was put; else above the stick - the floating
// stick's while it is held or its run goes on, wherever it came (w, h: the screen the state's pixels are of)
Geo lock_geo(const Layout &l, const State &s, float w, float h) {
    Geo lg = place(l, C_RUNLOCK, w, h);
    if (floating_stick() && !arrow_placed(l, C_RUNLOCK) && (s.stick_on || s.run_lock) && !s.edit)
        lg.c = lock_spot(s.bx, s.by, DEFS[C_STICK].r * l.scale[C_STICK] * h, h);
    return lg;
}

void stick_to(State &s, float x, float y) {  // (the knob under the thumb, kept inside the rim)
    s.fx = x, s.fy = y;
    float dx = x - s.bx, dy = y - s.by, d = sqrtf(dx * dx + dy * dy);
    float r = DEFS[C_STICK].r * s.layout.scale[C_STICK] * s.h;
    // (inside the rim: pushed from here into the lock circle, it may lock; every finger event, not each update, so that a
    // quick flick counts)
    if (d < r) s.run_armed = true;
    if (d > r) x = s.bx + dx / d * r, y = s.by + dy / d * r;
    s.kx = x, s.ky = y;
}

// The stick's locked run ends (why: for the log); it locks again only for a thumb come back inside the rim, or a new one
void run_end(State &s, const char *why) {
    s.run_over = false;
    if (!s.run_lock) return;
    s.run_lock = s.run_free = s.run_armed = false;
    static int dbg = -1;
    if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
    if (dbg) rt_logf("[touch] run let go (%s)\n", why);
}
// (v12) A locked run a menu cut (State.resume_run): once the menu is closed - by the player, a press or a finger within
// RESUME_INPUT of it (the port's settings: any close) - and the hunter is played again (run_can) RESUME_SETTLE in a row,
// the run is locked again, as it was; let go instead once a quest's hunter came or went (a quest's end, a cart home), the
// weapon is out, the stick is touched (the player walks on their own), the controls are hidden or edited, or no play
// came within RESUME_WAIT of the close (a cutscene, a zone's loading, another window of the game's). A new lock of the
// player's takes its place. The MHXX, MH4U and MH3U ports' the same
void resume_run_step(State &s, uint64_t now, bool stick_run, bool visible, bool menu_open, bool quest, bool dbg) {
    if (!s.resume_run) return;
    const char *drop = nullptr;
    if (s.run_lock) drop = "a new lock";
    else if (!stick_run || !visible || s.edit) drop = "the controls hidden, edited or StickRun off";
    else if (s.drawn == 1) drop = "the weapon out";
    else if (menu_open) s.resume_close_ns = s.resume_play_ns = 0;  // (still open, or another one after it: waits on; the
                                                                   // stick moves its cursor meanwhile, no walk)
    else if (s.stick_on) drop = "the stick touched";
    else if (!s.resume_close_ns) {
        s.resume_close_ns = now;
        if (!s.resume_port && now - s.input_ns >= RESUME_INPUT) drop = "the menu closed by the game";
    } else if (!s.run_can) {
        s.resume_play_ns = 0;
        if (now - s.resume_close_ns > RESUME_WAIT) drop = "the hunter not played after the menu";
    } else if (quest != s.resume_quest) {
        drop = "a quest's hunter came or went";
    } else if (!s.resume_play_ns) {
        s.resume_play_ns = now;
    } else if (now - s.resume_play_ns >= RESUME_SETTLE) {
        s.resume_run = false;
        s.run_lock = s.run_free = true;
        if (dbg) rt_logf("[touch] run locked again after the menu (%.0f ms after it closed)\n", (now - s.resume_close_ns) / 1e6);
        return;
    }
    if (drop) {
        s.resume_run = false;
        if (dbg) rt_logf("[touch] run: not taken up after the menu (%s)\n", drop);
    }
}
// The thumb at (x, y) is on the lock circle, past the rim (a stick placed high has the circle clamped near it)
bool on_lock_circle(const State &s, float x, float y) {
    float r = DEFS[C_STICK].r * s.layout.scale[C_STICK] * s.h;
    Geo lg = lock_geo(s.layout, s, s.w, s.h);  // (where it is: above the stick, or where the editor put it)
    return hypotf(x - s.bx, y - s.by) > r && hypotf(x - lg.c.x, y - lg.c.y) < LOCK_GRAB / LOCK_R * lg.r;
}
// A thumb from Guard keeps R as it slides ([Touch] GuardSlide): with the weapon out, no menu of the game's open
bool guard_slide(const State &s) { return config_live_touch_show(TB_GUARD_SLIDE) && s.drawn == 1 && !s.menu; }
void guard_log(const char *what) {  // (MHGU_TOUCH_LOG)
    static int dbg = -1;
    if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
    if (dbg) rt_logf("[touch] guard kept: %s\n", what);
}

Finger *finger(State &s, SDL_FingerID id) {
    for (Finger &f : s.f)
        if (f.kind != F_NONE && f.id == id) return &f;
    return nullptr;
}

// What one of the menu pad's group presses, given what it presses now (sent): its direction; a page tab the pair the
// game turns its pages with (its option: L / R, or ZL / ZR), the other tabs the other pair; Minus
uint64_t mpad_buttons(int ctl, int sent) {
    if (!sent) return 0;
    if (ctl == C_MPAD) return dpad_buttons(sent);
    if (ctl == C_MMINUS) return B(BTN_MINUS);
    bool z = menu_pages_zl() == (ctl == C_ML || ctl == C_MR), left = ctl == C_ML || ctl == C_MZL;
    return left ? B(z ? BTN_ZL : BTN_L) : B(z ? BTN_ZR : BTN_R);
}
const char *mpad_label(int ctl) {  // (a tab: what it presses)
    uint64_t b = mpad_buttons(ctl, 1);
    return b & B(BTN_ZL) ? "ZL" : b & B(BTN_ZR) ? "ZR" : b & B(BTN_L) ? "L" : b & B(BTN_R) ? "R" : "-";
}
int mpad_want(const Finger &f) { return f.ctl == C_MPAD ? f.part : 1; }  // (what its finger asks for now)

uint64_t finger_buttons(const Finger &f) {
    uint64_t b = f.ctl == C_ATTACK || f.ctl == C_CORNER ? PILL_BUTTONS[f.part]
               : of_mpad(f.ctl) ? mpad_buttons(f.ctl, f.sent)
               : is_dpad(f.ctl) ? dpad_buttons(f.part)
               : is_combo(f.ctl) ? (uint64_t)g_combo[f.ctl - C_COMBO].load()
               : f.ctl == C_LIGHT && f.part ? PILL_BUTTONS[2]
               : f.btn || f.ctl == C_ZL ? f.btn  // (the target and camera buttons: what they pressed as they landed, target_buttons
                                                 // (0 nothing) and camera_buttons)
                       : DEFS[f.ctl].buttons;
    return b | f.keep | (f.on_bar ? B(BTN_Y) : 0);  // (a guard kept as it slid: [Touch] GuardSlide)
}

void recompute_held(State &s) {  // (the menu pad's go by s.pad_held: touch_input, as a press may start)
    s.held = 0;
    for (Finger &f : s.f)
        if (f.kind == F_BUTTON && !f.done && !of_mpad(f.ctl)) s.held |= finger_buttons(f);
    for (int i = 0; i < C_COUNT; i++)  // (the buttons a tap holds down, Layout.hold)
        if (s.latched >> i & 1) s.held |= s.latch_btn[i];
    s.tapped |= s.held;
}
// The buttons a tap held down, let go (why: for the log): the controls hidden or edited, the app in the background, a
// profile changed; one alone where it is no longer on the screen (touch_input)
void unlatch(State &s, CtlBits which, const char *why) {
    if (!(s.latched & which)) return;
    for (int i = 0; i < C_COUNT; i++)
        if (which >> i & 1) s.latch_btn[i] = 0;
    s.latched &= ~which;
    rt_logf("[touch] held buttons let go (%s)\n", why);
}

// Every finger let go of, nothing held or waiting (the app to the background, an editor opened): no old direction of
// the menu pad's reaches a menu afterwards
void drop_fingers(State &s) {
    for (Finger &f : s.f) f.kind = F_NONE;
    for (Pulse &p : s.pulse) p.until = 0;
    s.stick_on = false, s.held = s.pad_held = s.tapped = 0, s.stick_part = 0, s.pinch = false;
    run_end(s, "every finger let go of");
    s.resume_run = false;  // (v12)
    unlatch(s, ~CtlBits(), "every finger let go of");
    s.bar_open = false;
}

// The lock-on on or off (the Lock-on button, a controller's right stick click), as the settings allow
void lock_set(State &s, bool on, const char *by) {
    on = on && config_live_lock_on();
    if (on != s.lock) rt_logf("[touch] lock-on %s (%s)\n", on ? "on" : "off", by);
    s.lock = on, s.hunt_ns = SDL_GetTicksNS();
    g_lock_engaged = on;
}

// The Keyboard plate's place (display pixels), at the top middle
Rect text_plate(float w, float h) {
    float pw = .42f * h, ph = .085f * h, y0 = .035f * h;
    return {w * .5f - pw * .5f, y0, w * .5f + pw * .5f, y0 + ph, true};
}

// The target button (ZL on the layout): in a hunt the game's change target, as the player's Control Type has it
// (hle/mousecam.c: ZL in Type 1, the d-pad in Type 2, the right stick's click in Type 3; the lock-on follows the
// monster it chooses); in a town ZL, the way to the multiplayer menu. 0: nothing a touch button can press
bool target_in_town(void) { return plat_now_ns() - g_town_ns < 500 * MS || g_menu_town.load(); }
uint64_t target_buttons(void) {
    if (target_in_town()) return B(BTN_ZL);
    return mousecam_target_buttons();
}
// The camera button (L on the layout): the game's camera centring, L, or ZL in a hunt
// with the game's L/R Button Controls swapped (L is then Type 1's change target, the target button's: both changed the
// monster, and nothing centred the camera); in a town L, beside the target button's ZL. The lock-on's pause for a turn by
// the game goes by the same button (touch_lock_buttons)
uint64_t camera_buttons(void) { return !target_in_town() && game_lr_swapped() ? B(BTN_ZL) : B(BTN_L); }
// and its badge: the button it presses (a d-pad's direction: an arrow, target_badge)
const char *target_letter(void) {
    uint64_t b = target_buttons();
    return b & B(BTN_L) ? "L" : b & B(BTN_RSTICK) ? "R3" : b & B(BTN_LSTICK) ? "L3" : b & B(BTN_DOWN) ? "v"
         : b & B(BTN_RIGHT) ? ">" : b & B(BTN_LEFT) ? "<" : b ? "ZL" : "";
}

// [Touch] SlideBoth ("Slide between buttons: both pressed", on by default; 1.0.1, Discord: "R to B, like R to X"; the MH4U
// port's the same): a thumb that slides from one of the game's face or shoulder buttons onto another keeps the first pressed
// with the second, as two fingers would - Guard onto Evade as onto the attacks, Evade onto an attack, one attack onto the
// other, the emulator-style layout's A, B, X, Y and shoulders, the combined buttons, a bow's or gun's reload, crouching fire,
// evade and sheathe. What the thumb pressed as it left the button it landed on stays pressed (`Finger.home_keep`), with
// the button it is on now: one it only passed over on the way (the pill between Guard and Evade) is let go again, as the
// MH4U port's; slid back onto the one it landed on, that one alone again. The weapon
// out or sheathed, never in a menu of the game's (slide_both). Not: the run (sliding onto an attack lets its R go, a draw
// attack), the stick, the d-pads, the arrows, nor a bow's or gun's fire and aim (a slide on them aims). Off: 1.0's slides
// exactly - a thumb from Guard or Evade slid onto the attacks becomes that attack, Guard keeping R with GuardSlide
bool slide_both(const State &s) { return config_live_touch_show(TB_SLIDE_BOTH) && !s.menu; }
// (1.0.2, S-CAM) [Touch] CameraRightHalf: a finger landing where no control is on the screen's left half turns no camera
// (a missed touch near the stick); its long press still hides the controls. Not in the game's menus: a drag moves
// their cursor anywhere
bool cam_left(const State &s, float x) { return config_live_touch_show(TB_CAM_RIGHT) && !s.menu && x < s.w * .5f; }
bool slide_keeps(int c) {
    switch (c) {
    case C_ATTACK: case C_CORNER: case C_HEAVY: case C_LIGHT: case C_R: case C_DODGE: case C_SHEATHE: case C_ZR: case C_ZL:
    case C_L: case C_RSECOND: case C_RSPECIAL: case C_RDODGE: case C_RSHEATHE:
    case C_EA: case C_EB: case C_EX: case C_EY: case C_EL: case C_ER: case C_EZL: case C_EZR:
        return true;
    default:
        return is_combo(c);
    }
}
// The thumb at (x, y), on such a button, is now on another (true): it presses that one, with what it pressed on the one it
// landed on kept (or that one alone, back on it). On the same control (the pill's or the band's other part) it is the slide
// along it (false)
bool slide_to(State &s, Finger *f, float x, float y) {
    int part = 0, c = hit(s.layout, x, y, s.w, s.h, &part, 1.22f, false, s.menu);
    if (c < 0 || c == f->ctl || !slide_keeps(c)) return false;
    // (as at the landing: the buttons whose places reach the item bar don't take a finger on it)
    if ((c == C_R || c == C_DODGE || c == C_CORNER || c == C_RSECOND) && zone_rect(zones(), HP_ITEMS, s.w, s.h).in(x, y)) return false;
    int from = f->ctl;
    if (from == f->home) f->home_keep = finger_buttons(*f) & ~(f->on_bar ? B(BTN_Y) : 0);  // (leaving it: what it pressed there)
    f->ctl = c, f->part = part, f->on_bar = false, f->keep = 0;
    f->btn = is_ranged(c) ? ranged_buttons(c, s.drawn, s.menu) : c == C_ZL ? target_buttons() : c == C_L ? camera_buttons() : 0;
    if (c != f->home) f->keep = f->home_keep & ~finger_buttons(*f);
    recompute_held(s);
    tap_due();
    static int dbg = -1;
    if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
    if (dbg)
        rt_logf("[touch] slid from %s onto %s: %llx kept, %llx pressed\n", DEFS[from].key, DEFS[c].key, (unsigned long long)f->keep,
                (unsigned long long)finger_buttons(*f));
    return true;
}

// (1.0.2) The port's menu is up as a menu: the chat window afloat over the game is none (settings_panel.h) - the touch
// controls are drawn and played round it
bool menu_up() { return overlay_menu_open() && !overlay_chat_floating(); }
// the port's settings menu takes the fingers as its mouse (overlay.cpp)
void to_menu(const SDL_Event *e) {
    SDL_Window *win = ui_window();
    int pw = 0, ph = 0;
    if (win) SDL_GetWindowSize(win, &pw, &ph);
    SDL_Event m;
    SDL_zero(m);
    float x = e->tfinger.x * pw, y = e->tfinger.y * ph;
    m.motion.type = SDL_EVENT_MOUSE_MOTION, m.motion.x = x, m.motion.y = y;
    overlay_event(&m);
    if (e->type == SDL_EVENT_FINGER_CANCELED) {  // (taken by the system: released away from everything, no click)
        m.motion.x = m.motion.y = -10000.0f;
        overlay_event(&m);
        x = y = -10000.0f;
    }
    if (e->type != SDL_EVENT_FINGER_MOTION) {
        SDL_zero(m);
        bool down = e->type == SDL_EVENT_FINGER_DOWN;
        m.button.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        m.button.button = SDL_BUTTON_LEFT, m.button.down = down, m.button.clicks = 1;
        m.button.x = x, m.button.y = y;
        overlay_event(&m);
    }
}

int g_language;  // the settings menu's (touch_draw, each frame): the editor's texts in it
const char *T(const char *english) { return settings_text(g_language, english); }
// (1.0.2, T10, Discord: the touch controls gone in the middle of a game) The controls hidden because something counts as a
// controller ([Touch] Controls Auto) while the player keeps tapping the game - three taps, each within 4 s of the last -:
// once a session a notice names the device and says how to show them anyway (an earbud's or a keyboard's buttons the
// phone calls a controller hid them, with nothing on the screen to say why)
void pad_hidden_tap(State &s, uint64_t now) {
    if (!s.pad_hidden || s.pad_said || s.menu) return;
    s.pad_taps = now - s.pad_tap_ns < 4000 * MS ? s.pad_taps + 1 : 1;
    s.pad_tap_ns = now;
    if (s.pad_taps < 3) return;
    s.pad_said = true;
    const char *name = host_input_real_pad_name();
    char t[400];
    snprintf(t, sizeof t,
             T("%s counts as a controller, so the touch controls are hidden. To show them anyway: gear, Controls, Show the touch controls, Always."),
             name[0] ? name : T("A device"));
    overlay_notice(T("Touch controls hidden"), t);
    rt_logf("[touch] taps on the game with the controls hidden by a controller (%s): the notice said why\n", name[0] ? name : "?");
}

// (1.0.2) The minimap's button: the HUD's Map hidden or shown in the arrangement drawn now (the editor's Hide, kept in
// touch_layout.txt as the editor's Save keeps it)
struct State;
void map_toggle(State &s);
// The buttons a tap holds down (Layout.hold) can be: those that press the game's buttons for as long as they are down -
// not the attacks' pill or band (a part each), the stick, the d-pads, the menu pad, the arrows (steps), the settings
// and Lock-on buttons, nor the aim (its tap is the scope or a bow's aiming mode, which stay by themselves). The MH4U
// port's the same
bool holdable(int i) {
    if (i < 0 || i >= C_LAID) return false;
    return !(i == C_ATTACK || i == C_CORNER || i == C_STICK || is_dpad(i) || i == C_MPAD || i == C_SETTINGS || i == C_LOCKON ||
             i == C_ITEML || i == C_ITEMR || i == C_RUNLOCK || i == C_AMMO_UP || i == C_AMMO_DOWN || i == C_RAIM || i == C_MAPTOG);
}
// A picture of the player's (Layout.image) can be on every control the editor places (1.0.1, the owner's call: the round
// buttons as in 1.0, and the stick - its base, and its knob apart -, both d-pads, the sprint lock's circle, the item bar's
// arrows, the attacks' pill and corner band, the menu pad), drawn in place of the control's whole look (pic_only); and
// the menu pad's Minus (1.0.2: it goes with the pad, its picture is its own; the tabs have none)
bool image_ok(int i) { return laid(i) || of_mpad(i); }  // (1.1, A6: the menu pad's tabs too)

// ---- the layout editor: the touch controls and the game's HUD. A panel in two rows: what is picked (smaller, bigger,
// hide or show a part - or a control of the emulator-style layout -, back to its default, held by a tap, a picture of
// the player's) and the rest (the profile, the melee or ranged layout, the attacks' style, which HUD it shows - the touch
// controls' or, while MoveHUD is On, the one without them -, defaults, cancel, save). Drag a control or a part to move
// it, pinch (a second finger anywhere) or the panel's - / + to size it; the FPS counter, while it shows, drags too. The
// panel itself goes where its title strip is dragged (a grip at each end of it), and is as small as EPANEL_MIN: picked
// there, a pinch or its - / + size it, so that it leaves free what is being placed
enum { E_SMALLER, E_BIGGER, E_HIDE, E_RESET, E_HOLD, E_IMAGE, E_PROFILES, E_SET, E_STYLE, E_PROF, E_DEFAULTS, E_CANCEL, E_SAVE, E_COUNT };
const int E_ROW2 = E_PROFILES;  // (the second row's first)
const int SEL_PANEL = -2;  // (s.sel / a finger's ctl: the editor's panel, picked by its title strip)
const int SEL_FPS = -3;    // (...the FPS counter's plate)
const int SEL_BARS = -4;   // (...the monster health bars, while [Hunting Aids] MonsterHealthBars is on)
const int SEL_WHEEL = -5;  // (...the item wheel's stand-in, while [Touch] ItemWheel is on: where it opens, its size; 1.2.1)
const uint64_t PANEL_REPEAT = 700 * MS;  // (taps on its - or + this close together: one button's, State::rep_btn)
bool grabbed(int ctl) { return ctl >= 0 || ctl == SEL_PANEL || ctl == SEL_BARS || ctl == SEL_WHEEL; }  // (a finger's ctl: something it moves)
void panel_dims(float w, float h, float k, float *pw, float *ph) { *pw = std::min(w * .94f, 1.9f * h) * k, *ph = .28f * h * k; }
// The panel, its buttons and its title strip (grab: where a finger picks and drags it), on the screen whole; its measure
// (the screen's height at 100 %, smaller with it). The emulator-style layout has no melee or ranged layout and no
// attacks' style: their buttons are left out
float editor_panel(const EditPanel &ep, float w, float h, Rect *panel, Rect btn[E_COUNT], Rect *grab = nullptr) {
    float k = std::clamp(ep.k, EPANEL_MIN, 1.0f), u = k * h, pw, ph;
    panel_dims(w, h, k, &pw, &ph);
    float x0 = ep.x < 0 ? (w - pw) * .5f : ep.x * w - pw * .5f, y0 = ep.y < 0 ? (h - ph) * .4f : ep.y * h - ph * .5f;
    x0 = std::clamp(x0, 0.0f, std::max(0.0f, w - pw)), y0 = std::clamp(y0, 0.0f, std::max(0.0f, h - ph));
    *panel = {x0, y0, x0 + pw, y0 + ph, true};
    float gap = .012f * u, bh = .082f * u, r1 = y0 + .1f * u, r2 = r1 + bh + gap, bw = (pw - gap * (E_ROW2 + 1)) / E_ROW2;
    if (grab) *grab = {x0, y0, x0 + pw, r1 - gap * .5f, true};
    for (int i = 0; i < E_ROW2; i++) btn[i] = {x0 + gap + i * (bw + gap), r1, x0 + gap + i * (bw + gap) + bw, r1 + bh, true};
    bool two = config_live_touch_hud() != 0;  // (MoveHUD Off: one HUD for all, no switch)
    bool emu = g_kind.load() == KIND_EMU;
    auto shown = [&](int i) { return !(i == E_PROF && !two) && !((i == E_SET || i == E_STYLE) && emu); };
    int n = 0, j = 0;
    for (int i = E_ROW2; i < E_COUNT; i++) n += shown(i);
    bw = (pw - gap * (n + 1)) / n;
    for (int i = E_ROW2; i < E_COUNT; i++) {
        btn[i] = {0, 0, 0, 0, false};
        if (!shown(i)) continue;
        btn[i] = {x0 + gap + j * (bw + gap), r2, x0 + gap + j * (bw + gap) + bw, r2 + bh, true};
        j++;
    }
    return u;
}
// The panel dragged by (dx, dy) pixels, kept on the screen whole
void panel_move(State &s, float dx, float dy) {
    Rect p, b[E_COUNT];
    editor_panel(s.epanel, s.w, s.h, &p, b);
    float hw = (p.x1 - p.x0) * .5f, hh = (p.y1 - p.y0) * .5f;
    s.epanel.x = std::clamp((p.x0 + p.x1) * .5f + dx, hw, std::max(hw, s.w - hw)) / s.w;
    s.epanel.y = std::clamp((p.y0 + p.y1) * .5f + dy, hh, std::max(hh, s.h - hh)) / s.h;
}
// The panel sized (whole percents, EPANEL_MIN to 100 %) about a point of it that stays where it is: the - or + under the
// finger (a few taps in a row stay on it), its middle for a pinch
void panel_resize(State &s, float to, float ax, float ay) {
    Rect p, b[E_COUNT];
    editor_panel(s.epanel, s.w, s.h, &p, b);
    float fx = (ax - p.x0) / std::max(1.0f, p.x1 - p.x0), fy = (ay - p.y0) / std::max(1.0f, p.y1 - p.y0), pw, ph;
    s.epanel.k = std::clamp(roundf(to * 100.0f) / 100.0f, EPANEL_MIN, 1.0f);
    panel_dims(s.w, s.h, s.epanel.k, &pw, &ph);
    s.epanel.x = (ax + (.5f - fx) * pw) / s.w, s.epanel.y = (ay + (.5f - fy) * ph) / s.h;
    panel_move(s, 0, 0);
}

// A line under the editor's panel for a few seconds (what a profile's action did, once its window closed)
void edit_note(State &s, const char *text) {
    snprintf(s.note, sizeof s.note, "%s", text);
    s.note_until = SDL_GetTicksNS() + 5000 * MS;
}
// The FPS counter's plate as it was last drawn (runtime/perfstats.cpp), in display pixels: the editor's frame for it,
// while it shows
bool fps_frame(float w, float h, Rect *r) {
    float v[4];
    if (!perfstats_rect(v) || w <= 0 || h <= 0) return false;
    *r = {v[0], v[1], v[2], v[3], true};
    return true;
}
// It dragged by (dx, dy) pixels, kept on the screen whole (from its own place the first time: where it shows)
void fps_move(State &s, float dx, float dy) {
    Rect r;
    if (!fps_frame(s.w, s.h, &r)) return;
    float hw = (r.x1 - r.x0) * .5f, hh = (r.y1 - r.y0) * .5f;
    float cx = s.layout.fps_x >= 0 ? s.layout.fps_x * s.w : (r.x0 + r.x1) * .5f, cy = s.layout.fps_y >= 0 ? s.layout.fps_y * s.h : (r.y0 + r.y1) * .5f;
    s.layout.fps_x = std::clamp(cx + dx, hw, std::max(hw, s.w - hw)) / s.w;
    s.layout.fps_y = std::clamp(cy + dy, hh, std::max(hh, s.h - hh)) / s.h;
    publish_hud(s.layout);
}

// The monster health bars as they were last drawn (runtime/hunt_overlay.cpp: in a quest, or their stand-in while an editor
// is open), in display pixels: the editors' frame for them, while [Hunting Aids] MonsterHealthBars is on
bool bars_frame(float w, float h, Rect *r) {
    float v[4];
    if (!config_live_monster_bars() || !hunt_bars_rect(v) || w <= 0 || h <= 0) return false;
    *r = {v[0], v[1], v[2], v[3], true};
    return true;
}
// They dragged by (dx, dy) pixels, kept on the screen whole (from where they show the first time)
void bars_move(State &s, float dx, float dy) {
    Rect r;
    if (!bars_frame(s.w, s.h, &r)) return;
    float hw = (r.x1 - r.x0) * .5f, hh = r.y1 - r.y0;
    // (fix1208) from their own place once they have one, as the FPS counter: the place they were last drawn at lags a
    // drag, and each move of the drag between two frames was lost: they followed the finger or the mouse slowly, and
    // hardly went down (a player of the MHGU port's PC)
    float cx = (s.layout.bars_x >= 0 ? s.layout.bars_x * s.w : (r.x0 + r.x1) * .5f) + dx;
    float top = (s.layout.bars_y >= 0 ? s.layout.bars_y * s.h : r.y0) + dy;
    s.layout.bars_x = std::clamp(cx, hw, std::max(hw, s.w - hw)) / s.w;
    s.layout.bars_y = std::clamp(top, 0.0f, std::max(0.0f, s.h - hh)) / s.h;
    publish_hud(s.layout);
}
// Their size (BARS_K_MIN..MAX, whole percents), their place pinned where they show first
void bars_size(State &s, float k) {
    Rect r;
    if (s.layout.bars_x < 0 && bars_frame(s.w, s.h, &r))
        s.layout.bars_x = (r.x0 + r.x1) * .5f / s.w, s.layout.bars_y = r.y0 / s.h;
    s.layout.bars_k = std::clamp(roundf(k * 100.0f) / 100.0f, BARS_K_MIN, BARS_K_MAX);
    publish_hud(s.layout);
}
void bars_reset(State &s) {
    s.layout.bars_x = s.layout.bars_y = -1.0f, s.layout.bars_k = 1.0f;
    publish_hud(s.layout);
}

// (1.2.1) The item wheel in the editors (the owner's "que se pueda mover donde aparece"), while it is on: a stand-in of its
// ring where it opens and at its size (item_wheel_panel.h Preview), on the game's picture, dragged to move it and sized as
// the bars; kept in the layout (its profile's), whole on the picture whatever its size and the window's. The settings'
// Wheel size is the same size
bool wheel_edited() { return config_live_touch_show(TB_ITEM_WHEEL) != 0; }
item_wheel::State wheel_state(const Layout &l, float w, float h) {
    item_wheel::State ws;
    const Pic p = picture(w, h);
    ws.ax = p.x0, ws.ay = p.y0, ws.aw = p.w, ws.ah = p.h;
    ws.at_x = l.wheel_x, ws.at_y = l.wheel_y, ws.size = l.wheel_k;
    item_wheel::Place(ws, w, h);
    return ws;
}
void wheel_move(State &s, float dx, float dy) {
    item_wheel::State ws = wheel_state(s.layout, s.w, s.h);
    item_wheel::PlaceAt(ws, s.w, s.h, ws.cx + dx, ws.cy + dy);
    s.layout.wheel_x = ws.at_x, s.layout.wheel_y = ws.at_y;
    publish_hud(s.layout);
}
void wheel_size(State &s, float k) {
    s.layout.wheel_k = std::clamp(roundf(k * 100.0f) / 100.0f, item_wheel::kSizeMin, item_wheel::kSizeMax);
    publish_hud(s.layout);
}
void wheel_reset(State &s) {
    s.layout.wheel_x = s.layout.wheel_y = -1.0f, s.layout.wheel_k = 1.0f;
    publish_hud(s.layout);
}
bool wheel_over(const State &s, float x, float y) { return wheel_edited() && item_wheel::Over(wheel_state(s.layout, s.w, s.h), x, y); }
// (its plate, "Item wheel: where it opens", drawn over the HUD's frames)
bool wheel_plate_over(const State &s, float x, float y) {
    return wheel_edited() && item_wheel::OverPlate(wheel_state(s.layout, s.w, s.h), x, y);
}

// A profile's layout is the one the editor edits now (loaded, or a new one): the HUD shown as it has it, the melee layout
void slot_into_editor(State &s, int n, const Layout &l) {
    s.layout = l;
    s.layout.profile = n, s.layout.profile_line = true;
    run_clear_of_band(s.layout);
    publish_hud(s.layout);
    g_style = s.layout.style;
    if (s.edit) g_edit_set = 0;  // (the touch layout editor: the melee layout first)
    s.sel = -1;
    rt_logf("[touch] layout editor: profile %d (%s)\n", n, s.layout.kind == KIND_EMU ? "emulator-style" : "the port's own");
}
// The layout saved into its profile's file (the editor's Save; touch_layout.txt is the one in use). false: it couldn't be
bool profile_store(const Layout &l) {
    std::string dir = profiles_dir();
    if (!make_folder(dir)) return false;
    return save_layout_file(profile_path(l.profile).c_str(), l, nullptr);
}
// Two layouts the same, as their files would be (an editor's changes not saved yet: same_layout(s.layout, s.base) false)
bool same_hud(const HudVals &a, const HudVals &b) {
    return a.dx == b.dx && a.dy == b.dy && a.k == b.k && a.alpha == b.alpha && a.hidden == b.hidden;
}
bool same_layout(const Layout &a, const Layout &b) {
    if (memcmp(a.x, b.x, sizeof a.x) || memcmp(a.y, b.y, sizeof a.y) || memcmp(a.scale, b.scale, sizeof a.scale)) return false;
    if (a.style != b.style || a.kind != b.kind || a.off != b.off || a.hold != b.hold || a.fps_x != b.fps_x ||
        a.fps_y != b.fps_y || a.bars_x != b.bars_x || a.bars_y != b.bars_y || a.bars_k != b.bars_k ||
        a.wheel_x != b.wheel_x || a.wheel_y != b.wheel_y || a.wheel_k != b.wheel_k)
        return false;
    for (int p = 0; p < HUD_PROFILES; p++)
        for (int k = 0; k < HP_COUNT; k++)
            if (!same_hud(a.hud[p][k], b.hud[p][k])) return false;
    for (int k = 0; k < TOUCH_COMBOS; k++)
        if (strcmp(a.combo[k], b.combo[k])) return false;
    if (a.letters != b.letters || strcmp(a.name, b.name) || a.wpic_n != b.wpic_n) return false;  // (1.1)
    for (int k = 0; k < a.wpic_n; k++)
        if (a.wpic[k].weapon != b.wpic[k].weapon || a.wpic[k].ctl != b.wpic[k].ctl || strcmp(a.wpic[k].file, b.wpic[k].file))
            return false;
    for (int i = 0; i < C_COUNT; i++)
        if (strcmp(a.image[i], b.image[i])) return false;
    return !strcmp(a.knob, b.knob);
}
// (T39, 1.0.2) The profile in use is about to be left (another one used or made new, from the settings or the editor):
// one whose file was never written - a new install's profile 1, a layout from before the profiles - gets it now, the
// layout in use as it is, so that going back to it finds it and not an empty slot (that New would make the defaults)
void keep_in_use(const Layout &in_use) {
    if (is_file(profile_path(in_use.profile))) return;
    Layout l = in_use;
    l.profile_line = true;
    if (profile_store(l))
        rt_logf("[touch] profiles: profile %d had no file: the layout in use written into it before leaving it\n", l.profile);
    else
        rt_logf("[touch] profiles: profile %d had no file and it couldn't be written (%s)\n", l.profile, profiles_dir().c_str());
}

void edit_begin(State &s) {
    s.edit = true, s.edit_request = false, s.sel = -1, s.pinch = false;
    g_edit_set = g_ranged.load() != 0;  // (the layout in use; the panel's button changes it)
    s.edit_prof = config_live_touch_hud() ? HUD_TOUCH : HUD_PLAIN;  // (the HUD in use with the touch controls)
    g_hud_edit_prof = s.edit_prof;
    s.saved = s.base = s.layout, s.epanel_open = s.epanel, s.rep_btn = -1;
    s.open_slot = s.layout.profile, s.prof_open = s.img_open = false, s.note_until = 0;
    drop_fingers(s);
    rt_logf("[touch] layout editor (profile %d)\n", s.layout.profile);
}
void edit_end(State &s, bool keep) {
    if (keep) {  // (the layout in use, and its profile's file: a save folder that can't be reached keeps only the first)
        if (s.layout.profile != s.saved.profile) keep_in_use(s.saved);  // (another profile in use from now: T39)
        s.layout.profile_line = true;
        save_layout(s.layout, s.epanel), s.saved = s.layout;
        if (!profile_store(s.layout)) {
            char t[200];
            snprintf(t, sizeof t, T("The layout is in use, but profile %d couldn't be saved in its folder. Is the save folder there?"),
                     s.layout.profile);
            overlay_notice(T("Control profiles"), t);
        }
    } else {
        s.layout = s.saved;
    }
    if (s.epanel != s.epanel_open) {  // (the panel stays where it was put, and as big, Save or Cancel: Cancel its line alone)
        if (!keep) save_panel(s.epanel);
        rt_logf("[touch] layout editor: its panel at %.2f %.2f, %d%%\n", s.epanel.x, s.epanel.y, (int)lroundf(s.epanel.k * 100));
    }
    publish_hud(s.layout);
    g_style = s.layout.style;
    g_edit_set = -1;
    g_hud_edit_prof = -1;
    s.edit = false, s.sel = -1, s.pinch = false, s.prof_open = s.img_open = false;
}

// ---- the profiles' window, over the editor (its Profile button): the ten slots in two rows, what each holds, the one
// in use and the one being edited; a slot picked, its buttons: Load it into the editor, Save the editor's layout in it
// (the editor goes on with that one), a New layout of either kind in it, Delete it; Close. What replaces or empties a
// profile asks for a second tap, as tabarong's overwrite does. Nothing is played with until the editor's Save
enum { PA_LOAD, PA_SAVE, PA_NEW_OURS, PA_NEW_EMU, PA_DELETE, PA_CLOSE, PA_COUNT };
// The window: its frame, the slots, its buttons, and where its line goes (y)
void prof_window(float w, float h, Rect *win, Rect slot[PROFILES_N], Rect btn[PA_COUNT], float *say_y) {
    float ww = std::min(w * .96f, 1.75f * h), wh = .74f * h, x0 = (w - ww) * .5f, y0 = (h - wh) * .5f;
    *win = {x0, y0, x0 + ww, y0 + wh, true};
    float gap = .016f * h, top = y0 + .095f * h, sw = (ww - gap * 6) / 5, sh = .2f * h;
    for (int i = 0; i < PROFILES_N; i++) {
        float sx = x0 + gap + (i % 5) * (sw + gap), sy = top + (i / 5) * (sh + gap);
        slot[i] = {sx, sy, sx + sw, sy + sh, true};
    }
    *say_y = top + 2 * sh + gap + .045f * h;
    float bh = .1f * h, by0 = y0 + wh - gap - bh, bw = (ww - gap * (PA_COUNT + 1)) / (float)PA_COUNT;
    for (int i = 0; i < PA_COUNT; i++) btn[i] = {x0 + gap + i * (bw + gap), by0, x0 + gap + i * (bw + gap) + bw, by0 + bh, true};
}
void prof_refresh(State &s) {
    for (int i = 0; i < PROFILES_N; i++) s.prof_used[i] = profile_info(i + 1, &s.prof_kind[i]);
}
void prof_say(State &s, const char *english, int n) { snprintf(s.prof_say, sizeof s.prof_say, T(english), n); }
void prof_open(State &s) {
    s.prof_open = true, s.img_open = false, s.prof_pick = s.layout.profile - 1, s.prof_arm = -1, s.prof_btn = -1;
    prof_refresh(s);
    bool chosen;
    profiles_dir(&chosen);
    snprintf(s.prof_say, sizeof s.prof_say, "%s",
             T(chosen ? "Pick a profile. They are kept in your save folder, and go with it to your other devices."
                      : "Pick a profile. Save in the editor plays with the one you are editing."));
}
void prof_action(State &s, int a) {
    int n = s.prof_pick + 1;
    bool used = s.prof_used[n - 1], again = s.prof_arm == a;
    s.prof_arm = -1;
    switch (a) {
    case PA_CLOSE:
        s.prof_open = false;
        break;
    case PA_LOAD: {
        Layout l;
        if (!used) prof_say(s, "Profile %d is empty: New makes a layout in it", n);
        else if (n == s.layout.profile) prof_say(s, "You are editing profile %d already", n);
        else if (!same_layout(s.layout, s.base) && !again)  // (T39: the editor's changes, lost without a word before)
            s.prof_arm = a, prof_say(s, "Profile %d has changes you haven't saved: tap again to leave them", s.layout.profile);
        else if (!load_layout_file(profile_path(n).c_str(), &l, nullptr)) prof_say(s, "Profile %d can't be read. Is the save folder there?", n);
        else {
            keep_in_use(s.saved);
            slot_into_editor(s, n, l), s.prof_open = false, s.base = s.layout;
            char t[200];
            snprintf(t, sizeof t, T("Profile %d loaded: Save plays with it, Cancel goes back"), n);
            edit_note(s, t);
        }
        break;
    }
    case PA_SAVE: {
        if (used && n != s.layout.profile && !again) {
            s.prof_arm = a;
            prof_say(s, "Profile %d holds a layout: tap Save here again to replace it", n);
            break;
        }
        Layout l = s.layout;
        l.profile = n, l.profile_line = true;
        if (n != s.saved.profile) keep_in_use(s.saved);
        if (!make_folder(profiles_dir()) || !save_layout_file(profile_path(n).c_str(), l, nullptr)) {
            prof_say(s, "Profile %d couldn't be saved. Is the save folder there?", n);
            break;
        }
        s.layout.profile = n, s.layout.profile_line = true;
        s.base = s.layout;
        prof_refresh(s);
        rt_logf("[touch] profiles: the editor's layout saved in profile %d\n", n);
        prof_say(s, "Saved in profile %d, which the editor edits now: its Save plays with it", n);
        break;
    }
    case PA_NEW_OURS:
    case PA_NEW_EMU: {
        if (used && !again) {
            s.prof_arm = a;
            prof_say(s, "Profile %d holds a layout: tap New again to start it over", n);
            break;
        }
        if (!same_layout(s.layout, s.base) && !again) {  // (T39)
            s.prof_arm = a;
            prof_say(s, "Profile %d has changes you haven't saved: tap again to leave them", s.layout.profile);
            break;
        }
        keep_in_use(s.saved);
        Layout l = defaults(a == PA_NEW_EMU ? KIND_EMU : KIND_OURS);
        slot_into_editor(s, n, l), s.prof_open = false, s.base = s.layout;
        char t[200];
        snprintf(t, sizeof t, T("A new layout in profile %d: Save keeps it and plays with it"), n);
        edit_note(s, t);
        break;
    }
    case PA_DELETE:
        if (!used) prof_say(s, "Profile %d is empty", n);
        else if (n == s.open_slot || n == s.layout.profile) prof_say(s, "Profile %d is in use or being edited: it can't be emptied", n);
        else if (!again) s.prof_arm = a, prof_say(s, "Tap Delete again to empty profile %d", n);
        else if (remove(profile_path(n).c_str()) != 0) prof_say(s, "Profile %d couldn't be emptied", n);
        else prof_refresh(s), prof_say(s, "Profile %d emptied", n), rt_logf("[touch] profiles: profile %d emptied\n", n), profile_mirror(n);
        break;
    }
}
// A finger down while the window is open: a slot picks it, a button acts (lit while held); elsewhere nothing
void prof_tap(State &s, float x, float y) {
    Rect win, slot[PROFILES_N], btn[PA_COUNT];
    float say_y;
    prof_window(s.w, s.h, &win, slot, btn, &say_y);
    for (int i = 0; i < PROFILES_N; i++)
        if (slot[i].in(x, y)) {
            if (s.prof_pick != i) s.prof_arm = -1;
            s.prof_pick = i;
            if (s.prof_used[i]) prof_say(s, s.prof_kind[i] == KIND_EMU ? "Profile %d: an emulator-style layout" : "Profile %d: a port layout", i + 1);
            else prof_say(s, "Profile %d is empty", i + 1);
            tap_due();
            return;
        }
    for (int i = 0; i < PA_COUNT; i++)
        if (btn[i].in(x, y)) {
            s.prof_btn = i;
            prof_action(s, i);
            tap_due();
            return;
        }
}

// ---- the pictures' window (the editor's Image button, a round button picked): the pictures in the profiles' images
// folder, a page of them; one tapped goes on the button. None takes it off; Add pictures opens the screen that copies
// the player's own in (Android's ImportActivity, a desktop's file dialog: runtime/pc_actions.c); the folder is read again
// while the window is open. The pictures are the player's own, and their responsibility. A picture is the control's
// whole look (pic_only: 1.0.1). For (the stick's alone): its base's picture or its knob's
enum { IA_NONE, IA_PREV, IA_NEXT, IA_KNOB, IA_LETTERS, IA_ADD, IA_CLOSE, IA_COUNT };
const int IMG_PAGE = 12;  // (two rows of six)
void img_window(float w, float h, Rect *win, Rect tile[IMG_PAGE], Rect btn[IA_COUNT], float *say_y) {
    float ww = std::min(w * .96f, 1.75f * h), wh = .74f * h, x0 = (w - ww) * .5f, y0 = (h - wh) * .5f;
    *win = {x0, y0, x0 + ww, y0 + wh, true};
    float gap = .016f * h, top = y0 + .095f * h, tw = (ww - gap * 7) / 6, th = .2f * h;
    for (int i = 0; i < IMG_PAGE; i++) {
        float tx = x0 + gap + (i % 6) * (tw + gap), ty = top + (i / 6) * (th + gap);
        tile[i] = {tx, ty, tx + tw, ty + th, true};
    }
    *say_y = top + 2 * th + gap + .045f * h;
    float bh = .1f * h, by0 = y0 + wh - gap - bh, bw = (ww - gap * (IA_COUNT + 1)) / (float)IA_COUNT;
    for (int i = 0; i < IA_COUNT; i++) btn[i] = {x0 + gap + i * (bw + gap), by0, x0 + gap + i * (bw + gap) + bw, by0 + bh, true};
}
bool picture_file(const char *name) {  // (what the window lists: PNG and BMP, which SDL reads; the import makes PNG)
    size_t n = strlen(name);
    if (n < 5 || n >= (size_t)IMAGE_NAME || name[0] == '.') return false;
    const char *e = name + n - 4;
    return !SDL_strcasecmp(e, ".png") || !SDL_strcasecmp(e, ".bmp");
}
void img_scan(State &s) {
    s.img_n = 0;
    if (DIR *d = opendir(images_dir().c_str())) {
        while (dirent *e = readdir(d))
            if (picture_file(e->d_name) && s.img_n < IMG_MAX) snprintf(s.img_names[s.img_n++].n, IMAGE_NAME, "%s", e->d_name);
        closedir(d);
    }
    std::sort(s.img_names, s.img_names + s.img_n, [](const ImgName &a, const ImgName &b) { return SDL_strcasecmp(a.n, b.n) < 0; });
    int pages = std::max(1, (s.img_n + IMG_PAGE - 1) / IMG_PAGE);
    s.img_page = std::clamp(s.img_page, 0, pages - 1);
    s.img_scan_ns = SDL_GetTicksNS();
}
// The picture the window sets for control c: the stick's knob's or the menu pad's Minus's while it picks that, else the
// control's own
char *img_target(State &s, int c) {
    return c == C_STICK && s.img_knob ? s.layout.knob : c == C_MPAD && s.img_minus ? s.layout.image[C_MMINUS] : s.layout.image[c];
}
const char *img_target(const State &s, int c) { return img_target(const_cast<State &>(s), c); }
// (the window's "For:" button: the stick's base or knob, the menu pad or its Minus while it shows)
bool img_has_part(int c) { return c == C_STICK || (c == C_MPAD && mpad_member(C_MMINUS)); }
void img_page_of(State &s) {  // (the page of the picture the button has)
    int c = s.sel >= 0 && s.sel < C_COUNT ? s.sel : -1;
    for (int i = 0; i < s.img_n && c >= 0; i++)
        if (!strcmp(s.img_names[i].n, img_target(s, c))) s.img_page = i / IMG_PAGE;
}
void img_open(State &s) {
    s.img_open = true, s.prof_open = false, s.img_page = 0, s.img_btn = -1;
    // (picked by a tap on the stick's knob or the menu pad's Minus: that one's picture, 1.0.2)
    s.img_knob = s.sel == C_STICK && s.sel_knob, s.img_minus = s.sel == C_MPAD && s.sel_minus && mpad_member(C_MMINUS);
    img_scan(s);
    img_page_of(s);
}
void request_pictures(void);  // (Add pictures: the platform's screen, below)
void img_tap(State &s, float x, float y) {
    Rect win, tile[IMG_PAGE], btn[IA_COUNT];
    float say_y;
    img_window(s.w, s.h, &win, tile, btn, &say_y);
    int c = s.sel >= 0 && s.sel < C_COUNT ? s.sel : -1;
    for (int i = 0; i < IMG_PAGE; i++) {
        int k = s.img_page * IMG_PAGE + i;
        if (k < s.img_n && tile[i].in(x, y) && c >= 0) {
            snprintf(img_target(s, c), IMAGE_NAME, "%s", s.img_names[k].n);
            rt_logf("[touch] layout editor: a picture on %s%s (%s)\n", DEFS[c == C_MPAD && s.img_minus ? C_MMINUS : c].key,
                    c == C_STICK && s.img_knob ? "'s knob" : "",
                    s.img_names[k].n);
            s.img_open = false;
            tap_due();
            return;
        }
    }
    int pages = std::max(1, (s.img_n + IMG_PAGE - 1) / IMG_PAGE);
    for (int i = 0; i < IA_COUNT; i++) {
        if (!btn[i].in(x, y)) continue;
        s.img_btn = i;
        tap_due();
        if (i == IA_NONE && c >= 0) img_target(s, c)[0] = 0, s.img_open = false;
        else if (i == IA_KNOB && c == C_STICK) {
            s.img_knob = !s.img_knob;
            img_page_of(s);
        } else if (i == IA_KNOB && img_has_part(c)) {
            s.img_minus = !s.img_minus;
            img_page_of(s);
        } else if (i == IA_LETTERS && c >= 0 && c != C_STICK) {  // (1.1, A8: the button's letters over its picture)
            int lc = c == C_MPAD && s.img_minus ? C_MMINUS : c;
            s.layout.letters ^= ctl_bit(lc);
        } else if (i == IA_PREV) s.img_page = (s.img_page + pages - 1) % pages;
        else if (i == IA_NEXT) s.img_page = (s.img_page + 1) % pages;
        else if (i == IA_ADD) make_folder(profiles_dir()), make_folder(images_dir()), request_pictures();
        else if (i == IA_CLOSE) s.img_open = false;
        return;
    }
}
// (1.1, A9) Pictures added named after a button go on it by themselves: the Add pictures screen (Android's
// PicturesActivity, a desktop's file dialog: runtime/pc_actions.c) lists what it copied in the images folder's .batch,
// read here at most once a second and then removed. <button>.png goes on that button of the layout in use (the stick's
// knob: stick_knob.png), <weapon>-<button>.png on it with that weapon in hand only (WEAPON_CODE: bow-fire.png); any other
// name stays in the folder for the editor's window. In the editor its layout takes them (Save keeps them); else the
// layout in use and its profile's file at once. A name such pictures are shared by: a whole set goes on in one go
int picture_by_name(Layout &l, const char *file) {
    const char *dot = strrchr(file, '.');
    if (!dot || dot == file) return 0;
    std::string base(file, dot - file);
    size_t dash = base.find('-');
    int w = dash == std::string::npos ? -1 : weapon_by_code(base.c_str(), dash);
    int c = pic_key(w >= 0 ? base.c_str() + dash + 1 : base.c_str());
    if (c < 0) return 0;
    if (w >= 0) wpic_set(l, w, c, file);
    else snprintf(c == PIC_KNOB ? l.knob : l.image[c], IMAGE_NAME, "%s", file);
    rt_logf("[touch] picture %s: on %s%s%s\n", file, pic_key_name(c), w >= 0 ? " with " : "", w >= 0 ? WEAPON_CODE[w] : "");
    return 1;
}
void pictures_batch_poll(State &s, uint64_t now) {
    static uint64_t next;
    if (now < next) return;
    next = now + 1000 * MS;
    std::string path = images_dir() + "/.batch", text;
    if (!read_text(path.c_str(), &text)) return;
    remove(path.c_str());
    int done = 0;
    for (size_t at = 0, end; at < text.size(); at = end + 1) {
        end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string f = text.substr(at, end - at);
        while (!f.empty() && (f.back() == '\r' || f.back() == ' ')) f.pop_back();
        if (f.empty() || f.size() >= (size_t)IMAGE_NAME || f.find('/') != std::string::npos || f.find('\\') != std::string::npos) continue;
        done += picture_by_name(s.layout, f.c_str());
    }
    bool editor = s.edit;
#ifndef __ANDROID__
    editor |= s.hud_edit;
#endif
    rt_logf("[touch] pictures added: %d put on their buttons by name%s\n", done, editor ? " (the editor's layout: Save keeps them)" : "");
    if (!done || editor) return;
    s.layout.profile_line = true;
    s.saved = s.base = s.layout;
    save_layout(s.layout, s.epanel);
    publish_hud(s.layout);
    profile_store(s.layout);
}
// The next way of laying out the attacks. What the corner band would cover goes inside its bend; leaving it, back to
// where it was when the editor opened
void next_style(State &s) {
    int style = (s.layout.style + 1) % STYLE_COUNT;
    s.layout.style = style, g_style = style;
    static const struct { int c; float x, y; } MOVED[3] = {{C_DODGE, .33f, .33f}, {C_SHEATHE, .5f, .5f}, {C_RUN, .325f, .455f}};
    for (const auto &m : MOVED) {
        Layout before = s.saved.style == STYLE_CORNER ? defaults() : s.saved;
        s.layout.x[m.c] = before.x[m.c], s.layout.y[m.c] = before.y[m.c];
        if (style != STYLE_CORNER) continue;
        Geo band = place(s.layout, C_CORNER, s.w, s.h), o = place(s.layout, m.c, s.w, s.h);
        if (band_distance(band, o.c.x, o.c.y, nullptr) < band.r * BAND_T + o.r)
            s.layout.x[m.c] = m.x, s.layout.y[m.c] = m.y;
    }
    if (s.sel >= 0 && s.sel < C_COUNT && !in_editor(s.sel)) s.sel = -1;
}
const int ZONE_SEL = 100;  // (s.sel / a finger's ctl: a HUD part, ZONE_SEL + its HP_*)

void clamp_place(State &s, int i) {
    float wmax = s.w / s.h;
    s.layout.scale[i] = std::clamp(s.layout.scale[i], i == C_CORNER ? .7f : .5f, i == C_CORNER ? 1.3f : 2.2f);
    if (of_mpad(i) && i != C_MPAD) {  // (1.1, A6: a tab or Minus moved on its own, kept on the screen)
        Geo g = place(s.layout, i, s.w, s.h);
        float dx = std::clamp(g.c.x, g.r, std::max(g.r, s.w - g.r)) - g.c.x, dy = std::clamp(g.c.y, g.r, std::max(g.r, s.h - g.r)) - g.c.y;
        s.layout.x[i] += dx / s.h, s.layout.y[i] -= dy / s.h;
        return;
    }
    if (i == C_MPAD) {  // (its whole group on the screen: the tabs above it, Minus below, as place() draws it)
        float k = s.layout.scale[i], hw = MPAD_HALF_W * k;
        s.layout.x[i] = std::clamp(s.layout.x[i], hw, std::max(hw, wmax - hw));
        s.layout.y[i] = std::clamp(s.layout.y[i], MPAD_BELOW * k, std::max(MPAD_BELOW * k, 1.0f - mpad_above() * k));
        return;
    }
    s.layout.x[i] = std::clamp(s.layout.x[i], .03f, wmax - .03f);
    s.layout.y[i] = std::clamp(s.layout.y[i], .03f, .97f);
}

// The part under a finger in the editor: of the frames within a little of it, the smallest (the target camera over the
// minimap); -1 none
int part_hit(const State &s, float x, float y) {
    int best = -1;
    float area = 1e30f, m = .012f * s.h;
    for (int k = 0; k < HP_COUNT; k++) {
        bool live;
        Rect r = part_frame(k, s.edit_prof, s.w, s.h, &live);
        if (x < r.x0 - m || x > r.x1 + m || y < r.y0 - m || y > r.y1 + m) continue;
        float a = (r.x1 - r.x0) * (r.y1 - r.y0);
        if (a < area) area = a, best = k;
    }
    return best;
}
// A part dragged by (dx, dy) pixels, 1:1 on any shape of picture (in canvas units through the squeezes: hud_parts.h), its
// frame kept on the picture (one already past an edge may come back)
void part_move(State &s, int k, float dx, float dy) {
    g_part_moved_ns = SDL_GetTicksNS();  // (the game draws it there: touch_editor_step)
    HudVals &v = s.layout.hud[s.edit_prof][k];
    Pic p = picture(s.w, s.h);
    bool live;
    Rect r = part_frame(k, s.edit_prof, s.w, s.h, &live);
    dx = std::clamp(dx, std::min(0.0f, p.x0 - r.x0), std::max(0.0f, p.x0 + p.w - r.x1));
    dy = std::clamp(dy, std::min(0.0f, p.y0 - r.y0), std::max(0.0f, p.y0 + p.h - r.y1));
    v.dx = std::clamp(v.dx + dx * 1280.0f / p.w / hud_squeeze(), -HUD_DX_MAX, HUD_DX_MAX);
    v.dy = std::clamp(v.dy + dy * 720.0f / p.h / hud_vsqueeze(), -HUD_DY_MAX, HUD_DY_MAX);
    publish_hud(s.layout);
}
// A part sized (whole percents: back at 100 it is the game's size), and moved back onto the picture if it now leaves it
void part_size(State &s, int k, float to) {
    g_part_moved_ns = SDL_GetTicksNS();  // (the game draws it there: touch_editor_step)
    HudVals &v = s.layout.hud[s.edit_prof][k];
    v.k = std::clamp(roundf(to * 100.0f) / 100.0f, HUD_SIZE_MIN, HUD_SIZE_MAX);
    publish_hud(s.layout);
    Pic p = picture(s.w, s.h);
    bool live;
    Rect r = part_frame(k, s.edit_prof, s.w, s.h, &live);
    float dx = r.x1 - r.x0 > p.w ? 0 : r.x0 < p.x0 ? p.x0 - r.x0 : r.x1 > p.x0 + p.w ? p.x0 + p.w - r.x1 : 0;
    float dy = r.y1 - r.y0 > p.h ? 0 : r.y0 < p.y0 ? p.y0 - r.y0 : r.y1 > p.y0 + p.h ? p.y0 + p.h - r.y1 : 0;
    if (dx != 0.0f || dy != 0.0f) part_move(s, k, dx, dy);
}
// A part picked up: an offset the render thread had to move to keep its middle on the picture (saved on another shape of
// window, or with another HUD anchor) is taken in, so that it stays where it shows (the shift is spent: the next frame
// tells the new one)
void part_pickup(State &s, int k) {
    if (g_hud_prof_now != s.edit_prof) return;
    HudVals &v = s.layout.hud[s.edit_prof][k];
    float fx = g_hud_shift_dx[k], fy = g_hud_shift_dy[k];
    bool custom = v.dx != 0.0f || v.dy != 0.0f || v.k != 1.0f || v.hidden;
    if (!custom || !std::isfinite(fx) || !std::isfinite(fy) || (fx == 0.0f && fy == 0.0f)) return;
    v.dx = std::clamp(v.dx + fx, -HUD_DX_MAX, HUD_DX_MAX), v.dy = std::clamp(v.dy + fy, -HUD_DY_MAX, HUD_DY_MAX);
    g_hud_shift_dx[k] = 0.0f, g_hud_shift_dy[k] = 0.0f;
    publish_hud(s.layout);
}
// The panel's buttons. Reset: what is picked, back to its default; Defaults: the touch controls (while their HUD shows)
// and the HUD shown, the other HUD kept; the HUD switch: the touch controls' or the one without them, the game showing
// it live (g_hud_edit_prof)
// The touch layout editor shows and edits the touch controls with their HUD; with MoveHUD Off there is one HUD for all,
// the one the touch controls play over, so they show and move with it (they were left out: only the HUD moved, #189)
static bool edit_controls(const State &s) { return s.edit_prof == HUD_TOUCH || !config_live_touch_hud(); }

void edit_button(State &s, int i) {
    int part = s.sel >= ZONE_SEL ? s.sel - ZONE_SEL : -1, c = s.sel >= 0 && s.sel < C_COUNT ? s.sel : -1;
    bool touch = edit_controls(s);
    switch (i) {
    case E_SMALLER:
    case E_BIGGER: {
        float by = i == E_BIGGER ? .1f : -.1f;
        if (part >= 0) part_size(s, part, s.layout.hud[s.edit_prof][part].k + by);
        else if (c >= 0) s.layout.scale[c] += by, clamp_place(s, c);
        else if (s.sel == SEL_PANEL) {  // (about the button pressed: it stays under the finger)
            Rect p, b[E_COUNT];
            editor_panel(s.epanel, s.w, s.h, &p, b);
            panel_resize(s, s.epanel.k + by, (b[i].x0 + b[i].x1) * .5f, (b[i].y0 + b[i].y1) * .5f);
        } else if (s.sel == SEL_BARS) bars_size(s, s.layout.bars_k + by);
        else if (s.sel == SEL_WHEEL) wheel_size(s, s.layout.wheel_k + by);
        break;
    }
    case E_HIDE:  // (not the item bar with the touch controls: hud_hide_ok; a control of the emulator-style layout's)
        if (part >= 0 && hud_hide_ok(s.edit_prof, part)) {
            s.layout.hud[s.edit_prof][part].hidden = !s.layout.hud[s.edit_prof][part].hidden;
            publish_hud(s.layout);
        } else if (c >= 0 && hideable(c)) {
            s.layout.off ^= ctl_bit(c);
            publish_hud(s.layout);
        }
        break;
    case E_RESET:
        if (part >= 0) s.layout.hud[s.edit_prof][part] = hud_default(), publish_hud(s.layout);
        else if (c >= 0) def_place(s.layout.kind, c, &s.layout.x[c], &s.layout.y[c]), s.layout.scale[c] = 1.0f;
        else if (s.sel == SEL_PANEL) s.epanel = EditPanel{};  // (the panel: its usual place and size)
        else if (s.sel == SEL_FPS) s.layout.fps_x = s.layout.fps_y = -1.0f, publish_hud(s.layout);  // (its own place)
        else if (s.sel == SEL_BARS) bars_reset(s);  // (their own place, at the top, and size)
        else if (s.sel == SEL_WHEEL) wheel_reset(s);  // (1.2.1: the middle, at its size)
        break;
    case E_HOLD:  // (a tap holds it down, the next lets it go: S13)
        if (holdable(c)) {
            s.layout.hold ^= ctl_bit(c);
            rt_logf("[touch] layout editor: %s %s by a tap\n", DEFS[c].key, s.layout.hold >> c & 1 ? "held" : "no longer held");
        }
        break;
    case E_IMAGE:
        if (image_ok(c)) img_open(s);
        break;
    case E_PROFILES:
        prof_open(s);
        break;
    case E_SET:
        if (!touch) break;
        g_edit_set = g_edit_set.load() == 1 ? 0 : 1;
        if (part < 0 && s.sel != SEL_PANEL) s.sel = -1;
        break;
    case E_STYLE:
        if (touch && !ranged_layout()) next_style(s);
        break;
    case E_PROF:
        s.edit_prof = touch ? HUD_PLAIN : HUD_TOUCH, g_hud_edit_prof = s.edit_prof;
        if (part < 0 && s.sel != SEL_PANEL) s.sel = -1;  // (a control: none in the HUD without them)
        rt_logf("[touch] layout editor: the HUD %s the touch controls\n", touch ? "without" : "with");
        break;
    case E_DEFAULTS: {  // (the kind's own: the profile stays the one it is)
        Layout was = s.layout;
        if (touch) s.layout = defaults(was.kind), s.layout.profile = was.profile, s.layout.profile_line = was.profile_line;
        memcpy(s.layout.combo, was.combo, sizeof was.combo);  // (the combined buttons stay: S2)
        for (int p = 0; p < HUD_PROFILES; p++)
            for (int k = 0; k < HP_COUNT; k++) s.layout.hud[p][k] = p == s.edit_prof ? hud_default() : was.hud[p][k];
        s.layout.wheel_x = s.layout.wheel_y = -1.0f, s.layout.wheel_k = 1.0f;  // (1.2.1: in both HUDs' editor)
        publish_hud(s.layout);
        g_style = s.layout.style;
        break;
    }
    default:
        edit_end(s, i == E_SAVE);
    }
}

void edit_event(State &s, const SDL_Event *e, float x, float y) {
    if (e->type == SDL_EVENT_FINGER_DOWN) {
        Finger *f = nullptr;
        for (Finger &g : s.f)
            if (g.kind == F_NONE) { f = &g; break; }
        if (!f) return;
        *f = {};
        f->id = e->tfinger.fingerID, f->x = f->x0 = x, f->y = f->y0 = y, f->ctl = -1;
        if (s.prof_open || s.img_open) {  // (a window over the editor: its own, nothing under it)
            f->kind = F_MENU, f->ctl = -1;
            if (s.prof_open) prof_tap(s, x, y);
            else img_tap(s, x, y);
            return;
        }
        Rect panel, btn[E_COUNT], grab;
        editor_panel(s.epanel, s.w, s.h, &panel, btn, &grab);
        // (taps in a row where the panel's - or + was press it again, though the panel it sizes slid at the screen's edge
        // and put another button there)
        uint64_t now = SDL_GetTicksNS();
        int again = s.rep_btn >= 0 && now - s.rep_ns < PANEL_REPEAT && s.rep_at.in(x, y) ? s.rep_btn : -1;
        for (int i = 0; i < E_COUNT; i++)
            if (i == again || (again < 0 && btn[i].in(x, y))) {
                f->kind = F_MENU, f->ctl = i;  // (held until it lifts: nothing under it moves; the button it lights)
                bool sizing = s.sel == SEL_PANEL && (i == E_SMALLER || i == E_BIGGER);
                edit_button(s, i);
                if (sizing) s.rep_btn = i, s.rep_ns = now, s.rep_at = again < 0 ? btn[i] : s.rep_at;
                else s.rep_btn = -1;
                if (!s.edit) f->kind = F_NONE;
                return;
            }
        s.rep_btn = -1;
        Finger *drag = nullptr;
        for (Finger &g : s.f)
            if (&g != f && g.kind == F_EDIT && grabbed(g.ctl)) drag = &g;
        if (drag) {  // a second finger: pinch what the first one drags, a control, a part or the panel
            s.pinch = true, s.pinch_d0 = std::max(1.0f, hypotf(x - drag->x, y - drag->y));
            s.pinch_s0 = drag->ctl == SEL_PANEL ? s.epanel.k
                       : drag->ctl == SEL_BARS ? s.layout.bars_k
                       : drag->ctl == SEL_WHEEL ? s.layout.wheel_k
                       : drag->ctl >= ZONE_SEL ? s.layout.hud[s.edit_prof][drag->ctl - ZONE_SEL].k : s.layout.scale[drag->ctl];
            f->kind = F_EDIT;
            return;
        }
        // the panel's title strip: the panel, picked and dragged, over what is under it. A little past its edges (not into
        // the buttons below it) it is the panel only where nothing else is: a control or a part there stays the one picked
        auto strip = [&](float m) { return x >= grab.x0 - m && x <= grab.x1 + m && y >= grab.y0 - m && y <= grab.y1; };
        if (strip(0.0f)) {
            f->kind = F_EDIT, f->ctl = SEL_PANEL;
            s.sel = SEL_PANEL;
            return;
        }
        // a control (with the touch controls' HUD), else the item wheel's stand-in, else a part of the game's HUD, else the
        // panel's face (nothing moves), else the panel by its title strip's edge
        int c = edit_controls(s) ? hit(s.layout, x, y, s.w, s.h, nullptr, 1.5f, true, false, true) : -1;
        s.sel_knob = s.sel_minus = false;  // (a tap on the stick's knob or on Minus: the picture window sets theirs, 1.0.2)
        if (c == C_STICK) {
            Geo g = place(s.layout, C_STICK, s.w, s.h);
            s.sel_knob = hypotf(x - g.c.x, y - g.c.y) < g.r * KNOB * 1.2f;
        } else if (c == C_MPAD && mpad_member(C_MMINUS)) {
            Geo g = place(s.layout, C_MMINUS, s.w, s.h), p = place(s.layout, C_MPAD, s.w, s.h);
            s.sel_minus = hypotf(x - g.c.x, y - g.c.y) / g.r < hypotf(x - p.c.x, y - p.c.y) / p.r;
        }
        // (1.2.1: the item wheel's stand-in, its ring, its page buttons or its plate: over the HUD's parts, which it lies
        // over - all of it that shows takes the finger)
        if (c < 0 && !panel.in(x, y) && (wheel_over(s, x, y) || wheel_plate_over(s, x, y))) c = SEL_WHEEL;
        Rect fps;
        if (c < 0 && fps_frame(s.w, s.h, &fps) && fps.in(x, y)) c = SEL_FPS;  // (the FPS counter, over the HUD's parts)
        Rect bars;
        if (c < 0 && bars_frame(s.w, s.h, &bars) && bars.in(x, y)) c = SEL_BARS;  // (the monster health bars, too)
        if (c < 0) {
            int k = part_hit(s, x, y);
            if (k >= 0) c = ZONE_SEL + k;
        }
        if (c < 0 && panel.in(x, y)) { f->kind = F_MENU; return; }
        if (c < 0 && strip(.02f * s.h)) c = SEL_PANEL;
        f->kind = F_EDIT, f->ctl = c;
        s.sel = c;
        if (c >= ZONE_SEL) part_pickup(s, c - ZONE_SEL);
        return;
    }
    Finger *f = finger(s, e->tfinger.fingerID);
    if (!f) return;
    if (e->type == SDL_EVENT_FINGER_MOTION) {
        float dx = x - f->x, dy = y - f->y;
        f->x = x, f->y = y;
        if (f->kind != F_EDIT) return;
        if (s.pinch) {
            Finger *a = nullptr, *b = nullptr;
            for (Finger &g : s.f)
                if (g.kind == F_EDIT) (a ? b : a) = &g;
            int c = a && grabbed(a->ctl) ? a->ctl : b && grabbed(b->ctl) ? b->ctl : -1;
            if (a && b && grabbed(c)) {
                float by = hypotf(a->x - b->x, a->y - b->y) / s.pinch_d0;
                if (c == SEL_PANEL) {  // (about its middle)
                    Rect p, bt[E_COUNT];
                    editor_panel(s.epanel, s.w, s.h, &p, bt);
                    panel_resize(s, s.pinch_s0 * by, (p.x0 + p.x1) * .5f, (p.y0 + p.y1) * .5f);
                } else if (c == SEL_BARS) bars_size(s, s.pinch_s0 * by);
                else if (c == SEL_WHEEL) wheel_size(s, s.pinch_s0 * by);
                else if (c >= ZONE_SEL) part_size(s, c - ZONE_SEL, s.pinch_s0 * by);
                else s.layout.scale[c] = s.pinch_s0 * by, clamp_place(s, c);
            }
        } else if (f->ctl == SEL_PANEL) {
            panel_move(s, dx, dy);
        } else if (f->ctl == SEL_FPS) {
            fps_move(s, dx, dy);
        } else if (f->ctl == SEL_BARS) {
            bars_move(s, dx, dy);
        } else if (f->ctl == SEL_WHEEL) {
            wheel_move(s, dx, dy);
        } else if (f->ctl >= ZONE_SEL) {
            part_move(s, f->ctl - ZONE_SEL, dx, dy);
        } else if (f->ctl >= 0) {
            if ((f->ctl == C_ITEML || f->ctl == C_ITEMR || f->ctl == C_RUNLOCK || f->ctl == C_WHEEL) && !arrow_placed(s.layout, f->ctl))
                pin_arrow(s, f->ctl);
            bool member = of_mpad(f->ctl) && f->ctl != C_MPAD;  // (1.1, A6: its offset from the pad, right and up)
            s.layout.x[f->ctl] += (DEFS[f->ctl].right && !member ? -dx : dx) / s.h;
            s.layout.y[f->ctl] -= dy / s.h;
            clamp_place(s, f->ctl);
        }
        return;
    }
    if (f->kind == F_EDIT) s.pinch = false;
    if (f->kind == F_MENU) s.prof_btn = s.img_btn = -1;  // (a window's button no longer held)
    f->kind = F_NONE;
}

#ifndef __ANDROID__
// ---- the HUD editor (a desktop's, with the mouse): every part of the HUD the touch layout editor offers (the clock,
// health and stamina, the sharpness and gauges, the party, the minimap, the target camera, the item bar, the Hunter
// Arts), in the HUD shown with the touch controls hidden (HUD_PLAIN: a keyboard, a controller; the touch editor's
// HUD: controller), from where the game puts them. Framed and named as in the touch editor, where they are drawn or
// where they would be (outside a hunt, hidden: part_frame); a part dragged moves, the wheel over it sizes it. A panel
// in one row: what is picked (- / +, hide or show, back to its default), then the layout profiles (the touch layout
// editor's window: the same ten), defaults (every part), cancel and save; Esc cancels. The FPS counter, while it
// shows, is picked and dragged as a part
enum { H_SMALLER, H_BIGGER, H_HIDE, H_RESET, H_PROFILES, H_DEFAULTS, H_CANCEL, H_SAVE, H_COUNT };
const int HUD_DRAG_FPS = 1000;  // (s.hud_drag: the FPS counter's plate)
const int HUD_DRAG_BARS = 1001;  // (...the monster health bars)
const int HUD_DRAG_WHEEL = 1002;  // (...the item wheel's stand-in, 1.2.1)
void hud_panel(float w, float h, Rect *panel, Rect btn[H_COUNT]) {
    float pw = std::min(w * .94f, 1.75f * h), ph = .2f * h, x0 = (w - pw) * .5f, y0 = (h - ph) * .4f;
    *panel = {x0, y0, x0 + pw, y0 + ph, true};
    // (the picked part's four, then the rest a little apart)
    float gap = .015f * h, split = 2.0f * gap, bw = (pw - gap * (H_COUNT + 1) - split) / H_COUNT;
    float by0 = y0 + ph * .5f, by1 = y0 + ph - gap;
    for (int i = 0; i < H_COUNT; i++) {
        float bx = x0 + gap + i * (bw + gap) + (i >= H_PROFILES ? split : 0.0f);
        btn[i] = {bx, by0, bx + bw, by1, true};
    }
}
// The part under the pointer (window pixels, on a w x h window): of the frames within a little of it, the smallest (the
// target camera over the minimap), as the touch editor's part_hit; none over the panel's buttons
int hud_over(float x, float y, float w, float h) {
    Rect panel, btn[H_COUNT];
    hud_panel(w, h, &panel, btn);
    for (int i = 0; i < H_COUNT; i++)
        if (btn[i].in(x, y)) return -1;
    int best = -1;
    float area = 1e30f, m = .012f * h;
    for (int k = 0; k < HP_COUNT; k++) {
        bool live;
        Rect r = part_frame(k, HUD_PLAIN, w, h, &live);
        if (x < r.x0 - m || x > r.x1 + m || y < r.y0 - m || y > r.y1 + m) continue;
        float a = (r.x1 - r.x0) * (r.y1 - r.y0);
        if (a < area) area = a, best = k;
    }
    return best;
}
void hud_cursor(bool move) {  // (the pointer over a part: the system's four arrows)
    static SDL_Cursor *arrows;
    static bool on;
    if (move == on) return;
    if (move && !arrows) arrows = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_MOVE);
    on = move;
    SDL_SetCursor(move && arrows ? arrows : SDL_GetDefaultCursor());
}
// The finger working it let go of (the editor closed, or the port's menu came over it, while it was down)
void hud_let_go(State &s) {
    if (s.hud_fingered) s.hud_lifting = true, s.hud_lift = s.hud_finger, s.hud_fingered = false;
}
void hud_hold_end(State &s) {  // (the press that closed it is up: the mouse is the game's again)
    g_hud_hold = false;
    hud_asked(s);
}
void hud_edit_begin(State &s) {
    s.hud_request = false;
    if (s.hud_edit || s.edit) {  // (open already, or the touch layout editor is: one at a time, nothing of it lost)
        hud_asked(s);
        return;
    }
    s.hud_edit = true, s.sel = -1, s.hud_btn = s.hud_drag = -1, s.hud_fingered = false;
    s.open_slot = s.layout.profile, s.prof_open = s.img_open = false, s.note_until = 0;
    // (the HUD without the touch controls, shown live as it is edited: part_size and part_pickup go by edit_prof)
    s.edit_prof = HUD_PLAIN, g_hud_edit_prof = HUD_PLAIN;
    s.saved = s.base = s.layout;
    drop_fingers(s);
    s.hud_px = s.hud_py = -1e9f;  // (where the pointer is: the button under it lights at once)
    SDL_Window *win = ui_window();
    int ww = 0, wh = 0, pw = 0, ph = 0;
    float mx = 0, my = 0;
    if (win && SDL_GetWindowSize(win, &ww, &wh) && SDL_GetWindowSizeInPixels(win, &pw, &ph) && ww > 0 && wh > 0) {
        SDL_GetMouseState(&mx, &my);
        s.w = (float)pw, s.h = (float)ph, s.hud_px = mx * pw / ww, s.hud_py = my * ph / wh;
    }
    g_hud_edit = true;
    hud_asked(s);
    rt_logf("[touch] HUD editor\n");
}
void hud_edit_end(State &s, bool keep) {
    if (keep) {  // (the layout in use and its profile, as the touch layout editor's Save)
        if (s.layout.profile != s.saved.profile) keep_in_use(s.saved);  // (another profile in use from now: T39)
        s.layout.profile_line = true;
        save_layout(s.layout, s.epanel), s.saved = s.layout;
        if (!profile_store(s.layout)) {
            char t[200];
            snprintf(t, sizeof t, T("The layout is in use, but profile %d couldn't be saved in its folder. Is the save folder there?"),
                     s.layout.profile);
            overlay_notice(T("Control profiles"), t);
        }
    } else {
        s.layout = s.saved;
    }
    s.prof_open = false;
    publish_hud(s.layout);
    g_hud_edit_prof = -1;
    s.hud_edit = false, s.sel = -1, s.hud_btn = s.hud_drag = -1;
    hud_let_go(s);  // (the finger that tapped Save or Cancel: its lift is no touch on the game)
    // (the left button that pressed Save or Cancel, or held through Esc: the rest of that press stays the editor's, no
    // touch for Forge's plugins and no capture of the mouse until it is up)
    g_hud_hold = (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK) != 0;
    g_hud_edit = false;
    hud_asked(s);
    hud_cursor(false);
}
// The panel's buttons: - / + (10% a click), Hide / Show and Reset for the picked part; Defaults puts every part back
// where the game has it, at its size, shown (the touch controls' HUD kept); Cancel, Save
void hud_button(State &s, int i) {
    int k = s.sel >= ZONE_SEL ? s.sel - ZONE_SEL : -1;
    HudVals *v = k >= 0 ? &s.layout.hud[HUD_PLAIN][k] : nullptr;
    switch (i) {
    case H_SMALLER:
    case H_BIGGER:
        if (v) part_size(s, k, v->k + (i == H_BIGGER ? .1f : -.1f));
        else if (s.sel == SEL_BARS) bars_size(s, s.layout.bars_k + (i == H_BIGGER ? .1f : -.1f));
        else if (s.sel == SEL_WHEEL) wheel_size(s, s.layout.wheel_k + (i == H_BIGGER ? .1f : -.1f));
        break;
    case H_HIDE:
        if (v) v->hidden = !v->hidden, publish_hud(s.layout);
        break;
    case H_RESET:
        if (v) *v = hud_default(), publish_hud(s.layout);
        else if (s.sel == SEL_FPS) s.layout.fps_x = s.layout.fps_y = -1.0f, publish_hud(s.layout);
        else if (s.sel == SEL_BARS) bars_reset(s);
        else if (s.sel == SEL_WHEEL) wheel_reset(s);
        break;
    case H_PROFILES:
        prof_open(s);
        break;
    case H_DEFAULTS:
        for (HudVals &d : s.layout.hud[HUD_PLAIN]) d = hud_default();
        bars_reset(s);  // (the monster health bars too: one place for both HUDs)
        wheel_reset(s);  // (1.2.1: and the item wheel)
        break;
    default:
        hud_edit_end(s, i == H_SAVE);
    }
}
void hud_press(State &s, float x, float y) {
    Rect panel, btn[H_COUNT];
    hud_panel(s.w, s.h, &panel, btn);
    s.hud_btn = s.hud_drag = -1;
    if (s.prof_open) {  // (the profiles' window over it: its own)
        prof_tap(s, x, y);
        return;
    }
    for (int i = 0; i < H_COUNT; i++)
        if (btn[i].in(x, y)) {
            s.hud_btn = i;  // (lit while held)
            hud_button(s, i);
            return;
        }
    if (!panel.in(x, y) && (wheel_plate_over(s, x, y) || wheel_over(s, x, y))) {  // (1.2.1: the item wheel's stand-in,
        s.sel = SEL_WHEEL, s.hud_drag = HUD_DRAG_WHEEL, s.hud_px = x, s.hud_py = y;  // its plate or its ring: over the
        return;                                                                      // parts, which it lies over)
    }
    Rect fps;  // (the FPS counter, over the parts)
    if (!panel.in(x, y) && fps_frame(s.w, s.h, &fps) && fps.in(x, y)) {
        s.sel = SEL_FPS, s.hud_drag = HUD_DRAG_FPS, s.hud_px = x, s.hud_py = y;
        return;
    }
    Rect bars;  // (the monster health bars, over the parts too)
    if (!panel.in(x, y) && bars_frame(s.w, s.h, &bars) && bars.in(x, y)) {
        s.sel = SEL_BARS, s.hud_drag = HUD_DRAG_BARS, s.hud_px = x, s.hud_py = y;
        return;
    }
    int k = hud_over(x, y, s.w, s.h);
    if (k < 0 && panel.in(x, y)) return;  // (the panel's face: nothing under it moves)
    s.sel = k >= 0 ? ZONE_SEL + k : -1;
    if (k < 0) return;
    // (a part the render thread keeps on the picture, its offset from another shape of window or HUD anchor: picked
    // up where it shows, and saved so)
    part_pickup(s, k);
    HudVals &v = s.layout.hud[HUD_PLAIN][k];
    bool live;
    s.hud_drag = k, s.hud_x0 = x, s.hud_y0 = y, s.hud_ox = v.dx, s.hud_oy = v.dy;
    s.hud_fr = part_frame(k, HUD_PLAIN, s.w, s.h, &live);
}
// The pointer moved: the part being dragged follows it from where it was picked up, in the canvas' units as in the
// touch layout editor, its frame kept on the picture (one already past an edge may come back; one wider or taller
// than the picture, sized up: its middle)
void hud_move(State &s, float x, float y) {
    float was_x = s.hud_px, was_y = s.hud_py;
    s.hud_px = x, s.hud_py = y;
    if (s.hud_drag == HUD_DRAG_FPS) {
        fps_move(s, x - was_x, y - was_y);
        return;
    }
    if (s.hud_drag == HUD_DRAG_BARS) {
        bars_move(s, x - was_x, y - was_y);
        return;
    }
    if (s.hud_drag == HUD_DRAG_WHEEL) {
        wheel_move(s, x - was_x, y - was_y);
        return;
    }
    if (s.hud_drag < 0) {
        hud_cursor(s.hud_btn < 0 && (hud_over(x, y, s.w, s.h) >= 0 || wheel_over(s, x, y) || wheel_plate_over(s, x, y)));
        return;
    }
    int k = s.hud_drag;
    Pic p = picture(s.w, s.h);
    Rect r = s.hud_fr;
    if (r.x1 - r.x0 > p.w) r.x0 = r.x1 = (r.x0 + r.x1) * .5f;
    if (r.y1 - r.y0 > p.h) r.y0 = r.y1 = (r.y0 + r.y1) * .5f;
    float dx = std::clamp(x - s.hud_x0, std::min(0.0f, p.x0 - r.x0), std::max(0.0f, p.x0 + p.w - r.x1));
    float dy = std::clamp(y - s.hud_y0, std::min(0.0f, p.y0 - r.y0), std::max(0.0f, p.y0 + p.h - r.y1));
    HudVals &v = s.layout.hud[HUD_PLAIN][k];
    v.dx = std::clamp(s.hud_ox + dx * 1280.0f / p.w / hud_squeeze(), -HUD_DX_MAX, HUD_DX_MAX);
    v.dy = std::clamp(s.hud_oy + dy * 720.0f / p.h / hud_vsqueeze(), -HUD_DY_MAX, HUD_DY_MAX);
    publish_hud(s.layout);
}
void hud_release(State &s) { s.hud_btn = s.hud_drag = -1, s.prof_btn = -1; }
void hud_wheel(State &s, float x, float y, int notches) {  // (over a part, or else the picked one: 5% a notch)
    if (!notches || s.hud_drag >= 0) return;  // (not while one is dragged: its frame at the drag's start holds)
    if (s.prof_open) return;
    if (wheel_over(s, x, y) || wheel_plate_over(s, x, y)) {  // (1.2.1: the item wheel's stand-in under the pointer)
        s.sel = SEL_WHEEL;
        wheel_size(s, s.layout.wheel_k + notches * .05f);
        return;
    }
    Rect bars;  // (the monster health bars under the pointer, or picked: their size)
    bool on_bars = bars_frame(s.w, s.h, &bars) && bars.in(x, y);
    if (on_bars || (s.sel == SEL_BARS && hud_over(x, y, s.w, s.h) < 0)) {
        s.sel = SEL_BARS;
        bars_size(s, s.layout.bars_k + notches * .05f);
        return;
    }
    int k = hud_over(x, y, s.w, s.h);
    if (k < 0 && s.sel == SEL_WHEEL) {  // (1.2.1: the item wheel's stand-in picked)
        s.sel = SEL_WHEEL;
        wheel_size(s, s.layout.wheel_k + notches * .05f);
        return;
    }
    if (k < 0 && s.sel >= ZONE_SEL) k = s.sel - ZONE_SEL;
    if (k < 0) return;
    s.sel = ZONE_SEL + k;
    part_size(s, k, s.layout.hud[HUD_PLAIN][k].k + notches * .05f);
}
// A touch screen: its first finger is the pointer, while the editor is open and the port's menu is not over it
void hud_finger(State &s, const SDL_Event *e, float x, float y) {
    SDL_FingerID id = e->tfinger.fingerID;
    bool up = e->type == SDL_EVENT_FINGER_UP || e->type == SDL_EVENT_FINGER_CANCELED;
    if (s.hud_lifting && id == s.hud_lift) {  // (one it let go of: nothing more of it)
        if (up) s.hud_lifting = false;
        return;
    }
    if (e->type == SDL_EVENT_FINGER_DOWN) {
        if (s.hud_fingered || !s.hud_edit || overlay_menu_open()) return;
        s.hud_fingered = true, s.hud_finger = id;
        s.hud_px = x, s.hud_py = y;
        hud_press(s, x, y);
        return;
    }
    if (!s.hud_fingered || id != s.hud_finger) return;
    if (!s.hud_edit || overlay_menu_open()) {  // (closed, or under the menu now: let go of)
        hud_let_go(s), hud_release(s);
        if (up) s.hud_lifting = false;
        return;
    }
    hud_move(s, x, y);
    if (up) s.hud_fingered = false, hud_release(s), s.hud_px = s.hud_py = -1e9f;
}
#endif

}  // namespace

uint64_t aim_hold_ns(void);  // (the game's R held this long is never a tap: touch_lock_shot's)
extern "C" bool touch_event(const SDL_Event *e) {
    if (e->type != SDL_EVENT_FINGER_DOWN && e->type != SDL_EVENT_FINGER_MOTION && e->type != SDL_EVENT_FINGER_UP &&
        e->type != SDL_EVENT_FINGER_CANCELED)
        return false;
    TapAfterUnlock tap_after;  // (declared first: it runs after the lock is released)
    TreeAfterUnlock tree_after;  // (the same)
    std::lock_guard<std::mutex> l(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    uint64_t now = SDL_GetTicksNS();
#ifndef __ANDROID__
    // The HUD editor's own fingers, and the rest of one it let go of (the tap that closed it, the port's menu opened
    // over it), are no touch for the touch controls: a desktop's wait for a finger on the game itself
    SDL_FingerID fid = e->tfinger.fingerID;
    if (e->type == SDL_EVENT_FINGER_DOWN) {  // (a new touch: an id it kept, whose lift never came, is free again)
        if (s.hud_lifting && fid == s.hud_lift) s.hud_lifting = false;
        if (s.hud_fingered && fid == s.hud_finger) s.hud_fingered = false, hud_release(s);
    }
    bool hud_own = (s.hud_edit && !overlay_menu_open()) || (s.hud_fingered && fid == s.hud_finger) ||
                   (s.hud_lifting && fid == s.hud_lift);
    s.last_ns = now, s.touched = s.touched || !hud_own;
#else
    s.last_ns = now, s.touched = true;
#endif
    SDL_Window *win = ui_window();
    int pw = 0, ph = 0;
    if (win) SDL_GetWindowSizeInPixels(win, &pw, &ph);
    if (pw <= 0 || ph <= 0) return true;
    s.w = (float)pw, s.h = (float)ph;
    float x = e->tfinger.x * s.w, y = e->tfinger.y * s.h;
    if (e->type == SDL_EVENT_FINGER_DOWN) s.input_ns = now;  // (v12: the player's own, anywhere: resume_run)
    if (s.edit && !overlay_menu_open()) { edit_event(s, e, x, y); return true; }
#ifndef __ANDROID__
    if (hud_own) { hud_finger(s, e, x, y); return true; }
#endif
    if (e->type == SDL_EVENT_FINGER_DOWN) {
        Finger *f = nullptr;
        for (Finger &g : s.f)
            if (g.kind == F_NONE) { f = &g; break; }
        if (!f) return true;
        *f = {};
        f->id = e->tfinger.fingerID, f->x = f->x0 = x, f->y = f->y0 = y, f->t0 = now, f->home = -1;
        // (another finger down: no long press hides the controls, neither this one's nor one held already - multi-touch is
        // a thumb on the stick and one on the camera, not a press on an empty spot)
        bool alone = true;
        for (Finger &g : s.f)
            if (&g != f && g.kind != F_NONE) alone = false, g.hold_ok = false;
        // (1.0.2, after tabarong's floating chat) the chat window afloat over the game (settings_panel.h): the chat button
        // over it first, then the window's own controls take the finger as the menu's; anywhere else - the blank part of
        // the window too - it is the game's, as with the menu closed, and while typing such a tap closes the window and the
        // phone's keyboard as well
        bool to_menu_too = overlay_menu_open();
        if (to_menu_too && overlay_chat_floating()) {
            if (chat_bubble_down(x / s.w, y / s.h)) {  // (a tap closes the window: chat_port.cpp)
                f->kind = F_CHAT;
                return true;
            }
            to_menu_too = settings_panel_chat_claims(x / s.w, y / s.h);
            if (!to_menu_too && settings_panel_chat_typing()) {
                settings_panel_chat_request(SETTINGS_CHAT_CLOSE);
                rt_logf("[touch] a tap away from the chat window while typing: it closes, the keyboard too\n");
            }
        }
        if (to_menu_too) {
            f->kind = F_MENU;
            bool other = false;
            for (Finger &g : s.f)
                if (&g != f && g.kind == F_MENU && g.part) other = true;
            f->part = !other;  // (the menu's mouse: the first finger only)
            if (f->part) to_menu(e);
            return true;
        }
        if (g_text_plate && text_plate(s.w, s.h).in(x, y)) {  // (the keyboard plate: the menu's keyboard for the entry)
            f->kind = F_MENU;  // (nothing more of it until it lifts)
            rt_logf("[touch] the keyboard plate: the menu's keyboard view for the game's text\n");
            if (!overlay_menu_open()) overlay_toggle_settings();
            settings_panel_request_view(SETTINGS_VIEW_GAME_TEXT);
            tap_due();
            return true;
        }
        if (!g_visible && !s.auto_wait) {
            int part = 0;
            if (g_gear_only && hit(s.layout, x, y, s.w, s.h, &part, 1.22f, false, s.menu) == C_SETTINGS) {
                f->kind = F_BUTTON, f->ctl = C_SETTINGS, f->part = part;  // (a tap opens the menu, as when they show)
                tap_due();
                return true;
            }
            pad_hidden_tap(s, now);
            // (a controller in the hands, a handheld's own: a tap on a Hunter Art's panel still performs it, without
            // letting go of the stick to reach the d-pad, #48)
            if (g_gear_only && !s.menu && config_live_touch_show(TB_ARTS_PAD)) {  // ([Touch] ArtsWithController)
                Zones z = zones();
                if (zone_rect(z, HP_ARTS, s.w, s.h).in(x, y)) {
                    f->kind = F_ARTS, f->part = art_row_at(z, s.w, s.h, y);
                    return true;
                }
            }
            if (chat_bubble_down(x / s.w, y / s.h)) {  // (the chat button: runtime/chat_port.cpp)
                f->kind = F_CHAT;
                return true;
            }
            f->kind = F_CAMERA;  // (hidden: a drag still turns the camera)
            f->hold_ok = alone;  // (held still, the controls the player hid show again: touch_input)
            f->cam_off = cam_left(s, x);
            return true;
        }
        Zones z = zones();
        // (in a menu of the game's the HUD's parts take no finger: a finger there is a drag that moves the cursor)
        Rect none = {0, 0, 0, 0, false}, item = zone_rect(z, HP_ITEMS, s.w, s.h), arts = s.menu ? none : zone_rect(z, HP_ARTS, s.w, s.h);
        // the sprint lock's circle, lit while the run goes on by itself: a tap there ends it, as touching the stick does
        // (the finger is no control's then)
        if (s.run_lock && !s.stick_on && on_lock_circle(s, x, y)) {
            run_end(s, "the lock circle touched");
            tap_due();
            return true;
        }
        // (1.1, A15) the sprint lock's circle as a button of its own ([Touch] AutoRunButton, off): shown where it is (above
        // the stick, or where the editor put it) whenever a run can lock, a tap there starts the locked run - the hunter
        // runs forward by itself, steered with the camera - and another tap, the stick, the weapon or a menu end it
        if (config_live_touch_show(TB_RUN_BUTTON) && !s.run_lock && s.run_can && !s.stick_on && on_lock_circle(s, x, y)) {
            s.run_lock = s.run_free = true;
            tap_due();
            rt_logf("[touch] run locked (the auto-run button)\n");
            return true;
        }
        int part = 0, c = hit(s.layout, x, y, s.w, s.h, &part, 1.22f, false, s.menu);
        if ((c == C_R || c == C_DODGE || c == C_CORNER || c == C_RSECOND || c == C_AMMO_UP || c == C_AMMO_DOWN) && item.in(x, y))
            c = -1;  // (narrow screens: their default places, and B's in layouts saved before, reach the item bar)
        int arrow = 0;
        if (c < 0 && item.ok && !s.menu && config_live_touch_show(TB_ITEM_ARROWS))
            for (int d = -1; d <= 1; d += 2) {
                Geo g = place(s.layout, d < 0 ? C_ITEML : C_ITEMR, s.w, s.h);
                if (hypotf(x - g.c.x, y - g.c.y) < g.r * 1.2f) arrow = d;
            }
        // the chat button (runtime/chat_port.cpp), where no control is: the controls keep their place over it
        if (c < 0 && !arrow && chat_bubble_down(x / s.w, y / s.h)) {
            f->kind = F_CHAT;
            return true;
        }
        if (c >= 0) {
            if (c == C_RAIM) s.bow_leave = 0;
            f->kind = F_BUTTON, f->ctl = c, f->part = part, f->home = c;
            f->btn = is_ranged(c) ? ranged_buttons(c, s.drawn, s.menu) : c == C_ZL ? target_buttons() : c == C_L ? camera_buttons() : 0;
            if ((c == C_AMMO_UP || c == C_AMMO_DOWN) && !s.menu)
                ammo_step(s, c == C_AMMO_UP ? 1 : -1), f->repeat_ns = now + 550 * MS;  // (held: more steps, touch_input)
            if (c == C_LOCKON) lock_set(s, !s.lock, "the Lock-on button");  // (as it lands; lit while held, presses nothing)
            if (c == C_MAPTOG) map_toggle(s);
            if (c == C_TREE) g_tree_tap = true, f->done = true;  // (1.0.2: the tree opens once the lock is let go)
            if (is_art(c) && !art_off(c - C_ART1, false)) art_tap(s, c - C_ART1, now);  // (1.1, A13: as a tap on its row of
                                                                                     // the HUD's panel; 1.2: off until ready)
            // (1.2: the item wheel opens under this finger, which is its own from here: slid and let go picks; its lift
            // comes back here and presses nothing)
            if (c == C_WHEEL) item_wheel_open_drag(e->tfinger.fingerID, x / s.w, y / s.h), f->done = true;
            // (a button a tap holds down, Layout.hold: this tap holds it, what it presses now staying pressed after the
            // finger lifts, lit; the next tap lets it go, and presses nothing more)
            if ((s.layout.hold >> c & 1) && holdable(c)) {
                if (s.latched >> c & 1) {
                    unlatch(s, ctl_bit(c), DEFS[c].key);
                    f->done = true;
                } else {
                    s.latched |= ctl_bit(c), s.latch_btn[c] = finger_buttons(*f);
                    rt_logf("[touch] %s held by a tap (%llx)\n", DEFS[c].key, (unsigned long long)s.latch_btn[c]);
                }
            }
            if (!of_mpad(c)) tap_due();  // (the menu pad's group: as it presses, touch_input)
        } else if (s.menu && item.in(x, y)) {
            f->kind = F_CAMERA;  // (the item bar in a menu: a drag on it moves the cursor, as anywhere else)
        } else if (arrow) {
            f->kind = F_MENU;  // (nothing more of it until it lifts)
            item_step(s, arrow, now);
        } else if (item.in(x, y)) {
            f->kind = F_ITEM;
        } else if (arts.in(x, y)) {
            // (the row under the finger, or the nearest one; performed on the tap, when it lifts: a drag turns the camera)
            f->kind = F_ARTS, f->part = art_row_at(z, s.w, s.h, y);
        } else if (!s.stick_on && in_mode(C_STICK, s.menu) && in_stick_zone(s, x, y, item)) {
            f->kind = F_STICK;
            Geo g = place(s.layout, C_STICK, s.w, s.h);
            run_end(s, "the stick touched again");  // (a run going on by itself stops: this thumb drives now)
            s.stick_on = true, s.bx = g.c.x, s.by = g.c.y;
            if (floating_stick()) s.bx = x, s.by = y;  // (the floating stick: its base under the thumb)
            stick_to(s, x, y);
            // (a new thumb may lock from wherever it landed, slid up into the circle again - not one that landed in it,
            // which a stick placed high has near)
            Geo lg = lock_geo(s.layout, s, s.w, s.h);
            if (hypotf(x - lg.c.x, y - lg.c.y) >= LOCK_GRAB / LOCK_R * lg.r) s.run_armed = true;
        } else {
            f->kind = F_CAMERA;
            f->hold_ok = alone;  // (an empty spot: held still, a long press hides the controls, touch_input)
            f->cam_off = cam_left(s, x);
        }
        recompute_held(s);
        static int dbg = -1;  // (MHGU_TOUCH_LOG=1: what each finger landed on)
        if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
        if (dbg)
            rt_logf("[touch] finger %.0f,%.0f of %.0fx%.0f: kind %d control %d part %d, buttons %llx; zones %d%d%d%s\n",
                    x, y, s.w, s.h, f->kind, f->ctl, f->part, (unsigned long long)s.held, item.ok, arts.ok,
                    zone_rect(z, HP_TARGET, s.w, s.h).ok,
                    s.menu ? " (menu)" : "");
        return true;
    }
    Finger *f = finger(s, e->tfinger.fingerID);
    if (!f) return true;
    if (f->kind == F_MENU) {
        if (overlay_menu_open() && f->part) to_menu(e);
        if (e->type != SDL_EVENT_FINGER_MOTION) f->kind = F_NONE;
        return true;
    }
    if (f->kind == F_CHAT) {  // (a drag moves the chat button, a tap opens the chat)
        bool up = e->type != SDL_EVENT_FINGER_MOTION;
        chat_bubble_finger(up, x / s.w, y / s.h);
        if (up) f->kind = F_NONE;
        return true;
    }
    if (e->type == SDL_EVENT_FINGER_MOTION) {
        float dx = x - f->x, dy = y - f->y;
        if (hypotf(x - f->x0, y - f->y0) > .025f * s.h) f->moved = true;
        if (f->kind == F_ARTS && f->moved) f->kind = F_CAMERA, dx = x - f->x0, dy = y - f->y0;  // (a drag: the camera)
        // a drag moves the cursor, following the finger, a step every so far (with a model shown, the smithy's or the item
        // box's, it turns the camera as anywhere else: the right stick, which turns the model there)
        if (f->kind == F_CAMERA && s.menu && !s.preview) {
            f->swipe += dx, f->swipe_y += dy;
            float ax = fabsf(f->swipe), ay = fabsf(f->swipe_y), step = .075f * s.h;
            if (now >= s.step_ns && std::max(ax, ay) >= step) {
                bool across = ax > ay;  // (a step: a press that starts, as the menu pad's; felt as it presses: touch_input)
                pulse(s, across ? (f->swipe > 0 ? DPAD_RIGHT : DPAD_LEFT) : (f->swipe_y > 0 ? DPAD_DOWN : DPAD_UP), MIN_PRESS, 0,
                      true, true);
                // (time to let go between steps: the game reads a press, not a hold; at a low frame rate, a frame's time)
                s.step_ns = now + std::max<uint64_t>(130 * MS, 2 * MIN_PRESS);
                f->swipe = across ? f->swipe - copysignf(step, f->swipe) : 0;
                f->swipe_y = across ? 0 : f->swipe_y - copysignf(step, f->swipe_y);
            }
        } else if (f->kind == F_BUTTON && f->ctl == C_RAIM && f->moved && !f->done && !s.menu) {
            // (a slide on the aim: across as a drag of the view; up and down the aim's own pitch, turned as the view's
            // drag would turn it - the game's quick aim took the stick's up and down only now and then: the owner's
            // Galaxy, "mantener R con distancia no apunta en vertical"; hle/mousecam.c touch_aim_pitch)
            s.cam_dx += dx, s.cam_ns = now;
            g_aim_pitch_deg = g_aim_pitch_deg.load() - dy / s.h * CAMERA_COUNTS * .08f * config_live_touch_camera();
        } else if ((f->kind == F_CAMERA && !f->cam_off) || (f->kind == F_BUTTON && f->ctl == C_RFIRE && f->moved && !f->done && !s.menu)) {
            s.cam_dx += dx, s.cam_dy += dy, s.cam_ns = now;  // (a drag on the shot aims while it is held)
        } else if (f->kind == F_STICK) stick_to(s, x, y);
        else if (f->kind == F_ITEM) {  // a swipe turns the bar, an item every so far; up or down with a gun: the ammo
            f->swipe += dx, f->swipe_y += dy;
            float step = .055f * s.h;
            if (g_ranged.load() && !f->done && fabsf(f->swipe_y) >= step * 1.3f && fabsf(f->swipe_y) > fabsf(f->swipe)) {
                ammo_step(s, f->swipe_y < 0 ? 1 : -1), tap_due();
                f->done = true;  // (one step a swipe: each takes a moment, and two would look like none)
            }
            while (!f->done && f->swipe >= step) item_step(s, 1, now), f->swipe -= step;
            while (!f->done && f->swipe <= -step) item_step(s, -1, now), f->swipe += step;
        } else if (f->kind == F_BUTTON && is_dpad(f->ctl)) {  // the d-pad: the direction the thumb is in now
            int part = dpad_part(place(s.layout, f->ctl, s.w, s.h), x, y, f->part);
            if (part != f->part) f->part = part, recompute_held(s), tap_due();
        } else if (f->kind == F_BUTTON && f->ctl == C_MPAD) {  // the menu pad: the same (pressed by touch_input, as a
            f->part = mpad_part(place(s.layout, C_MPAD, s.w, s.h), x, y, f->part);  // menu takes it: hle/input.c)
        } else if (f->kind == F_BUTTON && !f->done && slide_both(s) && slide_keeps(f->ctl) && slide_to(s, f, x, y)) {
            // (onto another of the game's buttons, the first kept with it, or back onto the one it landed on: slide_to)
        } else if (f->kind == F_BUTTON && (f->ctl == C_ATTACK || f->ctl == C_CORNER)) {  // sliding along it: another part
            int part = 0, c = hit(s.layout, x, y, s.w, s.h, &part, 1.22f, false, s.menu);
            if (c == f->ctl && part != f->part) {
                // (the corner's guard onto its attacks: R kept, [Touch] GuardSlide; back onto the guard, the guard alone - and
                // what another button the thumb came from kept stays)
                if (f->ctl == C_CORNER && f->part == 3 && part != 3 && (guard_slide(s) || slide_both(s))) f->keep |= B(BTN_R);
                if (part == 3) f->keep &= ~B(BTN_R);
                f->part = part, f->on_bar = false, recompute_held(s), tap_due();
            } else if (c == C_R && f->keep) {  // (a guard kept, back onto Guard: Guard again)
                f->ctl = C_R, f->part = 0, f->keep = 0, recompute_held(s), tap_due();
            }
        } else if (f->kind == F_BUTTON && (f->ctl == C_HEAVY || f->ctl == C_LIGHT)) {  // from one attack to the other
            int part = 0, c = hit(s.layout, x, y, s.w, s.h, &part, 1.22f, false, s.menu);
            if ((c == C_HEAVY || c == C_LIGHT) && (c != f->ctl || part != f->part)) f->ctl = c, f->part = part, recompute_held(s), tap_due();
            else if (c == C_R && f->keep) f->ctl = C_R, f->part = 0, f->keep = 0, recompute_held(s), tap_due();
        } else if (f->kind == F_BUTTON && (f->ctl == C_DODGE || f->ctl == C_R || f->ctl == C_RUN)) {  // a thumb sliding onto
            int part = 0, c = hit(s.layout, x, y, s.w, s.h, &part, 1.22f, false, s.menu);           // the attacks
            if (c == C_ATTACK || c == C_CORNER || c == C_HEAVY || c == C_LIGHT) {
                // (from Guard with the weapon out and [Touch] GuardSlide: R kept, R + X, R + A; from Run: the attack
                // alone, a draw attack, the run's R let go; from Dodge: the attack)
                f->keep = f->ctl == C_R && guard_slide(s) ? B(BTN_R) : 0;
                f->ctl = c, f->part = part, f->on_bar = false, recompute_held(s);
                if (f->keep) tap_due(), guard_log("R with the attacks");
            }
        }
        // (a thumb on Guard - the corner's too - slid onto the item bar with GuardSlide: R + Y while it is there)
        if (f->kind == F_BUTTON && !f->done && (f->ctl == C_R || (f->ctl == C_CORNER && f->part == 3))) {
            bool bar = guard_slide(s) && zone_rect(zones(), HP_ITEMS, s.w, s.h).in(x, y);
            if (bar != f->on_bar) f->on_bar = bar, recompute_held(s), tap_due(), guard_log(bar ? "R + Y on the item bar" : "off the item bar");
        }
        f->x = x, f->y = y;
        return true;
    }
    // up / cancelled. (Where the finger lifted counts too: a quick flick can come with no motion between its down and
    // its up, and on the item bar that was a tap: the item used instead of the bar turned)
    if (hypotf(x - f->x0, y - f->y0) > .025f * s.h) f->moved = true;
    if (f->kind == F_ITEM && e->type == SDL_EVENT_FINGER_UP && !f->done) {
        f->swipe += x - f->x, f->swipe_y += y - f->y;
        float step = .055f * s.h;
        if (g_ranged.load() && fabsf(f->swipe_y) >= step * 1.3f && fabsf(f->swipe_y) > fabsf(f->swipe)) {
            ammo_step(s, f->swipe_y < 0 ? 1 : -1), tap_due();
            f->done = true;
        }
        // (the last bit of a swipe: an item more once it is most of a step, as the finger lifting ends it)
        while (!f->done && f->swipe >= step * .6f) item_step(s, 1, now), f->swipe -= step;
        while (!f->done && f->swipe <= -step * .6f) item_step(s, -1, now), f->swipe += step;
    }
    bool tap = !f->moved && now - f->t0 < 300 * MS && e->type == SDL_EVENT_FINGER_UP;
    bool cancel = e->type == SDL_EVENT_FINGER_CANCELED;
    // The aim with a gun out (its R): a tap, let go within AIM_TAP and not slid, is the game's tap of R, the scope; held
    // longer or slid it is the quick aim, held while the thumb is (its slide turns the aim as a drag of the view does),
    // and its R stays down until the game can't take it for a tap (aim_hold_ns): the aim comes up and ends, no scope.
    // A bow's: its button enters the aiming mode, which stays until it is pressed again (0010:012, the game's Bow
    // Controls say which button: f->btn): a tap enters it; held or slid, the thumb aims and letting go leaves it
    uint64_t held_ns = now - f->t0;
    bool aim_hold = f->kind == F_BUTTON && f->ctl == C_RAIM && !s.menu && !cancel && s.drawn == 1 && (f->moved || held_ns >= AIM_TAP);
    if (aim_hold && g_ranged.load() == WEAPON_BOWGUN && (f->btn & B(BTN_R)) && held_ns < aim_hold_ns())
        pulse(s, B(BTN_R), aim_hold_ns() - held_ns);
    if (aim_hold && g_ranged.load() == WEAPON_BOW && f->btn) s.bow_leave = f->btn, s.bow_leave_until = now + 1500 * MS;
    if (f->kind == F_BUTTON && !f->done && !cancel && now - f->t0 < MIN_PRESS) {  // (a quick tap is held long enough for the game,
        if (of_mpad(f->ctl)) {  // which reads the buttons at its own update rate; the menu pad's the menu's, and a press
            int want = mpad_want(*f);  // not started yet starts with it)
            uint64_t b = mpad_buttons(f->ctl, want);
            if (b) pulse(s, b, MIN_PRESS - (now - f->t0), 0, true, f->sent != want, f->ctl, want);
        } else {
            uint64_t b = finger_buttons(*f);
            if (b) pulse(s, b, MIN_PRESS - (now - f->t0));
        }
    }
    if (f->kind == F_STICK) {
        s.stick_on = false;
        // The thumb lifted on the lock circle, armed (it came from inside the rim or landed elsewhere, and a run can
        // lock): the run locks and goes on by itself, the stick held full forward. Not when the system took the finger,
        // nor for a thumb that only passed over the circle
        bool over = s.run_can && s.run_armed && on_lock_circle(s, x, y);  // (where it lifted)
        s.run_over = false;
        if (!cancel && over && s.run_can && !s.run_lock) {
            s.run_lock = s.run_free = true;
            tap_due();
            static int dbg = -1;
            if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
            if (dbg) rt_logf("[touch] run locked (the thumb lifted on the lock circle)\n");
        }
    }
    if (f->kind == F_EDIT) s.pinch = false;
    if (f->kind == F_ITEM && s.bar_open && f->id == s.bar_finger) s.bar_open = false;  // (closed: no item used)
    if (f->kind == F_ITEM && tap && !f->done && fabsf(f->swipe) < .02f * s.h && fabsf(f->swipe_y) < .02f * s.h)
        pulse(s, B(BTN_Y), 80 * MS), tap_due();  // a tap: the item (Y)
    if (f->kind == F_ARTS && tap && f->part >= 0) art_tap(s, f->part, now);  // a tap on a Hunter Art's panel: that art
    // the settings button: a tap opens the port's menu (a long press opened the editor: touch_input)
    if (f->kind == F_BUTTON && f->ctl == C_SETTINGS && !f->done && e->type == SDL_EVENT_FINGER_UP) overlay_toggle_settings();
    f->kind = F_NONE;
    recompute_held(s);
    return true;
}

extern "C" void touch_input(bool pad_connected, bool typing, uint64_t *buttons, int *lx, int *ly, float *cam_dx,
                            float *cam_dy) {
    TapAfterUnlock tap_after;  // (declared first: it runs after the lock is released)
    std::lock_guard<std::mutex> l(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    uint64_t now = SDL_GetTicksNS();
    g_menu_buttons = 0;
    bool menu = menu_up();  // (1.0.2: the chat window afloat is no menu here - the controls go on: settings_panel.h)
    uint32_t hunter = weapon_hunter();
    g_in_quest = hunter != 0;  // (in_mode: the Lock-on button)
    g_weapon_now = hunter ? weapon_class(hunter) : -1;  // (1.1, A7: the pictures for the weapon in hand)
    g_prowler_now = weapon_prowler(hunter);
    {  // (1.2) the Hunter Arts' gauges, for their buttons' rings (art_ring): the game's own (hle/weapon.c weapon_arts); a
       // full one that drops was spent, its art begun: shown as used a moment, as the MHXX port's
        int gauge[3], full[3];
        int n = config_live_touch_show(TB_ART_BUTTONS) ? weapon_arts(hunter, gauge, full) : 0;
        for (int k = 0; k < 3; k++) {
            int f = n ? full[k] : 0, gg = n ? gauge[k] : 0, f0 = g_art_full[k].load();
            if (f0 > 0 && g_art_gauge[k].load() >= f0 && f > 0 && gg < f) {
                g_art_used_until[k] = now + 1200 * MS;
                if (dbg_arts()) rt_logf("[touch] Hunter Art %d spent (gauge %d of %d)\n", k + 1, gg, f);
            }
            g_art_gauge[k] = gg, g_art_full[k] = f;
        }
    }
    if (!hunter) g_art_rows = 0;  // (1.1, A13: the arts' buttons, as many as the panel shows)
    else if (config_live_touch_show(TB_ART_BUTTONS) && s.w > 0 && s.h > 0) {
        float rows[3][2];
        int n = arts_rows(zones(), s.w, s.h, rows);
        if (n > 0) g_art_rows = n;
    }
    pictures_batch_poll(s, now);  // (1.1, A9: pictures added named after a button go on it)
    play_seen(hunter);
    // (a bow or a gun being aimed draws on the layer of the game's menus, and it is the hunt's controls that it needs)
    bool game = game_menu(hunter) && !weapon_aiming(hunter) && !ranged_aim(hunter);
    static int dbg = -1;  // (MHGU_TOUCH_LOG: the menu, the hunter played or not, the menu pad's presses, as they change)
    if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
    // (a bow's aim held and let go: out of the aiming mode once the hunter is back in it - a shot taken meanwhile ends
    // there -; no more once it has left it by itself, a dodge or a sheathe)
    if (s.bow_leave) {
        unsigned act = weapon_action(hunter);
        if (now >= s.bow_leave_until || act >> 16 != 0x10 || s.drawn != 1) {
            s.bow_leave = 0;
        } else if (act == (0x10u << 16 | 12)) {
            pulse(s, s.bow_leave, MIN_PRESS);
            if (dbg) rt_logf("[touch] the bow's aim let go: out of the aiming mode\n");
            s.bow_leave = 0;
        }
    }
    // (a menu opened in a town, the item box, a shop, the smithy, its windows drawn: no Hunter Art comes of the d-pad
    // there, so what the menu pad presses passes whether a cursor of the game's ran or not - the item box's sorting moves
    // none of those, and the pad pressed nothing there, #174)
    bool town_menu = s.menu && g_menu_town.load() && g_frames_since_menu.load() <= 2;
    bool play = playable();
    menu_set_free(!play || town_menu);  // (the game's thread lets the menu pad's buttons through then too: hle/input.c)
    {
        static int was = -1;
        if (dbg && (int)play != was) {
            unsigned act = weapon_action(hunter);
            rt_logf("[touch] hunter %s (menu %d; action %04x:%03u, hunt camera %d)\n", play ? "played" : "not played",
                    (int)game, act >> 16, act & 0xffff, (int)mousecam_active());
        }
        was = play;
        static uint64_t said_ns;  // (a cursor of a menu's running in the field, no menu window: there should be none)
        if (dbg && play && !game && menu_cursor_age() == 0 && now - said_ns > 2000 * MS)
            rt_logf("[touch] a menu's cursor runs with no menu window open\n"), said_ns = now;
    }
    // The hunter: found now or a moment ago (the weapon in hand and whether it is out: the ranged layout and what its
    // buttons press). A moment without one changed the layout under the fingers, and the fire button pressed X - with the
    // gun out a reload (#89)
    if (hunter) {
        int d = weapon_drawn();
        s.hunter_ns = now, s.weapon_known = weapon_ranged(hunter);
        if (d >= 0) s.drawn_known = d;
    }
    bool hunter_lately = hunter || now - s.hunter_ns < 1500 * MS;
    s.weapon = hunter_lately ? s.weapon_known : 0;
    int ranged = config_live_touch_show(TB_RANGED) ? s.weapon : 0;
    s.drawn = hunter_lately ? s.drawn_known : -1;
    s.prowler = weapon_prowler(hunter);
    g_bow_type = weapon_bow_type();
    if (ranged != g_ranged.load()) {  // (a weapon in hand or gone: the other layout, under the same fingers)
        g_ranged = ranged;
        for (Finger &f : s.f)
            if (f.kind == F_BUTTON && !in_mode(f.ctl, s.menu)) f.done = true;
        recompute_held(s);
    }
    // (a window taken for a menu while a quest's hunter is played - an aim's or the scope's, a message - is no menu until
    // it has lasted MENU_SETTLE: for a frame the layout went to the menu's and back, and the lock-on's shot let go of its
    // R, the scope; the owner's Galaxy in the Arena, 2026-11-10)
    const uint64_t MENU_SETTLE = 200 * MS;
    if (game && !s.menu && hunter) {
        if (!s.menu_seen_ns) s.menu_seen_ns = now;
        if (now - s.menu_seen_ns < MENU_SETTLE) game = false;
    } else if (!game) {
        s.menu_seen_ns = 0;
    }
    if (game != s.menu) {  // (a menu of the game's opened or closed: the menu pad comes or goes, nothing else changes;
        s.menu = game;     // fingers on its group let go, its presses and steps waiting are dropped)
        g_game_menu = game;
        if (dbg) rt_logf("[touch] game menu %s (last seen %.0f ms ago, limit %.0f)\n", game ? "open" : "closed",
                         (now - g_menu_ns.load()) / 1e6, stale_limit() / 1e6);
        if (game) s.menu_on_ns = now, g_menu_on_ns = now, g_menu_town = plat_now_ns() - g_town_ns < 500 * MS;
        s.stick_cursor = false, s.stuck_ns = 0, s.turns = false;
        for (Finger &f : s.f)
            if (f.kind == F_BUTTON && !in_mode(f.ctl, game)) f.done = true;
        if (!game) {
            for (Pulse &p : s.pulse)
                if (p.menu) p.until = 0;
            s.pad_held = 0, g_menu_town = false;
        }
        recompute_held(s);
    }
    {  // a model shown in a town's menu (the smithy's weapon, the item box's hunter): the game turns it with the sticks,
       // so the stick and the drags are the game's there, as a controller's, and the menu pad moves the cursor (#172)
        bool preview = s.menu && g_menu_town.load() && g_frames_since_preview.load() <= 3;
        // (logged always, as it changes: the model that stops turning after a moment, Low-end at 50 %, #162, #186 - the log
        // says whether the model was seen, and whether the stick became the cursor's below)
        if (preview != s.preview) rt_logf("[touch] a model in the menu: %s\n", preview ? "the sticks turn it" : "gone");
        s.preview = preview;
    }
    // The menu pad's fingers: what each asks for is pressed, and stays down while the finger is on it (a long update
    // neither lets it go nor presses it again: no step too many, no repeat begun again); the game repeats a direction
    // held. The menu's alone: the game's thread gives it to the game as the d-pad while a menu takes input, else to the
    // menu's half of its pad (the note after playable). A click of the vibrator as it presses something new, not as it is touched
    s.pad_held = 0;
    uint32_t age = menu_cursor_age();
    static int said_want = -1, said_sent = -1, said_ctl = -1;  // (the log: once a change, not every update it waits)
    bool any = false;
    for (Finger &f : s.f) {
        if (f.kind != F_BUTTON || f.done || !of_mpad(f.ctl)) continue;
        any = true;
        int asked = mpad_want(f);
        if (asked != f.sent) {
            int was = f.sent;
            f.sent = asked;
            if (f.sent && f.sent != was) tap_due();
        }
        if (dbg && (asked || said_want > 0) && (asked != said_want || f.sent != said_sent || f.ctl != said_ctl))
            rt_logf("[touch] menu pad %d: presses %d (frame %llu, a menu's cursor %u updates ago%s)\n", f.ctl, f.sent,
                    (unsigned long long)g_present_count, age,
                    age <= 1 || !play || town_menu ? "" : ": to the menu's half of the game's pad");
        said_want = asked, said_sent = f.sent, said_ctl = f.ctl;
        s.pad_held |= mpad_buttons(f.ctl, f.sent);
    }
    if (!any) said_want = said_sent = said_ctl = -1;
    // the editor, asked for from the settings menu (which closes itself: settings_panel.cpp): once it has closed
#ifndef __ANDROID__
    if (s.edit_request && s.hud_edit) s.edit_request = false;  // (the HUD editor open: one at a time)
#endif
    if (s.edit_request && !overlay_menu_open()) edit_begin(s);
#ifndef __ANDROID__
    if (s.hud_request && !overlay_menu_open()) hud_edit_begin(s);  // (the HUD editor: the same way)
    if (s.hud_edit && menu) {  // (the port's menu over it: the usual pointer, and a finger or a drag under way let go)
        hud_cursor(false);
        hud_let_go(s), hud_release(s);
    }
    // (the press that closed it is up, wherever its button-up went)
    if (g_hud_hold && !s.hud_edit && !(SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK)) hud_hold_end(s);
#endif
    // a long press on the settings button opens the editor (L held is the game's L: the lock-on is its own button's)
    for (Finger &f : s.f) {
        if (f.kind != F_BUTTON || f.done) continue;
        if (f.ctl == C_SETTINGS && now - f.t0 > 700 * MS && !overlay_menu_open()) {
            f.done = true;
            edit_begin(s);
            break;
        }
    }
    // an ammo arrow held: another step every so often (a gun with many kinds of ammo, #89)
    for (Finger &f : s.f)
        if (f.kind == F_BUTTON && !f.done && (f.ctl == C_AMMO_UP || f.ctl == C_AMMO_DOWN) && !s.menu && f.repeat_ns &&
            now >= f.repeat_ns)
            ammo_step(s, f.ctl == C_AMMO_UP ? 1 : -1), f.repeat_ns = now + 320 * MS, tap_due();
    int mode = config_live_touch_controls();
#ifdef __ANDROID__
    bool screen = true;
#else
    bool screen = s.touched;  // (a desktop: Auto shows them once a finger has touched the screen)
#endif
    bool shown = !typing && (mode == TOUCH_ON || (mode == TOUCH_AUTO && !pad_connected && screen));  // (by the settings)
    s.pad_hidden = !typing && mode == TOUCH_AUTO && pad_connected && screen;  // (T10: a controller hides them)
    // A long press where no control is ([Touch] HoldToHide, 1.0.1; Discord: the controls off to watch a cutscene took the
    // settings menu): the finger landed on an empty spot, the only one down, held HOLD_HIDE without moving past the slop a
    // drag of the camera starts with - the controls hide, every one, the settings button too; another long press shows them
    // again, anywhere (hidden, every finger is the camera's). Not a hold that began on a control, the item bar or the
    // Hunter Arts, nor with a second finger down at any moment (hold_ok, touch_event); not while the port's menu, the editor
    // or a text entry is up. From HOLD_RING on a gold ring fills round the finger (touch_draw's hold_ring), so a press is
    // told from a drag before anything happens; each time they hide a line says how to show them again (the first time in a
    // session, also where to turn it off). The HUD keeps the touch controls' arrangement meanwhile (it doesn't jump), and the
    // setting turned off shows them again. The MH4U port's the same times
    bool hold_on = config_live_touch_show(TB_HOLD_HIDE) != 0, ring = false;
    for (Finger &f : s.f) {
        if (f.kind != F_CAMERA || !f.hold_ok || f.moved) continue;
        if (!hold_on || menu || s.edit || typing || (!shown && !s.user_hidden)) {
            if (now - f.t0 >= HOLD_HIDE) f.hold_ok = false;
            continue;
        }
        if (now - f.t0 < HOLD_HIDE) {
            ring |= now - f.t0 >= HOLD_RING;
            continue;
        }
        f.hold_ok = false;
        s.user_hidden = !s.user_hidden;
        f.kind = F_MENU, f.part = 0;  // (nothing more of this finger until it lifts: no turn of the camera, no menu step)
        s.cam_dx = s.cam_dy = 0;
        tap_due();
        rt_logf("[touch] controls %s by a long press where no control is\n", s.user_hidden ? "hidden" : "shown again");
        s.hint_first = s.user_hidden && !s.hint_said;
        s.hint_until = !s.user_hidden ? 0 : now + (s.hint_first ? 5000 : 2500) * MS;
        if (s.user_hidden) s.hint_said = true;
        break;
    }
    g_hold_ring = ring;
    if (s.user_hidden && (!hold_on || s.edit)) s.user_hidden = false, s.hint_until = 0;  // (turned off, the editor: shown)
    bool visible = s.edit || (shown && !s.user_hidden);
    s.auto_wait = !s.edit && !typing && mode == TOUCH_AUTO && !pad_connected && !screen;
#ifndef __ANDROID__
    if (s.hud_edit) visible = s.auto_wait = false;  // (the HUD editor: the HUD as it is with them hidden, nothing of theirs)
#endif
    g_visible = visible;
    // (hidden, by a controller or by Off: the settings button alone stays, or a phone without a controller had no way
    // back to the menu but clearing the app's data)
    g_gear_only = !visible && !typing && screen && !s.user_hidden;
    g_hold_hint = now < s.hint_until;
#ifdef __ANDROID__
    g_text_plate = typing && textinput_active() && !overlay_menu_open();
#endif
#ifndef __ANDROID__
    if (s.hud_edit) g_gear_only = false;
#endif
    {
        static int was = -1;
        if (was != (int)visible) {
            rt_logf("[touch] controls %s (setting %d, controller %d, typing %d, editor %d, hidden by a long press %d)\n",
                    visible ? "shown" : "hidden", mode, (int)pad_connected, (int)typing, (int)s.edit, (int)s.user_hidden);
            was = visible;
        }
    }
    g_hold_hidden = shown && s.user_hidden;
    g_touch_hud = (visible || g_hold_hidden) && config_live_touch_hud();
    // (the buttons a tap held down: let go with the controls hidden or edited; one alone once it is off the screen - the
    // ranged layout's as the weapon goes, Run as a menu opens -, or no longer held by a tap; the pictures' window read
    // again now and then, for the pictures being added)
    if (s.latched && (!visible || s.edit)) unlatch(s, s.latched, !visible ? "the controls hidden" : "the editor"), recompute_held(s);
    for (int i = 0; i < C_COUNT && s.latched; i++)
        if ((s.latched >> i & 1) && (!in_mode(i, s.menu) || !(s.layout.hold >> i & 1))) unlatch(s, ctl_bit(i), DEFS[i].key), recompute_held(s);
    if (s.edit && s.img_open && now - s.img_scan_ns > 1500 * MS) img_scan(s);
    // A long press on the item bar holds it open, its neighbouring items shown as while L is held, with nothing pressed
    // (L would turn the camera): a swipe meanwhile turns it, lifting closes it and uses no item (#109, as the MH4U port's)
    for (Finger &f : s.f)
        if (f.kind == F_ITEM && !f.done && !f.moved && !s.bar_open && now - f.t0 > BAR_HOLD && !s.menu && item_wheel_available()) {
            // (1.2: with the item wheel on, the long press opens it instead, its finger slid to an item and let go: the
            // item picked; its lift comes back here, as done: no item used)
            item_wheel_open_drag(f.id, f.x / s.w, f.y / s.h);
            f.done = true;
            tap_due();
            if (dbg) rt_logf("[touch] item bar held: the item wheel\n");
        } else if (f.kind == F_ITEM && !f.done && !f.moved && !s.bar_open && now - f.t0 > BAR_HOLD && !s.menu) {
            s.bar_open = true, s.bar_finger = f.id;
            tap_due();
            if (dbg) rt_logf("[touch] item bar held open\n");
        }
    if (s.bar_open && (menu || s.menu || !visible)) s.bar_open = false;  // (a menu over it: closed)
    itembar_hold(s.bar_open);
    // The stick's locked run ends once a run can't go on: StickRun turned off, the port's menu or one of the game's open,
    // the controls hidden or in the editor, the weapon out, the hunter not played (a cutscene, a cart, the quest's end);
    // and as the stick or the lock circle is touched again (touch_event)
    bool stick_run = config_live_touch_show(TB_STICK_RUN) != 0;
    s.run_can = stick_run && s.drawn != 1 && !s.menu && play && visible && !s.edit && !menu;
    if (*buttons | s.held | s.pad_held) s.input_ns = now;  // (v12: a press of the player's, a controller's or a key's too)
    if (s.run_lock && !s.run_can) {
        // (v12) cut by a menu the player opened (a press or a finger just before), or the port's settings: it goes on as
        // the menu closes
        bool port = menu && !s.menu;
        if (stick_run && visible && !s.edit && (menu || s.menu) && s.drawn != 1 && (port || now - s.input_ns < RESUME_INPUT)) {
            s.resume_run = true, s.resume_port = port, s.resume_quest = hunter_lately, s.resume_close_ns = s.resume_play_ns = 0;
            if (dbg) rt_logf("[touch] run: cut by %s, it goes on as it closes\n", port ? "the settings menu" : "a menu the player opened");
        }
        run_end(s, !stick_run ? "StickRun off" : menu ? "the settings menu" : !visible || s.edit ? "the controls hidden or edited"
                 : s.menu ? "a menu of the game's" : s.drawn == 1 ? "the weapon out" : "the hunter not played");
    }
    resume_run_step(s, now, stick_run, visible, menu || s.menu, hunter_lately, dbg != 0);
    bool ran = s.run;  // (the run's R in the last update that got to the end: below)
    s.run = false;
    // (while a menu is open the fingers are its mouse: nothing of theirs reaches the game or the menu's controller)
    if (menu) {
        s.cam_dx = s.cam_dy = s.smooth_x = s.smooth_y = 0;
        return;
    }
    for (Pulse &p : s.pulse) {
        if (p.until <= now || now < p.from) continue;
        if (p.fresh && !p.checked) {  // (a press that starts, the menu pad's or a drag's step)
            p.checked = true;
            if (dbg)
                rt_logf("[touch] a menu press %llx (frame %llu, a menu's cursor %u updates ago)\n", (unsigned long long)p.buttons,
                        (unsigned long long)g_present_count, age);
            tap_due();
        }
        if (p.ctl >= 0) s.lit_ctl = p.ctl, s.lit_part = p.part, s.lit_until = p.until;  // (lit while it presses)
        if (p.menu) g_menu_buttons |= p.buttons;  // (the game reads them only while a menu takes input: host_input.c)
        else *buttons |= p.buttons;
    }
    if (now < s.ammo_hold) *buttons |= B(BTN_L);
    if (s.h > 0 && !s.edit) {
        float k = CAMERA_COUNTS * config_live_touch_camera() / s.h, ox = s.cam_dx * k, oy = s.cam_dy * k;
        // [Touch] CameraSmoothing (1.0.1, gu-native #244): the drag's turn eased in rather than given at once - what is
        // left of it goes out a part each pass, by the time passed (the same at any polling rate: e^(-dt / tau), tau 12 ms
        // to 152 ms for 1 to 100), so the camera glides after the finger and stops a moment after it lifts. Every count of
        // the drag still comes; 0, the default: all of it at once, as before
        int smooth = std::clamp(config_live_touch_cam_smooth(), 0, 100);
        float dt = s.smooth_ns ? std::min((now - s.smooth_ns) / 1e9f, .1f) : 0.0f;
        s.smooth_ns = now;
        if (smooth > 0) {
            s.smooth_x += ox, s.smooth_y += oy;
            float part = 1.0f - expf(-dt / (.012f + .14f * smooth / 100.0f));
            ox = s.smooth_x * part, oy = s.smooth_y * part;
            s.smooth_x -= ox, s.smooth_y -= oy;
        }
        if (smooth <= 0 || fabsf(s.smooth_x) + fabsf(s.smooth_y) < .05f) ox += s.smooth_x, oy += s.smooth_y, s.smooth_x = s.smooth_y = 0;
        *cam_dx += ox, *cam_dy += oy;
        static float given;  // (MHGU_TOUCH_LOG: what went to the camera and what waits, every 50 ms while a drag is eased)
        static uint64_t said_ns;
        given += ox;
        if (dbg && smooth > 0 && (given != 0 || s.smooth_x != 0) && now - said_ns >= 50 * MS)
            rt_logf("[touch] camera smoothing %d: %.1f counts across given in %.0f ms, %.1f to come\n", smooth, given,
                    (now - said_ns) / 1e6, s.smooth_x), given = 0, said_ns = now;
    } else {
        s.smooth_x = s.smooth_y = 0;
    }
    s.cam_dx = s.cam_dy = 0;
    if (!visible || s.edit) return;
    *buttons |= s.held | s.tapped;
    s.tapped = 0;
    if (s.menu) g_menu_buttons |= s.pad_held;
    // (fix1208) The training's advice hidden with its Toggle Display (X; touch_hud_guide): the game holds the hunter and
    // takes only X, to show it again, and its A closes it only while it shows. A press of A then is the player's Close:
    // X first (the advice back), A a moment later (closed), so A closes it hidden or not (gu-native's Discord, "Bug Stuck
    // Reports", quest 30260 Valor style's training: stuck, the advice coming and going with every button)
    {
        const uint64_t a = (*buttons | g_menu_buttons) & B(BTN_A);
        if (a && !s.advice_a && advice_hidden() && !s.advice_seq) {
            *buttons &= ~B(BTN_A), g_menu_buttons &= ~B(BTN_A);
            pulse(s, B(BTN_X), 100 * MS), pulse(s, B(BTN_A), 100 * MS, 300 * MS);
            s.advice_seq = now + 600 * MS;
            rt_logf("[touch] A on the training's hidden advice: X to show it, then A to close it\n");
        } else if (now < s.advice_seq) {
            *buttons &= ~B(BTN_A), g_menu_buttons &= ~B(BTN_A);  // (the finger's own A held meanwhile: the pulse's alone)
            for (const Pulse &p : s.pulse)
                if ((p.buttons & B(BTN_A)) && now >= p.from && now < p.until) *buttons |= B(BTN_A);
        }
        if (now >= s.advice_seq) s.advice_seq = 0;
        s.advice_a = a != 0;
        // (the stick pushed there walks nobody: the advice is shown again, with its Close, once every 1.5 s at most)
        if (advice_hidden() && s.stick_on && !s.advice_seq && now >= s.advice_stick && s.h > 0) {
            const float r = DEFS[C_STICK].r * s.layout.scale[C_STICK] * s.h;
            if (hypotf(s.kx - s.bx, s.ky - s.by) > .3f * r) {
                pulse(s, B(BTN_X), 100 * MS);
                s.advice_stick = now + 1500 * MS;
                rt_logf("[touch] the stick on the training's hidden advice: X to show it (A closes it)\n");
            }
        }
    }
    // (a press that can open a menu, and a locked shot's aim: on every input's buttons, touch_lock_buttons and
    // touch_lock_shot)
    // In a menu where the hunter isn't played (the title, the main menu, a talk: nothing walks there) the stick moves the
    // cursor as before: the d-pad's direction, one at a time, held while it is tilted; only for a thumb that landed or
    // came back to the middle since the hunter was played, or one tilted as such a menu opened would move it at once.
    // Elsewhere, menu or not, it walks (the pause menu, the pouch: the game's menus there don't read the stick)
    // ...but for a menu opened in a town where the stick tilted moves the player nowhere for STUCK_NS (a shop, the
    // smithy, the quest counter: the town goes on under them): from then until it closes the stick moves its cursor
    // there too, unless it turns the hunter (below). Never in a hunt: a d-pad there is a Hunter Art
    float sr = DEFS[C_STICK].r * s.layout.scale[C_STICK] * s.h;
    int stick_dir = s.stick_on && s.h > 0 ? dpad_part({ImVec2(s.bx, s.by), sr * 1.7f}, s.kx, s.ky, s.stick_part) : 0;
    // (with a model shown there, never: the game turns it with the stick, s.preview. Nor where the stick tilted turns the
    // hunter where he stands, s.turns: the item box shows him up close and turns him with the left stick, its "Turn"
    // hint. The stick had become its cursor 300 ms in, and he stopped turning at once: #162, #186, Discord. RG406V,
    // the hunter's house: the game's stick held 3 s turned him from 37695 to 64499, the touch stick not at all; a talk's
    // menu, the house Felyne's, turns nobody, and its stick stays the cursor's)
    if (s.menu && g_menu_town.load() && !s.stick_cursor && !s.preview && !s.turns) {
        const uint64_t STUCK_NS = 300 * MS;
        const int TURNED = 400;  // (about 2 degrees: the game's stick turns him about 50 a second there)
        float px, pz;
        if (stick_dir && player_place(&px, &pz)) {
            int hd = player_heading();
            if (!s.stuck_ns || hypotf(px - s.stuck_x, pz - s.stuck_z) > 2.0f) {
                s.stuck_ns = now, s.stuck_x = px, s.stuck_z = pz, s.stuck_heading = hd;
            } else if (hd >= 0 && s.stuck_heading >= 0 && abs((int16_t)(uint16_t)(hd - s.stuck_heading)) > TURNED) {
                s.turns = true;
                rt_logf("[touch] the stick turns the hunter in this menu: it stays the game's stick\n");  // (always: once a menu)
            } else if (now - s.stuck_ns >= STUCK_NS) {
                s.stick_cursor = s.stick_menu_ok = true;
                rt_logf("[touch] the player walks nowhere in this menu: the stick moves its cursor\n");  // (always: once a menu)
            }
        } else {
            s.stuck_ns = 0;
        }
    }
    if (!stick_dir) s.stick_menu_ok = true;
    else if (play && !s.stick_cursor) s.stick_menu_ok = false;
    if (s.menu && (!play || s.stick_cursor) && s.stick_menu_ok && !s.preview) {
        if (stick_dir && stick_dir != s.stick_part) tap_due();
        s.stick_part = stick_dir;
        *buttons |= dpad_buttons(stick_dir);
        return;
    }
    s.stick_part = 0;
    bool moving = false;
    if (s.run_lock && s.h > 0) {  // (the sprint lock, the thumb out past the rim or lifted: the stick held full forward,
        *ly += 32767;              // where the camera looks: the right thumb steers)
        moving = true;
    } else if (s.stick_on && s.h > 0) {
        float r = DEFS[C_STICK].r * s.layout.scale[C_STICK] * s.h;
        float dx = (s.kx - s.bx) / r, dy = -(s.ky - s.by) / r;  // (screen y is down, the stick's up)
        float m = sqrtf(dx * dx + dy * dy);
        // a tiny dead zone (4%), and the first bit of tilt already past the game's own dead zone (about a quarter):
        // the hunter moves from the first millimetre, faster the farther; full at 90% of the rim
        if (m > .04f) {
            float o = .28f + .72f * std::min(1.0f, (m - .04f) / .86f), t = o / m;
            *lx += (int)(dx * t * 32767), *ly += (int)(dy * t * 32767);
            moving = m > .3f;
        }
    }
    // Running, R held: the dash with the weapon sheathed (never with it out: R is some weapons' guard, and not in a menu:
    // R turns its pages). [Touch] StickRun: the thumb past the rim, as before (the rim), and the sprint lock: the thumb
    // lifted on the lock circle above the stick, come from inside the rim while a lock can start, locks the run with a
    // click; it goes on forward (above) until run_end. StickRun Off: the Run button, while held. No run's R with X pressed
    // or just after: X draws the weapon, and R + X + A is another move (the Great Sword's guard from the sheath came out of
    // a run and a draw attack: #151, the rim's R starting as the sheathe ended, in the same update as the X + A). But a
    // run whose R was held RUN_X_WAIT already, a sprint going on, keeps it as X and A come together: R + X + A, as with a
    // controller's R held through a sprint. It is the Charge Blade's draw into the axe, sheathed (X + A alone does nothing
    // there): 0.1.8 had it from the rim's run, and from 0.1.9 the tap on the seam did nothing in a run (Discord, 1.0;
    // PC, a Charge Blade in Striker: the rim's run and the seam, 0002:002 and nothing; with R kept, 0010:000). X alone
    // still lets it go (a draw attack: with R held the same one, 0010:033)
    int drawn = s.drawn;
    static int drawn_was = -2;
    // (1.1) No run's R begins in a move of the weapon's own (0010:xxx), nor while the hunter sheathes (0001:276) and, in
    // Valor style's Valor State, holds the Valor Sheathe after it (0001:278): sheathed already, and a thumb past the
    // rim there pressed R, the Long Sword's Reverse Rising Slash (0010:102) instead of a run (gu-native #328; PC, the
    // training 30260 in Valor State: Y and the rim at once). Standing sheathed (0001:000) or moving, the rim's R runs
    // (the dash). A run going on keeps it (R + X + A)
    const bool own_move = !ran && hunter && (weapon_moving(hunter) || weapon_sheathing(hunter));
    static bool own_move_said;
    if (dbg && own_move != own_move_said && stick_run && drawn != 1) {
        unsigned act = weapon_action(hunter);
        if (own_move) rt_logf("[touch] run: no R in a move of the weapon's own (action %04x:%03u)\n", act >> 16, act & 0xffff);
        own_move_said = own_move;
    }
    if (drawn != drawn_was) {
        if (dbg) rt_logf("[touch] weapon %s\n", drawn == 1 ? "out" : drawn == 0 ? "sheathed" : "(not known)");
        drawn_was = drawn;
    }
    if (s.stick_on && s.h > 0) {
        float r = DEFS[C_STICK].r * s.layout.scale[C_STICK] * s.h, d = hypotf(s.fx - s.bx, s.fy - s.by);
        // (the rim, as before: well past it, so that a thumb at the edge in a fight still walks; r is the stick's size
        // in the layout: a bigger stick, farther)
        s.rim = stick_run && moving && drawn != 1 && !s.menu && !own_move && d > r * (s.rim ? RUN_OFF : RUN_ON);
        // (the thumb on the circle, armed: lit, and lifted there it locks, as the finger lifts; slid off it, nothing)
        bool in_lock = on_lock_circle(s, s.fx, s.fy);
        if (!s.run_can && in_lock) s.run_armed = false;  // (there while it couldn't lock - the weapon out as it was
                                                         // sheathed: not until it has come back inside the rim)
        bool over = s.run_can && s.run_armed && in_lock;
        if (dbg && over != s.run_over) rt_logf("[touch] run lock %s\n", over ? "armed (the thumb on its circle)" : "no longer armed");
        s.run_over = over;
    } else {
        s.rim = s.run_over = false;
    }
    bool run_held = false;  // (the Run button)
    for (const Finger &f : s.f) run_held |= f.kind == F_BUTTON && !f.done && f.ctl == C_RUN;
    run_held |= (s.latched >> C_RUN & 1) != 0;  // (held by a tap)
    bool want = s.run_lock || s.rim || (run_held && !stick_run && drawn != 1 && !s.menu && !own_move);
    const uint64_t XA = B(BTN_X) | B(BTN_A);
    bool keep = ran && now - s.run_t0 >= RUN_X_WAIT && (*buttons & XA) == XA;
    if ((*buttons & B(BTN_X)) && !keep) s.run_x_until = now + RUN_X_WAIT;
    s.run = want && (keep || now >= s.run_x_until);
    if (s.run && !ran) s.run_t0 = now;
    const bool r_own = (*buttons & B(BTN_R)) != 0;  // (fix1208: a control's R, RUN_R_GAP)
    // (v12) Not for X and A in a sprint whose R is kept (keep, above): a combined button's R + X + A reached the game as
    // X + A for the gap and R after it, and with the stick's run the A+X+R button did X + A's move instead of what R + X
    // + A does, as it did with the Run button or a controller's R held (Discord 1581345982015082677, MHXX). The run's R
    // held through is the press's R then, as a controller's R held through a sprint
    if (r_own && !s.r_own && ran && s.run && !s.r_gap_until && !keep) {
        s.r_gap_until = now + RUN_R_GAP, s.r_gap_frame = g_present_count, s.r_gap_max = now + RUN_R_GAP_MAX;
        s.r_gap_owed = false;
        if (dbg) rt_logf("[touch] run: R pressed by a control while the run held it: R let go a moment (a new press)\n");
    }
    s.r_own = r_own;
    bool gap = false;
    if (s.r_gap_until) {
        gap = now < s.r_gap_max && (now < s.r_gap_until || g_present_count < s.r_gap_frame + 2);
        if (gap) {
            *buttons &= ~B(BTN_R), s.r_gap_owed |= r_own;
        } else {
            if (s.r_gap_owed && !r_own && !s.run) pulse(s, B(BTN_R), 100 * MS);  // (a tap let go in the gap: its R)
            s.r_gap_until = 0, s.r_gap_owed = false;
            if (dbg) rt_logf("[touch] run: R back after its gap (%llu frames)\n", (unsigned long long)(g_present_count - s.r_gap_frame));
        }
    }
    if (s.run && !gap) *buttons |= B(BTN_R);
    static bool said_x, said_run, said_keep;  // (the log: once a change, what held R said as it lets go too)
    static const char *said_why = "";
    if (dbg && keep && s.run && !said_keep) rt_logf("[touch] run: R kept with X + A (a sprint: the game's R + X + A)\n");
    said_keep = keep && s.run;
    if (dbg && want && !s.run && !said_x) rt_logf("[touch] run: no R while X draws the weapon\n");
    said_x = want && !s.run;
    if (s.run) said_why = s.run_lock ? "the lock" : s.rim ? "the stick's rim" : "the Run button";
    if (dbg && s.run != said_run) rt_logf("[touch] run: R %s (%s)\n", s.run ? "held" : "let go", said_why);
    said_run = s.run;
}

// (MHGU_PERF_INPUT_WAKE) What touch_input does by the clock, between events: a finger down (the long presses, the
// stick's run, an ammo arrow held, the menu pad), a timed press (a tap's, an art's), the run
// held back after X, the locked run, the lock-on (its follow comes back LOCK_AFTER_TURN after a turn), a locked shot,
// a Hunter Art on the right stick, the item bar held open, the editor. While any is on the window loop polls every 3 ms
// as always
extern "C" bool touch_busy(void) {
    std::lock_guard<std::mutex> l(g_lock);
    const State &s = g_s;
    uint64_t now = SDL_GetTicksNS();
    for (const Finger &f : s.f)
        if (f.kind != F_NONE) return true;
    for (const Pulse &p : s.pulse)
        if (p.until > now) return true;
    if (s.stick_on || s.run || s.run_lock || s.run_free || s.r_gap_until || s.lock || s.bar_open || s.edit || s.edit_request || s.pinch)
        return true;
    if (s.held || s.tapped || s.pad_held || s.cam_dx != 0 || s.cam_dy != 0 || s.smooth_x != 0 || s.smooth_y != 0 || g_tap_due)
        return true;
    if (now < s.ammo_hold || now < s.ammo_ready || now < s.run_x_until || now < s.lit_until || now < s.rs_until ||
        now < s.item_flash || now < s.art_flash)
        return true;
    if (s.combo_t0 || s.assist_wait || now < s.assist_until || now < s.assist_fire || s.keep_r || now < s.replay_until)
        return true;
#ifndef __ANDROID__
    if (s.hud_edit || s.hud_request || g_hud_hold) return true;
#endif
    return false;
}

// (nvn/vulkan/exec.c: the HUD moved for them - shown, or hidden by the player's long press, when it stays as it was)
extern "C" bool touch_visible(void) { return g_visible || g_hold_hidden; }
extern "C" uint64_t touch_menu_buttons(void) { return g_menu_buttons; }
#ifndef __ANDROID__
extern "C" bool touch_drawn(void) { return g_visible || g_gear_only || (g_lock_mark && target_seen()) || g_hud_edit || g_text_plate || g_hold_hint || g_hold_ring; }
#else
extern "C" bool touch_drawn(void) { return g_visible || g_gear_only || (g_lock_mark && target_seen()) || g_text_plate || g_hold_hint || g_hold_ring; }
#endif
extern "C" bool touch_game_menu(void) { return g_game_menu.load(); }

extern "C" void touch_edit_begin(void) {
    std::lock_guard<std::mutex> l(g_lock);
    g_s.edit_request = true;
}

extern "C" void touch_game_held(bool on) { g_held_ns = on ? SDL_GetTicksNS() : 0; }

// (overlay.cpp, the game held for the editor: a part of the HUD dragged or sized since the last step - the item bar
// above all, which the touch controls go by -, the game takes a step at most every EDIT_STEP so that it draws it where
// it goes; the picture held stayed where the part was, and it looked as if it no longer moved: the owner's Galaxy)
// (hle/mousecam.c, each update of the hunter: the degrees the aim's slide turns the aim up by, taken)
extern "C" float touch_aim_pitch(void) { return g_aim_pitch_deg.exchange(0.0f); }
extern "C" void touch_aim_pitch_add(float deg) { g_aim_pitch_deg = g_aim_pitch_deg.load() + deg; }
// (a bow's or a bowgun's own aim turned right by deg, from the drag, the gyro, the mouse and the stick: host_input.c;
// hle/mousecam.c aim_turn takes it each update)
extern "C" float touch_aim_yaw(void) { return g_aim_yaw_deg.exchange(0.0f); }
extern "C" void touch_aim_yaw_add(float deg) { g_aim_yaw_deg = g_aim_yaw_deg.load() + deg; }

extern "C" void touch_hud_step(void) { g_part_moved_ns = SDL_GetTicksNS(); }
// (1.0.2) The chat's button where the editor has it (chat_port.cpp: chat_overlay.h OverlayPort.place), the layout in use's:
// its centre, fractions of the screen, and its radius, a fraction of the screen's height
extern "C" bool touch_chat_place(float *fx, float *fy, float *fr) {
    std::lock_guard<std::mutex> l(g_lock);
    const State &s = g_s;
    if (!s.loaded || s.w <= 0 || s.h <= 0) return false;
    const Geo g = place(s.layout, C_CHAT, s.w, s.h);
    *fx = g.c.x / s.w, *fy = g.c.y / s.h, *fr = g.r / s.h;
    return true;
}
extern "C" bool touch_editor_step(void) {
    const uint64_t EDIT_STEP = 100 * MS, now = SDL_GetTicksNS();
    if (g_part_moved_ns.load() <= g_step_ns.load() || now - g_step_ns.load() < EDIT_STEP) return false;
    g_step_ns = now;
    return true;
}

extern "C" bool touch_editor_open(void) {
    std::lock_guard<std::mutex> l(g_lock);
#ifndef __ANDROID__
    return g_s.edit || g_s.hud_edit;
#else
    return g_s.edit;
#endif
}

extern "C" void touch_editor_cancel(void) {  // (a controller's B: a player with a controller alone gets out)
    std::lock_guard<std::mutex> l(g_lock);
    if (g_s.edit) edit_end(g_s, false), drop_fingers(g_s);
#ifndef __ANDROID__
    else if (g_s.hud_edit) hud_edit_end(g_s, false);
#endif
}

extern "C" void touch_edit_cancel(void) {  // (the settings menu stayed open: "Cancel" in its unsaved-changes dialog)
    std::lock_guard<std::mutex> l(g_lock);
    g_s.edit_request = false;
#ifndef __ANDROID__
    g_s.hud_request = false;  // (the HUD editor's too)
    hud_asked(g_s);
#endif
}

#ifndef __ANDROID__
extern "C" void touch_hud_edit_begin(void) {
    std::lock_guard<std::mutex> l(g_lock);
    g_s.hud_request = true;
    hud_asked(g_s);
}

extern "C" bool touch_hud_editing(void) { return g_hud_asked.load(); }

extern "C" void touch_hud_pad(bool read) { g_hud_pad = read; }

// The mouse while the HUD editor is open (not under the port's menu: the menu has it then): a left click presses the
// panel's button or picks up the part under it, a drag moves that part, the wheel sizes one; any other button does
// nothing (no capture, no press of the game's), and Esc cancels the editor
extern "C" bool touch_edit_mouse(const SDL_Event *e) {
    // (the press that closed it, Save or Cancel or Esc in the middle of a drag: the rest of it is the editor's still,
    // until its button is up or a motion shows it up)
    if (g_hud_hold.load() && !g_hud_edit.load() &&
        (e->type == SDL_EVENT_MOUSE_MOTION || (e->type == SDL_EVENT_MOUSE_BUTTON_UP && e->button.button == SDL_BUTTON_LEFT))) {
        if (e->type == SDL_EVENT_MOUSE_BUTTON_UP || !(e->motion.state & SDL_BUTTON_LMASK)) {
            std::lock_guard<std::mutex> l(g_lock);
            hud_hold_end(g_s);
        }
        return true;
    }
    if (!g_hud_edit.load() || overlay_menu_open()) return false;
    bool esc = e->type == SDL_EVENT_KEY_DOWN && e->key.scancode == SDL_SCANCODE_ESCAPE;
    if (!esc && e->type != SDL_EVENT_MOUSE_MOTION && e->type != SDL_EVENT_MOUSE_BUTTON_DOWN &&
        e->type != SDL_EVENT_MOUSE_BUTTON_UP && e->type != SDL_EVENT_MOUSE_WHEEL)
        return false;
    std::lock_guard<std::mutex> l(g_lock);
    State &s = g_s;
    if (!s.hud_edit) return false;
    if (esc) {
        if (!e->key.repeat) hud_edit_end(s, false);
        return true;
    }
    SDL_Window *win = ui_window();  // (the mouse's place in the window's points; the editor's in its pixels)
    int ww = 0, wh = 0, pw = 0, ph = 0;
    if (!win || !SDL_GetWindowSize(win, &ww, &wh) || !SDL_GetWindowSizeInPixels(win, &pw, &ph) || ww <= 0 || wh <= 0 ||
        pw <= 0 || ph <= 0)
        return true;
    s.w = (float)pw, s.h = (float)ph;
    float kx = s.w / ww, ky = s.h / wh;
    switch (e->type) {
    case SDL_EVENT_MOUSE_MOTION:
        if (!(e->motion.state & SDL_BUTTON_LMASK)) hud_release(s);  // (let go away from the window: no up came)
        hud_move(s, e->motion.x * kx, e->motion.y * ky);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (e->button.button == SDL_BUTTON_LEFT) hud_press(s, e->button.x * kx, e->button.y * ky);
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e->button.button == SDL_BUTTON_LEFT) hud_release(s);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        hud_wheel(s, e->wheel.mouse_x * kx, e->wheel.mouse_y * ky,
                  e->wheel.integer_y * (e->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1));
        break;
    default:
        break;
    }
    return true;
}
#endif

extern "C" void touch_lock_toggle(void) {
    std::lock_guard<std::mutex> l(g_lock);
    lock_set(g_s, !g_s.lock, "the right stick's click");
}

// The lock-on: the hunt camera turns to its monster each update (hle/mousecam.c), while the player is not turning it (a
// finger, the right stick, the mouse: cam_input) and for LOCK_AFTER_TURN after, nor pressing L (the game's own turn:
// behind the hunter, or to the Target Cam's monster; the game's turns are seen there too). Off by itself once neither the
// hunt camera nor a hunter of a quest has been there for 10 s (the hunt over). It waits while a menu of the game's is open (game_menu): so that a menu
// is told from a window that came by itself whatever the player plays with, a press that can open one is noted here,
// from every input's buttons (the touch controls', the keys', a controller's)
extern "C" uint64_t touch_lock_buttons(uint64_t buttons, bool cam_input) {
    std::lock_guard<std::mutex> l(g_lock);
    State &s = g_s;
    uint64_t now = SDL_GetTicksNS();
    if (!menu_up()) {  // (the port's menu takes the presses while it is open - not the chat window afloat)
        static uint64_t was;
        // (with a gun out A fires, and the scope's window comes back after each shot)
        const uint64_t OPENS = (s.weapon && s.drawn == 1 ? 0 : B(BTN_A) | B(BTN_Y)) | B(BTN_PLUS) | B(BTN_MINUS) | B(BTN_ZL) | B(BTN_ZR);
        if (buttons & ~was & OPENS) g_press_ns = now;
        if (buttons & ~was & (B(BTN_PLUS) | B(BTN_MINUS))) g_menu_press_ns = now;  // (a bow or a gun out: game_menu)
        was = buttons;
    }
    bool hunt = mousecam_active() || s.weapon;  // (a gun aimed has a camera of its own)
    // (off once the quest is over: 10 s without the hunt camera and without a hunter of a quest - a mount, a cart, a long
    // cutscene in a quest run no hunt camera, and the lock-on went off by itself after a mount: #220)
    if (hunt || weapon_hunter()) s.hunt_ns = now;
    if (s.lock && now - s.hunt_ns > 10000 * MS) lock_set(s, false, "no hunt camera");
    static bool l_was;
    bool l_now = (buttons & camera_buttons()) != 0;  // (the game's camera centring: L, or ZL with L and ZL swapped)
    if (cam_input || (l_now && !l_was)) s.cam_ns = now;
    l_was = l_now;
    if (s.lock && !config_live_lock_on()) lock_set(s, false, "the settings");
    bool on = s.lock && !s.edit && hunt && !menu_up() && !s.menu;
    g_lock_shots = on;
    g_lock_follow = on && now - s.cam_ns > LOCK_AFTER_TURN;
    g_lock_mark = s.lock && !s.edit && !s.menu;
    g_lock_engaged = s.lock;
    return 0;  // (no L presses: the hunt camera follows the monster itself, hle/mousecam.c)
}

// With the lock-on on, a bowgun's shot from a normal stance aims first: only an aimed shot takes the monster's height
// (hle/mousecam.c). A press of A in the stance (weapon_stance: the gun out, standing or walking, in no move of its own,
// not aiming) is held back for the game's own two-button window (hle/combowin.c: 67 ms, or two updates with
// ComboInputWindow Strict): X joining it is crouching fire, B or Y another move, and they pass together as pressed. Then R
// aims (held: the quick aim) and A fires once the aim is up; a press while the hunter is still in that aim fires at once,
// and after a shot (the game leaves the aim then) the next press from the stance aims anew.
// Everything else is the player's and passes untouched: their own R (the quick aim, the scope), crouching fire, a reload, a
// dodge, a sheathe, the styles' moves (Valor's slide, its sheathing stance), and any press out of the stance (#132, #177),
// with L, ZL or ZR (the item bar, Control Type 3's Hunter Arts), with no monster to aim at (mousecam_lock_aimable) or
// while the camera is turned by hand (the follow paused: no shot is turned then).
// On every input's fire button (the touch controls', a key, a mouse button, a controller's: host_input.c gives them all,
// once each update). The aim is known by the hunter's actions (weapon_aiming) or by the hunt camera's handler stopping (a
// gun aimed has a camera of its own: so any style's aim is seen); a moment of R without either fires anyway: R is the aim
extern "C" uint64_t combowin_ns(void);         // (hle/combowin.c: how long the game waits for a second button now)
extern "C" uint64_t combowin_update_ns(void);  // (...and one of its updates)
const uint64_t SHOT_AIM = 1300 * MS;  // (a locked shot's aim stays this long after its last press)
const uint64_t SHOT_A = 110 * MS;     // (its A, pressed for the game this long)
// The game's R: let go within about 250 ms of its own time it is a tap, the scope; held longer, the quick aim, whose
// camera then comes up (the hunt camera's stops). Meanwhile (0001:045) the game takes no A, B, X or Y. Measured on the
// RG406V with a heavy bowgun: at 60 FPS 14 frames of R the scope, 15 the aim; at 30 FPS 8 frames the scope, 9 the aim
uint64_t aim_hold_ns(void) { return 250 * MS + 3 * combowin_update_ns(); }  // (R held this long: never the scope)
// (no aim seen this long after its R began: it fires anyway. The aim was seen after 375 ms at 60 FPS)
uint64_t shot_late_ns(void) { return std::max<uint64_t>(600 * MS, 250 * MS + 10 * combowin_update_ns()); }
std::atomic<bool> g_assist_waiting, g_player_aims;  // (touch_lock_assist_waiting, touch_lock_player_aims)
std::atomic<uint64_t> g_still_until;                // (touch_lock_still)
// Standing still (still: no stick from any input), a press of A alone - not with B, X, Y or a shoulder, not in crouching
// fire (0010:026, 028, 029, 033; 053 its dodge) - is the locked shot as 0.1.8 had it, the owner's call after trying the
// stance's on a Galaxy (2026-11-10: standing, it didn't shoot at the monster as before): no stance, no monster to wait for,
// and the hunter turned to the monster from the press to the shot (hle/mousecam.c, touch_lock_still). In an aim's actions
// already (weapon_aim_action, 0.1.8's weapon_aiming: 0001:046 stays after an aim, for minutes) A passes at once, as it did
// then. Else R at once (let go through the game's two-button window first if the help's R was still down: a new press for
// the game), A held back until the aim is up, then A for SHOT_A; R stays SHOT_AIM after the press. Unlike 0.1.8 the aim
// counts only once it is past going in (0001:045): there the game drops A, and 0.1.8's first shot from the stance never
// left (measured on a Moto g06 with a heavy bowgun, 2026-11-10). The player's own R, and B, X or Y joining, end it as
// they end the stance's
bool crouch_fire(unsigned act) {
    unsigned st = act >> 16, no = act & 0xffff;
    return st == 0x10 && (no == 26 || no == 28 || no == 29 || no == 33 || no == 53);
}
extern "C" uint64_t touch_lock_shot(uint64_t buttons, bool still) {
    std::lock_guard<std::mutex> l(g_lock);
    State &s = g_s;
    uint64_t now = SDL_GetTicksNS();
    const uint64_t in = buttons;  // (the player's own, from every input)
    static int dbg = -1;
    if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
    bool player_aims = false;
    if (s.weapon && s.drawn == 1 && (buttons & (B(BTN_A) | B(BTN_R) | B(BTN_X)))) g_ranged_press_ns = plat_now_ns();
    if (s.weapon == WEAPON_BOWGUN && s.drawn == 1 && g_lock_shots.load()) {
        uint32_t hunter = weapon_hunter();
        unsigned act = weapon_action(hunter);
        bool fire = (buttons & B(BTN_A)) != 0, press = fire && !s.fired;
        s.fired = fire;
        player_aims = (buttons & B(BTN_R)) != 0;  // (the player's own: nothing of the help's is in yet)
        uint64_t others = buttons & (B(BTN_B) | B(BTN_X) | B(BTN_Y)), joined = others & ~s.shot_others;
        s.shot_others = others;
        if (joined) s.others_ns = now;
        // (L, ZL or ZR with it: L + A turns the item bar, ZL + A is a Hunter Art with Control Type 3 - L + A with the L / R
        // Button Controls swapped -: held at the press or joining it in the window, no locked shot)
        uint64_t mods = buttons & (B(BTN_L) | B(BTN_ZL) | B(BTN_ZR));
        uint64_t window = combowin_ns();
        bool helping = s.combo_t0 || s.assist_wait || now < s.assist_until;
        if (player_aims && helping) {  // (the player's R: the aim is theirs, and the press held back fires with it)
            if (s.combo_t0 || s.assist_wait) s.assist_fire = now + SHOT_A;
            s.combo_t0 = s.assist_until = s.keep_r = 0, s.assist_wait = false;
            if (dbg) rt_logf("[touch] a locked shot ended: the player aims\n");
        } else if (s.combo_t0 && mods) {  // (a shoulder joined the press in the window: it passes with it, as pressed)
            if (!fire) s.assist_fire = now + SHOT_A;
            s.combo_t0 = 0, s.assist_off = true;
            if (dbg) rt_logf("[touch] a locked shot ended by L, ZL or ZR, its A passed with it\n");
        } else if (joined && helping) {
            // A dodge, a reload, crouching fire, a sheathe: the help ends, and none begins until A is let go. In the game's
            // window, before any R, the press held back passes with them as pressed (X + A crouching fire; a tap already let
            // go gets its A back for X). Once its R began, R stays down until it can't be a tap of R (aim_hold_ns: the
            // scope), and B, X or Y wait meanwhile (the game takes none while its aim starts) and reach it then as a press
            // of their own, a tap let go meanwhile too; A not with them: R + A + B is a Hunter Art with Control Type 2 (#89)
            uint64_t r_min = s.assist_t0 + aim_hold_ns();
            s.assist_fire = s.combo_t0 && !fire && (joined & B(BTN_X)) ? now + SHOT_A : 0;
            if (!s.combo_t0 && now < s.assist_until && now < r_min) s.keep_r = r_min;
            if (dbg)
                rt_logf("[touch] a locked shot ended by %s (action %04x:%03u)%s\n", joined & B(BTN_X) ? "X" : joined & B(BTN_B) ? "B" : "Y",
                        act >> 16, act & 0xffff, s.combo_t0 ? ", its A passed with it" : now < s.keep_r ? ", its R kept a moment" : "");
            s.combo_t0 = s.assist_until = 0, s.assist_wait = false, s.assist_off = true;
        }
        if (now < s.keep_r) s.keep_buttons |= joined;  // (B, X, Y pressed while the help's R finishes: they wait)
        if (!fire && !s.combo_t0) s.assist_off = false;
        if (press && !player_aims && !s.assist_off) {
            if (s.assist_wait) {
                // (another press while it waits for the aim: it fires with the first; the wait isn't begun again)
            } else if (now < s.assist_until && weapon_aiming(hunter)) {
                s.assist_until = now + SHOT_AIM;  // (the hunter in its aim: this one passes at once, and the aim stays)
                if (now < s.still_until) s.still_until = now + SHOT_AIM;
            } else if (!s.combo_t0 && still && !others && !mods && !crouch_fire(act) &&
                       (mousecam_hunt_camera() || weapon_aim_action(hunter))) {
                // (the hunt camera running, or an aim's actions: not crouching fire of another style's, whose actions
                // aren't crouch_fire's - its own camera stops the hunt camera's handler, as the stance's test knows.
                // With Valor's, a press held for its fire went to the help's aim and was held back, and the hunter was
                // turned meanwhile: #209)
                s.still_until = now + SHOT_AIM;
                bool in_aim = weapon_aim_action(hunter) && act != (1u << 16 | 45);
                if (in_aim) {
                } else if (now < s.assist_until) {  // (its R let go through the window first: a new press of R for the game)
                    s.combo_t0 = now, s.assist_until = 0, s.still_wait = true;
                } else {
                    s.assist_wait = s.still_wait = true, s.assist_t0 = now, s.assist_until = now + SHOT_AIM;
                }
                if (dbg) rt_logf("[touch] a locked shot standing still (action %04x:%03u)%s\n", act >> 16, act & 0xffff,
                                 in_aim ? ": in an aim's actions, it fires now" : "");
            } else if (!s.combo_t0) {
                bool stance = weapon_stance(hunter), alone = !others && !mods && now - s.others_ns >= window && !s.keep_r &&
                                                             now >= s.replay_until;
                // (and a monster to aim at, the camera not turned by hand just now - the mouse, a finger, the right stick, L:
                // hle/mousecam.c turns no shot then -: else the help would only hold the shot back)
                bool target = mousecam_lock_aimable() && g_lock_follow.load();
                if (stance && alone && target) {
                    // (after a shot the game leaves the aim, R held or not: the next press from the stance aims anew, its
                    // R let go through the window first, so the game takes it as a new press of R; held that long, its
                    // letting go is no tap of R)
                    s.combo_t0 = now, s.assist_until = 0;
                    if (dbg) rt_logf("[touch] a locked shot from the stance (action %04x:%03u)\n", act >> 16, act & 0xffff);
                } else if (dbg) {
                    rt_logf("[touch] fire passed: %s (action %04x:%03u)\n",
                            !alone ? "another button with it" : weapon_aiming(hunter) ? "aiming" : weapon_moving(hunter) ? "a weapon move"
                            : !mousecam_hunt_camera() ? "no hunt camera (an aim, crouching fire)"
                            : !stance ? "not in the stance" : !g_lock_follow.load() ? "the camera turned by hand" : "no monster to aim at",
                            act >> 16, act & 0xffff);
                }
            }
        }
        // the game's two-button window over, nothing joined: the aim begins, if the hunter is still in the stance
        if (s.combo_t0 && now - s.combo_t0 >= window) {
            if (weapon_stance(hunter) || s.still_wait) {
                s.assist_wait = true, s.assist_t0 = now, s.assist_until = now + SHOT_AIM;
            } else {
                if (!fire) s.assist_fire = now + SHOT_A;  // (the press passes as it came)
                s.assist_off = fire;
            }
            s.combo_t0 = 0;
        }
        if (s.assist_wait) {
            // The aim seen: the hunter's aiming actions, or the hunt camera stopped since R began (the gun's own camera: a
            // style's aim too), but not while it is still going in (0001:045, about 22 updates at 60 FPS): the game drops an
            // A there early on, and the camera stops some updates before the aim's own action (0001:046) comes. Measured on
            // the RG406V with a heavy bowgun, 2026-11-10: the press, its window and the aim, about 440 ms to the shot
            bool going_in = act == (1u << 16 | 45);
            bool aimed = !going_in && (weapon_aiming(hunter) || (now > s.assist_t0 && !mousecam_hunt_camera()));
            bool late = now - s.assist_t0 >= shot_late_ns();
            if (s.still_wait) aimed = !going_in && weapon_aim_action(hunter);  // (0.1.8's aim, not going in: A is dropped there)
            if (aimed || late) {
                s.assist_wait = false, s.assist_fire = now + SHOT_A;
                if (dbg) rt_logf("[touch] a locked shot: aim %s after %llu ms (action %04x:%03u)\n", aimed ? "up" : "not seen",
                                 (unsigned long long)((now - s.assist_t0) / MS), act >> 16, act & 0xffff);
                if (!aimed) {
                    static unsigned said[8];
                    unsigned k = 0;
                    while (k < 8 && said[k] && said[k] != act) k++;
                    if (k < 8 && !said[k]) {
                        said[k] = act;
                        rt_logf("[touch] a locked shot: no aim seen (action %04x:%03u), fired with R held\n",
                                act >> 16, act & 0xffff);
                    }
                }
            }
        }
        if (!s.assist_wait && !s.combo_t0) s.still_wait = false;
        if (player_aims || (joined && !s.assist_wait && now >= s.assist_until)) s.still_until = 0;
        if (s.combo_t0 || s.assist_wait) buttons &= ~B(BTN_A);  // (held back: the window, then the aim)
        if (now < s.assist_until) buttons |= B(BTN_R);
        if (s.keep_r && now >= s.keep_r) s.keep_r = 0, s.replay_until = now + SHOT_A;  // (R lets go, the presses come)
        if (now < s.keep_r) buttons = (buttons & ~(B(BTN_A) | B(BTN_B) | B(BTN_X) | B(BTN_Y))) | B(BTN_R);
        else if (now < s.replay_until) buttons |= s.keep_buttons;
        else s.keep_buttons = 0;
        if (now < s.assist_fire && !(buttons & B(BTN_B))) buttons |= B(BTN_A);
    } else {
        s.assist_wait = s.fired = s.assist_off = s.still_wait = false, s.assist_until = s.combo_t0 = s.keep_r = s.assist_fire = 0;
        s.keep_buttons = s.replay_until = s.still_until = 0;
    }
    // The help's R, however it ended - the lock-on off for a moment, the layout gone to a menu for a frame, the gun put
    // away -, stays down until the game can't take it for a tap of R, which opens the scope (the owner's Galaxy in the
    // Arena, 2026-11-10: "a veces cuando disparo se pone la mira grande sola")
    bool help_r = (buttons & B(BTN_R)) && !(in & B(BTN_R));
    if (help_r) {
        if (!s.help_r0) s.help_r0 = now;
    } else if (s.help_r0) {
        if (!(in & B(BTN_R)) && now < s.help_r0 + aim_hold_ns()) buttons |= B(BTN_R);
        else s.help_r0 = 0;
    }
    g_assist_until = s.assist_until;
    g_still_until = s.still_until;
    g_assist_waiting = s.assist_wait;
    g_player_aims = player_aims;
    return buttons;
}

// (the hunt camera's thread, hle/mousecam.c) the lock-on is on and the player is not turning the camera
extern "C" bool touch_lock_active(void) { return g_lock_follow.load(); }
extern "C" bool touch_lock_on(void) { return g_lock_shots.load(); }
extern "C" bool touch_lock_engaged(void) { return g_lock_engaged.load(); }
extern "C" bool touch_lock_assist(void) { return g_lock_shots.load() && SDL_GetTicksNS() < g_assist_until.load(); }
extern "C" bool touch_lock_assist_waiting(void) { return touch_lock_assist() && g_assist_waiting.load(); }
extern "C" bool touch_lock_player_aims(void) { return g_lock_shots.load() && g_player_aims.load(); }
extern "C" bool touch_lock_still(void) { return g_lock_shots.load() && SDL_GetTicksNS() < g_still_until.load(); }

// The app goes to the background (Android): every finger is gone (their ups will not come)
TreeAfterUnlock::~TreeAfterUnlock() {
    if (!g_tree_tap) return;
    g_tree_tap = false;
    tap_due();
    weapon_tree_open(false);
    if (weapon_tree_is_open()) touch_reset();
}

extern "C" void touch_reset(void) {
    std::lock_guard<std::mutex> l(g_lock);
    State &s = g_s;
    drop_fingers(s);
    s.cam_dx = s.cam_dy = s.smooth_x = s.smooth_y = 0;
}

extern "C" void touch_hud_piece(int part, float game_x, float game_y, float canvas_x, float canvas_y, float k, int flags) {
    (void)game_x;
    if (part < 0 || part >= HP_COUNT) return;
    Zones &b = g_build;
    if (!b.n[part]++) b.x0[part] = b.x1[part] = canvas_x, b.y0[part] = b.y1[part] = canvas_y, b.k[part] = k, b.hidden[part] = false;
    b.x0[part] = std::min(b.x0[part], canvas_x), b.x1[part] = std::max(b.x1[part], canvas_x);
    b.y0[part] = std::min(b.y0[part], canvas_y), b.y1[part] = std::max(b.y1[part], canvas_y);
    b.hidden[part] |= (flags & 2) != 0;
    if (!(flags & 1)) return;
    if (!b.nt[part]++) b.tx0[part] = b.tx1[part] = canvas_x, b.ty0[part] = b.ty1[part] = canvas_y;
    b.tx0[part] = std::min(b.tx0[part], canvas_x), b.tx1[part] = std::max(b.tx1[part], canvas_x);
    b.ty0[part] = std::min(b.ty0[part], canvas_y), b.ty1[part] = std::max(b.ty1[part], canvas_y);
    if (part == HP_ARTS && b.na < 64) b.agx[b.na] = game_x, b.agy[b.na] = game_y, b.acy[b.na] = canvas_y, b.na++;
}

extern "C" void touch_hud_menu(void) { g_build_menu = true; }
bool g_build_front;  // (render thread) the front end's backdrop in this frame
extern "C" void touch_hud_front(void) { g_build_front = true; }
bool g_build_preview;  // (render thread) a model in a window in this frame
extern "C" void touch_hud_preview(void) { g_build_preview = true; }
bool g_build_guide[2];  // (render thread, fix1208) the training advice's guide rows in this frame: Close, Toggle Display
extern "C" void touch_hud_guide(int row) { if (row == 0 || row == 1) g_build_guide[row] = true; }
// (render thread, frame generation: nvn/vulkan/framegen.c, before touch_hud_frame) this frame's menu window (bit 0) and
// the front end's backdrop (bit 1), and its HUD parts drawn, not hidden, on the 1280x720 canvas: their pieces' places and
// how far their art reaches past them (HUD_PAD, sized with them), the minimap by its box. Their pixels stay unwarped.
extern "C" int touch_frame_menu(void) { return (g_build_menu ? 1 : 0) | (g_build_front ? 2 : 0); }
extern "C" int touch_hud_frame_boxes(float (*out)[4], int max) {
    const Zones &b = g_build;
    float s = hud_squeeze();
    int n = 0;
    for (int k = 0; k < HP_COUNT && n < max; k++) {
        if (!b.n[k] || b.hidden[k]) continue;
        float m = b.k[k];
        int prof = g_hud_prof_now;
        if (HUD_FRAME_BOX(k) && prof >= 0 && prof < HUD_PROFILES) {
            hud_box(k, prof, g_hud_arts_top, out[n]);
        } else {
            out[n][0] = b.x0[k] - HUD_PAD[k][0] * m * s, out[n][1] = b.y0[k] - HUD_PAD[k][1] * m;
            out[n][2] = b.x1[k] + HUD_PAD[k][2] * m * s, out[n][3] = b.y1[k] + HUD_PAD[k][3] * m;
        }
        n++;
    }
    return n;
}
std::atomic<uint64_t> g_test_window_until;  // (tests: fakewindow) a menu's window seen in every frame until then
extern "C" void touch_test_window(int ms) {
    g_test_window_until = SDL_GetTicksNS() + (uint64_t)(ms > 0 ? ms : 0) * MS;
    rt_logf("[touch] (test) a window of the game's menus for %d ms\n", ms);
}

extern "C" void touch_item_step(int dir) {
    if (!dir) return;
    TapAfterUnlock tap_after;
    std::lock_guard<std::mutex> l(g_lock);
    State &s = g_s;
    uint64_t now = SDL_GetTicksNS();
    item_step(s, dir > 0 ? 1 : -1, now);
    g_tap_due = false;  // (a key or the wheel: no click of the phone's vibrator)
}

// A Hunter Art performed with the right stick (Control Type 4, or Type 1 with R Stick Controls swapped): the stick
// tilted all the way that way for a moment, on the right stick's value (host_input.c, after touch_input)
extern "C" void touch_right_stick(int *rx, int *ry) {
    std::lock_guard<std::mutex> l(g_lock);
    const State &s = g_s;
    if (!s.rs_dir || SDL_GetTicksNS() >= s.rs_until) return;
    *rx = s.rs_dir & 1 ? 32767 : s.rs_dir & 2 ? -32767 : 0;
    *ry = s.rs_dir & 4 ? 32767 : s.rs_dir & 8 ? -32767 : 0;
}

extern "C" void touch_hud_frame(void) {
    if (SDL_GetTicksNS() < g_test_window_until.load()) g_build_menu = true;
    {  // (MHGU_TOUCH_LOG: the frames without a menu window between two with one, the gaps inside a menu)
        static int dbg = -1, gap;
        static uint64_t last_with;
        if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
        uint64_t t = SDL_GetTicksNS();
        if (g_build_menu) {
            if (dbg && gap > 0 && t - last_with < 2000 * MS)
                rt_logf("[touch] menu window back after %d frames without (%.0f ms)\n", gap, (t - last_with) / 1e6);
            gap = 0, last_with = t;
        } else {
            gap++;
        }
    }
    if (g_build_front) g_frames_since_front = 0;
    else if (g_frames_since_front.load() < 1000) g_frames_since_front = g_frames_since_front.load() + 1;
    g_build_front = false;
    if (g_build_preview) g_frames_since_preview = 0;
    else if (g_frames_since_preview.load() < 1000) g_frames_since_preview = g_frames_since_preview.load() + 1;
    g_build_preview = false;
    {  // (fix1208: the training's advice hidden, advice_hidden)
        const bool hidden = g_build_guide[1] && !g_build_guide[0] && !g_build_menu;
        static bool said;
        if (hidden) g_frames_since_advice = 0;
        else if (g_frames_since_advice.load() < 1000) g_frames_since_advice = g_frames_since_advice.load() + 1;
        if (hidden != said) rt_logf("[touch] the training's advice %s\n", hidden ? "hidden (Toggle Display): the hunter held, A closes it" : "no longer hidden");
        said = hidden;
        g_build_guide[0] = g_build_guide[1] = false;
    }
    // (the menu pad: frames presented since the last one with a menu window, and when the second without one came)
    if (g_build_menu) {
        g_menu_ns = SDL_GetTicksNS();
        g_frames_since_menu = 0, g_menu_gone_ns = 0;
    } else {
        int n = g_frames_since_menu.load();
        if (n < 1000) g_frames_since_menu = ++n;
        if (n == 2) g_menu_gone_ns = SDL_GetTicksNS();
    }
    g_build_menu = false;
    // (a frame drawn without those parts keeps the last ones: they age out after 300 ms, zone_rect, when the HUD is
    // gone; a frame now and then without them must not leave a finger on the camera instead)
    bool any = false;
    for (int k = 0; k < HP_COUNT; k++) any |= g_build.nt[k] != 0;
    static uint64_t last;
    uint64_t t = SDL_GetTicksNS();
    if (last && t - last < 2000 * MS) g_frame_ns = (g_frame_ns * 7 + (t - last)) / 8;
    last = t;
    static int dbg = -1, frames, with;  // (MHGU_TOUCH_LOG: how many presented frames had them, every 2 s)
    static uint64_t since;
    if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
    if (dbg) {
        uint64_t now = SDL_GetTicksNS();
        frames++, with += any;
        if (now - since > 2000 * MS) {
            rt_logf("[touch] hud parts in %d of %d frames (item %d arts %d target %d)\n", with, frames, g_build.nt[HP_ITEMS],
                    g_build.nt[HP_ARTS], g_build.nt[HP_TARGET]);
            since = now, frames = with = 0;
        }
    }
    {
        std::lock_guard<std::mutex> l(g_zone_lock);
        if (any) g_zones = g_build, g_zones.ns = SDL_GetTicksNS();
        int prof = g_hud_prof_now;
        float s = hud_squeeze(), arts_top = g_hud_arts_top;
        for (int k = 0; k < HP_COUNT; k++) {  // (the editor's frames: every part drawn, a finger on it or not)
            if (!g_build.n[k]) continue;
            Seen &sn = g_seen[k];
            float m = g_build.k[k];
            hud_box(k, prof, arts_top, sn.e);
            if (HUD_FRAME_BOX(k)) memcpy(sn.r, sn.e, sizeof sn.r);
            else
                sn.r[0] = g_build.x0[k] - HUD_PAD[k][0] * m * s, sn.r[1] = g_build.y0[k] - HUD_PAD[k][1] * m,
                sn.r[2] = g_build.x1[k] + HUD_PAD[k][2] * m * s, sn.r[3] = g_build.y1[k] + HUD_PAD[k][3] * m;
            sn.prof = prof, sn.ns = SDL_GetTicksNS();
        }
    }
    memset(g_build.n, 0, sizeof g_build.n), memset(g_build.nt, 0, sizeof g_build.nt), g_build.na = 0;
}

extern "C" bool touch_hud_zone(int part, float w, float h, float rect[4]) {
    if (part < 0 || part >= HP_COUNT) return false;
    Rect r = zone_rect(zones(), part, w, h);
    if (r.ok) rect[0] = r.x0, rect[1] = r.y0, rect[2] = r.x1, rect[3] = r.y1;
    return r.ok;
}

extern "C" bool touch_hud_part_rect(int part, float w, float h, float rect[4]) {
    int prof = g_hud_prof_now;
    if (part < 0 || part >= HP_COUNT || prof < 0 || prof >= HUD_PROFILES || g_hud_hidden[prof][part]) return false;
    bool live;
    Rect r = part_frame(part, prof, w, h, &live);
    if (live) rect[0] = r.x0, rect[1] = r.y0, rect[2] = r.x1, rect[3] = r.y1;
    return live;
}

// ------------------------------------------------------------------ drawing (game thread)
namespace {

const ImU32 INK = IM_COL32(248, 252, 255, 255), GOLD = IM_COL32(96, 214, 255, 255), BRONZE = IM_COL32(24, 56, 82, 255),
            DEEP = IM_COL32(10, 14, 20, 255), GLOW = IM_COL32(174, 242, 255, 255), RED = IM_COL32(214, 62, 62, 255),
            MOSS = IM_COL32(24, 78, 114, 255), WINE = IM_COL32(10, 16, 24, 255);

ImU32 fade(ImU32 c, float a) {
    return (c & 0x00ffffffu) | ((ImU32)std::clamp(((c >> 24) & 0xff) * a, 0.0f, 255.0f) << 24);
}
ImVec2 P(ImVec2 c, float s, float x, float y) { return ImVec2(c.x + x * s, c.y + y * s); }
ImVec2 add(ImVec2 a, ImVec2 b, float k) { return ImVec2(a.x + b.x * k, a.y + b.y * k); }

void sword(ImDrawList *dl, ImVec2 c, float s, float dx, float dy, ImU32 col) {
    float n = sqrtf(dx * dx + dy * dy);
    dx /= n, dy /= n;
    float px = -dy, py = dx;
    ImVec2 b0(c.x - dx * .25f * s, c.y - dy * .25f * s), tip(c.x + dx * .9f * s, c.y + dy * .9f * s);
    ImVec2 sh(tip.x - dx * .22f * s, tip.y - dy * .22f * s);
    float w = .12f * s;
    ImVec2 blade[5] = {ImVec2(b0.x + px * w, b0.y + py * w), ImVec2(sh.x + px * w, sh.y + py * w), tip,
                       ImVec2(sh.x - px * w, sh.y - py * w), ImVec2(b0.x - px * w, b0.y - py * w)};
    dl->AddConvexPolyFilled(blade, 5, col);
    dl->AddLine(ImVec2(b0.x + px * .4f * s, b0.y + py * .4f * s), ImVec2(b0.x - px * .4f * s, b0.y - py * .4f * s), col,
                .14f * s);
    ImVec2 hilt(b0.x - dx * .42f * s, b0.y - dy * .42f * s);
    dl->AddLine(b0, hilt, col, .12f * s);
    dl->AddCircleFilled(ImVec2(hilt.x - dx * .06f * s, hilt.y - dy * .06f * s), .11f * s, col);
}

// the heavy attack: a great sword, point up (a broad blade with its fuller, a wide guard, the grip and pommel)
// a sword along u, its point toward +u, centred on c: the blade (and its fuller), the guard across, the grip, the pommel
void sword_along(ImDrawList *dl, ImVec2 c, ImVec2 u, float len, float bw, float guard, ImU32 col, ImU32 deep, bool fuller) {
    ImVec2 n(-u.y, u.x), base = add(c, u, -.18f * len), tip = add(c, u, .62f * len), sh = add(tip, u, -bw * 1.1f);
    ImVec2 blade[5] = {add(base, n, bw * .5f), add(sh, n, bw * .5f), tip, add(sh, n, -bw * .5f), add(base, n, -bw * .5f)};
    dl->AddConvexPolyFilled(blade, 5, col);
    if (fuller) dl->AddLine(add(base, u, bw * .3f), add(sh, u, -bw * .2f), deep, bw * .22f);
    dl->AddLine(add(base, n, guard * .5f), add(base, n, -guard * .5f), col, bw * .55f);
    ImVec2 grip = add(base, u, -.2f * len);
    dl->AddLine(base, grip, col, bw * .42f);
    dl->AddCircleFilled(add(grip, u, -bw * .2f), bw * .38f, col, 16);
}

void heavy_blade(ImDrawList *dl, ImVec2 c, float s, ImU32 col, ImU32 deep) {
    ImVec2 b[5] = {P(c, s, -.25f, .28f), P(c, s, -.25f, -.5f), P(c, s, 0, -.9f), P(c, s, .25f, -.5f), P(c, s, .25f, .28f)};
    dl->AddConvexPolyFilled(b, 5, col);
    dl->AddLine(P(c, s, 0, .18f), P(c, s, 0, -.55f), deep, .075f * s);         // (the fuller)
    dl->AddRectFilled(P(c, s, -.5f, .28f), P(c, s, .5f, .42f), col, .04f * s);  // (the guard)
    dl->AddRectFilled(P(c, s, -.075f, .42f), P(c, s, .075f, .76f), col);       // (the grip)
    dl->AddCircleFilled(P(c, s, 0, .83f), .105f * s, col, 16);                 // (the pommel)
}

// a crescent: the trail of a slash (thickest in its middle, tapering to points), from angle a0 to a1 round c
void crescent(ImDrawList *dl, ImVec2 c, float r, float width, float a0, float a1, ImU32 col) {
    const int N = 18;
    ImVec2 pts[2 * (N + 1)];
    for (int i = 0; i <= N; i++) {
        float t = (float)i / N, a = a0 + (a1 - a0) * t, ri = r - width * sinf(PI * t);
        pts[i] = ImVec2(c.x + cosf(a) * r, c.y + sinf(a) * r);
        pts[2 * N + 1 - i] = ImVec2(c.x + cosf(a) * ri, c.y + sinf(a) * ri);
    }
    dl->AddConcavePolyFilled(pts, 2 * (N + 1), col);
}

// the light attack: a slim blade pointing up and right, quick: three speed streaks along it on the side it comes from
void light_blade(ImDrawList *dl, ImVec2 c, float s, ImU32 col) {
    const float dx = .7071f, dy = -.7071f, nx = -.7071f, ny = -.7071f;  // (the blade's way; the side behind it)
    ImVec2 m = P(c, s, -nx * .16f, -ny * .16f);
    static const float off[3] = {.36f, .56f, .76f}, len[3] = {.62f, .46f, .3f}, alpha[3] = {.85f, .6f, .38f};
    for (int i = 0; i < 3; i++) {
        ImVec2 o(m.x + nx * off[i] * s + dx * .06f * s, m.y + ny * off[i] * s + dy * .06f * s);
        dl->AddLine(ImVec2(o.x - dx * len[i] * s, o.y - dy * len[i] * s), ImVec2(o.x + dx * len[i] * s * .7f, o.y + dy * len[i] * s * .7f),
                    fade(col, alpha[i]), .085f * s);
    }
    sword(dl, m, s * .9f, 1, -1, col);
}

void padlock(ImDrawList *dl, ImVec2 c, float s, bool closed, ImU32 col, ImU32 deep) {
    float sx = closed ? 0 : .28f;  // (open: the shackle swung up and to the right)
    dl->PathArcTo(P(c, s, sx, -.18f), .34f * s, PI, 2 * PI, 16);
    dl->PathStroke(col, 0, .13f * s);
    dl->AddLine(P(c, s, sx + .34f, -.18f), P(c, s, sx + .34f, closed ? .02f : -.1f), col, .13f * s);
    dl->AddLine(P(c, s, sx - .34f, -.18f), P(c, s, sx - .34f, .02f), col, .13f * s);
    dl->AddRectFilled(P(c, s, -.5f, -.02f), P(c, s, .5f, .72f), col, .1f * s);
    dl->AddCircleFilled(P(c, s, 0, .3f), .11f * s, deep, 12);
    dl->AddLine(P(c, s, 0, .3f), P(c, s, 0, .52f), deep, .08f * s);
}

// the lock-on with the touch controls hidden (a controller, a keyboard: no L to show it by): a lit padlock on a dark
// disc by the target camera's icons (their zone), pulsing while the camera follows the monster. It takes no taps
void lock_mark(ImDrawList *dl, const Rect &target, float a, float h, uint64_t now) {
    float glow = mousecam_lock_following() ? .75f + .25f * sinf(now / 1e9f * 4) : .6f;
    ImVec2 pc(target.x0 - .02f * h, target.y1 - .02f * h);
    dl->AddCircleFilled(pc, .022f * h, fade(DEEP, a * .85f), 20);
    dl->AddCircle(pc, .022f * h, fade(GOLD, a), 20, .003f * h);
    padlock(dl, pc, .026f * h, true, fade(GLOW, a * glow), fade(DEEP, a));
}

void icon(ImDrawList *dl, Icon ic, ImVec2 c, float r, ImU32 col, ImU32 deep) {
    float s = r * .62f;
    switch (ic) {
    case I_DODGE: {  // a roll: a curled arrow with motion lines
        float ar = .5f * s;
        dl->PathArcTo(ImVec2(c.x + .08f * s, c.y), ar, PI * .85f, PI * 2.35f, 24);
        dl->PathStroke(col, 0, .16f * s);
        float a = PI * 2.35f;
        ImVec2 e(c.x + .08f * s + cosf(a) * ar, c.y + sinf(a) * ar);
        dl->AddTriangleFilled(ImVec2(e.x - .26f * s, e.y - .16f * s), ImVec2(e.x + .12f * s, e.y - .3f * s),
                              ImVec2(e.x + .08f * s, e.y + .12f * s), col);
        for (int i = 0; i < 3; i++)
            dl->AddLine(P(c, s, -.95f, -.25f + .25f * i), P(c, s, -.62f, -.25f + .25f * i), col, .09f * s);
        break;
    }
    case I_SHIELD: {
        ImVec2 sh[5] = {P(c, s, -.55f, -.62f), P(c, s, .55f, -.62f), P(c, s, .55f, .05f), P(c, s, 0, .7f), P(c, s, -.55f, .05f)};
        dl->AddConvexPolyFilled(sh, 5, col);
        dl->AddLine(P(c, s, 0, -.45f), P(c, s, 0, .45f), deep, .1f * s);
        dl->AddLine(P(c, s, -.36f, -.12f), P(c, s, .36f, -.12f), deep, .1f * s);
        break;
    }
    case I_BURST: {  // a special move: an eight-point burst
        ImVec2 pts[16];
        for (int i = 0; i < 16; i++) {
            float a = i * PI / 8 - PI / 2, rr = (i % 2 ? .34f : .82f) * s;
            pts[i] = ImVec2(c.x + cosf(a) * rr, c.y + sinf(a) * rr);
        }
        for (int i = 0; i < 16; i += 2) {
            dl->AddTriangleFilled(c, pts[(i + 15) % 16], pts[i], col);
            dl->AddTriangleFilled(c, pts[i], pts[i + 1], col);
        }
        dl->AddCircleFilled(c, .2f * s, deep, 12);
        break;
    }
    case I_TARGET_SELECT: {  // the next target: a reticle between two arrows
        dl->AddCircle(c, .38f * s, col, 20, .11f * s);
        dl->AddCircleFilled(c, .1f * s, col);
        for (int i = 0; i < 4; i++) {
            float a = i * PI * .5f;
            dl->AddLine(ImVec2(c.x + cosf(a) * .26f * s, c.y + sinf(a) * .26f * s),
                        ImVec2(c.x + cosf(a) * .52f * s, c.y + sinf(a) * .52f * s), col, .1f * s);
        }
        for (int d = -1; d <= 1; d += 2)
            dl->AddTriangleFilled(P(c, s, .95f * d, 0), P(c, s, .68f * d, -.24f), P(c, s, .68f * d, .24f), col);
        break;
    }
    case I_CHAT: {  // (1.0.2) the chat's button: a speech bubble with three dots (chat_overlay.cpp's, the MH4U port's the same)
        const ImVec2 a = P(c, s, -.62f, -.42f), b = P(c, s, .62f, .3f);
        dl->AddRectFilled(a, b, col, .22f * s);
        dl->AddTriangleFilled(P(c, s, -.3f, .28f), P(c, s, -.46f, .66f), P(c, s, .02f, .28f), col);
        for (int i = -1; i <= 1; i++) dl->AddCircleFilled(P(c, s, i * .3f, -.06f), .09f * s, IM_COL32(10, 14, 20, 255), 10);
        break;
    }
    case I_ART: {  // (1.2) a Hunter Art: a burst, four long points and four short ones round a dark core (the MHXX port's)
        ImVec2 pts[16];
        for (int i = 0; i < 16; i++) {
            const float an = i * PI / 8 - PI * .5f, rr = i % 4 == 0 ? .95f : i % 2 == 0 ? .5f : .26f;
            pts[i] = ImVec2(c.x + cosf(an) * rr * s, c.y + sinf(an) * rr * s);
        }
        for (int i = 0; i < 16; i++) dl->AddTriangleFilled(c, pts[i], pts[(i + 1) % 16], col);
        dl->AddCircleFilled(c, .2f * s, deep, 16);
        dl->AddCircleFilled(c, .09f * s, col, 12);
        break;
    }
    case I_WHEEL: {  // (1.2) the item wheel: a ring of eight places round a pouch's flask, one lit (the other ports' the same)
        for (int i = 0; i < 8; i++) {
            float a = -PI * .5f + i * PI * .25f;
            ImVec2 p(c.x + cosf(a) * .62f * s, c.y + sinf(a) * .62f * s);
            if (i == 0) dl->AddCircleFilled(p, .17f * s, col, 12);
            else dl->AddCircle(p, .13f * s, col, 10, .07f * s);
        }
        dl->AddCircleFilled(P(c, s, 0, .08f), .2f * s, col, 14);
        dl->AddRectFilled(P(c, s, -.07f, -.22f), P(c, s, .07f, -.06f), col);
        dl->AddRectFilled(P(c, s, -.12f, -.28f), P(c, s, .12f, -.2f), col, .03f * s);
        break;
    }
    case I_TREE: {  // (1.0.2) the weapon tree: a trunk and three branches, a node at each end (the MH4U port's the same)
        const float t = .11f * s;
        dl->AddLine(P(c, s, -.62f, 0), P(c, s, -.08f, 0), col, t);
        for (float y : {-.5f, 0.f, .5f}) {
            dl->AddLine(P(c, s, -.08f, 0), P(c, s, -.08f, y), col, t);
            dl->AddLine(P(c, s, -.08f, y), P(c, s, .5f, y), col, t);
            dl->AddCircleFilled(P(c, s, .52f, y), .15f * s, col, 12);
        }
        dl->AddCircleFilled(P(c, s, -.62f, 0), .19f * s, col, 14);
        break;
    }
    case I_LOCKON: {  // the lock-on: a reticle with a padlock in its middle (the MH4U port's the same)
        dl->AddCircle(c, .74f * s, col, 28, .1f * s);
        for (int i = 0; i < 4; i++) {
            float a = i * PI * .5f;
            dl->AddLine(ImVec2(c.x + cosf(a) * .6f * s, c.y + sinf(a) * .6f * s),
                        ImVec2(c.x + cosf(a) * .95f * s, c.y + sinf(a) * .95f * s), col, .1f * s);
        }
        padlock(dl, ImVec2(c.x, c.y - .06f * s), .62f * s, true, col, deep);
        break;
    }
    case I_CAMERA: {  // centre the camera: a camera
        dl->AddRectFilled(P(c, s, -.66f, -.36f), P(c, s, .66f, .44f), col, .12f * s);
        dl->AddRectFilled(P(c, s, -.24f, -.54f), P(c, s, .24f, -.3f), col, .06f * s);
        dl->AddCircleFilled(P(c, s, 0, .05f), .27f * s, deep, 18);
        dl->AddCircleFilled(P(c, s, 0, .05f), .15f * s, col, 14);
        break;
    }
    case I_MENU:
        for (int i = -1; i <= 1; i++) dl->AddRectFilled(P(c, s, -.55f, i * .38f - .08f), P(c, s, .55f, i * .38f + .08f), col, .05f * s);
        break;
    case I_MAP: {
        ImVec2 m[6] = {P(c, s, -.7f, -.45f), P(c, s, -.24f, -.6f), P(c, s, .24f, -.45f), P(c, s, .7f, -.6f),
                       P(c, s, .7f, .5f), P(c, s, -.7f, .62f)};
        dl->AddConvexPolyFilled(m, 6, col);
        dl->AddLine(P(c, s, -.24f, -.6f), P(c, s, -.24f, .52f), deep, .07f * s);
        dl->AddLine(P(c, s, .24f, -.45f), P(c, s, .24f, .62f), deep, .07f * s);
        dl->AddCircleFilled(P(c, s, .45f, -.05f), .1f * s, RED);
        break;
    }
    case I_MINUS:
        dl->AddRectFilled(P(c, s, -.58f, -.12f), P(c, s, .58f, .12f), col, .06f * s);
        break;
    case I_MAPTOG: {  // (1.0.2) the minimap's button: a map folded in three, a route on it and a pin; hidden, a slash across
        ImVec2 m[3][4] = {{P(c, s, -.78f, -.46f), P(c, s, -.26f, -.62f), P(c, s, -.26f, .46f), P(c, s, -.78f, .62f)},
                          {P(c, s, -.26f, -.62f), P(c, s, .26f, -.46f), P(c, s, .26f, .62f), P(c, s, -.26f, .46f)},
                          {P(c, s, .26f, -.46f), P(c, s, .78f, -.62f), P(c, s, .78f, .46f), P(c, s, .26f, .62f)}};
        for (int i = 0; i < 3; i++) dl->AddConvexPolyFilled(m[i], 4, i == 1 ? fade(col, .78f) : col);
        ImVec2 route[4] = {P(c, s, -.6f, .3f), P(c, s, -.3f, .05f), P(c, s, .05f, .2f), P(c, s, .34f, -.08f)};
        dl->AddPolyline(route, 4, deep, .07f * s, 0);
        ImVec2 pin = P(c, s, .42f, -.2f);
        dl->AddTriangleFilled(ImVec2(pin.x - .13f * s, pin.y - .02f * s), ImVec2(pin.x + .13f * s, pin.y - .02f * s),
                              ImVec2(pin.x, pin.y + .22f * s), deep);
        dl->AddCircleFilled(pin, .14f * s, deep, 14);
        dl->AddCircleFilled(pin, .055f * s, col, 10);
        int prof = g_hud_edit_prof >= 0 ? (int)g_hud_edit_prof : (int)g_hud_prof_now;
        if (prof >= 0 && prof < HUD_PROFILES && g_hud_hidden[prof][HP_MAP]) {
            dl->AddLine(P(c, s, -.82f, -.78f), P(c, s, .82f, .78f), deep, .26f * s);
            dl->AddLine(P(c, s, -.82f, -.78f), P(c, s, .82f, .78f), col, .12f * s);
        }
        break;
    }
    case I_RUN: {  // a running boot with speed lines
        ImVec2 boot[6] = {P(c, s, -.12f, -.62f), P(c, s, .22f, -.62f), P(c, s, .22f, .2f), P(c, s, .62f, .32f),
                          P(c, s, .62f, .56f), P(c, s, -.18f, .56f)};
        dl->AddConvexPolyFilled(boot, 3, col);
        dl->AddRectFilled(P(c, s, -.18f, -.62f), P(c, s, .22f, .56f), col, .06f * s);
        dl->AddRectFilled(P(c, s, -.18f, .22f), P(c, s, .62f, .56f), col, .12f * s);
        for (int i = 0; i < 3; i++)
            dl->AddLine(P(c, s, -.88f, -.36f + .3f * i), P(c, s, -.36f, -.36f + .3f * i), col, .1f * s);
        break;
    }
    case I_SHEATHE: {  // a sword sliding down into its scabbard
        ImVec2 sc[4] = {P(c, s, -.22f, -.08f), P(c, s, .22f, -.08f), P(c, s, .16f, .82f), P(c, s, -.16f, .82f)};
        dl->AddConvexPolyFilled(sc, 4, col);  // (the scabbard)
        dl->AddLine(P(c, s, -.3f, .12f), P(c, s, .3f, .12f), deep, .07f * s);  // (its band)
        dl->AddRectFilled(P(c, s, -.42f, -.26f), P(c, s, .42f, -.14f), col, .04f * s);  // (the guard, at its mouth)
        dl->AddRectFilled(P(c, s, -.07f, -.62f), P(c, s, .07f, -.26f), col);  // (the grip)
        dl->AddCircleFilled(P(c, s, 0, -.68f), .1f * s, col, 14);  // (the pommel)
        for (int d = -1; d <= 1; d += 2)  // (down arrows beside it: in it goes)
            dl->AddTriangleFilled(P(c, s, .62f * d, .38f), P(c, s, .44f * d, .1f), P(c, s, .8f * d, .1f), col);
        break;
    }
    case I_SHOT: {  // a shell flying up and to the right, its trail behind it
        ImVec2 u(.7071f, -.7071f), n(.7071f, .7071f), b = add(c, u, -.12f * s), m = add(c, u, .3f * s), t = add(c, u, .78f * s);
        float w = .27f * s;
        ImVec2 body[5] = {add(b, n, w), add(m, n, w), t, add(m, n, -w), add(b, n, -w)};
        dl->AddConvexPolyFilled(body, 5, col);
        dl->AddLine(add(add(b, u, .17f * s), n, w), add(add(b, u, .17f * s), n, -w), deep, .07f * s);  // (its band)
        for (int k = -1; k <= 1; k++) {
            ImVec2 o = add(add(c, u, -.34f * s), n, k * .24f * s);
            dl->AddLine(o, add(o, u, -(k ? .34f : .54f) * s), fade(col, k ? .7f : 1.0f), .09f * s);
        }
        break;
    }
    case I_BOW: {  // a bow drawn, up and to the right, the arrow on its string
        const float at = -PI * .25f;
        ImVec2 u(.7071f, -.7071f), n(.7071f, .7071f), o = add(c, u, -.5f * s), nock = add(c, u, -.42f * s);
        float r0 = .95f * s, sweep = 1.0f;
        dl->PathArcTo(o, r0, at - sweep, at + sweep, 22);
        dl->PathStroke(col, 0, .13f * s);
        ImVec2 e0(o.x + cosf(at - sweep) * r0, o.y + sinf(at - sweep) * r0), e1(o.x + cosf(at + sweep) * r0, o.y + sinf(at + sweep) * r0);
        dl->AddLine(e0, nock, col, .05f * s);
        dl->AddLine(nock, e1, col, .05f * s);
        ImVec2 tip = add(c, u, .92f * s), sh = add(c, u, .56f * s);
        dl->AddLine(add(c, u, -.62f * s), sh, col, .08f * s);
        dl->AddTriangleFilled(tip, add(sh, n, .17f * s), add(sh, n, -.17f * s), col);
        dl->AddLine(add(add(c, u, -.62f * s), n, .13f * s), add(c, u, -.42f * s), col, .06f * s);  // (its fletching)
        dl->AddLine(add(add(c, u, -.62f * s), n, -.13f * s), add(c, u, -.42f * s), col, .06f * s);
        break;
    }
    case I_RELOAD: {  // a shell in a turning arrow
        float ar = .68f * s, a1 = PI * 1.55f;
        dl->PathArcTo(c, ar, -PI * .35f, a1, 28);
        dl->PathStroke(col, 0, .13f * s);
        ImVec2 e(c.x + cosf(a1) * ar, c.y + sinf(a1) * ar);
        dl->AddTriangleFilled(ImVec2(e.x + .34f * s, e.y + .02f * s), ImVec2(e.x - .1f * s, e.y - .3f * s), ImVec2(e.x - .1f * s, e.y + .3f * s), col);
        ImVec2 sh[5] = {P(c, s, -.17f, .34f), P(c, s, -.17f, -.1f), P(c, s, 0, -.38f), P(c, s, .17f, -.1f), P(c, s, .17f, .34f)};
        dl->AddConvexPolyFilled(sh, 5, col);
        break;
    }
    case I_SCOPE: {  // the view through a scope
        dl->AddCircle(c, .66f * s, col, 28, .13f * s);
        dl->AddCircleFilled(c, .09f * s, col, 12);
        for (int i = 0; i < 4; i++) {
            float a = i * PI * .5f;
            dl->AddLine(ImVec2(c.x + cosf(a) * .28f * s, c.y + sinf(a) * .28f * s), ImVec2(c.x + cosf(a) * .94f * s, c.y + sinf(a) * .94f * s), col, .1f * s);
        }
        break;
    }
    case I_CROUCH: {  // down on one knee: two chevrons over the ground
        for (int k = 0; k < 2; k++) {
            float y = -.5f + k * .42f;
            ImVec2 v[3] = {P(c, s, -.6f, y), P(c, s, 0, y + .42f), P(c, s, .6f, y)};
            dl->AddPolyline(v, 3, col, 0, .17f * s);
        }
        dl->AddRectFilled(P(c, s, -.7f, .5f), P(c, s, .7f, .63f), col, .05f * s);
        break;
    }
    case I_COATING: {  // a flask
        dl->AddRectFilled(P(c, s, -.17f, -.72f), P(c, s, .17f, -.2f), col, .03f * s);
        dl->AddRectFilled(P(c, s, -.27f, -.8f), P(c, s, .27f, -.66f), col, .04f * s);
        dl->AddCircleFilled(P(c, s, 0, .22f), .55f * s, col, 24);
        dl->AddCircleFilled(P(c, s, 0, .22f), .36f * s, deep, 20);
        dl->AddCircleFilled(P(c, s, 0, .3f), .24f * s, col, 16);
        break;
    }
    case I_MELEE:
        sword(dl, P(c, s, -.08f, .08f), s * 1.05f, 1, -1, col);
        break;
    case I_GATHER: {  // an open hand
        for (int i = 0; i < 4; i++) {
            float x = -.42f + i * .28f, top = i == 0 || i == 3 ? -.42f : -.66f;
            dl->AddLine(P(c, s, x, .1f), P(c, s, x, top), col, .2f * s);
            dl->AddCircleFilled(P(c, s, x, top), .1f * s, col, 10);
        }
        dl->AddLine(P(c, s, -.5f, .3f), P(c, s, -.84f, -.06f), col, .2f * s);
        dl->AddRectFilled(P(c, s, -.52f, 0), P(c, s, .52f, .66f), col, .18f * s);
        break;
    }
    case I_UP: case I_DOWN: {
        float d = ic == I_UP ? -1.0f : 1.0f;
        dl->AddTriangleFilled(P(c, s, 0, d * .78f), P(c, s, -.72f, -d * .3f), P(c, s, .72f, -d * .3f), col);
        dl->AddRectFilled(P(c, s, -.5f, d > 0 ? -.72f : .44f), P(c, s, .5f, d > 0 ? -.5f : .66f), fade(col, .7f), .04f * s);
        break;
    }
    case I_GEAR:
        dl->AddCircleFilled(c, .5f * s, col, 24);
        for (int i = 0; i < 8; i++) {
            float a = i * PI * .25f;
            dl->AddLine(ImVec2(c.x + cosf(a) * .4f * s, c.y + sinf(a) * .4f * s),
                        ImVec2(c.x + cosf(a) * .72f * s, c.y + sinf(a) * .72f * s), col, .24f * s);
        }
        dl->AddCircleFilled(c, .22f * s, deep, 16);
        break;
    default:
        break;
    }
}

// a disc: a soft shadow, the bronze ring with a gold rule and four studs, the dark face; pressed, it lights up
void disc(ImDrawList *dl, ImVec2 c, float r, bool pressed, float a) {
    dl->AddCircleFilled(ImVec2(c.x, c.y + r * .07f), r * 1.05f, fade(IM_COL32(0, 0, 0, 120), a), 40);
    dl->AddCircleFilled(c, r, fade(BRONZE, a * .95f), 40);
    dl->AddCircle(c, r * .91f, fade(GOLD, a), 40, r * .06f);
    dl->AddCircleFilled(c, r * .84f, fade(pressed ? IM_COL32(26, 94, 138, 255) : DEEP, a * (pressed ? .92f : .72f)), 40);
    dl->AddCircleFilled(ImVec2(c.x, c.y - r * .2f), r * .6f, fade(IM_COL32(204, 242, 255, 255), a * .05f), 32);
    for (int i = 0; i < 4; i++) {  // (studs on the ring)
        float an = PI * .25f + i * PI * .5f, sr = r * .955f;
        ImVec2 p(c.x + cosf(an) * sr, c.y + sinf(an) * sr);
        float d = r * .07f;
        ImVec2 q[4] = {ImVec2(p.x, p.y - d), ImVec2(p.x + d, p.y), ImVec2(p.x, p.y + d), ImVec2(p.x - d, p.y)};
        dl->AddConvexPolyFilled(q, 4, fade(GOLD, a));
    }
    if (pressed) {
        dl->AddCircle(c, r * 1.1f, fade(GLOW, a * .7f), 40, r * .08f);
        dl->AddCircle(c, r * 1.2f, fade(GLOW, a * .25f), 40, r * .06f);
    }
}

void badge(ImDrawList *dl, ImFont *font, ImVec2 b, float br, const char *letter, float a) {
    if (!letter[0]) return;
    dl->AddCircleFilled(b, br, fade(IM_COL32(8, 12, 18, 255), a), 20);
    dl->AddCircle(b, br, fade(GOLD, a), 20, br * .14f);
    float fs = br * (strlen(letter) > 1 ? 1.0f : 1.3f);
    ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, letter);
    dl->AddText(font, fs, ImVec2(b.x - ts.x * .5f, b.y - ts.y * .52f), fade(INK, a), letter);
}
// the same badge with a d-pad's direction on it ('v' down, '<' left, '>' right): a button of the d-pad, as the game's
// own prompts draw it
void badge_arrow(ImDrawList *dl, ImVec2 b, float br, char dir, float a) {
    dl->AddCircleFilled(b, br, fade(IM_COL32(8, 12, 18, 255), a), 20);
    dl->AddCircle(b, br, fade(GOLD, a), 20, br * .14f);
    float k = br * .5f;
    ImVec2 d = dir == '<' ? ImVec2(-1, 0) : dir == '>' ? ImVec2(1, 0) : ImVec2(0, 1), n(-d.y, d.x);
    dl->AddTriangleFilled(ImVec2(b.x + d.x * k, b.y + d.y * k), ImVec2(b.x - d.x * k * .55f + n.x * k * .8f, b.y - d.y * k * .55f + n.y * k * .8f),
                          ImVec2(b.x - d.x * k * .55f - n.x * k * .8f, b.y - d.y * k * .55f - n.y * k * .8f), fade(INK, a));
}

// the attack pill's outline (a capsule along PILL_U), as the current path
void capsule_path(ImDrawList *dl, ImVec2 c, float half, float r) {
    float an = atan2f(PILL_U.y, PILL_U.x);
    dl->PathArcTo(add(c, PILL_U, half), r, an - PI / 2, an + PI / 2, 20);
    dl->PathArcTo(add(c, PILL_U, -half), r, an + PI / 2, an + 3 * PI / 2, 20);
}
// one half (0 upper, 1 lower) of its face, from the seam out, as the current path
void half_path(ImDrawList *dl, ImVec2 c, float half, float r, int which, float seam) {
    float an = atan2f(PILL_U.y, PILL_U.x), d = which ? -1.0f : 1.0f;
    ImVec2 n(-PILL_U.y, PILL_U.x), s0 = add(c, PILL_U, d * seam);
    dl->PathLineTo(add(s0, n, which ? r : -r));
    dl->PathArcTo(add(c, PILL_U, d * half), r, an + (which ? PI / 2 : -PI / 2), an + (which ? 3 * PI / 2 : PI / 2), 20);
    dl->PathLineTo(add(s0, n, which ? -r : r));
}

void pill_body(ImDrawList *dl, Geo g, int pressed_mask, float a) {
    float r = g.r, half = r * PILL_HALF, seam = half * PILL_SEAM;
    ImVec2 c = g.c, n(-PILL_U.y, PILL_U.x);
    capsule_path(dl, ImVec2(c.x, c.y + r * .07f), half, r * 1.05f);
    dl->PathFillConvex(fade(IM_COL32(0, 0, 0, 120), a));
    capsule_path(dl, c, half, r);
    dl->PathFillConvex(fade(BRONZE, a * .95f));
    capsule_path(dl, c, half, r * .91f);
    dl->PathStroke(fade(GOLD, a), ImDrawFlags_Closed, r * .06f);
    for (int h = 0; h < 2; h++) {
        bool on = pressed_mask & (1 << h);
        half_path(dl, c, half, r * .84f, h, seam);
        dl->PathFillConvex(fade(on ? IM_COL32(26, 94, 138, 255) : DEEP, a * (on ? .92f : .72f)));
    }
    // the seam: both buttons; a gold rule each side and a stud in the middle
    bool both = (pressed_mask & 3) == 3;
    ImVec2 q[4] = {add(add(c, PILL_U, seam), n, r * .84f), add(add(c, PILL_U, seam), n, -r * .84f),
                   add(add(c, PILL_U, -seam), n, -r * .84f), add(add(c, PILL_U, -seam), n, r * .84f)};
    dl->AddConvexPolyFilled(q, 4, fade(both ? IM_COL32(42, 130, 182, 255) : IM_COL32(16, 28, 42, 255), a * .85f));
    dl->AddLine(add(add(c, PILL_U, seam), n, r * .86f), add(add(c, PILL_U, seam), n, -r * .86f), fade(GOLD, a), r * .045f);
    dl->AddLine(add(add(c, PILL_U, -seam), n, r * .86f), add(add(c, PILL_U, -seam), n, -r * .86f), fade(GOLD, a), r * .045f);
    float d = r * .13f;
    ImVec2 st[4] = {ImVec2(c.x, c.y - d), ImVec2(c.x + d, c.y), ImVec2(c.x, c.y + d), ImVec2(c.x - d, c.y)};
    dl->AddConvexPolyFilled(st, 4, fade(both ? GLOW : GOLD, a));
    if (pressed_mask & 3) {
        capsule_path(dl, c, half, r * 1.1f);
        dl->PathStroke(fade(GLOW, a * .6f), ImDrawFlags_Closed, r * .08f);
    }
}

void pill_letters(ImDrawList *dl, ImFont *font, Geo g, const char *upper, const char *lower, float a) {
    float r = g.r, fs = r * .38f;
    ImVec2 n(-PILL_U.y, PILL_U.x);
    for (int h = 0; h < 2; h++) {
        const char *t = h ? lower : upper;
        float sgn = h ? -1.0f : 1.0f;
        ImVec2 at = add(add(g.c, PILL_U, sgn * r * 2.3f), n, sgn * r * .5f), ts = font->CalcTextSizeA(fs, FLT_MAX, 0, t);
        dl->AddText(font, fs, ImVec2(at.x - ts.x * .5f + fs * .05f, at.y - ts.y * .5f + fs * .06f), fade(IM_COL32(0, 0, 0, 255), a * .8f), t);
        dl->AddText(font, fs, ImVec2(at.x - ts.x * .5f, at.y - ts.y * .5f), fade(GOLD, a), t);
    }
}

void pill(ImDrawList *dl, ImFont *font, Geo g, int pressed_mask, float a) {
    float r = g.r;
    ImVec2 c = g.c;
    pill_body(dl, g, pressed_mask, a);
    // the icons in the middle of each half (between the seam and the round end: 1.5 radii from the centre), along the
    // pill: a great sword for the heavy attack on the upper half, a small sword for the light one on the lower; the
    // game's letter engraved by the outer end of each half, on the side away from the guard
    ImU32 cu = fade(pressed_mask & 1 ? GLOW : INK, a), cl = fade(pressed_mask & 2 ? GLOW : INK, a);
    sword_along(dl, add(c, PILL_U, r * 1.5f), PILL_U, r * 2.05f, r * .46f, r * .95f, cu, fade(DEEP, a), true);
    sword_along(dl, add(c, PILL_U, -r * 1.5f), PILL_U, r * 1.25f, r * .24f, r * .6f, cl, fade(DEEP, a), false);
    pill_letters(dl, font, g, "A", "X", a);
}

// L and R: tabs, as the game's own pages, an arrow to their side
void tab(ImDrawList *dl, ImFont *font, Geo g, bool left, const char *t, bool pressed, float a) {
    float w = g.r * TAB_W, h = g.r * TAB_H, rd = h * .55f;
    ImVec2 p0(g.c.x - w, g.c.y - h), p1(g.c.x + w, g.c.y + h), in(g.r * .13f, g.r * .13f);
    dl->AddRectFilled(ImVec2(p0.x, p0.y + g.r * .08f), ImVec2(p1.x, p1.y + g.r * .1f), fade(IM_COL32(0, 0, 0, 120), a), rd);
    dl->AddRectFilled(p0, p1, fade(BRONZE, a * .95f), rd);
    dl->AddRect(ImVec2(p0.x + in.x * .45f, p0.y + in.y * .45f), ImVec2(p1.x - in.x * .45f, p1.y - in.y * .45f), fade(pressed ? GLOW : GOLD, a), rd * .85f, 0, g.r * .06f);
    dl->AddRectFilled(ImVec2(p0.x + in.x, p0.y + in.y), ImVec2(p1.x - in.x, p1.y - in.y),
                      fade(pressed ? IM_COL32(26, 94, 138, 255) : DEEP, a * (pressed ? .92f : .72f)), rd * .7f);
    float d = left ? -1.0f : 1.0f, ax = g.c.x + d * w * .62f, ch = g.r * .34f;
    dl->AddTriangleFilled(ImVec2(ax + d * ch * .8f, g.c.y), ImVec2(ax - d * ch * .3f, g.c.y - ch), ImVec2(ax - d * ch * .3f, g.c.y + ch),
                          fade(pressed ? GLOW : GOLD, a));
    float fs = g.r * (t[1] ? .8f : .95f);  // (ZL / ZR: two letters in the same tab)
    ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, t), at(g.c.x - d * g.r * .28f - ts.x * .5f, g.c.y - ts.y * .52f);
    dl->AddText(font, fs, ImVec2(at.x + fs * .04f, at.y + fs * .05f), fade(IM_COL32(0, 0, 0, 255), a * .7f), t);
    dl->AddText(font, fs, at, fade(pressed ? GLOW : INK, a), t);
}

// The band's outline between two points along it, f off its middle line both ways, as the current path; a round end
// where it is one of the band's own
void band_path(ImDrawList *dl, Geo g, float s0, float s1, float f, bool cap0, bool cap1) {
    const int N = 44;
    for (int i = 0; i <= N; i++) { ImVec2 p = band_point(g, s0 + (s1 - s0) * i / N, f); dl->PathLineTo(p); }
    if (cap1) dl->PathArcTo(band_point(g, s1, 0), f, 0, -PI, 14);
    for (int i = N; i >= 0; i--) { ImVec2 p = band_point(g, s0 + (s1 - s0) * i / N, -f); dl->PathLineTo(p); }
    if (cap0) dl->PathArcTo(band_point(g, s0, 0), f, -PI * .5f, -PI * 1.5f, 14);
}
// Filled as a strip of quads (no triangulation of a shape so bent, which took in its inside; no edge smoothing between
// them, which would show as lines) with round ends
void band_fill(ImDrawList *dl, Geo g, float s0, float s1, float f, ImU32 col, bool cap0, bool cap1) {
    const int N = 44;
    ImDrawListFlags keep = dl->Flags;
    dl->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (int i = 0; i < N; i++) {
        float a = s0 + (s1 - s0) * i / N, b = s0 + (s1 - s0) * (i + 1) / N;
        dl->AddQuadFilled(band_point(g, a, f), band_point(g, b, f), band_point(g, b, -f), band_point(g, a, -f), col);
    }
    if (cap1) { dl->PathArcTo(band_point(g, s1, 0), f, 0, -PI, 16); dl->PathFillConvex(col); }
    if (cap0) { dl->PathArcTo(band_point(g, s0, 0), f, -PI * .5f, -PI * 1.5f, 16); dl->PathFillConvex(col); }
    dl->Flags = keep;
}
ImVec2 band_along(Geo g, float s) {  // its direction at s
    ImVec2 a = band_point(g, s - g.r * .02f, 0), b = band_point(g, s + g.r * .02f, 0);
    float dx = b.x - a.x, dy = b.y - a.y, n = std::max(1e-3f, hypotf(dx, dy));
    return ImVec2(dx / n, dy / n);
}
// All three in one band round the corner: the guard along the bottom, the light attack at the bend, the heavy one up the
// side, the seam between the attacks pressing both; bits of mask: 1 heavy, 2 light, 4 guard
void corner_band(ImDrawList *dl, ImFont *font, Geo g, int mask, float a) {
    float t = g.r * BAND_T, len = g.r * BAND_LEN, s0 = len * BAND_GUARD, s1 = len * BAND_SEAM0, s2 = len * BAND_SEAM1, e = .84f * t;
    ImU32 lit = IM_COL32(26, 94, 138, 255);
    band_fill(dl, {ImVec2(g.c.x, g.c.y + t * .08f), g.r}, 0, len, t * 1.04f, fade(IM_COL32(0, 0, 0, 120), a), true, true);
    band_fill(dl, g, 0, len, t, fade(BRONZE, a * .95f), true, true);
    band_path(dl, g, 0, len, t, true, true);
    dl->PathStroke(fade(BRONZE, a * .95f), ImDrawFlags_Closed, 1.2f);  // (its outer edges smooth)
    band_path(dl, g, 0, len, t * .91f, true, true);
    dl->PathStroke(fade(GOLD, a), ImDrawFlags_Closed, t * .06f);
    auto face = [&](float from, float to, bool c0, bool c1, bool on) {
        band_fill(dl, g, from, to, e, fade(on ? lit : DEEP, a * (on ? .92f : .72f)), c0, c1);
    };
    face(0, s0, true, false, mask & 4);
    face(s0, s1, false, false, mask & 2);
    face(s2, len, false, true, mask & 1);
    bool both = (mask & 3) == 3;
    band_fill(dl, g, s1, s2, e, fade(both ? IM_COL32(42, 130, 182, 255) : IM_COL32(16, 28, 42, 255), a * .85f), false, false);
    for (float at : {s0, s1, s2}) dl->AddLine(band_point(g, at, t * .86f), band_point(g, at, -t * .86f), fade(GOLD, a), t * .045f);
    ImVec2 m = band_point(g, (s1 + s2) * .5f, 0);
    float d = t * .13f;
    ImVec2 st[4] = {ImVec2(m.x, m.y - d), ImVec2(m.x + d, m.y), ImVec2(m.x, m.y + d), ImVec2(m.x - d, m.y)};
    dl->AddConvexPolyFilled(st, 4, fade(both ? GLOW : GOLD, a));
    if (mask) {
        band_path(dl, g, 0, len, t * 1.1f, true, true);
        dl->PathStroke(fade(GLOW, a * .6f), ImDrawFlags_Closed, t * .08f);
    }
    ImU32 ch = fade(mask & 1 ? GLOW : INK, a), cl = fade(mask & 2 ? GLOW : INK, a), cg = fade(mask & 4 ? GLOW : INK, a);
    float sh = (s2 + len) * .5f, sl = (s0 + s1) * .5f, sg = s0 * .52f;
    sword_along(dl, band_point(g, sh, 0), band_along(g, sh), t * 2.05f, t * .46f, t * .95f, ch, fade(DEEP, a), true);
    sword_along(dl, band_point(g, sl, 0), band_along(g, sl), t * 1.25f, t * .24f, t * .6f, cl, fade(DEEP, a), false);
    icon(dl, I_SHIELD, band_point(g, sg, 0), t * .95f, cg, fade(DEEP, a));
    float fs = t * .38f;
    const struct { const char *t; ImVec2 at; } letters[3] = {
        {"A", band_point(g, sh + t * 1.0f, -t * .52f)}, {"X", band_point(g, sl - t * .95f, -t * .52f)}, {"R", band_point(g, sg - t * .95f, -t * .52f)}};
    for (const auto &l : letters) {
        ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, l.t);
        dl->AddText(font, fs, ImVec2(l.at.x - ts.x * .5f + fs * .05f, l.at.y - ts.y * .5f + fs * .06f), fade(IM_COL32(0, 0, 0, 255), a * .8f), l.t);
        dl->AddText(font, fs, ImVec2(l.at.x - ts.x * .5f, l.at.y - ts.y * .5f), fade(GOLD, a), l.t);
    }
}

// the d-pad's directions: right, left, up, down (the part's bits)
const float DPAD_DIR[4][2] = {{1, 0}, {-1, 0}, {0, -1}, {0, 1}};
// the direction pressed: its quarter of the well lit, and a gold arc outside the rim, which shows round the thumb
void dpad_lit(ImDrawList *dl, ImVec2 c, float r, int part, float a) {
    for (int i = 0; i < 4; i++) {
        if (!(part & (1 << i))) continue;
        float an = atan2f(DPAD_DIR[i][1], DPAD_DIR[i][0]);
        dl->PathLineTo(c);
        dl->PathArcTo(c, r * .84f, an - PI * .25f, an + PI * .25f, 14);
        dl->PathFillConvex(fade(IM_COL32(26, 94, 138, 255), a * .9f));
        dl->PathArcTo(c, r * 1.1f, an - PI * .23f, an + PI * .23f, 14);
        dl->PathStroke(fade(GLOW, a * .85f), ImDrawFlags_None, r * .07f);
        dl->PathArcTo(c, r * 1.2f, an - PI * .18f, an + PI * .18f, 12);
        dl->PathStroke(fade(GLOW, a * .3f), ImDrawFlags_None, r * .05f);
    }
}
// the d-pad: a round bronze well like the other buttons, a long cross on it with a cream arrow near each tip
void dpad(ImDrawList *dl, Geo g, int part, float a) {
    ImVec2 c = g.c;
    float r = g.r, hw = r * .3f, len = r * .8f, edge = r * .045f;  // (an arm's half width and length, its bronze edge)
    const auto &dir = DPAD_DIR;
    disc(dl, c, r, false, a);
    auto lit = [&](int i) { return (part & (1 << i)) != 0; };
    dpad_lit(dl, c, r, part, a);
    // (the arms out from a square in the middle, one piece: drawn from the centre they would overlap there, and show)
    auto arm = [&](const float *d, float from, float to, float w, ImU32 col) {
        ImVec2 p0(c.x + d[0] * from - (d[1] != 0 ? w : 0), c.y + d[1] * from - (d[0] != 0 ? w : 0));
        ImVec2 p1(c.x + d[0] * to + (d[1] != 0 ? w : 0), c.y + d[1] * to + (d[0] != 0 ? w : 0));
        ImDrawFlags tip = d[0] > 0 ? ImDrawFlags_RoundCornersRight : d[0] < 0 ? ImDrawFlags_RoundCornersLeft
                        : d[1] < 0 ? ImDrawFlags_RoundCornersTop : ImDrawFlags_RoundCornersBottom;
        dl->AddRectFilled(ImVec2(std::min(p0.x, p1.x), std::min(p0.y, p1.y)), ImVec2(std::max(p0.x, p1.x), std::max(p0.y, p1.y)), col, w * .3f, tip);
    };
    const ImU32 face = fade(IM_COL32(18, 30, 44, 255), a * .95f), pressed = fade(IM_COL32(36, 118, 168, 255), a);
    float out = hw + edge;
    for (int i = 0; i < 4; i++) arm(dir[i], out, len + edge, out, fade(BRONZE, a));
    dl->AddRectFilled(ImVec2(c.x - out, c.y - out), ImVec2(c.x + out, c.y + out), fade(BRONZE, a));
    for (int i = 0; i < 4; i++) arm(dir[i], hw, len, hw, lit(i) ? pressed : face);
    dl->AddRectFilled(ImVec2(c.x - hw, c.y - hw), ImVec2(c.x + hw, c.y + hw), face);
    dl->AddCircleFilled(c, hw * .68f, fade(DEEP, a), 20);
    float d = hw * .36f;
    ImVec2 q[4] = {ImVec2(c.x, c.y - d), ImVec2(c.x + d, c.y), ImVec2(c.x, c.y + d), ImVec2(c.x - d, c.y)};
    dl->AddConvexPolyFilled(q, 4, fade(GOLD, a));
    for (int i = 0; i < 4; i++) {  // (the arrows; pressed, a little farther out)
        float dx = dir[i][0], dy = dir[i][1], px = -dy, py = dx, s = hw * .62f, at = r * (lit(i) ? .75f : .72f);
        ImVec2 tip(c.x + dx * at, c.y + dy * at), b0(tip.x - dx * s * 1.25f + px * s, tip.y - dy * s * 1.25f + py * s),
            b1(tip.x - dx * s * 1.25f - px * s, tip.y - dy * s * 1.25f - py * s);
        dl->AddTriangleFilled(tip, b0, b1, fade(lit(i) ? GLOW : INK, a));
    }
}

void stick_rim(ImDrawList *dl, ImVec2 base, float r, float a, bool on) {
    dl->AddCircleFilled(base, r, fade(IM_COL32(6, 10, 16, 255), a * (on ? .42f : .26f)), 48);
    dl->AddCircle(base, r, fade(BRONZE, a), 48, r * .07f);
    dl->AddCircle(base, r * .955f, fade(GOLD, a * .85f), 48, r * .025f);
}
void stick_knob(ImDrawList *dl, ImVec2 knob, float kr, float a, bool on) {
    disc(dl, knob, kr, on, a);
    float d = kr * .32f;
    ImVec2 q[4] = {ImVec2(knob.x, knob.y - d), ImVec2(knob.x + d, knob.y), ImVec2(knob.x, knob.y + d), ImVec2(knob.x - d, knob.y)};
    dl->AddConvexPolyFilled(q, 4, fade(GOLD, a));
}
void stick_base(ImDrawList *dl, ImVec2 base, float r, float a, bool on) {
    stick_rim(dl, base, r, a, on);
    for (int i = 0; i < 8; i++) {  // (eight notches: the directions)
        float an = i * PI * .25f;
        ImVec2 o(base.x + cosf(an) * r * .82f, base.y + sinf(an) * r * .82f);
        float d = r * (i % 2 ? .035f : .06f);
        ImVec2 q[4] = {ImVec2(o.x + cosf(an) * d * 1.6f, o.y + sinf(an) * d * 1.6f), ImVec2(o.x - sinf(an) * d, o.y + cosf(an) * d),
                       ImVec2(o.x - cosf(an) * d * 1.6f, o.y - sinf(an) * d * 1.6f), ImVec2(o.x + sinf(an) * d, o.y - cosf(an) * d)};
        dl->AddConvexPolyFilled(q, 4, fade(GOLD, a * .8f));
    }
}
void stick(ImDrawList *dl, ImVec2 base, ImVec2 knob, float r, float a, bool on) {
    stick_base(dl, base, r, a, on);
    stick_knob(dl, knob, r * KNOB, a, on);
}

// The menu pad: the stick's base, smaller, with four arrows for its notches (it is the d-pad); the direction pressed
// lit as on the d-pad, the knob under the thumb (kept inside the rim)
void menu_pad(ImDrawList *dl, Geo g, ImVec2 knob, int part, float a, bool on) {
    ImVec2 c = g.c;
    float r = g.r;
    dl->AddCircleFilled(ImVec2(c.x, c.y + r * .07f), r * 1.05f, fade(IM_COL32(0, 0, 0, 120), a), 40);
    dl->AddCircleFilled(c, r, fade(IM_COL32(6, 10, 16, 255), a * (on ? .55f : .42f)), 48);
    dpad_lit(dl, c, r, part, a);
    dl->AddCircle(c, r, fade(BRONZE, a), 48, r * .08f);
    dl->AddCircle(c, r * .95f, fade(GOLD, a * .85f), 48, r * .03f);
    for (int i = 0; i < 4; i++) {  // (the arrows, pointing out near the rim; pressed, lit and a little farther out)
        bool lit = (part & (1 << i)) != 0;
        float dx = DPAD_DIR[i][0], dy = DPAD_DIR[i][1], px = -dy, py = dx, s = r * .14f, at = r * (lit ? .86f : .82f);
        ImVec2 tip(c.x + dx * at, c.y + dy * at), b0(tip.x - dx * s * 1.3f + px * s, tip.y - dy * s * 1.3f + py * s),
            b1(tip.x - dx * s * 1.3f - px * s, tip.y - dy * s * 1.3f - py * s);
        dl->AddTriangleFilled(tip, b0, b1, fade(lit ? GLOW : GOLD, a * (lit ? 1.0f : .85f)));
    }
    float kr = r * KNOB;
    disc(dl, knob, kr, part != 0, a);
    float d = kr * .32f;
    ImVec2 q[4] = {ImVec2(knob.x, knob.y - d), ImVec2(knob.x + d, knob.y), ImVec2(knob.x, knob.y + d), ImVec2(knob.x - d, knob.y)};
    dl->AddConvexPolyFilled(q, 4, fade(GOLD, a));
}

void combo_label(int i, char *out, size_t size) { config_combo_text(g_combo[i - C_COMBO].load(), out, size); }

// What a control of the ranged layout shows now: the weapon in hand, the game's Bow Controls, out or sheathed (the editor,
// with no such weapon in hand, shows a bowgun's, out)
void ranged_face(int i, int drawn, Icon *ic, char *letter, size_t size) {
    bool bow = g_ranged.load() == WEAPON_BOW, out = drawn == 1;
    uint64_t b = ranged_buttons(i, drawn);
    *ic = i == C_RFIRE ? (bow ? I_BOW : I_SHOT)
        : i == C_RSECOND ? (!out ? I_GATHER : bow ? I_MELEE : I_RELOAD)
        : i == C_RSPECIAL ? (bow ? I_COATING : I_CROUCH)
                          : DEFS[i].icon;
    snprintf(letter, size, "%s", i == C_AMMO_UP || i == C_AMMO_DOWN ? "" : (b & B(BTN_X)) && (b & B(BTN_A)) ? "X+A" : b & B(BTN_A) ? "A"
                                  : b & B(BTN_X) ? "X" : b & B(BTN_R) ? "R" : DEFS[i].letter);
}

// The sprint lock's circle above the stick ([Touch] StickRun): a small disc with a padlock, open, faded in (a) as the thumb
// pushes up toward it; armed (the thumb on it: lifted there it locks), lit, the padlock still open; locked, lit, the
// padlock closed, a gold ring round it. The same in the MH4U port's touch.cpp
void lock_circle(ImDrawList *dl, ImVec2 c, float cr, float a, bool armed, bool locked) {
    if (a <= 0.0f) return;
    disc(dl, c, cr, armed || locked, a);
    padlock(dl, ImVec2(c.x, c.y - cr * .08f), cr * .74f, locked, fade(armed || locked ? GLOW : INK, a), fade(DEEP, a));
    if (locked) dl->AddCircle(c, cr * 1.18f, fade(GLOW, a * (.6f + .3f * sinf(SDL_GetTicksNS() / 1e9f * 4))), 32, cr * .1f);
}

// an arrow of the item bar's: a disc with an arrowhead pointing its way, lit as it turns the bar
void item_arrow_disc(ImDrawList *dl, Geo g, int d, bool lit, float a) {
    disc(dl, g.c, g.r, lit, a);
    float ch = g.r * .42f;
    dl->AddTriangleFilled(ImVec2(g.c.x + d * ch, g.c.y), ImVec2(g.c.x - d * ch * .6f, g.c.y - ch), ImVec2(g.c.x - d * ch * .6f, g.c.y + ch),
                          fade(lit ? GLOW : INK, a));
}
// ---- the players' pictures on the buttons (Layout.image, S06: the port keeps its own look, and a player may put a
// picture of their own on any round button, at their own responsibility): read from the profiles' images folder the
// first time one is drawn (the game thread, inside the overlay's ImGui frame), at most PIC_SIDE pixels a side, kept as
// ImGui textures the overlay's renderer uploads with the font's (runtime/overlay.cpp; the MH4U port's SDL renderer the
// same way). A file that can't be read or isn't a PNG or a BMP is tried once and drawn as the button's own icon.
// Each picture takes one of the overlay's textures (a Vulkan descriptor of its pool, overlay.cpp OVERLAY_TEXTURES), so
// one not drawn for a while is given back (overlay_retire_texture) and read again when it is next shown: in 1.0 every
// picture seen stayed, and past the pool's 16 (the buttons' and a page or two of the editor's window) the game closed
// (gu-native #237)
const int PIC_SIDE = 256, PIC_CACHE = 64;
const uint64_t PIC_KEEP_NS = 10000000000ull, PIC_SWAP_NS = 2000000000ull;  // (unused this long: given back; or for room)
const int PIC_FRAMES = 8;  // (nor drawn in as many of the overlay's frames: no copy of a frame being drawn still has it)
struct PicTex {
    char name[IMAGE_NAME];  // (empty: a free slot)
    ImTextureData *tex;
    uint64_t tried_ns;  // (not read: tried again after a while, a picture being copied in)
    uint64_t used_ns;   // (drawn last: when, and the overlay's frame)
    int used_frame;
    bool failed_said;
};
PicTex g_pics[PIC_CACHE];
// A slot's picture given back to the overlay (its texture destroyed once no frame can draw it any more), the slot freed
void pic_drop(PicTex &p) {
    if (p.tex) overlay_retire_texture(p.tex);
    p = PicTex{};
}
bool pic_idle(const PicTex &p, uint64_t now, uint64_t ns) {
    return ImGui::GetFrameCount() - p.used_frame >= PIC_FRAMES && now - p.used_ns >= ns;
}
// Once a frame of the touch controls: the pictures no longer shown (another page of the editor's window, a button's
// picture changed) given back after a while
void pics_sweep() {
    uint64_t now = SDL_GetTicksNS();
    for (PicTex &p : g_pics)
        if (p.name[0] && pic_idle(p, now, PIC_KEEP_NS)) pic_drop(p);
}
ImTextureData *pic_texture(const char *name) {
    if (!name || !name[0]) return nullptr;
    uint64_t now = SDL_GetTicksNS();
    int frame = ImGui::GetFrameCount();
    PicTex *found = nullptr;
    for (int i = 0; i < PIC_CACHE && !found; i++)
        if (!strcmp(g_pics[i].name, name)) found = &g_pics[i];
    if (found) found->used_ns = now, found->used_frame = frame;
    if (found && found->tex && found->tex->Status == ImTextureStatus_OK && found->tex->TexID == ImTextureID_Invalid) {
        // (made with no descriptor for it: drawn as the button's own icon, not as an empty disc - the overlay leaves out
        // the draws of a texture it has not)
        if (!found->failed_said) rt_logf("[touch] picture %s: no room for it in the overlay, the icon instead\n", name);
        found->failed_said = true;
        return nullptr;
    }
    if (found && (found->tex || now - found->tried_ns < 3000000000ull)) return found->tex;
    bool fresh = !found;
    if (!found) {  // (a free slot; else the one drawn longest ago, if it has been gone a moment)
        for (PicTex &p : g_pics)
            if (!p.name[0]) { found = &p; break; }
        if (!found) {
            PicTex *old = nullptr;
            for (PicTex &p : g_pics)
                if (pic_idle(p, now, PIC_SWAP_NS) && (!old || p.used_ns < old->used_ns)) old = &p;
            if (!old) return nullptr;
            pic_drop(*old);
            found = old;
        }
        found->used_ns = now, found->used_frame = frame;
    }
    PicTex &p = *found;
    snprintf(p.name, sizeof p.name, "%s", name);
    p.tex = nullptr, p.tried_ns = now;
    std::string data;
    if (!read_text((images_dir() + "/" + name).c_str(), &data) || data.empty()) {
        if (fresh) rt_logf("[touch] picture %s: not in %s\n", name, images_dir().c_str());
        return nullptr;
    }
    SDL_Surface *src = SDL_LoadSurface_IO(SDL_IOFromConstMem(data.data(), data.size()), true);
    if (!src) {
        if (fresh) rt_logf("[touch] picture %s can't be read: %s\n", name, SDL_GetError());
        return nullptr;
    }
    int w = src->w, h = src->h;
    float k = std::min(1.0f, (float)PIC_SIDE / (float)std::max(w, h));
    SDL_Surface *rgba = SDL_ConvertSurface(src, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(src);
    if (rgba && k < 1.0f) {
        SDL_Surface *small = SDL_ScaleSurface(rgba, std::max(1, (int)(w * k)), std::max(1, (int)(h * k)), SDL_SCALEMODE_LINEAR);
        SDL_DestroySurface(rgba);
        rgba = small;
    }
    if (!rgba) {
        if (fresh) rt_logf("[touch] picture %s can't be converted: %s\n", name, SDL_GetError());
        return nullptr;
    }
    ImTextureData *t = IM_NEW(ImTextureData)();
    t->Create(ImTextureFormat_RGBA32, rgba->w, rgba->h);
    t->UseColors = true;
    for (int y = 0; y < rgba->h; y++) memcpy(t->Pixels + (size_t)y * rgba->w * 4, (const uint8_t *)rgba->pixels + (size_t)y * rgba->pitch, (size_t)rgba->w * 4);
    rt_logf("[touch] picture %s: %dx%d, drawn at %dx%d\n", name, w, h, rgba->w, rgba->h);
    SDL_DestroySurface(rgba);
    ImGui::RegisterUserTexture(t);
    p.tex = t;
    return t;
}
void pic_in_rect(ImDrawList *dl, ImTextureData *t, const Rect &b, float a) {
    float bw = b.x1 - b.x0, bh = b.y1 - b.y0, k = std::min(bw / (float)t->Width, bh / (float)t->Height);
    float w = t->Width * k, h = t->Height * k, x0 = b.x0 + (bw - w) * .5f, y0 = b.y0 + (bh - h) * .5f;
    dl->AddImage(t->GetTexRef(), ImVec2(x0, y0), ImVec2(x0 + w, y0 + h), ImVec2(0, 0), ImVec2(1, 1), fade(IM_COL32(255, 255, 255, 255), a));
}
// ---- a control drawn as the player's picture (1.0.1, the owner's call: "que solo quede el png"). The picture alone,
// whole and uncut, fitted in the control's square (its shape kept), with nothing of the port's look - no disc, ring,
// frame, letter badge or glow; up to 1.0.1's first test builds it sat cut round on the button's bronze disc, its letter
// badged over it. A press shows on the picture itself: pressed (press 1), a little smaller and darker; a state that
// lasts (the run locked, the lock-on following) pulses it. Without a picture every control is drawn as before
const float PIC_PRESS_SCALE = .08f, PIC_PRESS_DARK = .25f;
ImU32 pic_tint(float press, float a) {  // (white, darkened by the press, at the control's opacity)
    int v = (int)lroundf(255.0f * (1.0f - PIC_PRESS_DARK * std::clamp(press, 0.0f, 1.0f)));
    return fade(IM_COL32(v, v, v, 255), a);
}
float pic_pulse(void) { return .45f + .4f * (.5f + .5f * sinf(SDL_GetTicksNS() / 1e9f * 4)); }
// The picture fitted in a box of half sizes hw x hh about c, its shape kept
void pic_fit(ImDrawList *dl, ImTextureData *t, ImVec2 c, float hw, float hh, ImU32 col) {
    float k = std::min(hw / (float)t->Width, hh / (float)t->Height), w = t->Width * k, h = t->Height * k;
    dl->AddImage(t->GetTexRef(), ImVec2(c.x - w, c.y - h), ImVec2(c.x + w, c.y + h), ImVec2(0, 0), ImVec2(1, 1), col);
}
// A control's picture in its square (r: half its side), pressed by press (0..1), moved by shift (a d-pad's direction)
void pic_only(ImDrawList *dl, ImTextureData *t, ImVec2 c, float r, float press, float a, ImVec2 shift = ImVec2(0, 0)) {
    float k = 1.0f - PIC_PRESS_SCALE * std::clamp(press, 0.0f, 1.0f);
    pic_fit(dl, t, ImVec2(c.x + shift.x, c.y + shift.y), r * k, r * k, pic_tint(press, a));
}
// (1.1, A7) A control's picture now: the layout's for the weapon in hand, if it has one, else its own (PIC_KNOB the knob)
const char *pic_name(const Layout &l, int i) {
    int w = g_weapon_now.load();
    if (w >= 0)
        for (int k = 0; k < l.wpic_n; k++)
            if (l.wpic[k].weapon == w && l.wpic[k].ctl == i) return l.wpic[k].file;
    return i == PIC_KNOB ? l.knob : l.image[i];
}
ImTextureData *pic_of(const Layout &l, int i) { return image_ok(i) ? pic_texture(pic_name(l, i)) : nullptr; }
// A round control's picture (a button, an item bar's arrow, the menu pad), if it has one
bool pic_face(ImDrawList *dl, const Layout &l, int i, Geo g, float press, float a, ImVec2 shift = ImVec2(0, 0)) {
    ImTextureData *t = pic_of(l, i);
    if (!t) return false;
    pic_only(dl, t, g.c, g.r, press, a, shift);
    return true;
}
// The way a d-pad's (or the menu pad's) picture leans while a direction is pressed (dpad_part's bits): toward it
ImVec2 pic_lean(int part, float r) {
    ImVec2 v(0, 0);
    for (int i = 0; i < 4; i++)
        if (part & (1 << i)) v.x += DPAD_DIR[i][0] * r * .07f, v.y += DPAD_DIR[i][1] * r * .07f;
    return v;
}
bool pic_dpad(ImDrawList *dl, const Layout &l, int i, Geo g, int part, float a) {
    return pic_face(dl, l, i, g, part ? .6f : 0.0f, a, pic_lean(part, g.r));
}
// The attack pill's picture: along the pill, tilted with it - the picture's width along the pill's length, its right
// end up at A's end, its top on the pill's upper side -, fitted in the capsule's length and thickness (a wide picture,
// about 3:1, fills it). Each half darker while its attack is pressed (the seam: both); mask's bits: 1 A, 2 X
bool pic_pill(ImDrawList *dl, const Layout &l, Geo g, int mask, float a) {
    ImTextureData *t = pic_of(l, C_ATTACK);
    if (!t) return false;
    float L = g.r * (PILL_HALF + 1.0f), H = g.r, aspect = (float)t->Width / (float)t->Height;
    float hw = aspect >= L / H ? L : H * aspect, hh = aspect >= L / H ? L / aspect : H;
    ImVec2 u = PILL_U, n(-PILL_U.y, PILL_U.x);  // (the picture's right; its down: the pill's lower side)
    auto at = [&](float x, float y) { return ImVec2(g.c.x + u.x * x * hw + n.x * y * hh, g.c.y + u.y * x * hw + n.y * y * hh); };
    for (int half = 0; half < 2; half++) {  // (0 the lower half, X: the picture's left; 1 the upper, A)
        float x0 = half ? 0.0f : -1.0f, x1 = half ? 1.0f : 0.0f, u0 = half ? .5f : 0.0f, u1 = half ? 1.0f : .5f;
        bool on = mask & (half ? 1 : 2);
        dl->AddImageQuad(t->GetTexRef(), at(x0, -1), at(x1, -1), at(x1, 1), at(x0, 1), ImVec2(u0, 0), ImVec2(u1, 0), ImVec2(u1, 1),
                         ImVec2(u0, 1), pic_tint(on ? 1.0f : 0.0f, a));
    }
    return true;
}
// The corner band's picture: fitted in the band's box, from its left end along the bottom to its top up the side
// (a picture of the band's shape, transparent inside its bend, fills it), darker while any of its parts is pressed
bool pic_band(ImDrawList *dl, const Layout &l, Geo g, int mask, float a) {
    ImTextureData *t = pic_of(l, C_CORNER);
    if (!t) return false;
    float th = g.r * BAND_T, x0 = g.c.x - BAND_LEFT * g.r - th, x1 = g.c.x + g.r + th, y0 = g.c.y - BAND_UP * g.r - th, y1 = g.c.y + g.r + th;
    pic_fit(dl, t, ImVec2((x0 + x1) * .5f, (y0 + y1) * .5f), (x1 - x0) * .5f, (y1 - y0) * .5f, pic_tint(mask ? 1.0f : 0.0f, a));
    return true;
}
// The stick with the player's pictures: its base (Layout.image) and its knob (Layout.knob), each alone in its place (the
// knob pressed while the thumb is on it); either missing, the port's own of that one
void stick_of(ImDrawList *dl, const Layout &l, ImVec2 base, ImVec2 knob, float r, float a, bool on) {
    ImTextureData *tb = pic_texture(pic_name(l, C_STICK)), *tk = pic_texture(pic_name(l, PIC_KNOB));
    if (!tb && !tk) {
        stick(dl, base, knob, r, a, on);
        return;
    }
    float kr = r * KNOB;
    if (tb) pic_only(dl, tb, base, r, 0.0f, a);
    else stick_base(dl, base, r, a, on);
    if (tk) pic_only(dl, tk, knob, kr, on ? 1.0f : 0.0f, a);
    else stick_knob(dl, knob, kr, a, on);
}
// The sprint lock's circle with a picture of the player's, faded in as the port's (lock_circle): pressed while armed,
// pulsing while locked
void lock_circle_of(ImDrawList *dl, const Layout &l, ImVec2 c, float cr, float a, bool armed, bool locked) {
    ImTextureData *t = a > 0.0f ? pic_texture(pic_name(l, C_RUNLOCK)) : nullptr;
    if (!t) {
        lock_circle(dl, c, cr, a, armed, locked);
        return;
    }
    pic_only(dl, t, c, cr, locked ? pic_pulse() : armed ? 1.0f : 0.0f, a);
}
// The mark of a button a tap holds (Layout.hold): a small padlock at its upper left, closed and lit while it is held
void hold_mark(ImDrawList *dl, Geo g, bool held, float a) {
    ImVec2 c(g.c.x - g.r * .72f, g.c.y - g.r * .72f);
    float s = std::max(g.r * .34f, 6.0f);
    dl->AddCircleFilled(c, s * .62f, fade(IM_COL32(8, 12, 18, 255), a), 20);
    dl->AddCircle(c, s * .62f, fade(held ? GLOW : GOLD, a), 20, s * .08f);
    padlock(dl, ImVec2(c.x, c.y - s * .04f), s * .62f, held, fade(held ? GLOW : INK, a), fade(DEEP, a));
}
// The parts of control i lit for buttons a slide kept ([Touch] SlideBoth, GuardSlide): the pill's halves and the band's three parts by
// their buttons, a button whose own buttons are all kept
int kept_mask(int i, uint64_t keep) {
    if (i == C_ATTACK) return (keep & B(BTN_A) ? 1 : 0) | (keep & B(BTN_X) ? 2 : 0);
    if (i == C_CORNER) return (keep & B(BTN_A) ? 1 : 0) | (keep & B(BTN_X) ? 2 : 0) | (keep & B(BTN_R) ? 4 : 0);
    if (!slide_keeps(i) || is_combo(i)) return 0;
    uint64_t own = DEFS[i].buttons;
    return own && (keep & own) == own ? 1 : 0;
}
void control_face(ImDrawList *dl, ImFont *font, const Layout &l, int i, float w, float h, const State &s, float a) {
    Geo g = place(l, i, w, h);
    bool held = (s.latched >> i & 1) != 0;  // (a tap holds it down: lit)
    const bool art_dim = is_art(i) && art_off(i - C_ART1, s.edit);  // (1.2: off until ready, faded and never lit)
    if (art_dim) a *= .45f, held = false;
    if (i == C_ITEML || i == C_ITEMR) {  // (the editor's: in a hunt they go with the item bar)
        if (!pic_face(dl, l, i, g, 0.0f, a)) item_arrow_disc(dl, g, i == C_ITEML ? -1 : 1, false, a);
        return;
    }
    if (i == C_RUNLOCK) {  // (the editor's: in a hunt it shows as the thumb pushes toward it, with the stick)
        lock_circle_of(dl, l, g.c, g.r, a * .8f, false, false);
        return;
    }
    if (i == C_STICK) {
        if ((s.stick_on || s.run_free) && !s.edit) {
            // (a locked run going on by itself: the knob held at the rim, forward)
            ImVec2 base(s.bx, s.by), knob = s.stick_on ? ImVec2(s.kx, s.ky) : ImVec2(s.bx, s.by - g.r);
            stick_of(dl, l, base, knob, g.r, a, true);
            // the sprint lock's circle: faded in as the thumb pushes up past the rim while a lock could start; lit with
            // the thumb on it (armed) and locked
            // (toward the circle, wherever the editor put it: above the stick unless moved)
            float v = s.run_lock || s.run_over ? 1.0f : 0.0f;
            Geo lg = lock_geo(l, s, w, h);
            if (!s.run_lock && !s.run_over && s.run_can && s.stick_on) {
                float ux = lg.c.x - s.bx, uy = lg.c.y - s.by, ud = std::max(1.0f, hypotf(ux, uy));
                float dx = s.fx - s.bx, dy = s.fy - s.by, d = hypotf(dx, dy), up = d > 1.0f ? (dx * ux + dy * uy) / (d * ud) : 0.0f;
                float reach = std::max(1.0f, ud - lg.r - .9f * g.r);
                v = std::clamp((d - .9f * g.r) / reach, 0.0f, 1.0f) * std::clamp((up - LOCK_UP) / .15f, 0.0f, 1.0f);
            }
            lock_circle_of(dl, l, lg.c, lg.r, a * v, s.run_over, s.run_lock);
            if (s.run && !pic_texture(pic_name(l, C_STICK))) {  // (running: a gold ring round the rim, and streaks behind the
                                                            // knob; not round a picture of the player's)
                dl->AddCircle(base, g.r * 1.12f, fade(GLOW, a * .85f), 48, g.r * .07f);
                float dx = knob.x - s.bx, dy = knob.y - s.by, n = std::max(1.0f, hypotf(dx, dy));
                dx /= n, dy /= n;
                for (int i = -1; i <= 1; i++) {
                    ImVec2 o(knob.x - dy * i * g.r * .22f, knob.y + dx * i * g.r * .22f);
                    dl->AddLine(ImVec2(o.x - dx * g.r * .55f, o.y - dy * g.r * .55f), ImVec2(o.x - dx * g.r * .95f, o.y - dy * g.r * .95f),
                                fade(GLOW, a * (i ? .5f : .8f)), g.r * .06f);
                }
            }
        }
        else stick_of(dl, l, g.c, g.c, g.r, a * .8f, false);
        return;
    }
    int mask = 0;
    ImVec2 thumb = g.c;  // (the menu pad's knob: under its finger, inside the rim)
    for (const Finger &f : s.f)
        if (f.kind == F_BUTTON && !f.done) {
            if (f.ctl == i) mask |= i == C_ATTACK ? (f.part == 2 ? 3 : 1 << f.part)
                                  : i == C_CORNER ? (f.part == 2 ? 3 : f.part == 3 ? 4 : 1 << f.part)
                                  : i == C_MPAD ? f.sent  // (the menu pad's group: what it presses, not what is asked)
                                  : of_mpad(i) ? f.sent != 0
                                  : is_dpad(i) ? f.part : 1;
            if (i == C_MPAD && f.ctl == i) {
                float dx = f.x - g.c.x, dy = f.y - g.c.y, d = hypotf(dx, dy), m = g.r * (1 - KNOB * .5f);
                thumb = d > m ? ImVec2(g.c.x + dx / d * m, g.c.y + dy / d * m) : ImVec2(f.x, f.y);
            }
            if (i == C_HEAVY && f.ctl == C_LIGHT && f.part) mask |= 1;  // (the seam between them: both lit)
            if (f.keep && f.ctl != i) mask |= kept_mask(i, f.keep);  // (what a slide kept: lit where it was pressed)
            else if (f.keep & B(BTN_R) && i == C_CORNER) mask |= 4;  // (the band's own guard, kept onto its attacks)
        }
    if (of_mpad(i) && s.lit_ctl == i && SDL_GetTicksNS() < s.lit_until) mask |= i == C_MPAD ? s.lit_part : 1;  // (a tap)
    if (held && !s.edit) mask |= 1;
    if (i == C_ATTACK) {
        if (!pic_pill(dl, l, g, mask, a)) pill(dl, font, g, mask, a);
        return;
    }
    if (i == C_MPAD) {  // (a picture of the player's leans toward the direction pressed, as a d-pad's)
        if (!pic_face(dl, l, i, g, mask ? .6f : 0.0f, a, pic_lean(mask, g.r))) menu_pad(dl, g, thumb, mask, a, thumb.x != g.c.x || thumb.y != g.c.y);
        return;
    }
    if (is_tab(i)) {  // (1.1, A6: a picture of the player's in the tab's box)
        if (ImTextureData *t = pic_of(l, i)) {
            float k = 1.0f - PIC_PRESS_SCALE * (mask ? 1.0f : 0.0f);
            pic_fit(dl, t, g.c, g.r * TAB_W * k, g.r * TAB_H * k, pic_tint(mask ? 1.0f : 0.0f, a));
        } else {
            tab(dl, font, g, i == C_ML || i == C_MZL, mpad_label(i), mask != 0, a);
        }
        return;
    }
    if (i == C_CORNER) {
        if (!pic_band(dl, l, g, mask, a)) corner_band(dl, font, g, mask, a);
        return;
    }
    if ((i == C_HEAVY || i == C_LIGHT) && pic_face(dl, l, i, g, mask ? 1.0f : 0.0f, a)) return;
    if (i == C_HEAVY || i == C_LIGHT) {  // (a great sword, a small one, as on the pill)
        float r = mask ? g.r * .95f : g.r;
        disc(dl, g.c, r, mask != 0, a);
        ImU32 col = fade(mask ? GLOW : INK, a);
        if (i == C_HEAVY) sword_along(dl, ImVec2(g.c.x - PILL_U.x * r * .08f, g.c.y - PILL_U.y * r * .08f), PILL_U, r * 1.55f, r * .36f, r * .72f, col, fade(DEEP, a), true);
        else sword_along(dl, ImVec2(g.c.x - PILL_U.x * r * .05f, g.c.y - PILL_U.y * r * .05f), PILL_U, r * 1.2f, r * .2f, r * .5f, col, fade(DEEP, a), false);
        badge(dl, font, ImVec2(g.c.x + r * .7f, g.c.y + r * .7f), r * .3f, DEFS[i].letter, a);
        ImVec2 at;
        float size;
        if (i == C_LIGHT && separate_seam(l, w, h, &at, &size)) {  // (between the two: both)
            bool both = false;
            for (const Finger &f : s.f) both |= f.kind == F_BUTTON && !f.done && f.ctl == C_LIGHT && f.part;
            float d = size * .55f;
            ImVec2 q[4] = {ImVec2(at.x, at.y - d), ImVec2(at.x + d, at.y), ImVec2(at.x, at.y + d), ImVec2(at.x - d, at.y)};
            dl->AddConvexPolyFilled(q, 4, fade(both ? GLOW : GOLD, a));
        }
        return;
    }
    if (is_dpad(i)) {
        if (!pic_dpad(dl, l, i, g, mask, a)) dpad(dl, g, mask, a);
        return;
    }
    if (DEFS[i].icon == I_LETTER || DEFS[i].icon == I_COMBO) {  // (the diamond: the game's letter, large, as on the Switch)
        char label[32];
        if (is_combo(i)) combo_label(i, label, sizeof label);
        else snprintf(label, sizeof label, "%s", DEFS[i].letter);
        if (pic_face(dl, l, i, g, mask ? 1.0f : 0.0f, a)) return;
        float r = mask ? g.r * .95f : g.r, fs = r * 1.05f;
        disc(dl, g.c, r, mask != 0, a);
        ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, label);
        if (ts.x > r * 1.55f) fs *= r * 1.55f / ts.x, ts = font->CalcTextSizeA(fs, FLT_MAX, 0, label);  // (inside the disc)
        dl->AddText(font, fs, ImVec2(g.c.x - ts.x * .5f + fs * .04f, g.c.y - ts.y * .5f + fs * .05f), fade(IM_COL32(0, 0, 0, 255), a * .7f), label);
        dl->AddText(font, fs, ImVec2(g.c.x - ts.x * .5f, g.c.y - ts.y * .52f), fade(mask ? GLOW : INK, a), label);
        return;
    }
    float r = mask ? g.r * .95f : g.r;
    if (i == C_RUN && s.drawn == 1 && !s.edit) a *= .45f, mask = 0;  // (the weapon out: dimmed, it presses nothing)
    {  // (a picture of the player's: it alone, pressed; the Lock-on button's lit while the lock-on is on, pulsing while the
       // camera follows the monster)
        bool on = i == C_LOCKON && s.lock && !s.edit;
        if (pic_face(dl, l, i, g, mask ? 1.0f : on ? (mousecam_lock_following() ? pic_pulse() : .5f) : 0.0f, a)) return;
    }
    disc(dl, g.c, r, mask != 0, a);
    if (i == C_RUN && s.run) dl->AddCircle(g.c, g.r * 1.16f, fade(GLOW, a * (.6f + .3f * sinf(SDL_GetTicksNS() / 1e9f * 4))), 40, g.r * .09f);
    // (the lock-on, as the MH4U port's: a ring round its button while it is on, pulsing while the camera follows the
    // monster)
    if (i == C_LOCKON && s.lock && !s.edit)
        dl->AddCircle(g.c, g.r * 1.16f, fade(GLOW, a * (mousecam_lock_following() ? .6f + .3f * sinf(SDL_GetTicksNS() / 1e9f * 4) : .45f)),
                      40, g.r * .09f);
    Icon ic = DEFS[i].icon;
    char letter[8];
    snprintf(letter, sizeof letter, "%s", i == C_ZL && !s.edit ? target_letter()
                                          : i == C_L && !s.edit && camera_buttons() == B(BTN_ZL) ? "ZL" : DEFS[i].letter);
    if (is_ranged(i)) ranged_face(i, s.edit ? 1 : s.drawn, &ic, letter, sizeof letter);
    bool lit = mask || (i == C_LOCKON && s.lock && !s.edit);  // (the Lock-on button lit while the lock-on is on)
    if (is_art(i) && art_state(i - C_ART1, s.edit) == 1) lit = true;  // (1.2: a Hunter Art ready, lit gold)
    if (art_dim) lit = false;
    icon(dl, ic, g.c, i == C_RFIRE ? r * .94f : r, fade(lit ? GLOW : INK, a), fade(DEEP, a));
    float br = std::max(r * (i == C_RFIRE ? .22f : .3f), .021f * h);  // (the large one's as large as the others')
    ImVec2 bc(g.c.x + r * .7f, g.c.y + r * .7f);
    if (i == C_ZL && strchr("v<>", letter[0]) && letter[0]) badge_arrow(dl, bc, br, letter[0], a);  // (Type 2: the d-pad's)
    else if (i != C_MMINUS) badge(dl, font, bc, br, letter, a);  // (the small Minus: its glyph)
}

// A control, and over it the mark of a button a tap holds: in the editor, and while it is held (in play not over a
// picture of the player's, which shows it pressed itself)
// (1.1, A8) Over a picture of the player's, the button's letters when the layout asks (Layout.letters: the pictures'
// window's Letters): a combined button's buttons ("A+X"), another's own letter; large, gold, with a dark edge to read on
// any picture
void letters_over(ImDrawList *dl, ImFont *font, const Layout &l, int i, float w, float h, float a) {
    if (!(l.letters >> i & 1) || !pic_of(l, i)) return;
    char t[32];
    if (is_combo(i)) combo_label(i, t, sizeof t);
    else snprintf(t, sizeof t, "%s", i == C_ATTACK ? "A / X" : i == C_CORNER ? "A / X / R" : DEFS[i].letter);
    if (!t[0]) return;
    Geo g = place(l, i, w, h);
    float fs = g.r * .9f;
    ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, t);
    if (ts.x > g.r * 1.8f) fs *= g.r * 1.8f / ts.x, ts = font->CalcTextSizeA(fs, FLT_MAX, 0, t);
    ImVec2 p(g.c.x - ts.x * .5f, g.c.y - ts.y * .52f);
    float o = std::max(1.0f, fs * .07f);
    const float OX[4] = {1, -1, 0, 0}, OY[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; k++) dl->AddText(font, fs, ImVec2(p.x + o * OX[k], p.y + o * OY[k]), fade(IM_COL32(0, 0, 0, 255), a * .9f), t);
    dl->AddText(font, fs, p, fade(GOLD, a), t);
}
// (1.2) A Hunter Art's button, as the MHXX port's: its gauge a ring round the disc, filling clockwise from the top
// (charging); the whole ring lit, a slow glow round it (ready: a tap uses it); crimson, a bright arc turning on it (just
// spent: the art begun). The gauges are the game's (g_art_gauge). In the editor: as ready. Round a picture of the player's
// too
void art_ring(ImDrawList *dl, Geo g, int k, bool edit, float a) {
    float fill = 0;
    int st = art_state(k, edit, &fill);
    const uint64_t now = SDL_GetTicksNS();
    const float ring = g.r * 1.13f, t = std::max(g.r * .12f, 1.5f);
    dl->AddCircle(g.c, ring, fade(DEEP, a * .85f), 48, t * 1.3f);  // (the ring's track)
    if (st == 0) {
        if (fill > .005f) {
            dl->PathArcTo(g.c, ring, -PI * .5f, -PI * .5f + 2 * PI * std::min(fill, 1.0f), 48);
            dl->PathStroke(fade(GOLD, a), t * 1.3f);  // (as wide as the track: reads at a glance)
        }
    } else if (st == 1) {  // (the owner's design: ready, the whole ring green, a slow green glow round it)
        const float pulse = .5f + .4f * sinf(now / 1e9f * 5.0f);
        dl->AddCircle(g.c, ring, fade(IM_COL32(104, 214, 76, 255), a), 48, t * 1.3f);
        dl->AddCircle(g.c, ring + t * 1.3f, fade(IM_COL32(150, 240, 110, 255), a * pulse * .6f), 48, t * .8f);
    } else if (st == 2) {
        dl->AddCircle(g.c, ring, fade(RED, a), 48, t);
        const float an = now / 1e9f * 6.0f;
        dl->PathArcTo(g.c, ring, an, an + PI * .55f, 16);
        dl->PathStroke(fade(IM_COL32(255, 156, 126, 255), a), t);
    }
}
void control(ImDrawList *dl, ImFont *font, const Layout &l, int i, float w, float h, const State &s, float a) {
    control_face(dl, font, l, i, w, h, s, a);
    if (is_art(i)) art_ring(dl, place(l, i, w, h), i - C_ART1, s.edit, a);  // (1.2)
    letters_over(dl, font, l, i, w, h, a);
    bool held = (s.latched >> i & 1) != 0;
    if ((l.hold >> i & 1) && holdable(i) && (s.edit || (held && !pic_of(l, i)))) hold_mark(dl, place(l, i, w, h), held && !s.edit, a);
}

// a plate in the game's window style: wine-dark, a black edge, red and green rules top and bottom
void plate(ImDrawList *dl, Rect r, float line, float a, bool lit) {
    dl->AddRectFilled(ImVec2(r.x0, r.y0), ImVec2(r.x1, r.y1), fade(lit ? IM_COL32(24, 84, 124, 255) : WINE, a * .94f));
    dl->AddRect(ImVec2(r.x0, r.y0), ImVec2(r.x1, r.y1), fade(IM_COL32(0, 0, 0, 255), a), 0, 0, line);
    dl->AddRectFilled(ImVec2(r.x0, r.y0), ImVec2(r.x1, r.y0 + line), fade(GOLD, a));
    dl->AddRectFilled(ImVec2(r.x0, r.y0 + line), ImVec2(r.x1, r.y0 + line * 1.7f), fade(MOSS, a));
    dl->AddRectFilled(ImVec2(r.x0, r.y1 - line * 1.7f), ImVec2(r.x1, r.y1 - line), fade(MOSS, a));
    dl->AddRectFilled(ImVec2(r.x0, r.y1 - line), ImVec2(r.x1, r.y1), fade(GOLD, a));
}

void text_center(ImDrawList *dl, ImFont *font, float size, ImVec2 c, ImU32 col, const char *t, float w = 0) {
    ImVec2 ts = font->CalcTextSizeA(size, FLT_MAX, 0, t);
    if (w > 0) c.x = std::clamp(c.x, ts.x * .5f + size * .3f, w - ts.x * .5f - size * .3f);  // (inside the screen)
    dl->AddText(font, size, ImVec2(c.x - ts.x * .5f + size * .05f, c.y - ts.y * .5f + size * .06f), IM_COL32(0, 0, 0, 200), t);
    dl->AddText(font, size, ImVec2(c.x - ts.x * .5f, c.y - ts.y * .5f), col, t);
}

void dashed_rect(ImDrawList *dl, Rect r, ImU32 col, float t) {
    float seg = t * 5;
    for (float x = r.x0; x < r.x1; x += seg * 2) {
        dl->AddLine(ImVec2(x, r.y0), ImVec2(std::min(x + seg, r.x1), r.y0), col, t);
        dl->AddLine(ImVec2(x, r.y1), ImVec2(std::min(x + seg, r.x1), r.y1), col, t);
    }
    for (float y = r.y0; y < r.y1; y += seg * 2) {
        dl->AddLine(ImVec2(r.x0, y), ImVec2(r.x0, std::min(y + seg, r.y1)), col, t);
        dl->AddLine(ImVec2(r.x1, y), ImVec2(r.x1, std::min(y + seg, r.y1)), col, t);
    }
}

// A control drawn by the editor: the layout's, or one of the menu pad's tabs or its Minus, which go with it
bool editor_shows(int i) {
    if (laid(i)) return in_editor(i);
    return of_mpad(i) && in_editor(C_MPAD) && mpad_member(i);
}
// The control's place, a thumb's slop more, touches a rectangle (a part's frame: the editor's warning)
bool control_on(const Layout &l, int i, const Rect &r, float w, float h) {
    Geo g = place(l, i, w, h);
    if (i == C_ATTACK || i == C_CORNER || is_tab(i)) {  // (thin, tilted, bent or square: points across the frame)
        for (int a = 0; a <= 6; a++)
            for (int b = 0; b <= 6; b++) {
                float x = r.x0 + (r.x1 - r.x0) * a / 6, y = r.y0 + (r.y1 - r.y0) * b / 6;
                float d = i == C_ATTACK ? pill_distance(g, x, y) / (g.r * 1.15f)
                        : i == C_CORNER ? band_distance(g, x, y, nullptr) / (g.r * BAND_T * 1.15f)
                                        : std::max(fabsf(x - g.c.x) / (g.r * TAB_W * 1.22f), fabsf(y - g.c.y) / (g.r * TAB_H * 1.22f));
                if (d < 1) return true;
            }
        return r.in(g.c.x, g.c.y);
    }
    float x = std::clamp(g.c.x, r.x0, r.x1), y = std::clamp(g.c.y, r.y0, r.y1);
    return hypotf(x - g.c.x, y - g.c.y) < g.r * (i == C_MPAD ? MPAD_GRAB : 1.22f);
}

// The HUD's parts in an editor (the touch layout editor's, a desktop's HUD editor): each framed where it is (where it
// would be when it isn't drawn: outside a hunt, hidden), gold, grey while hidden, red where the touch editor finds it
// on a control (red_part), the picked one (pick, HP_*; -1 none) pulsing, the one under a desktop's pointer (over)
// brighter; each named beside its frame on a dark plate, with how it is (hidden, not on the screen) and the picked
// one's size
void draw_part_frames(ImDrawList *dl, ImFont *font, const HudVals *hud, int pick, int over, const Rect fr[HP_COUNT],
                      const bool live[HP_COUNT], const bool red_part[HP_COUNT], const Rect &panel, float w, float h) {
    float pulse_t = SDL_GetTicksNS() / 1e9f;
    for (int k = 0; k < HP_COUNT; k++) {  // (the frames first: the names go over all of them)
        bool sel = k == pick;
        Rect f = fr[k];
        ImU32 col = red_part[k] ? RED : hud[k].hidden ? IM_COL32(150, 146, 140, 220) : !live[k] ? IM_COL32(96, 214, 255, 150) : IM_COL32(96, 214, 255, 210);
        if (k == over && !red_part[k]) col = hud[k].hidden ? IM_COL32(196, 190, 182, 240) : GOLD;
        if (sel) col = red_part[k] ? fade(RED, .65f + .35f * sinf(pulse_t * 6)) : fade(GLOW, .65f + .35f * sinf(pulse_t * 6));
        if (live[k] && !hud[k].hidden) dl->AddRectFilled(ImVec2(f.x0, f.y0), ImVec2(f.x1, f.y1), sel ? IM_COL32(140, 232, 255, 48) : IM_COL32(96, 214, 255, 22));
        dashed_rect(dl, f, col, (sel || k == over ? .005f : live[k] ? .0035f : .0025f) * h);
    }
    // The names: each touching its own frame (below it, above it, inside its top left, beside it, inside its other
    // corners), never on another part's frame, another name or the panel; the small frames first (the clock, the
    // sharpness), which have the fewest places. Where every place is taken, the one that covers least
    Rect used[HP_COUNT + 1];
    int nused = 0;
    used[nused++] = panel;
    int order[HP_COUNT];
    for (int k = 0; k < HP_COUNT; k++) order[k] = k;
    std::sort(order, order + HP_COUNT, [&](int a, int b) {
        return (fr[a].x1 - fr[a].x0) * (fr[a].y1 - fr[a].y0) < (fr[b].x1 - fr[b].x0) * (fr[b].y1 - fr[b].y0);
    });
    for (int n = 0; n < HP_COUNT; n++) {
        int k = order[n];
        bool sel = k == pick;
        Rect f = fr[k];
        // (its name, how it is - hidden, not on the screen - and the picked one's size; where that long a name has no
        // clear place, the name alone, which the frame's look and the line under the panel explain)
        char t[96], name[64];
        snprintf(name, sizeof name, "%s", T(HUD_NAME[k]));
        if (hud[k].hidden) snprintf(t, sizeof t, T("%s (hidden)"), name);
        else if (!live[k]) snprintf(t, sizeof t, T("%s (not on the screen)"), name);
        else snprintf(t, sizeof t, "%s", name);
        if (sel) {
            snprintf(t + strlen(t), sizeof t - strlen(t), "   %d%%", (int)lroundf(hud[k].k * 100));
            snprintf(name + strlen(name), sizeof name - strlen(name), "   %d%%", (int)lroundf(hud[k].k * 100));
        }
        float fs = .022f * h, th = fs * 1.24f, m = fs * .1f;
        auto cover = [](const Rect &a, const Rect &b) {  // (how much of two rectangles lies on both)
            float x = std::min(a.x1, b.x1) - std::max(a.x0, b.x0), y = std::min(a.y1, b.y1) - std::max(a.y0, b.y0);
            return x > 1.0f && y > 1.0f ? x * y : 0.0f;
        };
        // The places, as the plate's middle: below and above, slid along the frame as far as it still touches it, its
        // middle first; inside the top left; to the right and left, at the frame's top, middle and bottom; the other
        // inside corners. The first that covers nothing, else the one that covers least (another name, another part's
        // frame, much more the panel); off the screen never
        auto find = [&](const char *text, ImVec2 *at, float *plate_w) {
            float pw = font->CalcTextSizeA(fs, FLT_MAX, 0, text).x + fs * .7f;
            ImVec2 cand[40];
            int nc = 0;
            float lo = f.x0 - pw * .5f + std::min(pw, f.x1 - f.x0) * .3f, hi = f.x1 + pw * .5f - std::min(pw, f.x1 - f.x0) * .3f;
            static const float SLIDE[9] = {.5f, .375f, .625f, .25f, .75f, .125f, .875f, 0.0f, 1.0f};
            for (float y : {f.y1 + th * .5f, f.y0 - th * .5f})
                for (float t01 : SLIDE) cand[nc++] = ImVec2(lo + (hi - lo) * t01, y);
            cand[nc++] = ImVec2(f.x0 + m + pw * .5f, f.y0 + m + th * .5f);
            for (float x : {f.x1 + pw * .5f, f.x0 - pw * .5f})
                for (float y : {f.y0 + th * .5f, (f.y0 + f.y1) * .5f, f.y1 - th * .5f}) cand[nc++] = ImVec2(x, y);
            cand[nc++] = ImVec2(f.x0 + m + pw * .5f, f.y1 - m - th * .5f);
            cand[nc++] = ImVec2(f.x1 - m - pw * .5f, f.y0 + m + th * .5f);
            cand[nc++] = ImVec2(f.x1 - m - pw * .5f, f.y1 - m - th * .5f);
            float best = 1e30f;
            *at = cand[0], *plate_w = pw;
            for (int j = 0; j < nc && best > 0.0f; j++) {
                Rect r = {cand[j].x - pw * .5f, cand[j].y - th * .5f, cand[j].x + pw * .5f, cand[j].y + th * .5f, true};
                if (r.x0 < 0 || r.x1 > w || r.y0 < 0 || r.y1 > h) continue;
                float cost = cover(r, panel) * 1000.0f;
                for (int u = 1; u < nused; u++) cost += cover(r, used[u]) * 10.0f;
                for (int o = 0; o < HP_COUNT; o++)
                    if (o != k) cost += cover(r, fr[o]);
                if (cost < best) best = cost, *at = cand[j];
            }
            if (best >= 1e30f)
                at->x = std::clamp(at->x, pw * .5f, std::max(pw * .5f, w - pw * .5f)), at->y = std::clamp(at->y, th * .5f, h - th * .5f);
            return best;
        };
        ImVec2 c, c2;
        float pw, pw2, cost = find(t, &c, &pw);
        if (cost > 0.0f && strcmp(t, name) && find(name, &c2, &pw2) < cost) c = c2, pw = pw2, snprintf(t, sizeof t, "%s", name);
        Rect plate_r = {c.x - pw * .5f, c.y - th * .5f, c.x + pw * .5f, c.y + th * .5f, true};
        dl->AddRectFilled(ImVec2(plate_r.x0, plate_r.y0), ImVec2(plate_r.x1, plate_r.y1), IM_COL32(10, 14, 20, 205), fs * .3f);
        text_center(dl, font, fs, c, sel ? GLOW : hud[k].hidden || !live[k] ? fade(INK, .75f) : INK, t, w);
        if (nused < HP_COUNT + 1) used[nused++] = plate_r;
    }
}

// A button's word on its plate: on one line, smaller where it is too long; where that would make it much smaller (a small
// panel, a narrow screen), on two lines split at the space nearest its middle, when those come out larger (never after a
// one-letter word: "Diseño:" over "a distancia", not "Diseño: a" over "distancia")
void button_text(ImDrawList *dl, ImFont *font, const Rect &b, float fs, ImU32 col, const char *t) {
    float room = (b.x1 - b.x0) * .92f, wide = font->CalcTextSizeA(fs, FLT_MAX, 0, t).x, one = wide > room ? fs * room / wide : fs;
    ImVec2 c((b.x0 + b.x1) * .5f, (b.y0 + b.y1) * .5f);
    int n = (int)strlen(t), cut = -1;
    for (int k = 2; k < n - 1; k++)
        if (t[k] == ' ' && t[k - 2] != ' ' && (cut < 0 || abs(2 * k - n) < abs(2 * cut - n))) cut = k;
    if (one < fs * .8f && cut > 0 && n < 64) {
        char first[64];
        snprintf(first, sizeof first, "%.*s", cut, t);
        const char *second = t + cut + 1;
        float w2 = std::max(font->CalcTextSizeA(fs, FLT_MAX, 0, first).x, font->CalcTextSizeA(fs, FLT_MAX, 0, second).x);
        float two = std::min(std::min(fs, fs * room / std::max(1.0f, w2)), (b.y1 - b.y0) * .44f);
        if (two > one * 1.1f) {
            text_center(dl, font, two, ImVec2(c.x, c.y - two * .52f), col, first);
            text_center(dl, font, two, ImVec2(c.x, c.y + two * .52f), col, second);
            return;
        }
    }
    text_center(dl, font, one, c, col, t);
}

// A grip of the editor's panel: four arrowheads round a cross on a dark plate with a gold edge (its title strip drags it)
void grip(ImDrawList *dl, const Rect &r, ImU32 col) {
    ImVec2 c((r.x0 + r.x1) * .5f, (r.y0 + r.y1) * .5f);
    float s = std::min(r.x1 - r.x0, r.y1 - r.y0) * .5f, a = s * .74f, hw = s * .25f, t = s * .12f;
    dl->AddRectFilled(ImVec2(r.x0, r.y0), ImVec2(r.x1, r.y1), fade(DEEP, .9f), s * .25f);
    dl->AddRect(ImVec2(r.x0, r.y0), ImVec2(r.x1, r.y1), fade(col, .75f), s * .25f, 0, s * .08f);
    dl->AddLine(ImVec2(c.x - a * .6f, c.y), ImVec2(c.x + a * .6f, c.y), col, t);
    dl->AddLine(ImVec2(c.x, c.y - a * .6f), ImVec2(c.x, c.y + a * .6f), col, t);
    for (int q = 0; q < 4; q++) {
        ImVec2 d = q == 0 ? ImVec2(1, 0) : q == 1 ? ImVec2(-1, 0) : q == 2 ? ImVec2(0, 1) : ImVec2(0, -1), n(-d.y, d.x);
        ImVec2 tip(c.x + d.x * a, c.y + d.y * a), base(c.x + d.x * (a - hw * 1.6f), c.y + d.y * (a - hw * 1.6f));
        dl->AddTriangleFilled(tip, ImVec2(base.x + n.x * hw, base.y + n.y * hw), ImVec2(base.x - n.x * hw, base.y - n.y * hw), col);
    }
}
// The panel's grips, at both ends of its title strip (grab), in its measure u
void panel_grips(const Rect &grab, float u, Rect g[2]) {
    float gw = .07f * u, m = .012f * u;
    g[0] = {grab.x0 + m, grab.y0 + m * 1.4f, grab.x0 + m + gw, grab.y1 - m * .5f, true};
    g[1] = {grab.x1 - m - gw, g[0].y0, grab.x1 - m, g[0].y1, true};
}

// The windows over the editor (its Profile and Image buttons), in the game's window style: a plate, a serif title, the
// tiles, a line saying what happened or what a second tap does, the buttons (lit while held)
void window_frame(ImDrawList *dl, const Rect &win, float h, const char *title) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(ImGui::GetIO().DisplaySize.x, h), IM_COL32(0, 0, 0, 110));
    plate(dl, win, .005f * h, 1.0f, false);
    ImFont *serif = ImGui::GetIO().Fonts->Fonts.Size > 1 ? ImGui::GetIO().Fonts->Fonts[1] : ImGui::GetFont();
    text_center(dl, serif, .045f * h, ImVec2((win.x0 + win.x1) * .5f, win.y0 + .05f * h), GLOW, title);
}
void window_line(ImDrawList *dl, ImFont *font, const Rect &win, float y, float h, const char *t, ImU32 col) {
    float fs = .026f * h, room = (win.x1 - win.x0) * .94f, tw = font->CalcTextSizeA(fs, FLT_MAX, 0, t).x;
    if (tw > room) fs *= room / tw;
    text_center(dl, font, fs, ImVec2((win.x0 + win.x1) * .5f, y), col, t);
}
void window_button(ImDrawList *dl, ImFont *font, const Rect &b, float h, const char *t, bool lit, bool off, bool armed) {
    plate(dl, b, .0035f * h, off ? .45f : 1.0f, lit && !off);
    if (armed) dl->AddRect(ImVec2(b.x0 - .003f * h, b.y0 - .003f * h), ImVec2(b.x1 + .003f * h, b.y1 + .003f * h),
                           fade(RED, .65f + .35f * sinf(SDL_GetTicksNS() / 1e9f * 6)), 0, 0, .005f * h);
    button_text(dl, font, b, .03f * h, fade(armed ? GLOW : INK, off ? .45f : 1.0f), t);
}
void draw_profiles(ImDrawList *dl, ImFont *font, const State &s, float w, float h) {
    Rect win, slot[PROFILES_N], btn[PA_COUNT];
    float say_y;
    prof_window(w, h, &win, slot, btn, &say_y);
    window_frame(dl, win, h, T("Control profiles"));
    for (int i = 0; i < PROFILES_N; i++) {
        const Rect &r = slot[i];
        bool pick = i == s.prof_pick, used = s.prof_used[i], use = i + 1 == s.open_slot, editing = i + 1 == s.layout.profile;
        plate(dl, r, .0035f * h, used || editing ? 1.0f : .6f, pick);
        if (pick) dl->AddRect(ImVec2(r.x0 - .004f * h, r.y0 - .004f * h), ImVec2(r.x1 + .004f * h, r.y1 + .004f * h),
                              fade(GLOW, .65f + .35f * sinf(SDL_GetTicksNS() / 1e9f * 6)), 0, 0, .006f * h);
        char num[8];
        snprintf(num, sizeof num, "%d", i + 1);
        float cx = (r.x0 + r.x1) * .5f, rh = r.y1 - r.y0;
        text_center(dl, font, rh * .34f, ImVec2(cx, r.y0 + rh * .3f), pick ? GLOW : used || editing ? GOLD : fade(INK, .5f), num);
        int kind = editing ? s.layout.kind : s.prof_kind[i];
        const char *what = used || editing ? T(kind == KIND_EMU ? "Emulator style" : "Ours") : T("Empty");
        float fs = rh * .13f, tw = font->CalcTextSizeA(fs, FLT_MAX, 0, what).x, room = (r.x1 - r.x0) * .9f;
        text_center(dl, font, tw > room ? fs * room / tw : fs, ImVec2(cx, r.y0 + rh * .63f), used || editing ? INK : fade(INK, .55f), what);
        const char *tag = editing ? T("Editing") : use ? T("In use") : nullptr;
        if (tag) {
            float ts = rh * .12f, tww = font->CalcTextSizeA(ts, FLT_MAX, 0, tag).x;
            if (tww > room) ts *= room / tww;
            text_center(dl, font, ts, ImVec2(cx, r.y0 + rh * .84f), GLOW, tag);
        }
    }
    window_line(dl, font, win, say_y, h, s.prof_say, s.prof_arm >= 0 ? GLOW : INK);
    const char *const LABEL[PA_COUNT] = {"Load", "Save here", "New: ours", "New: emulator style", "Delete", "Close"};
    int n = s.prof_pick + 1;
    bool used = s.prof_used[s.prof_pick];
    for (int i = 0; i < PA_COUNT; i++) {
        bool off = (i == PA_LOAD && (!used || n == s.layout.profile)) || (i == PA_DELETE && (!used || n == s.open_slot || n == s.layout.profile));
        window_button(dl, font, btn[i], h, T(LABEL[i]), s.prof_btn == i, off, s.prof_arm == i);
    }
}
void draw_pictures(ImDrawList *dl, ImFont *font, const State &s, float w, float h) {
    Rect win, tile[IMG_PAGE], btn[IA_COUNT];
    float say_y;
    img_window(w, h, &win, tile, btn, &say_y);
    int c = s.sel >= 0 && s.sel < C_COUNT ? s.sel : -1;
    char title[96];
    snprintf(title, sizeof title, T("Picture for: %s"), c < 0 ? "" : c == C_STICK && s.img_knob ? T("the stick's knob")
                                                        : c == C_MPAD && s.img_minus ? T("the menu pad's Minus")
                                                        : is_combo(c) ? T("Combined button") : T(DEFS[c].name));
    window_frame(dl, win, h, title);
    for (int i = 0; i < IMG_PAGE; i++) {
        int k = s.img_page * IMG_PAGE + i;
        const Rect &r = tile[i];
        if (k >= s.img_n) {
            plate(dl, r, .0035f * h, .35f, false);
            continue;
        }
        bool on = c >= 0 && !strcmp(img_target(s, c), s.img_names[k].n);
        plate(dl, r, .0035f * h, 1.0f, on);
        Rect in = {r.x0 + .012f * h, r.y0 + .012f * h, r.x1 - .012f * h, r.y1 - .04f * h, true};
        if (ImTextureData *t = pic_texture(s.img_names[k].n)) pic_in_rect(dl, t, in, 1.0f);
        else text_center(dl, font, .024f * h, ImVec2((r.x0 + r.x1) * .5f, (in.y0 + in.y1) * .5f), fade(INK, .6f), "?");
        float fs = .018f * h, tw = font->CalcTextSizeA(fs, FLT_MAX, 0, s.img_names[k].n).x, room = (r.x1 - r.x0) * .92f;
        text_center(dl, font, tw > room ? fs * room / tw : fs, ImVec2((r.x0 + r.x1) * .5f, r.y1 - .02f * h), on ? GLOW : INK, s.img_names[k].n);
    }
    char line[200];
    int pages = std::max(1, (s.img_n + IMG_PAGE - 1) / IMG_PAGE);
    if (!s.img_n) snprintf(line, sizeof line, "%s", T("No pictures yet: Add pictures copies yours in (PNG or JPG). They are your own responsibility."));
    else if (c < 0) snprintf(line, sizeof line, T("Page %d of %d. The pictures you add are your own responsibility."), s.img_page + 1, pages);
    else {  // (1.1, A9: the name that puts a picture added on this button by itself, and on it with one weapon only)
        const char *key = pic_key_name(c == C_STICK && s.img_knob ? PIC_KNOB : c == C_MPAD && s.img_minus ? C_MMINUS : c);
        int wn = g_weapon_now.load();
        const char *code = wn >= 0 && WEAPON_CODE[wn][0] ? WEAPON_CODE[wn] : "bow";
        snprintf(line, sizeof line, T("Page %d of %d. Added named %s.png, a picture goes here by itself; %s-%s.png, with that weapon only."),
                 s.img_page + 1, pages, key, code, key);
    }
    window_line(dl, font, win, say_y, h, line, INK);
    const char *const LABEL[IA_COUNT] = {"No picture", "<", ">",
                                         c == C_MPAD ? (s.img_minus ? "For: Minus" : "For: pad") : s.img_knob ? "For: knob" : "For: base",
                                         c >= 0 && (s.layout.letters >> (c == C_MPAD && s.img_minus ? C_MMINUS : c) & 1) ? "Letters: on" : "Letters: off",
                                         "Add pictures", "Close"};
    for (int i = 0; i < IA_COUNT; i++) {
        bool off = (i == IA_NONE && (c < 0 || !img_target(s, c)[0])) || ((i == IA_PREV || i == IA_NEXT) && pages < 2) ||
                   (i == IA_KNOB && !img_has_part(c)) || (i == IA_LETTERS && (c < 0 || c == C_STICK));
        window_button(dl, font, btn[i], h, T(LABEL[i]), s.img_btn == i, off, false);
    }
}

// (1.2.1) The item wheel's stand-in in an editor, while it is on: where it opens and at its size, its ring under the
// HUD's frames, its plate over them (parts: item_wheel_panel.h kPreview*); its size on its plate while it is picked
void draw_wheel_stand_in(ImDrawList *dl, const State &s, float w, float h, int parts) {
    if (!wheel_edited()) return;
    item_wheel::State ws = wheel_state(s.layout, w, h);
    item_wheel::Look look;  // (the touch controls' colours, as runtime/item_wheel.cpp's)
    look.plate = IM_COL32(10, 14, 20, 255), look.plate_lit = IM_COL32(24, 84, 124, 255), look.rim = IM_COL32(28, 76, 110, 255);
    look.gold = IM_COL32(96, 214, 255, 255), look.ink = IM_COL32(248, 252, 255, 255), look.dim = IM_COL32(168, 194, 214, 255);
    look.glow = IM_COL32(174, 242, 255, 255);
    const bool sel = s.sel == SEL_WHEEL;
    char label[96];
    const int asked = (int)lroundf(s.layout.wheel_k * 100), fits = (int)lroundf(ws.k * 100);
    if (!sel) snprintf(label, sizeof label, "%s", T("Item wheel: where it opens"));
    else if (fits < asked) snprintf(label, sizeof label, "%s  %d%%  (%s %d%%)", T("Item wheel: where it opens"), asked, T("fits"), fits);
    else snprintf(label, sizeof label, "%s  %d%%", T("Item wheel: where it opens"), asked);
    item_wheel::Preview(dl, w, h, sel ? .75f + .25f * sinf(SDL_GetTicksNS() / 1e9f * 6) : .8f, look, ws, label, sel, parts);
}

// The monster health bars in an editor (runtime/hunt_overlay.cpp draws them, or a stand-in outside a quest, under the
// editor's dimming): framed and named as the FPS counter, their size beside the name while picked
void draw_bars_frame(ImDrawList *dl, ImFont *font, const State &s, float w, float h) {
    Rect bars;
    if (!bars_frame(w, h, &bars)) return;
    bool sel = s.sel == SEL_BARS;
    Rect f = {bars.x0 - .008f * h, bars.y0 - .006f * h, bars.x1 + .008f * h, bars.y1 + .006f * h, true};
    dashed_rect(dl, f, sel ? fade(GLOW, .65f + .35f * sinf(SDL_GetTicksNS() / 1e9f * 6)) : IM_COL32(96, 214, 255, 210),
                (sel ? .005f : .0035f) * h);
    char t[96];
    if (sel) snprintf(t, sizeof t, "%s  %d%%", T("Monster health bars"), (int)lroundf(s.layout.bars_k * 100));
    else snprintf(t, sizeof t, "%s", T("Monster health bars"));
    float fs = .022f * h, ny = f.y1 + fs * .8f > h ? f.y0 - fs * .8f : f.y1 + fs * .8f;
    ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, t);
    ImVec2 c(std::clamp((f.x0 + f.x1) * .5f, ts.x * .5f + fs * .4f, w - ts.x * .5f - fs * .4f), ny);
    dl->AddRectFilled(ImVec2(c.x - ts.x * .5f - fs * .35f, c.y - fs * .62f), ImVec2(c.x + ts.x * .5f + fs * .35f, c.y + fs * .62f),
                      IM_COL32(10, 14, 20, 205), fs * .3f);
    text_center(dl, font, fs, c, sel ? GLOW : INK, t, w);
}

// The editor: the game's HUD parts framed where they are (where they would be when they aren't drawn: outside a hunt,
// hidden), named below them on a dark plate, the picked one pulsing with its size; the touch controls over them, with
// their names (with the touch controls' HUD); a part and a control over each other both red; the panel, and a line under
// it for what the player should know (the item bar can't be hidden with the touch controls, a hidden part a tap no
// longer works, the frames outside a hunt)
void draw_editor(ImDrawList *dl, ImFont *font, const State &s, float w, float h) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(w, h), IM_COL32(0, 0, 0, 96));
    bool touch = edit_controls(s);
    const HudVals *hud = s.layout.hud[s.edit_prof];
    Rect panel, btn[E_COUNT], grab;
    float u = editor_panel(s.epanel, w, h, &panel, btn, &grab);
    Rect fr[HP_COUNT];
    bool live[HP_COUNT], any_live = false, red_part[HP_COUNT] = {}, red_ctl[C_COUNT] = {};
    for (int k = 0; k < HP_COUNT; k++) fr[k] = part_frame(k, s.edit_prof, w, h, &live[k]), any_live |= live[k];
    // (a part shown on a control's place, where it isn't with the factory's places of both: a fresh layout warns of
    // nothing, the player's own move or size does)
    Layout factory = defaults(s.layout.kind);
    const float FACTORY[3] = {0.0f, 0.0f, 1.0f};
    for (int k = 0; k < HP_COUNT && touch; k++) {
        if (hud[k].hidden) continue;
        bool unused;
        Rect f0 = part_frame(k, s.edit_prof, w, h, &unused, FACTORY);
        for (int i = 0; i < C_COUNT; i++)
            if (editor_shows(i) && control_on(s.layout, i, fr[k], w, h) && !control_on(factory, i, f0, w, h))
                red_part[k] = red_ctl[i == C_MPAD || of_mpad(i) ? C_MPAD : i] = true;
    }
    draw_wheel_stand_in(dl, s, w, h, item_wheel::kPreviewRing);  // (1.2.1)
    draw_part_frames(dl, font, hud, s.sel >= ZONE_SEL ? s.sel - ZONE_SEL : -1, -1, fr, live, red_part, panel, w, h);
    draw_wheel_stand_in(dl, s, w, h, item_wheel::kPreviewPlate);  // (1.2.1: over the frames, under the controls)
    // (the floating stick: how far from its place a thumb brings it, dashed)
    if (touch && floating_stick() && in_editor(C_STICK)) {
        Geo g = place(s.layout, C_STICK, w, h);
        float reach = stick_reach(g, h);
        for (int k = 0; k < 48; k += 2)
            dl->PathArcTo(g.c, reach, k * PI / 24, (k + 1) * PI / 24, 4), dl->PathStroke(fade(GOLD, .55f), ImDrawFlags_None, .003f * h);
        text_center(dl, font, .02f * h, ImVec2(g.c.x, std::max(g.c.y - reach - .02f * h, .02f * h)), fade(GOLD, .8f), T("Floating stick"), w);
    }
    for (int i = 0; i < C_COUNT && touch; i++) {
        if (!laid(i) || !in_editor(i)) continue;  // (the controls no longer there stay in the file's order only)
        bool hid = hideable(i) && (s.layout.off >> i & 1);  // (the emulator-style layout's, hidden: faded)
        control(dl, font, s.layout, i, w, h, s, hid ? .35f : 1.0f);
        if (i == C_MPAD)  // (its tabs and Minus with it, where it puts them)
            for (int j = C_ML; j <= C_MMINUS; j++)
                if (mpad_member(j)) control(dl, font, s.layout, j, w, h, s, 1.0f);
        Geo g = place(s.layout, i, w, h);
        float rr = i == C_ATTACK ? g.r * PILL_HALF * .75f + g.r : i == C_MPAD ? MPAD_BELOW * s.layout.scale[i] * h : g.r;
        if (red_ctl[i]) {  // (a part of the HUD on it: red round it)
            if (i == C_ATTACK) {
                capsule_path(dl, g.c, g.r * PILL_HALF, g.r * 1.3f);
                dl->PathStroke(fade(RED, .9f), ImDrawFlags_Closed, .005f * h);
            } else if (i == C_CORNER) {
                band_path(dl, g, 0, g.r * BAND_LEN, g.r * BAND_T * 1.3f, true, true);
                dl->PathStroke(fade(RED, .9f), ImDrawFlags_Closed, .005f * h);
            } else {
                dl->AddCircle(g.c, g.r * (i == C_MPAD ? MPAD_GRAB : 1.32f), fade(RED, .9f), 48, .005f * h);
            }
        }
        if (i == s.sel) {
            float t = SDL_GetTicksNS() / 1e9f, pulse_a = .65f + .35f * sinf(t * 6);
            if (i == C_ATTACK) {
                capsule_path(dl, g.c, g.r * PILL_HALF, g.r * 1.22f);
                dl->PathStroke(fade(GLOW, pulse_a), ImDrawFlags_Closed, .006f * h);
            } else if (i == C_CORNER) {
                band_path(dl, g, 0, g.r * BAND_LEN, g.r * BAND_T * 1.2f, true, true);
                dl->PathStroke(fade(GLOW, pulse_a), ImDrawFlags_Closed, .006f * h);
            } else {
                dl->AddCircle(g.c, g.r * 1.25f, fade(GLOW, pulse_a), 48, .006f * h);
            }
        }
        if (i == C_CORNER) {  // (its name above its upright part, its size beside it)
            ImVec2 top = band_point(g, g.r * BAND_LEN, 0);
            float ny = top.y - g.r * BAND_T - .03f * h;
            text_center(dl, font, .024f * h, ImVec2(top.x - g.r * .22f, ny), i == s.sel ? GLOW : INK, T(DEFS[i].name), w);
            if (i == s.sel) {
                char pct[16];
                snprintf(pct, sizeof pct, "%d%%", (int)lroundf(s.layout.scale[i] * 100));
                text_center(dl, font, .03f * h, ImVec2(top.x - g.r * .22f, ny - .035f * h), GLOW, pct, w);
            }
            continue;
        }
        // its name below it, or above it near the bottom edge, or beside it in a column at an edge (the control below
        // would be under it); the selected one's size on the other side
        char own[64];
        if (is_combo(i)) combo_label(i, own, sizeof own);
        else snprintf(own, sizeof own, "%s", T(DEFS[i].name));
        if (hid) snprintf(own + strlen(own), sizeof own - strlen(own), " %s", T("(hidden)"));
        const char *t = own;
        float fs = .024f * h;
        ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, t);
        float side = DEFS[i].right ? -1.0f : 1.0f, tx = g.c.x + side * (g.r * 1.3f + ts.x * .5f);
        bool beside = s.layout.x[i] < .12f && i != C_ATTACK && i != C_STICK && i != C_MPAD;
        for (int j = 0; j < C_COUNT && beside; j++) {  // (not over another control: then below or above it)
            if (j == i || !laid(j) || !in_editor(j)) continue;
            Geo o = place(s.layout, j, w, h);
            if (j == C_CORNER) continue;
            if (j == C_ATTACK) {  // (a thin tilted capsule: the label's corners, edges and middle against its axis)
                for (int k = 0; k < 9; k++)
                    if (pill_distance(o, tx + (k % 3 - 1) * ts.x * .5f, g.c.y + (k / 3 - 1) * fs * .6f) < o.r) beside = false;
                continue;
            }
            if (fabsf(o.c.x - tx) < ts.x * .5f + o.r && fabsf(o.c.y - g.c.y) < fs * .6f + o.r) beside = false;
        }
        if (beside) {
            text_center(dl, font, fs, ImVec2(tx, g.c.y), i == s.sel ? GLOW : INK, t, w);
            if (i == s.sel) {
                char pct[16];
                snprintf(pct, sizeof pct, "%d%%", (int)lroundf(s.layout.scale[i] * 100));
                text_center(dl, font, .03f * h, ImVec2(tx, g.c.y + .035f * h), GLOW, pct, w);
            }
            continue;
        }
        bool above = g.c.y + rr + .05f * h > h;
        float ny = above ? g.c.y - rr - .03f * h : g.c.y + rr + .03f * h, py = above ? g.c.y + rr + .035f * h : g.c.y - rr - .035f * h;
        if (py > h - .02f * h || py < .02f * h) py = g.c.y;
        text_center(dl, font, .024f * h, ImVec2(g.c.x, ny), i == s.sel ? GLOW : INK, t, w);
        if (i == s.sel) {
            char pct[16];
            snprintf(pct, sizeof pct, "%d%%", (int)lroundf(s.layout.scale[i] * 100));
            text_center(dl, font, .03f * h, ImVec2(g.c.x, py), GLOW, pct, w);
        }
    }
    Rect fps;  // (the FPS counter, while it shows: framed, named, picked like a part)
    if (fps_frame(w, h, &fps)) {
        bool sel = s.sel == SEL_FPS;
        Rect f = {fps.x0 - .006f * h, fps.y0 - .006f * h, fps.x1 + .006f * h, fps.y1 + .006f * h, true};
        dashed_rect(dl, f, sel ? fade(GLOW, .65f + .35f * sinf(SDL_GetTicksNS() / 1e9f * 6)) : IM_COL32(96, 214, 255, 210), (sel ? .005f : .0035f) * h);
        float fs = .022f * h, ny = f.y1 + fs * .8f > h ? f.y0 - fs * .8f : f.y1 + fs * .8f;
        ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, T("FPS counter"));
        ImVec2 c(std::clamp((f.x0 + f.x1) * .5f, ts.x * .5f + fs * .4f, w - ts.x * .5f - fs * .4f), ny);
        dl->AddRectFilled(ImVec2(c.x - ts.x * .5f - fs * .35f, c.y - fs * .62f), ImVec2(c.x + ts.x * .5f + fs * .35f, c.y + fs * .62f),
                          IM_COL32(10, 14, 20, 205), fs * .3f);
        text_center(dl, font, fs, c, sel ? GLOW : INK, T("FPS counter"), w);
    }
    draw_bars_frame(dl, font, s, w, h);  // (the monster health bars, while they are on: framed, named, picked like a part)
    int part = s.sel >= ZONE_SEL ? s.sel - ZONE_SEL : -1;
    int ctl = s.sel >= 0 && s.sel < C_COUNT ? s.sel : -1;
    float line = .004f * u;
    plate(dl, panel, line, 1.0f, false);
    // (the panel picked: pulsing round it, its grips lit, its size by the right one)
    bool picked = s.sel == SEL_PANEL;
    if (picked) {
        float pulse_a = .65f + .35f * sinf(SDL_GetTicksNS() / 1e9f * 6), m = .004f * h;
        dl->AddRect(ImVec2(panel.x0 - m, panel.y0 - m), ImVec2(panel.x1 + m, panel.y1 + m), fade(GLOW, pulse_a), 0, 0, .006f * h);
    }
    Rect grips[2];
    panel_grips(grab, u, grips);
    for (const Rect &g : grips) grip(dl, g, picked ? GLOW : GOLD);
    ImFont *title = ImGui::GetIO().Fonts->Fonts.Size > 1 ? ImGui::GetIO().Fonts->Fonts[1] : font;  // (the serif: overlay.cpp)
    text_center(dl, title, .034f * u, ImVec2((panel.x0 + panel.x1) * .5f, panel.y0 + .045f * u), GLOW, T("Controls and HUD"));
    if (picked) {
        char pct[16];
        snprintf(pct, sizeof pct, "%d%%", (int)lroundf(std::clamp(s.epanel.k, EPANEL_MIN, 1.0f) * 100));
        float pf = .03f * u, pw = font->CalcTextSizeA(pf, FLT_MAX, 0, pct).x;
        text_center(dl, font, pf, ImVec2(grips[1].x0 - .012f * u - pw * .5f, panel.y0 + .045f * u), GLOW, pct);
    }
    const char *say = T(picked              ? "The panel: drag its title to move it  -  pinch or use - / + for its size"
                        : s.sel == SEL_FPS  ? "The FPS counter: drag it to move it  -  Reset puts it back at the top"
                        : s.sel == SEL_BARS ? "The monster health bars: drag to move them  -  pinch or use - / + for their size  -  Reset puts them back"
                        : s.sel == SEL_WHEEL ? "The item wheel: drag it where it should open, a pinch or - / + for its size  -  Reset puts it back in the middle"
                        : s.sel == C_MPAD   ? "Shows while a menu of the game's is open - drag to move, pinch or use - / + for its size"
                        : part >= 0 && hud[part].hidden ? "Hidden: Show brings it back"
                        : ctl >= 0 && hideable(ctl) && (s.layout.off >> ctl & 1) ? "Hidden: Show brings it back"
                        : s.sel >= 0        ? "Drag to move  -  pinch or use - / + for its size"
                                            : "Tap a control or a part of the game's screen to pick it, drag it to move it");
    float ss = .022f * u, room = grips[1].x0 - grips[0].x1 - .024f * u, wide = font->CalcTextSizeA(ss, FLT_MAX, 0, say).x;
    if (wide > room) ss *= room / wide;  // (a narrow screen, a long sentence: on one line, smaller)
    text_center(dl, font, ss, ImVec2((panel.x0 + panel.x1) * .5f, panel.y0 + .078f * u), INK, say);
    static const char *const STYLE_LABEL[STYLE_COUNT] = {"Attacks: pill", "Attacks: buttons", "Attacks: corner"};
    bool shown_hidden = (part >= 0 && hud[part].hidden) || (ctl >= 0 && hideable(ctl) && (s.layout.off >> ctl & 1));
    char prof_label[64];
    snprintf(prof_label, sizeof prof_label, T(s.layout.kind == KIND_EMU ? "Profile %d: emulator style" : "Profile %d: ours"), s.layout.profile);
    const char *const LABEL[E_COUNT] = {"-", "+", shown_hidden ? "Show" : "Hide", "Reset",
                                        ctl >= 0 && (s.layout.hold >> ctl & 1) ? "Hold: On" : "Hold: Off", "Picture", prof_label,
                                        ranged_layout() ? "Layout: ranged" : "Layout: melee", STYLE_LABEL[s.layout.style],
                                        touch ? "HUD: touch" : "HUD: controller", "Defaults", "Cancel", "Save"};
    for (int i = 0; i < E_COUNT; i++) {
        if (!btn[i].ok) continue;
        bool off = ((i == E_SMALLER || i == E_BIGGER) && ((s.sel < 0 && !picked && s.sel != SEL_BARS && s.sel != SEL_WHEEL) || s.sel == SEL_FPS)) ||
                   (i == E_RESET && s.sel < 0 && !picked && s.sel != SEL_FPS && s.sel != SEL_BARS && s.sel != SEL_WHEEL) ||
                   (i == E_HIDE && !(part >= 0 && hud_hide_ok(s.edit_prof, part)) && !(ctl >= 0 && hideable(ctl))) ||
                   (i == E_HOLD && !holdable(ctl)) || (i == E_IMAGE && !image_ok(ctl)) || ((i == E_SET || i == E_STYLE) && !touch) ||
                   (i == E_STYLE && ranged_layout());
        bool lit = false;
        for (const Finger &f : s.f)
            if (f.kind == F_MENU && f.ctl == i) lit = true;
        plate(dl, btn[i], line * .8f, off ? .45f : 1.0f, lit && !off);
        bool on = i == E_HOLD && ctl >= 0 && (s.layout.hold >> ctl & 1) && !off;  // (the switch on: lit)
        button_text(dl, font, btn[i], (i < E_HIDE ? .05f : .028f) * u, fade(i == E_SAVE || on ? GLOW : INK, off ? .45f : 1.0f),
                    i == E_PROFILES ? prof_label : T(LABEL[i]));
    }
    // (what the player should know: about the part picked first, else a hidden part a tap no longer works, else why the
    // frames show outside a hunt)
    const char *note = nullptr;
    int hidden_tap = touch && hud[HP_ARTS].hidden ? HP_ARTS : -1;
    if (touch && part == HP_ITEMS) note = "Without the item bar, items can't be picked or used with a finger: only with the game's buttons";
    else if (touch && part == HP_ARTS && hud[part].hidden) hidden_tap = part;
    if (!note && hidden_tap == HP_ARTS) note = "Hidden: no tap performs the Hunter Arts - the game's own buttons for them do";
    if (!note && !any_live && s.sel < 0) note = "Outside a hunt the frames show where each part goes";
    bool told = SDL_GetTicksNS() < s.note_until;  // (what a profile's action did: before anything else, for a while)
    if (told || note) {
        const char *t = told ? s.note : T(note);
        float fs = .022f * h, tw = font->CalcTextSizeA(fs, FLT_MAX, 0, t).x, maxw = std::max((panel.x1 - panel.x0) * .96f, w * .6f);
        if (tw > maxw) fs *= maxw / tw, tw = maxw;
        ImVec2 c((panel.x0 + panel.x1) * .5f, panel.y1 + fs * 1.1f);  // (under the panel, above it at the bottom edge)
        if (c.y + fs * .75f > h) c.y = panel.y0 - fs * 1.1f;
        c.x = std::clamp(c.x, tw * .5f + fs * .5f, std::max(tw * .5f + fs * .5f, w - tw * .5f - fs * .5f));
        dl->AddRectFilled(ImVec2(c.x - tw * .5f - fs * .5f, c.y - fs * .75f), ImVec2(c.x + tw * .5f + fs * .5f, c.y + fs * .75f),
                          IM_COL32(28, 20, 15, 215), fs * .3f);
        text_center(dl, font, fs, c, GOLD, t);
    }
    if (s.prof_open) draw_profiles(dl, font, s, w, h);  // (a window over it: the profiles, the pictures)
    else if (s.img_open) draw_pictures(dl, font, s, w, h);
}

#ifndef __ANDROID__
// The game's B as the controller in use marks it ([Controls] ButtonIcons; FaceButtons: overlay_face_position), on the
// touch controls' badge: on the HUD editor's Cancel, which it presses too
void pad_b_badge(ImDrawList *dl, ImFont *font, ImVec2 c, float r, int icons) {
    int at = overlay_face_position(1) & 3;  // (0 the bottom button, 1 the right one, 2 the left, 3 the top)
    if (icons != 2) {
        static const char *const XBOX[4] = {"A", "B", "X", "Y"}, *const SWITCH[4] = {"B", "A", "Y", "X"};
        badge(dl, font, c, r, (icons == 1 ? SWITCH : XBOX)[at], 1.0f);
        return;
    }
    dl->AddCircleFilled(c, r, IM_COL32(8, 12, 18, 255), 20);  // (PlayStation's: its shapes)
    dl->AddCircle(c, r, GOLD, 20, r * .14f);
    float q = r * .45f, t = r * .16f;
    if (at == 0) {
        dl->AddLine(ImVec2(c.x - q, c.y - q), ImVec2(c.x + q, c.y + q), INK, t);
        dl->AddLine(ImVec2(c.x - q, c.y + q), ImVec2(c.x + q, c.y - q), INK, t);
    } else if (at == 1) {
        dl->AddCircle(c, q, INK, 20, t);
    } else if (at == 2) {
        dl->AddRect(ImVec2(c.x - q, c.y - q), ImVec2(c.x + q, c.y + q), INK, 0, 0, t);
    } else {
        dl->AddTriangle(ImVec2(c.x, c.y - q), ImVec2(c.x + q, c.y + q * .75f), ImVec2(c.x - q, c.y + q * .75f), INK, t);
    }
}
// A key of the keyboard in the badge's look, as tall as its disc (r: half its height) and as wide as its name, its middle
// at c; and its width
float key_badge_width(ImFont *font, float r, const char *name) {
    return std::max(r * 2.0f, font->CalcTextSizeA(r * 1.15f, FLT_MAX, 0, name).x + r * 1.1f);
}
void key_badge(ImDrawList *dl, ImFont *font, ImVec2 c, float r, const char *name) {
    float w = key_badge_width(font, r, name), k = r * .45f;
    ImVec2 a(c.x - w * .5f, c.y - r), b(c.x + w * .5f, c.y + r);
    dl->AddRectFilled(a, b, IM_COL32(8, 12, 18, 255), k);
    dl->AddRect(a, b, GOLD, k, 0, r * .14f);
    ImVec2 ts = font->CalcTextSizeA(r * 1.15f, FLT_MAX, 0, name);
    dl->AddText(font, r * 1.15f, ImVec2(c.x - ts.x * .5f, c.y - ts.y * .52f), INK, name);
}

// The HUD editor: every part framed and named as in the touch layout editor (draw_part_frames: where it is drawn, or
// where it would be), the one under the pointer brighter, the picked one pulsing with its size; the panel (icons:
// [Controls] ButtonIcons), and a line under it for what the player should know (a hidden part, the frames outside a
// hunt)
void draw_hud_editor(ImDrawList *dl, ImFont *font, const State &s, float w, float h, int icons) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(w, h), IM_COL32(0, 0, 0, 96));
    const HudVals *hud = s.layout.hud[HUD_PLAIN];
    Rect panel, btn[H_COUNT];
    hud_panel(w, h, &panel, btn);
    Rect fr[HP_COUNT];
    bool live[HP_COUNT], any_live = false, red[HP_COUNT] = {};
    for (int k = 0; k < HP_COUNT; k++) fr[k] = part_frame(k, HUD_PLAIN, w, h, &live[k]), any_live |= live[k];
    int part = s.sel >= ZONE_SEL ? s.sel - ZONE_SEL : -1;
    int over = s.hud_drag < 0 && s.hud_btn < 0 ? hud_over(s.hud_px, s.hud_py, w, h) : -1;
    draw_wheel_stand_in(dl, s, w, h, item_wheel::kPreviewRing);  // (1.2.1)
    draw_part_frames(dl, font, hud, part, over, fr, live, red, panel, w, h);
    draw_wheel_stand_in(dl, s, w, h, item_wheel::kPreviewPlate);  // (1.2.1: over the frames)
    Rect fps;  // (the FPS counter, while it shows)
    if (fps_frame(w, h, &fps)) {
        bool sel = s.sel == SEL_FPS;
        Rect f = {fps.x0 - .006f * h, fps.y0 - .006f * h, fps.x1 + .006f * h, fps.y1 + .006f * h, true};
        dashed_rect(dl, f, sel ? fade(GLOW, .65f + .35f * sinf(SDL_GetTicksNS() / 1e9f * 6)) : IM_COL32(96, 214, 255, 210), (sel ? .005f : .0035f) * h);
        float fs = .022f * h;
        text_center(dl, font, fs, ImVec2((f.x0 + f.x1) * .5f, f.y1 + fs * .8f > h ? f.y0 - fs * .8f : f.y1 + fs * .8f), sel ? GLOW : INK, T("FPS counter"), w);
    }
    draw_bars_frame(dl, font, s, w, h);  // (the monster health bars, while they are on)
    float line = .004f * h, mid = (panel.x0 + panel.x1) * .5f;
    plate(dl, panel, line, 1.0f, false);
    text_center(dl, font, .034f * h, ImVec2(mid, panel.y0 + .045f * h), GLOW, T("Move the HUD"));
    const char *say = T(part >= 0 && hud[part].hidden ? "Hidden: Show brings it back"
                        : s.sel == SEL_BARS           ? "The monster health bars: drag to move them  -  the wheel or - / + for their size  -  Reset puts them back"
                        : s.sel == SEL_WHEEL          ? "The item wheel: drag it where it should open, the mouse wheel or - / + for its size  -  Reset puts it back in the middle"
                        : part >= 0                   ? "Drag to move  -  the wheel or - / + for its size"
                                                      : "Click a part to pick it, drag it to move it");
    float ss = .022f * h, room = (panel.x1 - panel.x0) * .94f, wide = font->CalcTextSizeA(ss, FLT_MAX, 0, say).x;
    if (wide > room) ss *= room / wide;  // (a narrow window, a long sentence: on one line, smaller)
    text_center(dl, font, ss, ImVec2(mid, panel.y0 + .078f * h), INK, say);
    char prof_label[64];
    snprintf(prof_label, sizeof prof_label, T(s.layout.kind == KIND_EMU ? "Profile %d: emulator style" : "Profile %d: ours"), s.layout.profile);
    const char *const LABEL[H_COUNT] = {"-", "+", part >= 0 && hud[part].hidden ? "Show" : "Hide", "Reset", prof_label, "Defaults", "Cancel", "Save"};
    // (on Cancel what cancels it too: a controller's B when a controller is read and was the last thing used
    // (host_input.c), else Esc)
    bool pad_b = g_hud_pad && overlay_last_input() == USED_PAD;
    for (int i = 0; i < H_COUNT; i++) {
        if (!btn[i].ok) continue;
        bool off = i <= H_RESET && part < 0 && !(i == H_RESET && s.sel == SEL_FPS) &&
                   !(i != H_HIDE && (s.sel == SEL_BARS || s.sel == SEL_WHEEL));  // (what is picked: nothing yet; the bars and
                                                                                 // the item wheel: no Hide, their switch is the menu's)
        bool lit = !off && (s.hud_btn == i || (s.hud_btn < 0 && s.hud_drag < 0 && btn[i].in(s.hud_px, s.hud_py)));
        plate(dl, btn[i], line * .8f, off ? .45f : 1.0f, lit);
        float br = i == H_CANCEL ? std::min(.022f * h, (btn[i].y1 - btn[i].y0) * .3f) : 0.0f;
        float bw = br > 0 ? pad_b ? br * 2 : key_badge_width(font, br, "Esc") : 0.0f;  // (the badge's width)
        float bs = (i < 2 ? .05f : .028f) * h, broom = (btn[i].x1 - btn[i].x0) * .92f - bw * 1.1f,
              bwide = font->CalcTextSizeA(bs, FLT_MAX, 0, i == H_PROFILES ? prof_label : T(LABEL[i])).x;
        if (bwide > broom) bs *= broom / bwide;
        text_center(dl, font, bs, ImVec2((btn[i].x0 + btn[i].x1) * .5f - bw * .55f, (btn[i].y0 + btn[i].y1) * .5f),
                    fade(i == H_SAVE ? GLOW : INK, off ? .45f : 1.0f), i == H_PROFILES ? prof_label : T(LABEL[i]));
        ImVec2 at(btn[i].x1 - br * .6f - bw * .5f, (btn[i].y0 + btn[i].y1) * .5f);
        if (br > 0 && pad_b) pad_b_badge(dl, font, at, br, icons);
        else if (br > 0) key_badge(dl, font, at, br, "Esc");
    }
    // (what the player should know: no part on the screen - outside a hunt, a menu over it -, where the frames are)
    bool told = SDL_GetTicksNS() < s.note_until;  // (what a profile's action did, for a while)
    if (told || (!any_live && part < 0)) {
        const char *t = told ? s.note : T("Outside a hunt the frames show where each part goes");
        float fs = .022f * h, tw = font->CalcTextSizeA(fs, FLT_MAX, 0, t).x, maxw = (panel.x1 - panel.x0) * .96f;
        if (tw > maxw) fs *= maxw / tw, tw = maxw;
        ImVec2 c(mid, panel.y1 + fs * 1.1f);
        dl->AddRectFilled(ImVec2(c.x - tw * .5f - fs * .5f, c.y - fs * .75f), ImVec2(c.x + tw * .5f + fs * .5f, c.y + fs * .75f),
                          IM_COL32(28, 20, 15, 215), fs * .3f);
        text_center(dl, font, fs, c, GOLD, t);
    }
    if (s.prof_open) draw_profiles(dl, font, s, w, h);
}
#endif

// A hunt button under the menu pad's group (its tabs reach ZR, ZL and L at their usual places): it fades out as the pad
// comes in and back as it goes, as in the MH4U port (its under_mpad); there the pad's group takes the finger first (hit).
// Never the attacks nor B (a menu's confirm and back). The hunt's d-pad (ShowDpad) wherever it is: the menu pad takes its
// place, so it goes as the pad comes in and comes back as it goes, and no finger takes it meanwhile (hit; 4u-native #25);
// with [Touch] DpadInMenus it stays, wherever it is, and presses the d-pad there (gu-native #196, Discord: a Control Type
// that plays with the d-pad lost it in every menu)
bool under_mpad(const Layout &l, int i, float w, float h) {
    if (of_mpad(i) || i == C_SETTINGS || i == C_ATTACK || i == C_CORNER || i == C_HEAVY || i == C_LIGHT || i == C_DODGE)
        return false;
    if (i == C_HDPAD) return !dpad_in_menus();
    Geo g = place(l, i, w, h);
    for (int m : {C_ML, C_MR, C_MZL, C_MZR, C_MMINUS}) {
        if (!mpad_member(m)) continue;
        Geo t = place(l, m, w, h);
        float hw = is_tab(m) ? t.r * TAB_W : t.r, hh = is_tab(m) ? t.r * TAB_H : t.r;
        if (fabsf(g.c.x - t.c.x) < hw + g.r && fabsf(g.c.y - t.c.y) < hh + g.r) return true;
    }
    Geo p = place(l, C_MPAD, w, h);
    return hypotf(g.c.x - p.c.x, g.c.y - p.c.y) < p.r + g.r;
}

// A long press where no control is, on its way ([Touch] HoldToHide): from HOLD_RING a gold ring round the finger fills
// until HOLD_HIDE, when the controls hide or show
void hold_ring(ImDrawList *dl, const State &s, float h, uint64_t now) {
    for (const Finger &f : s.f) {
        if (f.kind != F_CAMERA || !f.hold_ok || f.moved || now - f.t0 < HOLD_RING || now - f.t0 >= HOLD_HIDE) continue;
        float p = (float)(now - f.t0 - HOLD_RING) / (float)(HOLD_HIDE - HOLD_RING), r = .055f * h;
        ImVec2 c(f.x, f.y);
        dl->AddCircle(c, r, IM_COL32(28, 20, 15, 150), 40, .012f * h);
        dl->PathArcTo(c, r, -PI * .5f, -PI * .5f + 2 * PI * p, 40);
        dl->PathStroke(fade(GLOW, .9f), ImDrawFlags_None, .008f * h);
    }
}
// (MHGU_PERF_OVERLAY_REUSE, runtime/overlay.cpp) Everything touch_draw's picture is made of, for one frame: the controls'
// state (its clocks that draw nothing cleared, those that do as what they draw), what shows and where (in_mode, the HUD
// parts' places), the settings (their generation), the weapon's layout, the game's buttons named on the badges, the
// screen. Two frames with the same key draw the same lists. false: something moves by itself (a finger down, the stick, a
// run, the lock-on's pulse, the menu pad coming or going, the editor): no frame stands for the next
struct DrawKey {
    State s;
    float w, h;
    int flags, ranged, bow_type, style, edit_set, config_gen, nrows;
    float pad_a, mpad_out, rows[3][2], parts[3][5];  // (parts: the target camera's, the item bar's, the arts' zone_rect)
    uint64_t camera;
    CtlBits modes;
    char target[8];
};
static_assert(C_COUNT <= 128, "CtlBits: a bit per control");
bool g_reuse_on;      // (touch_reuse_begin: the overlay reuses frames, touch_draw keeps the key of each)
DrawKey g_drawn;      // (game thread) the key of the frame touch_draw drew last...
bool g_drawn_ok;      // ...and whether it may stand for another
bool draw_key(float w, float h, DrawKey *k) {
    memset(k, 0, sizeof *k);
    {
        std::lock_guard<std::mutex> l(g_lock);
        memcpy(&k->s, &g_s, sizeof k->s);
    }
    State &s = k->s;
    uint64_t now = SDL_GetTicksNS();
    bool lit = s.lit_until && now < s.lit_until, item_lit = now < s.item_flash, art_lit = now < s.art_flash;
    float untouched = s.last_ns ? (now - s.last_ns) / 1e9f : 99.0f;  // (as touch_draw: dimmer after 5 s untouched)
    bool idle = untouched > 5.0f;
    k->pad_a = s.menu ? std::min(1.0f, (float)(now - s.menu_on_ns) / (float)MPAD_IN) * mpad_fade(now) : 0.0f;
    k->mpad_out = s.menu ? mpad_fade(now) : 0.0f;
    if (s.edit || s.edit_request || s.stick_on || s.run || s.run_lock || s.run_free || s.lock || g_lock_mark || now < s.hint_until)
        return false;
#ifndef __ANDROID__
    if (s.hud_edit || g_hud_edit) return false;
#endif
    for (const Finger &f : s.f)
        if (f.kind != F_NONE) return false;
    if ((k->pad_a > 0 && k->pad_a < 1) || (k->mpad_out > 0 && k->mpad_out < 1)) return false;
    // (clocks: those that draw something as what they draw; the others, which move while nothing changes, cleared)
    s.last_ns = s.menu_on_ns = s.item_flash = s.art_flash = s.lit_until = s.hint_until = 0;
    s.hunt_ns = s.hunter_ns = s.cam_ns = s.step_ns = s.others_ns = s.stuck_ns = s.smooth_ns = 0;
    s.smooth_x = s.smooth_y = 0;  // (the camera's, which the controls don't draw)
    k->flags = (int)g_visible | (int)g_gear_only << 1 | (int)menu_up() << 2 | (int)lit << 3 | (int)item_lit << 4 |
               (int)art_lit << 5 | (int)idle << 6 | (int)menu_pages_zl() << 7;
    k->w = w, k->h = h;
    k->ranged = g_ranged.load(), k->bow_type = g_bow_type.load(), k->style = g_style.load(), k->edit_set = g_edit_set.load();
    k->config_gen = config_live_generation();
    k->camera = camera_buttons();
    snprintf(k->target, sizeof k->target, "%s", target_letter());
    for (int i = 0; i < C_COUNT; i++)
        if (in_mode(i, s.menu)) k->modes |= ctl_bit(i);
    Zones z = zones();
    const int parts[3] = {HP_TARGET, HP_ITEMS, HP_ARTS};
    for (int i = 0; i < 3; i++) {
        Rect r = zone_rect(z, parts[i], w, h);
        if (!r.ok) continue;
        float *v = k->parts[i];
        v[0] = r.x0, v[1] = r.y0, v[2] = r.x1, v[3] = r.y1, v[4] = 1;
    }
    k->nrows = arts_rows(z, w, h, k->rows);
    return true;
}

// (Add pictures in the pictures' window: the platform's screen, which copies them into the images folder)
void request_pictures(void) { ui_request_pictures(); }

}  // namespace

extern "C" void touch_pictures_dir(char *out, size_t size) { snprintf(out, size, "%s", images_dir().c_str()); }
// ---- the control profiles from the settings menu (its Control profiles page: settings_panel.cpp): what a slot holds, the
// one in use, and an action on one at once, the layout in use and its files written as the editor's Save writes them
// (not while an editor is open: false)
namespace {
// The layout in use is now `l` (its profile's): in touch_layout.txt, published; the fingers on what it no longer has let go
void profile_in_use(State &s, const Layout &l, const char *why) {
    s.layout = l, s.layout.profile_line = true;
    run_clear_of_band(s.layout);
    s.saved = s.layout;
    save_layout(s.layout, s.epanel);
    publish_hud(s.layout);
    g_style = s.layout.style;
    drop_fingers(s);
    rt_logf("[touch] profiles: profile %d in use (%s, %s)\n", s.layout.profile, why,
            s.layout.kind == KIND_EMU ? "emulator-style" : "the port's own");
}
bool editing(const State &s) {
#ifndef __ANDROID__
    if (s.hud_edit) return true;
#endif
    return s.edit;
}
}  // namespace
extern "C" int touch_profile_active(void) {
    std::lock_guard<std::mutex> l(g_lock);
    ensure_loaded(g_s);
    return g_s.layout.profile;
}
extern "C" int touch_profile_kind(int n) {
    std::lock_guard<std::mutex> l(g_lock);
    ensure_loaded(g_s);
    int kind;
    if (n < 1 || n > PROFILES_N) return -1;
    if (profile_info(n, &kind)) return kind;
    return n == g_s.layout.profile ? g_s.layout.kind : -1;  // (in use, its file not written yet: a layout of before)
}
extern "C" bool touch_profile_use(int n) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    Layout l;
    if (n < 1 || n > PROFILES_N || editing(s) || !load_layout_file(profile_path(n).c_str(), &l, nullptr)) return false;
    l.profile = n;
    if (n != s.layout.profile) keep_in_use(s.layout);  // (T39)
    profile_in_use(s, l, "the settings' Use");
    return true;
}
extern "C" bool touch_profile_store(int n) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    if (n < 1 || n > PROFILES_N || editing(s)) return false;
    Layout l = s.layout;
    l.profile = n;
    if (n != s.layout.profile) keep_in_use(s.layout);  // (T39)
    if (!profile_store(l)) return false;
    profile_in_use(s, l, "the settings' Save the current layout here");
    return true;
}
extern "C" bool touch_profile_new(int n, int kind) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    if (n < 1 || n > PROFILES_N || editing(s)) return false;
    Layout l = defaults(kind == KIND_EMU ? KIND_EMU : KIND_OURS);
    l.profile = n;
    if (n != s.layout.profile) keep_in_use(s.layout);  // (T39)
    if (!profile_store(l)) return false;
    profile_in_use(s, l, "the settings' New");
    return true;
}
extern "C" uint32_t touch_combo_live(int k) { return k >= 0 && k < TOUCH_COMBOS ? g_combo[k].load() : 0; }
extern "C" void touch_combo_text(int k, char *out, size_t size) {
    std::lock_guard<std::mutex> lk(g_lock);
    ensure_loaded(g_s);
    snprintf(out, size, "%s", k >= 0 && k < TOUCH_COMBOS ? g_s.layout.combo[k] : "");
}
extern "C" bool touch_combo_set(int k, const char *text) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    if (k < 0 || k >= TOUCH_COMBOS || editing(s)) return false;
    char t[sizeof s.layout.combo[0]];
    config_combo_text(config_combo_mask(text ? text : ""), t, sizeof t);
    if (!strcmp(t, s.layout.combo[k])) return true;
    snprintf(s.layout.combo[k], sizeof s.layout.combo[k], "%s", t);
    s.layout.profile_line = true;
    s.saved = s.base = s.layout;
    save_layout(s.layout, s.epanel);
    publish_hud(s.layout);
    bool ok = profile_store(s.layout);
    rt_logf("[touch] combined button %d: %s (profile %d%s)\n", k + 1, t[0] ? t : "none", s.layout.profile,
            ok ? "" : ", its file not written");
    return ok;
}
// (1.1, A10) A profile's name, the player's (the settings' profile pages): "" none or no such profile; and named so at
// once (one line, at most PROFILE_NAME - 1 bytes), its file written - the layout in use's too, when it is that one.
// false: an editor open, an empty slot, the file not written
extern "C" void touch_profile_name(int n, char *out, size_t size) {
    std::lock_guard<std::mutex> lk(g_lock);
    ensure_loaded(g_s);
    if (!size) return;
    out[0] = 0;
    if (n < 1 || n > PROFILES_N) return;
    if (n == g_s.layout.profile) {
        snprintf(out, size, "%s", g_s.layout.name);
        return;
    }
    Layout l;
    if (load_layout_file(profile_path(n).c_str(), &l, nullptr)) snprintf(out, size, "%s", l.name);
}
extern "C" bool touch_profile_set_name(int n, const char *name) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    if (n < 1 || n > PROFILES_N || editing(s)) return false;
    char t[PROFILE_NAME];
    snprintf(t, sizeof t, "%s", name ? name : "");
    for (char *c = t; *c; c++)
        if (*c == '\n' || *c == '\r' || *c == '\t') *c = ' ';
    size_t len = strlen(t);
    while (len && (unsigned char)t[len - 1] >= 0x80 && (unsigned char)t[len - 1] < 0xC0) len--;  // (a cut UTF-8 letter)
    if (len && (unsigned char)t[len - 1] >= 0xC0) len--;
    t[len] = 0;
    while (len && t[len - 1] == ' ') t[--len] = 0;
    const char *from = t;
    while (*from == ' ') from++;
    bool ok;
    if (n == s.layout.profile) {
        snprintf(s.layout.name, sizeof s.layout.name, "%s", from);
        s.layout.profile_line = true;
        s.saved = s.base = s.layout;
        save_layout(s.layout, s.epanel);
        ok = profile_store(s.layout);
    } else {
        Layout l;
        if (!load_layout_file(profile_path(n).c_str(), &l, nullptr)) return false;
        snprintf(l.name, sizeof l.name, "%s", from);
        l.profile = n;
        ok = save_layout_file(profile_path(n).c_str(), l, nullptr);
    }
    rt_logf("[touch] profile %d named \"%s\"%s\n", n, from, ok ? "" : " (its file not written)");
    return ok;
}
// ---- (1.0.2, S3) A profile in a .zip and back: Export and Import on the settings' profile page. The .zip holds
// mhgu_profile.txt (the profile's file, its combined buttons too) and images/<file> for each picture it names that the
// images folder has (never the port's own art). Read with runtime/unzip.c (stored or Deflate), written by zipw.c. A .zip
// with any other entry, a path that would go outside (.., absolute, a drive), no profile file or one without its
// layout_kind line is turned down whole; so are more than 64 entries, a profile file over 256 KB, a picture over 16 MB
// or over 128 MB in all. Its pictures come into the images folder: one of the same name and bytes is that picture;
// another of that name stays, and the new one is <name>_2 (_3...), the profile's lines changed to match. The MH4U
// port's the same (mh4u_profile.txt: one game's profile is no profile of the other's)
namespace {
const char *const ZIP_PROFILE = "mhgu_profile.txt", *const IMPORT_FILE = "profile_import.zip", *const EXPORT_DIR = "profile_export";
const size_t ZIP_PROFILE_MOST = 256 << 10, ZIP_PICTURE_MOST = 16 << 20;
const uint64_t ZIP_ALL_MOST = 128ull << 20;
const int ZIP_ENTRIES_MOST = 64;
std::mutex g_io_lock;
std::string g_io_said;              // what the last export or import did (touch_profile_said)
std::atomic<int> g_import_wait{0};  // (Android) the slot the .zip the app's screen copies in goes to
// (1.2) the settings menu's language for what an export or an import says: g_language is only set by the drawings that
// use it (the editor, the hints), so from the menu's rows these lines came out in English in a Spanish menu
void io_language() { g_language = config_editable().language; }
void io_say(const char *english, int n = 0) {
    io_language();
    char t[400];
    snprintf(t, sizeof t, T(english), n);
    std::lock_guard<std::mutex> l(g_io_lock);
    g_io_said = t;
}
// A path for SDL's file functions: UTF-8, and whole on Android (where SDL takes a relative one as the app's internal
// storage's or its assets', not the folder the runtime works in)
std::string utf8_of(const std::string &native) {
    std::string p = native;
#ifdef __ANDROID__
    char cwd[1024];
    if (!p.empty() && p[0] != '/' && getcwd(cwd, sizeof cwd)) p = std::string(cwd) + "/" + p;
#endif
    char out[1400];
    return plat_path_to_utf8(p.c_str(), out, sizeof out) ? std::string(out) : p;
}
// A picture's name in the .zip (images/<it>): one file, a picture's extension, no character a file name can't have
bool zip_picture_name(const char *f) {
    size_t n = strlen(f);
    if (!n || n >= IMAGE_NAME - 4 || f[0] == '.' || f[0] == ' ') return false;
    for (const char *p = f; *p; p++)
        if ((unsigned char)*p < 32 || strchr("/\\:*?\"<>|", *p)) return false;
    const char *dot = strrchr(f, '.');
    if (!dot) return false;
    static const char *const EXT[] = {".png", ".jpg", ".jpeg", ".webp", ".bmp"};
    for (const char *x : EXT)
        if (!SDL_strcasecmp(dot, x)) return true;
    return false;
}
// A path in the .zip that would go outside the folder it is unpacked in: absolute, a drive, ..
bool zip_escapes(const char *name) {
    if (name[0] == '/' || strchr(name, ':')) return true;
    for (const char *p = name; *p;) {
        size_t n = strcspn(p, "/");
        if (n == 2 && p[0] == '.' && p[1] == '.') return true;
        p += n;
        if (*p) p++;
    }
    return false;
}
}  // namespace
extern "C" void touch_profile_zip_name(int n, char *out, size_t size) {
    time_t t = time(nullptr);
    struct tm tm;
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    snprintf(out, size, "MHGU_profile_%02d_%04d-%02d-%02d.zip", n, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}
// Slot n's file and pictures into the .zip `path` (UTF-8): Export's, and the visible folder's copy (profile_mirror). 0
// done, 1 the slot is empty, 2 it couldn't be written. (The caller holds g_lock)
int profile_zip(int n, const char *path) {
    Layout l;
    std::string text, tmp = profiles_dir() + "/export.tmp";
    if (!load_layout_file(profile_path(n).c_str(), &l, nullptr)) return 1;
    // (its file as this version writes it: the combined buttons it takes from the settings, for one from before)
    l.profile = n, l.profile_line = true;
    if (!make_folder(profiles_dir()) || !save_layout_file(tmp.c_str(), l, nullptr) || !read_text(tmp.c_str(), &text)) {
        remove(tmp.c_str());
        return 2;
    }
    remove(tmp.c_str());
    std::vector<std::string> names, data;
    auto picture = [&](const char *name) {
        std::string bytes;
        if (!name[0] || std::find(names.begin(), names.end(), name) != names.end()) return;
        if (!read_text((images_dir() + "/" + name).c_str(), &bytes)) return;  // (named, and gone: left out)
        names.push_back(name), data.push_back(std::move(bytes));
    };
    for (int i = 0; i < C_COUNT; i++) picture(l.image[i]);  // (the menu pad's tabs' too)
    picture(l.knob);
    for (int k = 0; k < l.wpic_n; k++) picture(l.wpic[k].file);  // (1.2: the pictures for one weapon go along too)
    std::vector<std::string> zipped(names.size());
    std::vector<ZipItem> items;
    items.push_back({ZIP_PROFILE, text.data(), text.size()});
    for (size_t i = 0; i < names.size(); i++) {
        zipped[i] = "images/" + names[i];
        items.push_back({zipped[i].c_str(), data[i].data(), data[i].size()});
    }
    if (!zip_write(path, items.data(), (int)items.size())) {
        rt_logf("[touch] profiles: profile %d not written into %s: %s\n", n, path, SDL_GetError());
        return 2;
    }
    rt_logf("[touch] profiles: profile %d written with %d picture(s) into %s\n", n, (int)names.size(), path);
    return 0;
}
extern "C" bool touch_profile_export(int n, const char *path) {
    {
        std::lock_guard<std::mutex> lk(g_lock);
        State &s = g_s;
        ensure_loaded(s);
        if (n < 1 || n > PROFILES_N) return false;
        if (n == s.layout.profile) keep_in_use(s.layout);  // (in use with no file of its own yet: written now)
        if (int r = profile_zip(n, path)) {
            if (r == 1) io_say("Profile %d is empty", n);
            else io_say("It couldn't be done. Is the save folder there?");
            return false;
        }
    }
    const char *base = strrchr(path, '/');
    if (const char *b2 = strrchr(path, '\\')) base = !base || b2 > base ? b2 : base;
    char t[400];
    io_language();
    snprintf(t, sizeof t, T("Exported: %s"), base ? base + 1 : path);
    std::lock_guard<std::mutex> io(g_io_lock);
    g_io_said = t;
    return true;
}
// (1.2) Another port's profile (profile_port.h): its text in this port's lines, what of it has no equivalent here, its
// pictures. The places to look in, this port's own copy of its profiles (profile_mirror) and the last search's finds
const profport::Game SELF_GAME = profport::GAME_GU;
profport::Game g_import_hint = profport::GAME_NONE;  // (a found .zip's port, for its Import: touch_profile_import_found)
bool profile_key_known(const char *key) { return ctl_by_key(key) >= 0 || member_by_key(key) >= 0; }
float screen_aspect() { return g_s.w > 0 && g_s.h > 0 ? g_s.w / g_s.h : 16.0f / 9.0f; }
std::string mirror_dir() {
    const profport::Places at = profport::places_here();
    return at.documents.empty() ? std::string() : at.documents + "/" + profport::game_name(SELF_GAME) + "/profiles";
}
// (the caller holds g_lock) Slot n's copy in Documents/MHGU/profiles (profport::mirror_name) written again, or taken away
// with the slot empty; without access there (Android without all files' access) nothing
void profile_mirror(int n) {
    const std::string dir = mirror_dir();
    if (dir.empty() || n < 1 || n > PROFILES_N) return;
    const std::string zip = dir + "/" + profport::mirror_name(SELF_GAME, n);
    if (!is_file(profile_path(n))) {
        if (is_file(zip)) remove(zip.c_str());
        return;
    }
    if (!make_folders(dir)) return;
    profile_zip(n, utf8_of(zip).c_str());
}
void profile_mirror_path(const char *path) {  // (a slot's file of the profiles' folder: its slot's)
    const std::string p = path, dir = profiles_dir() + "/profile_";
    if (p.size() != dir.size() + 6 || p.compare(0, dir.size(), dir) != 0 || p.compare(p.size() - 4, 4, ".txt") != 0) return;
    profile_mirror(atoi(p.c_str() + dir.size()));
}
void profile_mirror_all() {  // (once a session, at the first load: each slot's copy as its file is, where older or missing)
    const std::string dir = mirror_dir();
    if (dir.empty()) return;
    for (int n = 1; n <= PROFILES_N; n++) {
        const std::string zip = dir + "/" + profport::mirror_name(SELF_GAME, n);
        struct stat a, b;
        const bool has = stat(profile_path(n).c_str(), &a) == 0, copy = stat(zip.c_str(), &b) == 0;
        if (has != copy || (has && a.st_mtime > b.st_mtime)) profile_mirror(n);
    }
}
std::vector<profport::Found> g_found;  // (touch_profile_find's)
// A .zip's profile text (this port's entry, or the 3DS ports' mh4u_profile.txt), "" none
std::string zip_profile_text(const std::string &path) {
    Unzip z;
    std::string text;
    if (unzip_open(&z, utf8_of(path).c_str()) == UNZIP_OK) {
        for (int i = 0; i < z.count && text.empty(); i++) {
            const UnzipEntry *e = &z.entries[i];
            if (e->dir || (e->flags & 1) || e->size > ZIP_PROFILE_MOST || (strcmp(e->name, ZIP_PROFILE) && strcmp(e->name, "mh4u_profile.txt")))
                continue;
            const std::string tmp = profiles_dir() + "/found.tmp";
            make_folder(profiles_dir());
            if (unzip_extract(&z, i, utf8_of(tmp).c_str(), nullptr, nullptr) == UNZIP_OK) read_text(tmp.c_str(), &text);
            remove(tmp.c_str());
        }
    }
    unzip_close(&z);
    return text;
}
std::string file_profile_text(const std::string &path) {
    std::string t;
    struct stat st;
    return stat(path.c_str(), &st) == 0 && st.st_size <= (off_t)ZIP_PROFILE_MOST && read_text(path.c_str(), &t) ? t : std::string();
}
// A profile's text into slot n, as Import does: another port's converted first; its pictures by name from pic(name, &bytes).
// what: where it came from (the log). IMPORT_*; the page's line said
int import_text(int n, std::string text, profport::Game from, const std::function<bool(const std::string &, std::string *)> &pic,
                const std::string &what) {
    profport::Converted conv;
    const bool other = from != profport::GAME_NONE && from != SELF_GAME;
    if (other) {
        io_language();  // (the controls this game hasn't, named in the menu's language)
        conv = profport::convert(text, from, SELF_GAME, screen_aspect(), profile_key_known, g_language == 1);
        text = conv.text;
    }
    Layout l;
    parse_layout(text, &l, nullptr);
    int why = IMPORT_OK, pics = 0;
    // (its pictures into the images folder: the same picture there already, or a name nothing has; the profile's lines
    // with the name it has here)
    std::vector<std::string> names;
    auto named = [&](const char *f) {
        if (f[0] && zip_picture_name(f) && std::find(names.begin(), names.end(), f) == names.end()) names.push_back(f);
    };
    for (int i = 0; i < C_COUNT; i++) named(l.image[i]);
    named(l.knob);
    for (int k = 0; k < l.wpic_n; k++) named(l.wpic[k].file);
    const std::string images = images_dir();
    for (const std::string &name : names) {
        std::string got, there;
        if (!pic(name, &got)) continue;  // (named, and not there: left as it is, as a profile whose picture is gone)
        if (!make_folder(profiles_dir()) || !make_folder(images)) {
            why = IMPORT_FAILED;
            break;
        }
        std::string stem = name, ext, final_name;
        const size_t dot = stem.rfind('.');
        ext = stem.substr(dot), stem.resize(dot);
        for (int k = 1; k < 100 && final_name.empty(); k++) {
            const std::string cand = k == 1 ? name : stem + "_" + std::to_string(k) + ext, at = images + "/" + cand;
            if (!is_file(at)) {
                if (write_text(at, got)) final_name = cand;
                else why = IMPORT_FAILED;
                break;
            }
            if (read_text(at.c_str(), &there) && there == got) final_name = cand;
        }
        if (final_name.empty() && why == IMPORT_OK) why = IMPORT_FAILED;
        if (why != IMPORT_OK) break;
        pics++;
        if (final_name != name) {
            for (int i = 0; i < C_COUNT; i++)
                if (name == l.image[i]) snprintf(l.image[i], IMAGE_NAME, "%s", final_name.c_str());
            if (name == l.knob) snprintf(l.knob, IMAGE_NAME, "%s", final_name.c_str());
            for (int k = 0; k < l.wpic_n; k++)
                if (name == l.wpic[k].file) snprintf(l.wpic[k].file, IMAGE_NAME, "%s", final_name.c_str());
            rt_logf("[touch] profiles: import: the picture %s is %s here (another one had its name)\n", name.c_str(), final_name.c_str());
        }
    }
    if (why == IMPORT_OK) {
        std::lock_guard<std::mutex> lk(g_lock);
        State &s = g_s;
        ensure_loaded(s);
        l.profile = n, l.profile_line = true;
        if (editing(s) || !profile_store(l)) why = IMPORT_FAILED;
        else if (n == s.layout.profile) profile_in_use(s, l, "the settings' Import");  // (the one in use: replaced, as asked)
    }
    rt_logf("[touch] profiles: import into %d from %s%s%s: %s (%d picture(s)%s)\n", n, what.c_str(), other ? ", a profile of " : "",
            other ? profport::game_name(from) : "", why == IMPORT_OK ? "done" : "failed", pics,
            other ? (", " + std::to_string(conv.placed) + " controls placed, " + std::to_string(conv.missing.size()) + " without an equivalent").c_str() : "");
    if (why != IMPORT_OK) {
        io_say("It couldn't be done. Is the save folder there?");
    } else if (!other) {
        io_say("Imported into profile %d", n);
    } else {
        char t[600];
        io_language();
        snprintf(t, sizeof t, T("From %s: %d controls into profile %d."), profport::game_name(from), conv.placed, n);
        std::string said = t;
        if (!conv.missing.empty()) {
            said += std::string(" ") + T("Not in this game:") + " ";
            for (size_t i = 0; i < conv.missing.size(); i++) said += (i ? ", " : "") + conv.missing[i];
            said += ".";
        }
        std::lock_guard<std::mutex> io(g_io_lock);
        g_io_said = said;
    }
    return why;
}
extern "C" int touch_profile_import(int n, const char *path) {
    if (n < 1 || n > PROFILES_N) return IMPORT_FAILED;
    Unzip z;
    if (unzip_open(&z, path) != UNZIP_OK) {
        unzip_close(&z);
        rt_logf("[touch] profiles: import into %d: not a .zip (%s)\n", n, path);
        io_say("That file is not a .zip, or it is damaged.");
        return IMPORT_NOT_ZIP;
    }
    int prof = -1, why = IMPORT_OK;
    uint64_t total = 0;
    std::vector<int> pics;
    if (z.count > ZIP_ENTRIES_MOST) why = IMPORT_NOT_PROFILE;
    for (int i = 0; i < z.count && why == IMPORT_OK; i++) {
        const UnzipEntry *e = &z.entries[i];
        const char *nm = e->name;
        total += e->size;
        if (zip_escapes(nm)) why = IMPORT_ESCAPES;
        else if (e->flags & 1) why = IMPORT_NOT_PROFILE;
        else if ((!strcmp(nm, ZIP_PROFILE) || !strcmp(nm, "mh4u_profile.txt")) && !e->dir && prof < 0 && e->size <= ZIP_PROFILE_MOST)
            prof = i;  // (1.2: the 3DS ports' too, converted: import_text)
        else if (!strcmp(nm, "images/") && e->dir) continue;
        else if (!strncmp(nm, "images/", 7) && !e->dir && zip_picture_name(nm + 7) && e->size <= ZIP_PICTURE_MOST) pics.push_back(i);
        else why = IMPORT_NOT_PROFILE;
    }
    if (why == IMPORT_OK && (prof < 0 || total > ZIP_ALL_MOST)) why = IMPORT_NOT_PROFILE;
    std::string text, dir = profiles_dir(), tmp = dir + "/import.tmp";
    if (why == IMPORT_OK) {
        if (!make_folder(dir)) why = IMPORT_FAILED;
        else if (unzip_extract(&z, prof, utf8_of(tmp).c_str(), nullptr, nullptr) != UNZIP_OK || !read_text(tmp.c_str(), &text))
            why = IMPORT_NOT_PROFILE;
        remove(tmp.c_str());
        bool kind = false;  // (its signature: the layout_kind line every profile file has)
        for (size_t at = text.find("layout_kind "); at != std::string::npos && !kind; at = text.find("layout_kind ", at + 1))
            kind = at == 0 || text[at - 1] == '\n';
        if (why == IMPORT_OK && !kind) why = IMPORT_NOT_PROFILE;
    }
    if (why == IMPORT_OK) {  // (1.2: this port's or another's, the pictures it names from the .zip's images/)
        const profport::Game from = profport::game_of_text(text, g_import_hint != profport::GAME_NONE ? g_import_hint
                                                                 : !strcmp(z.entries[prof].name, "mh4u_profile.txt") ? profport::GAME_4U : SELF_GAME);
        const std::string part = images_dir() + "/import.tmp";
        auto pic = [&](const std::string &name, std::string *got) {
            for (int p : pics)
                if (name == z.entries[p].name + 7) {
                    make_folder(profiles_dir()), make_folder(images_dir());
                    const bool ok = unzip_extract(&z, p, utf8_of(part).c_str(), nullptr, nullptr) == UNZIP_OK && read_text(part.c_str(), got);
                    remove(part.c_str());
                    return ok;
                }
            return false;
        };
        const int r = import_text(n, text, from, pic, path);
        unzip_close(&z);
        return r;
    }
    unzip_close(&z);
    rt_logf("[touch] profiles: import into %d from %s: %s\n", n, path,
            why == IMPORT_ESCAPES ? "turned down, a path goes outside" : why == IMPORT_NOT_PROFILE ? "turned down, not a control profile" : "failed");
    if (why == IMPORT_ESCAPES) io_say("That .zip has files that would go outside its folder: it was not imported.");
    else if (why == IMPORT_NOT_PROFILE) io_say("That .zip is not a control profile of this game.");
    else io_say("It couldn't be done. Is the save folder there?");
    return why;
}
extern "C" bool touch_profile_export_app(int n) {
    char name[96];
    make_folder(EXPORT_DIR);
    if (DIR *d = opendir(EXPORT_DIR)) {  // (one .zip there at a time: the one the app's screen copies out)
        while (dirent *e = readdir(d))
            if (e->d_name[0] != '.') remove((std::string(EXPORT_DIR) + "/" + e->d_name).c_str());
        closedir(d);
    }
    touch_profile_zip_name(n, name, sizeof name);
    return touch_profile_export(n, utf8_of(std::string(EXPORT_DIR) + "/" + name).c_str());
}
extern "C" void touch_profile_import_wait(int n) {
    remove(IMPORT_FILE);
    g_import_wait = n;
}
extern "C" void touch_profile_import_poll(void) {
    int n = g_import_wait.load();
    if (!n || !is_file(IMPORT_FILE)) return;
    g_import_wait = 0;
    touch_profile_import(n, utf8_of(IMPORT_FILE).c_str());
    remove(IMPORT_FILE);
}
extern "C" bool touch_profile_said(char *out, size_t size) {
    std::lock_guard<std::mutex> l(g_io_lock);
    if (g_io_said.empty()) return false;
    snprintf(out, size, "%s", g_io_said.c_str());
    g_io_said.clear();
    return true;
}
extern "C" int touch_profile_find(void) {
    io_language();  // (the list's titles, touch_profile_found: "Perfil" in a Spanish menu)
    g_found = profport::find(SELF_GAME, profport::places_here(), zip_profile_text, file_profile_text);
    rt_logf("[touch] profiles: %d of the other ports' found\n", (int)g_found.size());
    for (const profport::Found &f : g_found) rt_logf("[touch] profiles:   %s (%s)\n", profport::title(f, false).c_str(), f.path.c_str());
    return (int)g_found.size();
}
extern "C" void touch_profile_found(int i, char *title, size_t tsize, char *where, size_t wsize) {
    const bool ok = i >= 0 && i < (int)g_found.size();
    if (tsize) snprintf(title, tsize, "%s", ok ? profport::title(g_found[i], g_language == 1).c_str() : "");
    if (wsize) snprintf(where, wsize, "%s", ok ? g_found[i].where.c_str() : "");
}
extern "C" int touch_profile_import_found(int n, int i) {
    if (n < 1 || n > PROFILES_N || i < 0 || i >= (int)g_found.size()) return IMPORT_FAILED;
    const profport::Found f = g_found[i];
    if (f.zip) {
        g_import_hint = f.game;
        const int r = touch_profile_import(n, utf8_of(f.path).c_str());
        g_import_hint = profport::GAME_NONE;
        return r;
    }
    // (a profile's file in a folder - khorne-ports' of 1.1 -: its pictures in images/ beside it)
    const std::string text = file_profile_text(f.path), dir = f.path.substr(0, f.path.find_last_of('/'));
    if (text.empty() || text.find("layout_kind ") == std::string::npos) {
        io_say("That .zip is not a control profile of this game.");
        return IMPORT_NOT_PROFILE;
    }
    auto pic = [&](const std::string &name, std::string *got) {
        struct stat st;
        const std::string at = dir + "/images/" + name;
        return stat(at.c_str(), &st) == 0 && st.st_size <= (off_t)ZIP_PICTURE_MOST && read_text(at.c_str(), got);
    };
    return import_text(n, text, f.game, pic, f.path);
}
// (1.0.2, T18, GU#258) The settings' Show rows of the game's buttons the emulator-style layout has too: with that layout
// in use they show and hide its button (its editor's Hide, kept in the layout), so Show L3 / Show R3 work there as well.
// The setting's own value stays the port's layout's
namespace {
int emu_twin(int tb) {
    switch (tb) {
    case TB_PLUS: return C_EPLUS;
    case TB_MINUS: return C_EMINUS;
    case TB_DPAD: return C_EDPAD;
    case TB_L: return C_EL;
    case TB_ZL: return C_EZL;
    case TB_ZR: return C_EZR;
    case TB_L3: return C_EL3;
    case TB_R3: return C_ER3;
    default: return -1;
    }
}
}  // namespace
extern "C" int touch_emu_shown(int tb) {
    std::lock_guard<std::mutex> lk(g_lock);
    ensure_loaded(g_s);
    int c = emu_twin(tb);
    if (c < 0 || g_s.layout.kind != KIND_EMU) return -1;
    return !(g_s.layout.off >> c & 1);
}
extern "C" bool touch_emu_show(int tb, bool on) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    int c = emu_twin(tb);
    if (c < 0 || s.layout.kind != KIND_EMU || editing(s)) return false;
    if (on) s.layout.off &= ~ctl_bit(c);
    else s.layout.off |= ctl_bit(c);
    s.layout.profile_line = true;
    s.saved = s.layout;
    save_layout(s.layout, s.epanel);
    publish_hud(s.layout);
    bool ok = profile_store(s.layout);
    rt_logf("[touch] emulator-style layout: %s %s (the settings' Show row, profile %d)\n", DEFS[c].key, on ? "shown" : "hidden",
            s.layout.profile);
    return ok;
}
extern "C" bool touch_profile_clear(int n) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    if (n < 1 || n > PROFILES_N || n == s.layout.profile || editing(s)) return false;
    bool ok = remove(profile_path(n).c_str()) == 0;
    if (ok) rt_logf("[touch] profiles: profile %d emptied (the settings)\n", n);
    if (ok) profile_mirror(n);  // (1.2: its copy goes too)
    return ok;
}

extern "C" bool touch_fps_place(float w, float h, float pw, float ph, float *x0, float *y0) {
    float fx = g_fps_x.load(), fy = g_fps_y.load();
    if (fx < 0 || fy < 0 || w <= 0 || h <= 0) return false;
    *x0 = std::clamp(fx * w - pw * .5f, 0.0f, std::max(0.0f, w - pw));
    *y0 = std::clamp(fy * h - ph * .5f, 0.0f, std::max(0.0f, h - ph));
    return true;
}

extern "C" void touch_bars_place(float *x, float *y, float *k) { *x = g_bars_x.load(), *y = g_bars_y.load(), *k = g_bars_k.load(); }

// (1.2.1) The item wheel: the game's picture in a display of w x h (area: x0, y0, width, height) and where the layout in
// use has it open and at what size (runtime/item_wheel.cpp)
extern "C" void touch_item_wheel_spot(float w, float h, float area[4], float *x, float *y, float *k) {
    const Pic p = picture(w, h);
    area[0] = p.x0, area[1] = p.y0, area[2] = p.w, area[3] = p.h;
    *x = g_wheel_x.load(), *y = g_wheel_y.load(), *k = g_wheel_k.load();
}
namespace {
bool window_px(float *w, float *h) {  // (the window's pixels, as the fingers': the editors' and the settings')
    SDL_Window *win = ui_window();
    int pw = 0, ph = 0;
    if (!win || !SDL_GetWindowSizeInPixels(win, &pw, &ph) || pw <= 0 || ph <= 0) return false;
    *w = (float)pw, *h = (float)ph;
    return true;
}
}  // namespace
extern "C" float touch_item_wheel_get(int which) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    if (which == 0) return s.layout.wheel_k;
    const float at = which == 1 ? s.layout.wheel_x : s.layout.wheel_y;
    float w, h;
    if (at >= 0 || !window_px(&w, &h)) return at < 0 ? .5f : at;
    item_wheel::State ws = wheel_state(s.layout, w, h);  // (the usual place: where it shows now)
    item_wheel::PlaceAt(ws, w, h, ws.cx, ws.cy);
    return which == 1 ? ws.at_x : ws.at_y;
}
extern "C" bool touch_item_wheel_set(int which, float v) {
    std::lock_guard<std::mutex> lk(g_lock);
    State &s = g_s;
    ensure_loaded(s);
    if (which < 0 || which > 2 || editing(s)) return false;
    if (which == 0) {
        s.layout.wheel_k = v > 0 ? std::clamp(v, item_wheel::kSizeMin, item_wheel::kSizeMax) : 1.0f;
    } else {
        float w, h;
        if ((s.layout.wheel_x < 0 || s.layout.wheel_y < 0) && window_px(&w, &h)) {  // (the other kept where it shows now)
            item_wheel::State ws = wheel_state(s.layout, w, h);
            item_wheel::PlaceAt(ws, w, h, ws.cx, ws.cy);
            if (s.layout.wheel_x < 0) s.layout.wheel_x = ws.at_x;
            if (s.layout.wheel_y < 0) s.layout.wheel_y = ws.at_y;
        }
        if (s.layout.wheel_x < 0) s.layout.wheel_x = .5f;
        if (s.layout.wheel_y < 0) s.layout.wheel_y = .5f;
        (which == 1 ? s.layout.wheel_x : s.layout.wheel_y) = std::clamp(v, 0.0f, 1.0f);
    }
    s.layout.profile_line = true;
    s.saved = s.base = s.layout;
    save_layout(s.layout, s.epanel);
    publish_hud(s.layout);
    bool ok = profile_store(s.layout);
    rt_logf("[touch] item wheel: at %.2f %.2f, size %.2f (the settings, profile %d%s)\n", s.layout.wheel_x, s.layout.wheel_y,
            s.layout.wheel_k, s.layout.profile, ok ? "" : ", its file not written");
    return ok;
}

// (MHGU_PERF_OVERLAY_REUSE, runtime/overlay.cpp: the game thread, once at the start) touch_draw keeps each frame's key
extern "C" void touch_reuse_begin(void) { g_reuse_on = true; }
// (the game thread, before a frame is built) the controls would draw the very same lists as in the frame drawn last
extern "C" bool touch_draw_unchanged(float w, float h) {
    if (!g_drawn_ok) return false;
    DrawKey k;
    return draw_key(w, h, &k) && !memcmp(&k, &g_drawn, sizeof k);
}

extern "C" void touch_draw(float w, float h) {
    if (g_reuse_on) g_drawn_ok = draw_key(w, h, &g_drawn);  // (MHGU_PERF_OVERLAY_REUSE: what this frame is made of)
    pics_sweep();  // (the players' pictures not shown for a while given back)
#ifndef __ANDROID__
    if ((!g_visible && !g_gear_only && !g_lock_mark && !g_hud_edit && !g_hold_hint && !g_hold_ring) || menu_up()) return;
#else
    if ((!g_visible && !g_gear_only && !g_lock_mark && !g_text_plate && !g_hold_hint && !g_hold_ring) || menu_up()) return;
#endif
    State s;
    {
        std::lock_guard<std::mutex> l(g_lock);
        s = g_s;
    }
    if (!s.loaded) return;
    if (s.w > 0 && (s.w != w || s.h != h)) {  // (the fingers' pixels are the window's; the picture's may differ)
        float kx = w / s.w, ky = h / s.h;
        s.bx *= kx, s.kx *= kx, s.by *= ky, s.ky *= ky, s.fx *= kx, s.fy *= ky;
        for (Finger &f : s.f) f.x *= kx, f.y *= ky;
#ifndef __ANDROID__
        s.hud_px *= kx, s.hud_py *= ky;
#endif
    }
    ImFont *font = ImGui::GetFont();
#ifndef __ANDROID__
    if (s.hud_edit) {
        Config c = config_editable();
        g_language = c.language;
        draw_hud_editor(ImGui::GetForegroundDrawList(), font, s, w, h, c.button_icons);
        return;
    }
#endif
    if (s.edit) {
        g_language = config_editable().language;
        draw_editor(ImGui::GetForegroundDrawList(), font, s, w, h);
        return;
    }
    uint64_t now = SDL_GetTicksNS();
    float idle = s.last_ns ? (now - s.last_ns) / 1e9f : 99.0f;
    float a = config_live_touch_opacity() * (idle > 5.0f ? .65f : 1.0f);  // (dimmer after a while untouched)
    ImDrawList *dl = ImGui::GetBackgroundDrawList();  // (under the port's menus and notices)
    Zones z = zones();
    Rect target = zone_rect(z, HP_TARGET, w, h);
    if (!g_visible) {  // (hidden: the settings button alone, a little fainter; while the lock-on is on its padlock, opaque
                       // as the HUD it goes by)
        if (g_text_plate) {  // (a text entry of the game's: the Keyboard plate, as the menu's buttons look)
            g_language = config_editable().language;
            Rect r = text_plate(w, h);
            plate(dl, r, .004f * h, 1.0f, false);
            text_center(dl, font, .036f * h, ImVec2((r.x0 + r.x1) * .5f, (r.y0 + r.y1) * .5f), INK, T("Keyboard"), w);
        }
        if (g_gear_only) control(dl, font, s.layout, C_SETTINGS, w, h, s, a * .75f);
        hold_ring(dl, s, h, now);
        if (now < s.hint_until) {  // (hidden by a long press: how to show them again - the first time in a session also
                                   // where to turn it off -, a few seconds, small, fading out)
            g_language = config_editable().language;
            const char *t1 = T("Long-press an empty spot to show the controls");
            const char *t2 = s.hint_first ? T("Settings › Controls › Touch controls can turn this off.") : nullptr;
            float fs = .026f * h, k = std::min(1.0f, (s.hint_until - now) / 600e6f);
            float tw = std::max(font->CalcTextSizeA(fs, FLT_MAX, 0, t1).x, t2 ? font->CalcTextSizeA(fs * .85f, FLT_MAX, 0, t2).x : 0.0f);
            if (tw > w * .6f) fs *= w * .6f / tw, tw = w * .6f;  // (a narrow screen, a long line: smaller)
            float lines = t2 ? 2.15f : 1.0f;
            ImVec2 c(w * .5f, .24f * h);
            dl->AddRectFilled(ImVec2(c.x - tw * .5f - fs * .6f, c.y - fs * .8f), ImVec2(c.x + tw * .5f + fs * .6f, c.y + fs * (lines * 1.0f - .2f)),
                              fade(IM_COL32(10, 14, 20, 255), .78f * k), fs * .35f);
            text_center(dl, font, fs, c, fade(GOLD, k), t1, w);
            if (t2) text_center(dl, font, fs * .85f, ImVec2(c.x, c.y + fs * 1.15f), fade(INK, k), t2, w);
        }
        if (g_lock_mark && target.ok) lock_mark(dl, target, 1.0f, h, now);
        Rect arts = zone_rect(z, HP_ARTS, w, h);  // (a Hunter Art tapped: its row lit a moment, as with them shown)
        float rows[3][2];
        if (g_gear_only && arts.ok && now < s.art_flash && s.art_row < arts_rows(z, w, h, rows))
            dl->AddRect(ImVec2(arts.x0, rows[s.art_row][0]), ImVec2(arts.x1, rows[s.art_row][1]), fade(GLOW, a), .01f * h, 0, .005f * h);
        return;
    }
    // (the menu pad's group, over the rest: in as the menu opens, out as its windows go)
    float pad_a = s.menu ? std::min(1.0f, (float)(now - s.menu_on_ns) / (float)MPAD_IN) * mpad_fade(now) : 0.0f;
    {
        static int dbg = -1;  // (MHGU_TOUCH_LOG: when the menu pad began to go and when it was gone, after the last window)
        static float was;
        if (dbg < 0) dbg = getenv("MHGU_TOUCH_LOG") != nullptr;
        float out = s.menu ? mpad_fade(now) : 0.0f;
        uint64_t m = g_menu_ns.load();
        if (dbg && m && was >= 1.0f && out < 1.0f) rt_logf("[touch] menu pad going, %.0f ms after the last menu window\n", (now - m) / 1e6);
        if (dbg && m && was > 0.0f && out <= 0.0f) rt_logf("[touch] menu pad gone, %.0f ms after the last menu window\n", (now - m) / 1e6);
        was = out;
    }
    // (in a menu of the game's the player's buttons stay, at half strength so its window reads under them, as in the
    // MH4U port; the menu pad's group over them at full)
    for (int i = 0; i < C_COUNT; i++) {
        if (!in_mode(i, s.menu)) continue;
        float k = of_mpad(i) ? pad_a : s.menu && i != C_TREE ? .5f : 1.0f;  // (the tree's button: the menu's own)
        if (!of_mpad(i) && pad_a > 0 && in_mode(C_MPAD, s.menu) && under_mpad(s.layout, i, w, h)) k *= 1 - pad_a;
        if (k > .01f) control(dl, font, s.layout, i, w, h, s, a * k);
    }
    // (1.1, A15) the auto-run button: the sprint lock's circle, at rest while a run can lock (with the stick or the run going
    // on, the stick draws it)
    if (config_live_touch_show(TB_RUN_BUTTON) && s.run_can && !s.stick_on && !s.run_free) {
        Geo lg = lock_geo(s.layout, s, w, h);
        lock_circle_of(dl, s.layout, lg.c, lg.r, a, false, false);
    }
    // the HUD parts that answer a finger: the item bar's turn, the art performed (the item bar's arrows as
    // in a hunt while a menu is open too: nothing changes as one opens, though they turn nothing then)
    Rect item = zone_rect(z, HP_ITEMS, w, h), arts = zone_rect(z, HP_ARTS, w, h);
    if (item.ok && config_live_touch_show(TB_ITEM_ARROWS)) {
        for (int d = -1; d <= 1; d += 2) {
            bool lit = now < s.item_flash && s.item_dir == d;
            int c = d < 0 ? C_ITEML : C_ITEMR;
            Geo g = place(s.layout, c, w, h);
            // (a picture of the player's on it, as the editor shows: until 1.0.1 only the editor drew it)
            if (!pic_face(dl, s.layout, c, g, lit ? 1.0f : 0.0f, a)) item_arrow_disc(dl, g, d, lit, a);
        }
    } else if (item.ok) {
        float cy = (item.y0 + item.y1) * .5f, ch = .03f * h;
        for (int d = -1; d <= 1; d += 2) {
            bool lit = now < s.item_flash && s.item_dir == d;
            float x = d < 0 ? item.x0 - .012f * h : item.x1 + .012f * h;
            dl->AddTriangleFilled(ImVec2(x + d * ch * .55f, cy), ImVec2(x - d * ch * .45f, cy - ch), ImVec2(x - d * ch * .45f, cy + ch),
                                  fade(lit ? GLOW : GOLD, a * (lit ? 1.0f : .55f)));
        }
    }
    if (arts.ok && now < s.art_flash) {
        float rows[3][2];
        int nr = arts_rows(z, w, h, rows);
        if (s.art_row < nr)
            dl->AddRect(ImVec2(arts.x0, rows[s.art_row][0]), ImVec2(arts.x1, rows[s.art_row][1]), fade(GLOW, a), .01f * h, 0, .005f * h);
    }
    hold_ring(dl, s, h, now);
}
