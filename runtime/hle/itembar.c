// The mouse wheel turns the item bar directly: one item left or right per notch, without holding L (host_input.c).
//
// The player keeps the selected pouch slot at +0x3298 (u16: 0x28 the empty "(No Item)" place, else the slot: in a test
// save 0 Potion, 1 Mega Potion). Its item bar handler (0x4f7f38, r0 = the player; called every update from 0x49baf4)
// returns early unless f_47bcd0(player) == 1, f_47b918(player) == 0 and vfunc +0x230(player, 1) == 1 (the player may
// pick an item now). Then, while the bar is open (L held: vfunc +0x25c(player, 1)) or for the player's actions 0x43 /
// 0x44 (vfunc +0x2e8, "action pressed": an item to the left / right without L), it moves the selection: actions 0xa /
// 0x44 right, 9 / 0x43 left: +0x3298 = f_4880fc(player, slot, 0 right / 1 left), which skips the empty slots (and
// stops at the empty place, the bar's left end), and sets bit 1 (right) or 2 (left) of +0x253c for the bar's turn
// animation. The handler is hooked: after it, a notch of
// the wheel does the same, past the same checks. One notch per update, at most a few waiting; notches while the
// handler doesn't run (towns, menus, cutscenes) are dropped; those while the player may not pick an item wait 0.6 s.
// The bar held open (the touch controls' long press on it, #109): the vfuncs +0x25c / +0x260 / +0x264 (0x4a3018,
// 0x4a302c, 0x4a3040, the same for every weapon's class) test, set and clear bits of the hunter's word +0x2770. Bit 0 is
// the bar open: the handler clears it, then sets it while the player's action 6 (L held) is down and bit 20 (0x100000) is
// not, and the HUD draws the bar with its neighbouring items while it is set. After the handler, while a hold is asked
// for, it is set too, past the same checks, with nothing pressed: the camera's L isn't touched.
// (1.2) The item wheel (runtime/item_wheel.cpp) reads the pouch here and picks a slot here: f_4880fc's own data, the
// pouch's object (*0x1a584b8, the variable its GOT entry 0x1a3a828 points at: f_39bfcc's r8) holds its 50 slots from
// +0x1a, 4 bytes each: u16 the item, s16 how many. Which ones the bar stops on is the game's own walk, f_4880fc from the
// empty place (0x28) to the right until it comes back to it: the bar's order (the items 0..23, then the game's other
// places; the ammo's 24..31 only for a gunner's bar). A pick is written as the handler writes a turn, past the same
// checks (the selected slot and the turn's bit, which way it is shorter), at the first update the hunter may pick; one
// that can't be taken waits 0.6 s, as a notch. Only while the wheel is open (itembar_watch) is the walk made.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "../hle.h"
#include "itembar.h"
#include "mousecam.h"

#define FN_ITEM_BAR      0x4f7f38u  // the player's item bar handler (r0 = the player)
#define FN_PL_IS_LOCAL   0x47bcd0u  // (player) 1: the handler goes on
#define FN_PL_BUSY       0x47b918u  // (player) 0: the handler goes on
#define FN_ITEM_NEXT     0x4880fcu  // (player, slot, 0 right / 1 left): the next slot holding an item
#define VF_CAN_SELECT    0x230u     // vfunc (player, 1) 1: may pick an item now
#define PL_ITEM_SLOT     0x3298u    // u16: the selected pouch slot
#define PL_ITEM_FLAGS    0x253cu    // bit 1: turned right, bit 2: turned left (the bar's animation)
#define PL_BAR_BITS      0x2770u    // bit 0: the bar open (its neighbouring items shown), bit 20: not now
#define BAR_OPEN         0x1u
#define BAR_BLOCKED      0x100000u
#define HOLD_NS          250000000ull  // a hold not asked for again within this is over (the touch side stopped)
#define MAX_WAITING      4
#define ACTIVE_NS        200000000ull  // notches older than the handler's last run by this much are dropped
#define G_POUCH          0x1a584b8u    // the pouch's object * (1.2, the item wheel)
#define G_GAMECONTROL    0x1a8ca48u    // sGameControl *: +0xa5 the game's language (hle/weapontree.c)
#define POUCH_SLOT0      0x1au         // + 4 * slot: u16 the item, then s16 how many
#define WATCH_NS         1500000000ull // the wheel's snapshot taken this long after it last asked
#define PICK_KEEP_NS     600000000ull  // a pick the hunter can't take now waits this long

static bool sane(uint32_t a);
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_steps;                  // notches waiting: < 0 left, > 0 right
static volatile uint64_t g_seen_ns;  // when the handler last ran
static uint64_t g_steps_ns;          // when the last one came
static volatile uint64_t g_hold_ns;  // when the bar was last asked to be held open (0: not)
#define KEEP_NS 600000000ull         // a notch the player may not take now (a swing, a roll) waits this long

void itembar_scroll(int steps) {
    uint64_t seen = g_seen_ns, now = plat_now_ns();
    if (!seen || now - seen >= ACTIVE_NS) return;  // (no item bar now)
    pthread_mutex_lock(&g_lock);
    g_steps_ns = now;
    g_steps += steps;
    if (g_steps > MAX_WAITING) g_steps = MAX_WAITING;
    if (g_steps < -MAX_WAITING) g_steps = -MAX_WAITING;
    pthread_mutex_unlock(&g_lock);
}

void itembar_hold(bool open) { g_hold_ns = open ? plat_now_ns() : 0; }

// ---- (1.2) the item wheel's
static ItembarPouch g_pouch;           // (g_lock)
static volatile uint64_t g_watch_ns;
static int g_pick = -1;                // (g_lock) a slot asked for, -1 none
static uint64_t g_pick_ns;
static volatile uint32_t g_picked;
static volatile uint64_t g_bar_ns;     // the hunter's bar handled lately (a quest, not a Prowler)
static int g_wheel_log = -1;           // MHGU_WHEEL_LOG=1: the pouch as it changes, the picks

void itembar_watch(void) { g_watch_ns = plat_now_ns(); }

bool itembar_pouch(ItembarPouch *out) {
    pthread_mutex_lock(&g_lock);
    *out = g_pouch;
    pthread_mutex_unlock(&g_lock);
    return out->serial && plat_now_ns() - out->ns < WATCH_NS;
}

void itembar_pick(int slot) {
    pthread_mutex_lock(&g_lock);
    g_pick = slot, g_pick_ns = plat_now_ns();
    pthread_mutex_unlock(&g_lock);
}

uint32_t itembar_picked(void) { return g_picked; }

int itembar_language(void) {
    uint32_t gc = LD32(G_GAMECONTROL);
    int l = sane(gc) ? LD8(gc + 0xa5) : 1;
    return l >= 1 && l <= 5 ? l : 1;
}

bool itembar_ready(void) {
    uint64_t b = g_bar_ns;
    return b && plat_now_ns() - b < ACTIVE_NS;
}

static uint32_t call(Cpu *c, uint32_t fn, uint32_t r0, uint32_t r1, uint32_t r2) {
    uint32_t saved[16];
    for (int i = 0; i < 16; i++) saved[i] = c->r[i];
    c->r[0] = r0, c->r[1] = r1, c->r[2] = r2;
    guest_call(c, fn);
    uint32_t v = c->r[0];
    for (int i = 0; i < 16; i++) c->r[i] = saved[i];
    return v;
}

static bool sane(uint32_t a) { return a >= 0x08000000u && a < 0xF0000000u && !(a & 3); }

// The pouch now, and the bar's walk through it (the game's own turn, f_4880fc, from its empty place to the right)
static void snapshot(Cpu *c, uint32_t pl, uint64_t now, ItembarPouch *p) {
    memset(p, 0, sizeof *p);
    uint32_t obj = LD32(G_POUCH);
    p->selected = LD16(pl + PL_ITEM_SLOT);
    uint32_t gc = LD32(G_GAMECONTROL);
    p->language = sane(gc) ? LD8(gc + 0xa5) : 1;
    if (!sane(obj)) return;
    for (int i = 0; i < ITEMBAR_SLOTS; i++) {
        p->id[i] = LD16(obj + POUCH_SLOT0 + 4u * i);
        p->count[i] = (int16_t)LD16(obj + POUCH_SLOT0 + 2 + 4u * i);
    }
    uint32_t at = ITEMBAR_EMPTY;
    for (int k = 0; k < ITEMBAR_SLOTS; k++) {
        at = call(c, FN_ITEM_NEXT, pl, at, 0) & 0xffff;
        if (at == ITEMBAR_EMPTY || at >= ITEMBAR_SLOTS || p->usable[at]) break;
        p->usable[at] = 1, p->order[p->n_order++] = (int)at;
    }
    pthread_mutex_lock(&g_lock);
    p->serial = g_pouch.serial + 1, p->ns = now;
    bool changed = memcmp(p->id, g_pouch.id, sizeof p->id) || memcmp(p->count, g_pouch.count, sizeof p->count) ||
                   memcmp(p->usable, g_pouch.usable, sizeof p->usable) || p->selected != g_pouch.selected;
    g_pouch = *p;
    pthread_mutex_unlock(&g_lock);
    if (g_wheel_log > 0 && changed) {
        char line[1024];
        int n = snprintf(line, sizeof line, "[item wheel] pouch %08x, on the bar %d:", obj, p->selected);
        for (int i = 0; i < ITEMBAR_SLOTS && n < (int)sizeof line - 24; i++)
            if (p->id[i]) n += snprintf(line + n, sizeof line - n, " %d=%u x%d%s", i, p->id[i], p->count[i], p->usable[i] ? "" : "(no)");
        LOG("%s\n", line);
    }
}

// The wheel's part of an update of the bar's handler: the snapshot while it is open, a pick past the handler's checks
static void wheel(Cpu *c, uint32_t pl, uint64_t now) {
    if (g_wheel_log < 0) g_wheel_log = getenv("MHGU_WHEEL_LOG") ? atoi(getenv("MHGU_WHEEL_LOG")) : 0;
    g_bar_ns = now;
    pthread_mutex_lock(&g_lock);
    int pick = g_pick;
    uint64_t pick_ns = g_pick_ns;
    pthread_mutex_unlock(&g_lock);
    uint64_t w = g_watch_ns;
    if (pick < 0 && (!w || now - w > WATCH_NS)) return;
    ItembarPouch p;
    snapshot(c, pl, now, &p);
    if (pick < 0) return;
    uint32_t vt = LD32(pl), can_select = vt ? LD32(vt + VF_CAN_SELECT) : 0;
    bool may = call(c, FN_PL_BUSY, pl, 0, 0) == 0 && can_select && call(c, can_select, pl, 1, 0) == 1;
    if (!may && now - pick_ns <= PICK_KEEP_NS) return;  // (a swing, a roll: a moment more)
    pthread_mutex_lock(&g_lock);
    if (g_pick == pick) g_pick = -1;
    pthread_mutex_unlock(&g_lock);
    if (!may || pick >= ITEMBAR_SLOTS || !p.usable[pick]) {
        if (g_wheel_log > 0) LOG("[item wheel] slot %d not picked (%s)\n", pick, !may ? "the hunter can't pick an item now" : "not on the bar");
        return;
    }
    int cur = p.selected, from = -1, to = -1;
    for (int k = 0; k < p.n_order; k++) {
        if (p.order[k] == cur) from = k;
        if (p.order[k] == pick) to = k;
    }
    if (cur != pick) {  // (the turn's animation the shorter way round, as the bar would turn)
        int n = p.n_order + 1, right = from < 0 ? 1 : ((to - from) % n + n) % n <= n / 2;
        ST16(pl + PL_ITEM_SLOT, pick);
        ST32(pl + PL_ITEM_FLAGS, LD32(pl + PL_ITEM_FLAGS) | (right ? 2u : 4u));
    }
    g_picked++;
    if (g_wheel_log > 0) LOG("[item wheel] slot %d (item %u) on the bar, was %d\n", pick, p.id[pick], cur);
}

static void item_bar(Cpu *c) {
    uint32_t pl = c->r[0];
    fnhook_call_original(c, FN_ITEM_BAR);
    uint64_t now = plat_now_ns(), seen = g_seen_ns;
    g_seen_ns = now;
    bool local = pl == weapon_hunter();
    if (local) mousecam_lock_shot();  // (the hunt camera's handler doesn't run while a gun aims)
    uint64_t hold = g_hold_ns;
    if (hold && local && now - hold < HOLD_NS && sane(pl) && call(c, FN_PL_IS_LOCAL, pl, 0, 0) == 1 &&
        call(c, FN_PL_BUSY, pl, 0, 0) == 0) {  // (held open: as the handler opens it for L, past its checks)
        uint32_t vt = LD32(pl), can_select = vt ? LD32(vt + VF_CAN_SELECT) : 0;
        uint32_t bits = LD32(pl + PL_BAR_BITS);
        if (can_select && call(c, can_select, pl, 1, 0) == 1 && !(bits & BAR_BLOCKED)) ST32(pl + PL_BAR_BITS, bits | BAR_OPEN);
    }
    if (local && sane(pl) && !weapon_prowler(pl) && call(c, FN_PL_IS_LOCAL, pl, 0, 0) == 1) wheel(c, pl, now);
    pthread_mutex_lock(&g_lock);
    if (seen && now - seen >= ACTIVE_NS) g_steps = 0;  // (scrolled while it didn't run)
    int dir = g_steps > 0 ? 1 : g_steps < 0 ? -1 : 0;
    pthread_mutex_unlock(&g_lock);
    if (!dir || !sane(pl) || call(c, FN_PL_IS_LOCAL, pl, 0, 0) != 1) return;  // (another player's: not ours)
    if (weapon_prowler(pl)) {  // (a Prowler's bar holds Support Moves, chosen with L + Y / A: runtime/touch.cpp)
        pthread_mutex_lock(&g_lock);
        g_steps = 0;
        pthread_mutex_unlock(&g_lock);
        return;
    }
    uint32_t vt = LD32(pl);
    uint32_t can_select = vt ? LD32(vt + VF_CAN_SELECT) : 0;  // (vtables are in main's image: not heap addresses)
    bool may = call(c, FN_PL_BUSY, pl, 0, 0) == 0 && can_select && call(c, can_select, pl, 1, 0) == 1;
    pthread_mutex_lock(&g_lock);
    // (not now: kept a moment, for the end of a swing, a roll; then dropped, not kept for when a long attack is over.
    // Dropped at once, a swipe in a fight often did nothing)
    if (may) g_steps -= dir;
    else if (now - g_steps_ns > KEEP_NS) g_steps = 0;
    pthread_mutex_unlock(&g_lock);
    if (!may) return;
    uint32_t slot = call(c, FN_ITEM_NEXT, pl, LD16(pl + PL_ITEM_SLOT), dir > 0 ? 0 : 1);
    ST16(pl + PL_ITEM_SLOT, slot);
    ST32(pl + PL_ITEM_FLAGS, LD32(pl + PL_ITEM_FLAGS) | (dir > 0 ? 2u : 4u));
}

void itembar_init(void) {
    fnhook_set(FN_ITEM_BAR, hle_register("itembar:item_bar", item_bar));
}
