// The item wheel (item_wheel.h): the app's side. The pouch and the pick are runtime/hle/itembar.c's; the panel is
// runtime/item_wheel_panel.cpp (the other ports' the same); this file gives it the game's names and icons, opens and
// closes it, and feeds it the fingers, the mouse, a key, a controller's button and stick.
//
// The pouch's slots as the wheel shows them: the items' three pages as the game keeps them (0..7, 8..15, 16..23: each
// item always in the same direction, 0 up and on clockwise), then what else the bar stops on (a gunner's ammo or
// coatings, the game's own ammo that never runs out), eight to a page in the bar's order. A page with nothing is left
// out. The items' icons and colours: table/itemData.itm (44 bytes an item, the id its index: +0x10 the icon, +0x11 its
// colour), names: <lang>/table/itemData_<lang>.gmd (two strings an item), the icons: the grey sheet the weapon tree
// reads (<lang>/GUI/99_texture/HD_cmn_icon_GSM_NOMIP.tex: its large icons from y 416, 48 pixels a cell, ten a row, a
// cell's number the item's icon: 22 a potion's bottle, 42 a whetstone, 21 a pickaxe), as the game tints them.
#include "item_wheel.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "config.h"
#include "haptics.h"
#include "hle/input.h"
#include "hle/itembar.h"
#include "imgui.h"
#include "item_wheel_panel.h"
#include "logwriter.h"
#include "overlay.h"
#include "weapon_tree.h"
#include "platform.h"
#include "touch.h"  // (1.2.1: touch_item_wheel_spot)

extern "C" const char *romfs_host_path(const char *rpath);  // (runtime/romfs.h, a C header)
extern "C" uint32_t tegra_default_block_height_log2(uint32_t height_in_blocks);  // (runtime/nvn/tegra.h, a C header)
extern "C" void tegra_deswizzle(const uint8_t *src, uint8_t *dst, uint32_t wb, uint32_t hb, uint32_t d, uint32_t bpb,
                                uint32_t block_height_log2, uint32_t block_depth_log2);
#define LOG(...) rt_logf(__VA_ARGS__)
#define B(btn) (1ull << (btn))

namespace {

const uint64_t MS = 1000000ull;
const float ANIM_MS = 120.f;
const char *const LANG_FOLDER[6] = {"eng", "eng", "fre", "spa", "ger", "ita"};  // (the font has Latin letters only)
const int ITEM_PAGES = 3;  // (the pouch's items: 24 slots, three pages of eight)

std::string read_file(const char *rpath) {
    const char *path = romfs_host_path(rpath);
    FILE *f = path ? fopen(path, "rb") : nullptr;
    if (!f) return std::string();
    std::string d;
    char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0 && d.size() < (16u << 20)) d.append(buf, n);
    fclose(f);
    return d;
}
uint32_t u32(const std::string &d, size_t o) {
    uint32_t v = 0;
    if (o + 4 <= d.size()) memcpy(&v, d.data() + o, 4);
    return v;
}
std::vector<std::string> gmd(const std::string &d) {  // (the weapon tree's reader: the strings in order)
    std::vector<std::string> out;
    if (d.size() < 0x30 || memcmp(d.data(), "GMD", 3)) return out;
    uint32_t n = u32(d, 0x18), bytes = u32(d, 0x20);
    if (bytes > d.size() || n > 0x10000) return out;
    for (size_t p = d.size() - bytes; p < d.size() && out.size() < n;) {
        size_t e = d.find('\0', p);
        if (e == std::string::npos) e = d.size();
        out.emplace_back(d, p, e - p);
        p = e + 1;
    }
    return out;
}

// ---- the game's tables (game thread: read once a language, as the wheel is first wanted)
struct Tables {
    int lang = -1;
    std::vector<uint8_t> icon, colour;   // by item
    std::vector<std::string> names;      // the gmd's strings (an item's name: 2 * id)
    item_wheel::Icons icons;
};
Tables g_tables;

void load_tables(int lang) {
    if (g_tables.lang == lang) return;
    Tables t;
    t.lang = lang;
    const std::string d = read_file("nativeNX/table/itemData.itm");
    const size_t n = u32(d, 4);
    if (d.size() >= 8 && n && n < 0x4000 && (d.size() - 8) % n == 0 && (d.size() - 8) / n >= 0x12) {
        const size_t size = (d.size() - 8) / n;
        t.icon.resize(n), t.colour.resize(n);
        for (size_t i = 0; i < n; i++) t.icon[i] = (uint8_t)d[8 + i * size + 0x10], t.colour[i] = (uint8_t)d[8 + i * size + 0x11];
    } else {
        LOG("[item wheel] the items' table can't be read (%s): drawn icons\n", d.empty() ? "no file" : "not the one known");
    }
    const char *lf = LANG_FOLDER[lang >= 1 && lang <= 5 ? lang : 1];
    char p[128];
    snprintf(p, sizeof p, "nativeNX/%s/table/itemData_%s.gmd", lf, lf);
    t.names = gmd(read_file(p));
    snprintf(p, sizeof p, "nativeNX/%s/GUI/99_texture/HD_cmn_icon_GSM_NOMIP.tex", lf);
    const std::string x = read_file(p);
    // TEX: +8 the levels (bits 0-5), the width (6-18) and the height (19-31), +12 the format (bits 8-15: 7 RGBA8)
    const uint32_t b = u32(x, 8), c = u32(x, 12);
    const int w = (b >> 6) & 0x1fff, h = (b >> 19) & 0x1fff;
    if (x.size() >= 0x18 && !memcmp(x.data(), "TEX", 4) && ((c >> 8) & 0xff) == 7 && w >= 256 && w % 256 == 0 && h == 2 * w &&
        x.size() >= 0x18 + (size_t)w * h * 4) {
        std::vector<uint8_t> lin((size_t)w * h * 4);
        tegra_deswizzle((const uint8_t *)x.data() + 0x18, lin.data(), w, h, 1, 4, tegra_default_block_height_log2(h), 0);
        // the large icons, each cell made twice its size pixel for pixel (crisp when the wheel draws them large)
        const int sc = w / 256, cell = 24 * sc, top = 208 * sc, cols = 10, rows = (h - top) / cell, out = cell * 2;
        item_wheel::Icons &ic = t.icons;
        ic.cell = out, ic.columns = cols, ic.rows = rows;
        ic.rgba.assign((size_t)out * cols * out * rows * 4, 0);
        const size_t stride = (size_t)out * cols;
        for (int j = 0; j < cols * rows; j++) {
            const int sx = j % cols * cell, sy = top + j / cols * cell, dx = j % cols * out, dy = j / cols * out;
            for (int y = 0; y < out; y++)
                for (int xx = 0; xx < out; xx++)
                    memcpy(&ic.rgba[((size_t)(dy + y) * stride + dx + xx) * 4], &lin[((size_t)(sy + y / 2) * w + sx + xx / 2) * 4], 4);
        }
        ic.serial = g_tables.icons.serial + 1;
    } else {
        LOG("[item wheel] the game's icons can't be read (%s): drawn ones\n", x.empty() ? "no file" : "not the sheet known");
    }
    LOG("[item wheel] the game's items read (language %d): %zu in the table, %zu names, icons %s\n", lang, t.icon.size(),
        t.names.size() / 2, t.icons.rgba.empty() ? "none" : "the game's");
    g_tables = std::move(t);
}

// ---- the state (g_lock): the input thread opens it and feeds it, the game thread builds what it shows and draws it
std::mutex g_lock;
item_wheel::State g_state;
item_wheel::Content g_content;
uint32_t g_serial;           // the pouch's snapshot the content was built from
int g_built_lang = -1;
bool g_open;                 // (g_lock) open
bool g_want_tables;          // (g_lock) the game thread reads the tables (wanted soon)
SDL_FingerID g_drag;         // the finger that opened it held (kDrag), and the one that went down on it (kTap)
SDL_FingerID g_tap;
bool g_tap_on;
bool g_by_mouse;             // opened by a key: the mouse points (its motion is the wheel's)
bool g_held_was;             // the key or the controller's button, at the last update
uint64_t g_prev_buttons;     // (the controller's L, R, B, d-pad: their presses while it is open)
uint64_t g_in, g_out;        // when it opened, when it closed (the fade)
uint64_t g_gone_ns;          // since when the bar isn't there (it closes after a moment)
uint64_t g_closed_off_ns;    // closed by a finger off it (its button tapped again: no new one under that finger)
float g_w = 1280, g_h = 720; // the window as drawn last
bool g_drawing;
// the use of the item picked ([Touch] ItemWheelUse): Y pressed once the pick is taken
bool g_use_pending;
uint32_t g_use_base;
uint64_t g_use_t0, g_use_until;

int g_log = -1;  // MHGU_WHEEL_LOG

float ease(float t) {
    t = std::clamp(t, 0.f, 1.f);
    return 1 - (1 - t) * (1 - t);
}

// What the wheel shows, from the bar's snapshot (g_lock)
void build(const ItembarPouch &p) {
    using namespace item_wheel;
    Content &c = g_content;
    c.pages.clear();
    c.on_bar = p.selected;
    c.spanish = config_language() == 1;
    c.icons = g_tables.icons.rgba.empty() ? nullptr : &g_tables.icons;
    auto item = [&](int slot) {
        Item it;
        it.slot = slot, it.id = p.id[slot], it.count = p.count[slot], it.usable = p.usable[slot] != 0;
        if (it.id > 0 && (size_t)it.id < g_tables.icon.size()) it.icon = g_tables.icon[it.id], it.colour = g_tables.colour[it.id];
        if (it.id > 0 && 2 * (size_t)it.id < g_tables.names.size()) it.name = g_tables.names[2 * it.id];
        if (it.count <= 0) it.id = 0;
        return it;
    };
    for (int pg = 0; pg < ITEM_PAGES; pg++) {  // (the items: their own places)
        Page page;
        bool any = false;
        for (int k = 0; k < kSectors; k++) {
            page.items[k] = item(pg * kSectors + k);
            any |= page.items[k].id > 0;
        }
        if (any) c.pages.push_back(page);
    }
    Page extra;  // (the rest the bar stops on, in its order)
    int n = 0;
    for (int k = 0; k < p.n_order; k++) {
        const int s = p.order[k];
        if (s < ITEM_PAGES * kSectors || s == ITEMBAR_EMPTY) continue;
        extra.items[n++] = item(s);
        if (n == kSectors) c.pages.push_back(extra), extra = Page(), n = 0;
    }
    if (n) c.pages.push_back(extra);
    if (c.pages.empty()) c.pages.push_back(Page());
}

bool refresh() {  // (g_lock) the content from the bar's last snapshot; false: no bar now
    ItembarPouch p;
    const bool ok = itembar_pouch(&p);
    if (!ok && !p.serial) return false;
    if (p.serial != g_serial || g_built_lang != g_tables.lang) {
        g_serial = p.serial, g_built_lang = g_tables.lang;
        build(p);
    }
    g_content.hint = g_state.way == item_wheel::kHeld ? (g_by_mouse ? 2 : 1) : 0;
    return true;
}

// (1.2.1) On the game's picture, where the layout in use has it and at its size (touch.cpp: the editors' stand-in of it,
// the settings' Wheel size)
void spot(float w, float h) {
    float area[4];
    touch_item_wheel_spot(w, h, area, &g_state.at_x, &g_state.at_y, &g_state.size);
    g_state.ax = area[0], g_state.ay = area[1], g_state.aw = area[2], g_state.ah = area[3];
}

void open_locked(int way, float x, float y) {
    itembar_watch();
    refresh();
    spot(g_w, g_h);
    item_wheel::Place(g_state, g_w, g_h);
    item_wheel::Open(g_state, g_content, way, x * g_w, y * g_h);
    g_open = true, g_in = plat_now_ns(), g_out = 0, g_tap_on = false;
    if (g_log > 0) LOG("[item wheel] opened (%s), page %d of %zu\n", way == item_wheel::kDrag ? "held" : way == item_wheel::kHeld ? (g_by_mouse ? "a key" : "a controller") : "a tap",
                       g_state.page + 1, g_content.pages.size());
}

void close_locked(const char *why) {
    if (!g_open) return;
    g_open = false, g_out = plat_now_ns(), g_tap_on = false;
    item_wheel::Close(g_state);
    if (g_log > 0) LOG("[item wheel] closed (%s)\n", why);
}

// A result of the panel's: a pick goes to the bar (and is used, with the option), a close closes (g_lock)
void result(const item_wheel::Result &r) {
    if (r.act == item_wheel::Result::kPick) {
        itembar_pick(r.slot);
        if (config_live_touch_show(TB_WHEEL_USE)) g_use_pending = true, g_use_base = itembar_picked(), g_use_t0 = plat_now_ns();
        haptics_tap();
        if (g_log > 0) LOG("[item wheel] slot %d picked%s\n", r.slot, g_use_pending ? ", to be used" : "");
        close_locked("picked");
    } else if (r.act == item_wheel::Result::kClose) {
        close_locked("closed by the player");
    }
}

int panel_kind(Uint32 type) {
    return type == SDL_EVENT_FINGER_DOWN ? item_wheel::kDown : type == SDL_EVENT_FINGER_MOTION ? item_wheel::kMove : item_wheel::kUp;
}

}  // namespace

extern "C" {

bool item_wheel_on(void) { return config_live_touch_show(TB_ITEM_WHEEL) != 0; }

bool item_wheel_available(void) { return item_wheel_on() && itembar_ready(); }

bool item_wheel_is_open(void) {
    std::lock_guard<std::mutex> l(g_lock);
    return g_open;
}

bool item_wheel_drawing(void) {
    std::lock_guard<std::mutex> l(g_lock);
    return g_open || g_drawing;
}

void item_wheel_open_drag(SDL_FingerID finger, float x, float y) {
    if (!item_wheel_available()) return;
    std::lock_guard<std::mutex> l(g_lock);
    if (g_open || (g_closed_off_ns && plat_now_ns() - g_closed_off_ns < 300 * MS)) return;
    if (g_log < 0) g_log = getenv("MHGU_WHEEL_LOG") ? atoi(getenv("MHGU_WHEEL_LOG")) : 0;
    g_drag = finger, g_by_mouse = false;
    open_locked(item_wheel::kDrag, x, y);
    haptics_tap();
}

bool item_wheel_event(const SDL_Event *e) {
    std::lock_guard<std::mutex> l(g_lock);
    if (!g_open) return false;
    const float w = g_w, h = g_h;
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN:
        if (!e->key.repeat && (e->key.scancode == SDL_SCANCODE_AC_BACK || e->key.scancode == SDL_SCANCODE_ESCAPE)) {
            close_locked("Back");
            return true;
        }
        return false;
    case SDL_EVENT_FINGER_DOWN: case SDL_EVENT_FINGER_MOTION: case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED: {
        const SDL_FingerID id = e->tfinger.fingerID;
        const float x = e->tfinger.x * w, y = e->tfinger.y * h;
        const bool up = e->type == SDL_EVENT_FINGER_UP || e->type == SDL_EVENT_FINGER_CANCELED;
        if (g_state.way == item_wheel::kDrag && id == g_drag) {
            if (e->type == SDL_EVENT_FINGER_CANCELED) {
                close_locked("the finger taken by the system");
                return false;
            }
            result(item_wheel::Finger(panel_kind(e->type), x, y, g_content, g_state));
            return !up;  // (its lift goes on to the touch controls too: the button's finger ends there, pressing nothing)
        }
        if (e->type == SDL_EVENT_FINGER_DOWN) {
            if (g_state.way == item_wheel::kDrag) {  // (another finger while one slides: only the page buttons)
                bool off = false;
                item_wheel::Finger(item_wheel::kDown, x, y, g_content, g_state, &off);
                return false;
            }
            if (g_tap_on) return false;  // (one finger on it at a time: the others are the controls')
            bool off = false;
            item_wheel::Result r = item_wheel::Finger(item_wheel::kDown, x, y, g_content, g_state, &off);
            if (off) {  // (off the wheel: it closes, and the finger goes on to the controls)
                close_locked("a finger off it");
                g_closed_off_ns = plat_now_ns();
                return false;
            }
            g_tap = id, g_tap_on = true;
            result(r);
            return true;
        }
        if (!g_tap_on || id != g_tap) return false;  // (a finger that was down before: the controls')
        if (up) g_tap_on = false;
        if (e->type == SDL_EVENT_FINGER_CANCELED) return true;
        result(item_wheel::Finger(panel_kind(e->type), x, y, g_content, g_state));
        return true;
    }
    case SDL_EVENT_MOUSE_MOTION:
        if (e->motion.which == SDL_TOUCH_MOUSEID) return false;
        if (g_state.way == item_wheel::kHeld) {
            if (g_by_mouse) item_wheel::MouseMove(e->motion.xrel, e->motion.yrel, h, g_content, g_state);
            return true;
        }
        if (e->motion.state & SDL_BUTTON_LMASK) {
            SDL_Window *win = SDL_GetWindowFromID(e->motion.windowID);
            int ww = 0, wh = 0;
            if (win) SDL_GetWindowSize(win, &ww, &wh);
            if (ww > 0 && wh > 0) result(item_wheel::Finger(item_wheel::kMove, e->motion.x / ww * w, e->motion.y / wh * h, g_content, g_state));
        }
        return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP: {
        if (e->button.which == SDL_TOUCH_MOUSEID) return false;
        const bool down = e->type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (e->button.button == SDL_BUTTON_RIGHT) {
            if (down) close_locked("a right click");
            return true;
        }
        if (e->button.button != SDL_BUTTON_LEFT) return true;
        if (g_state.way == item_wheel::kHeld) {  // (a click while the key is held: the item pointed at)
            if (down) result(item_wheel::Release(g_content, g_state));
            return true;
        }
        SDL_Window *win = SDL_GetWindowFromID(e->button.windowID);
        int ww = 0, wh = 0;
        if (win) SDL_GetWindowSize(win, &ww, &wh);
        if (ww <= 0 || wh <= 0) return true;
        bool off = false;
        item_wheel::Result r = item_wheel::Finger(down ? item_wheel::kDown : item_wheel::kUp, e->button.x / ww * w,
                                                  e->button.y / wh * h, g_content, g_state, &off);
        if (off) close_locked("a click off it");
        else result(r);
        return true;
    }
    case SDL_EVENT_MOUSE_WHEEL:
        if (e->wheel.y != 0) item_wheel::Turn(e->wheel.y < 0 ? 1 : -1, g_content, g_state);
        return true;
    default: return false;
    }
}

void item_wheel_input(bool held, bool mouse, uint64_t *buttons, int *rx, int *ry) {
    const uint64_t now = plat_now_ns();
    std::lock_guard<std::mutex> l(g_lock);
    if (g_log < 0) g_log = getenv("MHGU_WHEEL_LOG") ? atoi(getenv("MHGU_WHEEL_LOG")) : 0;
    const bool avail = item_wheel_available();
    g_want_tables |= avail;
    // (the bar gone a moment - a menu of the game's, a cutscene, the quest's end -, or the settings menu: closed)
    if (g_open && (!avail || overlay_menu_open() || weapon_tree_is_open())) {
        if (!g_gone_ns) g_gone_ns = now;
        if (now - g_gone_ns > 250 * MS || overlay_menu_open()) close_locked(avail ? "the settings menu" : "the item bar gone");
    } else {
        g_gone_ns = 0;
    }
    const uint64_t pressed = *buttons & ~g_prev_buttons;
    g_prev_buttons = *buttons;
    if (held && !g_held_was && avail && !g_open) {
        g_by_mouse = mouse;
        open_locked(item_wheel::kHeld, .5f, .5f);
    }
    if (g_open && g_state.way == item_wheel::kHeld) {
        if (!held) {
            result(item_wheel::Release(g_content, g_state));
        } else {
            const float x = *rx / 32767.f, y = -*ry / 32767.f, len = std::min(1.f, hypotf(x, y));
            item_wheel::Point(x, y, len, g_content, g_state);
            *rx = *ry = 0;  // (the stick points: the camera stays)
        }
    }
    if (g_open) {
        itembar_watch();
        if (pressed & (B(BTN_L) | B(BTN_LEFT))) item_wheel::Turn(-1, g_content, g_state);
        if (pressed & (B(BTN_R) | B(BTN_RIGHT))) item_wheel::Turn(1, g_content, g_state);
        if (pressed & B(BTN_B)) close_locked("B");
        *buttons &= ~(B(BTN_L) | B(BTN_R) | B(BTN_LEFT) | B(BTN_RIGHT) | B(BTN_B));
    }
    g_held_was = held;
    // the item picked used: Y once the bar has it (a moment at most), as a tap on the bar uses it
    if (g_use_pending) {
        if (itembar_picked() != g_use_base) {
            g_use_pending = false, g_use_until = now + 110 * MS;
            if (g_log > 0) LOG("[item wheel] used: Y, the pick taken after %d ms\n", (int)((now - g_use_t0) / MS));
        } else if ((int64_t)(now - g_use_t0) > (int64_t)(900 * MS)) {  // (signed: a held key's pick starts after `now`)
            g_use_pending = false;
            if (g_log > 0) LOG("[item wheel] not used: the pick not taken in time\n");
        }
    }
    if (now < g_use_until) *buttons |= B(BTN_Y);
}

void item_wheel_draw(float w, float h) {
    if (w <= 0 || h <= 0) return;
    const uint64_t now = plat_now_ns();
    std::lock_guard<std::mutex> l(g_lock);
    g_w = w, g_h = h;
    spot(w, h);
    if (g_want_tables) load_tables(itembar_language());
    if (g_open) {
        itembar_watch();
        refresh();
    }
    float a;
    if (g_open) a = ease((now - g_in) / (ANIM_MS * MS));
    else if (g_out && now - g_out < (uint64_t)(ANIM_MS * MS)) a = 1 - ease((now - g_out) / (ANIM_MS * MS));
    else a = 0;
    g_drawing = a > 0;
    if (a <= 0) return;
    item_wheel::Look &look = g_content.look;  // (the touch controls' colours: touch.cpp)
    look.plate = IM_COL32(10, 14, 20, 255), look.plate_lit = IM_COL32(24, 84, 124, 255), look.rim = IM_COL32(28, 76, 110, 255);
    look.gold = IM_COL32(96, 214, 255, 255), look.ink = IM_COL32(248, 252, 255, 255), look.dim = IM_COL32(168, 194, 214, 255);
    look.glow = IM_COL32(174, 242, 255, 255);
    item_wheel::Draw(ImGui::GetForegroundDrawList(), w, h, a, g_content, g_state);
}

}  // extern "C"
