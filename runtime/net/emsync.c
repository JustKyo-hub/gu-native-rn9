// Small monsters synced in multiplayer (ini [Multiplayer] SyncSmallMonsters). The game syncs only large monsters:
// each has a master player whose game runs its AI and sends every new action with its full state (netEmAction),
// the others replay it. Small monsters ("zako", network ids 10000 + a quest-wide spawn index) get the same code but
// never a master: every game runs them itself (flag 0x80, "simulate locally"), so each player sees them elsewhere.
// Here, per zone, one player becomes their master (the first one there; claims below) (flag 8: the game then
// sends their actions), the others' copies follow (0x80 cleared: they replay what arrives). Only that zone's small
// monsters, only while this player stands there with another one; when this player's zone changes, at once (before the
// zones settle), and at any other moment, the monsters marked get their own two bits back and no other one is written
// (MHXX's and MH4U's 1.0.2.6 marks outlived a change of zone: the game kept that monster past its zone's end, and its
// code or tables went from under it). A filter in the game's per-monster receive (tools/gen.py PATCHES, 0x2cb120) lets
// a small monster's message through only into a copy marked to follow, from the master it follows, in its zone.
// Details: docs/research/small-monster-sync.md.
#include <string.h>

#include "../config.h"
#include "../hle.h"
#include "net.h"

// Game data (main, v1.4.0; runtime addresses)
#define G_SENEMY      0x1a51fe0u  // sEnemy *: +0x1c: the 10 live enemies of the loaded zone
#define G_SPLAYER     0x1a85b58u  // sPlayer *: +0x1c: the 4 player slots
#define G_MEMBER      0x1a8ca48u  // +0x30: the local player's slot
#define EN_INFO       0x1428u     // enemy: status block pointer
#define INFO_FLAGS    0x1a8u      // u32: 8 = master (sends), 0x80 = simulated locally (small monsters)
#define INFO_ID       0x1b6u      // u16: network id (0xffff none; small monsters 10000+)
#define PL_AREA       0x1054u     // player: current area (zone) number, u8 0..12 (setter: uPlayer vtable +0xa4)
#define EN_AREA       0x1054u     // enemy: the zone it is in (u8, as a player's)
// (1.1) the player's move flags: bit 16 set as it walks out of its zone, seconds before the zone byte changes and the
// game lets the old zone's small monsters go (PC, quest 101, MHGU_MOVE_TRACE: set about 3 s ahead, off once in the new
// zone), as MHXX's +0x23a8 (xx-native, xx_online.cpp) and MH4U's +0x23c: the sync is cut then, not at the byte
#define PL_MOVE_FLAGS 0x2748u
#define MOVE_LEAVING  0x10000u
#define F_MASTER      0x8u
#define F_LOCAL       0x80u
#define ZAKO_FIRST    10000u

static int g_area = -1;
static bool g_master, g_shared;  // master of the local zone's small monsters / someone else is in this zone
static int g_state;              // 0 the game's own way, 1 runs them (master), 2 follows g_master_slot
static int g_master_slot = -1;   // whose small monsters this game's copies follow (state 2)

// The small monsters this file marked, each with its own 8 / 0x80 bits from before (put back on unmarking).
typedef struct { uint32_t en, info, bits; uint16_t id; } Marked;
#define MARKED_MAX 16
static Marked g_marked[MARKED_MAX];
static int g_marked_n;

static bool sane(uint32_t a) { return a >= 0x08000000u && a < 0xF0000000u && !(a & 3); }

static bool is_zako(uint32_t en, uint32_t *info) {
    if (!sane(en)) return false;
    uint32_t in = LD32(en + EN_INFO);
    if (!sane(in)) return false;
    uint16_t id = LD16(in + INFO_ID);
    *info = in;
    return id >= ZAKO_FIRST && id != 0xffff;
}

// The zone of a player slot, -1: no such player.
static int slot_area_raw(uint32_t splayer, int i) {
    uint32_t p = LD32(splayer + 0x1c + 4u * (uint32_t)i);
    return sane(p) ? (int)LD8(p + PL_AREA) : -1;
}

// The same, debounced: a new value counts once it has been read for STABLE_NS. (Seen in tests: a value that differs
// for a moment flipped the zone's master between two players standing still.)
#define STABLE_NS 700000000ull
static struct { int stable, cand, raw; uint64_t since; } g_sa[4] = {
    {-1, -1, -1, 0}, {-1, -1, -1, 0}, {-1, -1, -1, 0}, {-1, -1, -1, 0}};

static void areas_update(uint32_t splayer, uint64_t now) {
    for (int i = 0; i < 4; i++) {
        int v = slot_area_raw(splayer, i);
        g_sa[i].raw = v;
        if (v == g_sa[i].stable) {
            if (g_sa[i].cand != v && now - g_sa[i].since > 50000000ull)
                LOG("[emsync] slot %d: area read %d for %llu ms, ignored\n", i, g_sa[i].cand,
                    (unsigned long long)((now - g_sa[i].since) / 1000000));
            g_sa[i].cand = v;
            continue;
        }
        if (v != g_sa[i].cand) g_sa[i].cand = v, g_sa[i].since = now;
        else if (now - g_sa[i].since >= STABLE_NS || g_sa[i].stable == -2) g_sa[i].stable = v;
    }
}
static int slot_area(uint32_t splayer, int i) { (void)splayer; return g_sa[i].stable; }

static void set_bits(uint32_t info, uint32_t bits) {  // (8 and 0x80 as `bits` has them, the rest kept)
    uint32_t *f = (uint32_t *)G2H(info + INFO_FLAGS);
    uint32_t v = __atomic_load_n(f, __ATOMIC_RELAXED), n;
    do {
        n = (v & ~(F_MASTER | F_LOCAL)) | bits;
        if (n == v) return;
    } while (!__atomic_compare_exchange_n(f, &v, n, true, __ATOMIC_SEQ_CST, __ATOMIC_RELAXED));
}

static Marked *find_marked(uint32_t en, uint32_t info, uint16_t id) {
    for (int k = 0; k < g_marked_n; k++)
        if (g_marked[k].en == en && g_marked[k].info == info && g_marked[k].id == id) return &g_marked[k];
    return NULL;
}

// Every marked small monster still in sEnemy's slots (the same monster, status block and id) gets its own bits back
// and the list is emptied (one gone from the slots is never written again); with keep_zone >= 0, that zone's stay
// marked (the caller marks them again). Returns how many got their bits back.
static int unmark_all(uint32_t sen, int keep_zone) {
    Marked kept[MARKED_MAX];
    int nk = 0, n = 0;
    for (int k = 0; sane(sen) && k < 10; k++) {
        uint32_t en = LD32(sen + 0x1c + 4u * (uint32_t)k), info;
        if (!is_zako(en, &info)) continue;
        Marked *m = find_marked(en, info, LD16(info + INFO_ID));
        if (!m) continue;
        if (keep_zone >= 0 && (int)LD8(en + EN_AREA) == keep_zone) {
            if (nk < MARKED_MAX) kept[nk++] = *m;
            continue;
        }
        set_bits(info, m->bits);
        n++;
    }
    memcpy(g_marked, kept, sizeof kept[0] * (size_t)nk);
    g_marked_n = nk;
    return n;
}

// Who runs a zone's small monsters: claims, exchanged over the local play link (ldn_send_aux) twice a second and on
// every change. The player already in a zone keeps it (a newcomer's freshly spawned monsters follow the ones that
// have been running there); two claims for one zone (players arriving together): the lower slot keeps it.
typedef struct { uint8_t magic, slot, area, claim; } Claim;  // claim: 1 = runs `area`'s small monsters
#define CLAIM_MAGIC 0xE5
#define CLAIM_STALE_NS 2500000000ull
static struct { volatile uint64_t at; volatile uint8_t area, claim; } g_claims[4];
static bool g_claiming;  // our own claim (kept while we stay in the zone)

void emsync_aux_received(const void *data, uint32_t len) {
    Claim m;
    if (len < sizeof m) return;
    memcpy(&m, data, sizeof m);
    if (m.magic != CLAIM_MAGIC || m.slot > 3) return;
    g_claims[m.slot].area = m.area, g_claims[m.slot].claim = m.claim;
    g_claims[m.slot].at = plat_now_ns();
}

static bool claims_area(int slot, int area, uint64_t now) {
    return g_claims[slot].claim && g_claims[slot].area == area && now - g_claims[slot].at < CLAIM_STALE_NS;
}

// Every small monster this file marked gets its own bits back (sEnemy still there), and the state is off.
static void sync_off(const char *why) {
    if (g_marked_n) {
        uint32_t sen = LD32(G_SENEMY);
        int n = sane(sen) ? unmark_all(sen, -1) : 0;
        g_marked_n = 0;
        LOG("[emsync] small monsters as the game runs them (%s; %d given their own marks back)\n", why, n);
    }
    g_area = -1, g_claiming = false, g_master = false, g_shared = false, g_state = 0, g_master_slot = -1;
}

// From the game's input polling (each frame, on the game's thread): who is master here, and the flags that follow:
// only on the small monsters of this player's zone, only while another player is there; a change of this player's
// zone gives the marked ones their own bits back at once (the claims still wait for STABLE_NS).
// (research, MHGU_MOVE_TRACE=1: with or without a network) the local player's words whose only change is bit 16, by
// frame, with its zone byte and the small monsters in sEnemy's slots: which goes first as it walks out of a zone
static void move_trace(void) {
    static uint32_t prev[0xc00];
    static int prev_area = -2, prev_small = -1;
    static uint64_t frame;
    uint32_t sen = LD32(G_SENEMY), spl = LD32(G_SPLAYER), mem = LD32(G_MEMBER);
    frame++;
    if (!sane(spl) || !sane(mem)) return;
    int me = (int)LD32(mem + 0x30);
    if (me < 0 || me > 3) return;
    uint32_t pl = LD32(spl + 0x1c + 4u * (uint32_t)me);
    if (!sane(pl)) return;
    int area = (int)LD8(pl + PL_AREA), small = 0;
    for (int k = 0; sane(sen) && k < 10; k++) {
        uint32_t info;
        small += is_zako(LD32(sen + 0x1c + 4u * (uint32_t)k), &info);
    }
    if (area != prev_area) LOG("[emsync] move trace: t%llu zone byte %d -> %d\n", (unsigned long long)frame, prev_area, area), prev_area = area;
    if (small != prev_small) LOG("[emsync] move trace: t%llu small monsters in the slots %d -> %d\n", (unsigned long long)frame, prev_small, small), prev_small = small;
    for (uint32_t k = 0; k < 0xc00; k++) {
        uint32_t v = LD32(pl + 4 * k);
        if ((v ^ prev[k]) == 0x10000u)
            LOG("[emsync] move trace: t%llu player +0x%x bit 16 %u (%08x, zone byte %d)\n", (unsigned long long)frame, 4 * k, (v >> 16) & 1, v, area);
        prev[k] = v;
    }
}

void emsync_tick(void) {
    static uint64_t last, last_sent;
    if (ENV("MHGU_MOVE_TRACE")) move_trace();
    static int sent_area = -2, sent_claim = -1;
    uint64_t now = plat_now_ns();
    if (now - last < 33000000ull) return;
    last = now;
    static int was = -1;  // last logged state
    // (crossplay: as the original game, small monsters stay each game's own: net.h)
    if (!g_config.sync_small_monsters || !ldn_net_up() || ldn_crossplay_vanilla()) {
        if (g_marked_n || was > 0) sync_off(!g_config.sync_small_monsters ? "the sync off" : "no network");
        g_area = -1, g_claiming = false, was = -1, sent_area = -2, sent_claim = -1;
        return;
    }
    uint32_t sen = LD32(G_SENEMY), spl = LD32(G_SPLAYER), mem = LD32(G_MEMBER);
    if (!sane(sen) || !sane(spl) || !sane(mem)) {  // (the zone's monsters gone: nothing of ours to give back)
        g_marked_n = 0;
        g_area = -1, g_claiming = false, g_state = 0, g_master_slot = -1;
        return;
    }
    int me = (int)LD32(mem + 0x30);
    if (me < 0 || me > 3) return;  // (keep the last state: a passing glitch)
    areas_update(spl, now);
    int area = slot_area(spl, me), here = 0, master_slot = -1;
    bool in_zone = area >= 0 && area <= 12;
    if (area != g_area) g_claiming = false;  // (a new zone: claims start over)
    bool lower_claim = false;
    for (int i = 0; in_zone && i < 4; i++) {
        if (slot_area(spl, i) != area) continue;
        here++;
        if (i != me && claims_area(i, area, now)) {
            if (master_slot < 0) master_slot = i;
            if (i < me) lower_claim = true;
        }
    }
    if (g_claiming && lower_claim) g_claiming = false;  // (arrived together: the lower slot keeps it)
    if (!g_claiming && master_slot < 0 && in_zone) g_claiming = true;  // nobody runs this zone: we do
    if (g_claiming != (sent_claim == 1) || area != sent_area || now - last_sent > 500000000ull) {
        Claim m = {CLAIM_MAGIC, (uint8_t)me, (uint8_t)area, g_claiming};
        ldn_send_aux(&m, sizeof m);
        sent_area = area, sent_claim = g_claiming, last_sent = now;
    }
    g_area = area, g_shared = here > 1, g_master = g_claiming;
    uint32_t my = LD32(spl + 0x1c + 4u * (uint32_t)me);
    bool leaving = sane(my) && (LD32(my + PL_MOVE_FLAGS) & MOVE_LEAVING) != 0;
    // (this player's zone as read now, and not on its way out: either cuts the sync at once)
    bool settled = in_zone && g_sa[me].raw == area && !leaving;
    int state = !settled || !g_shared ? 0 : g_master ? 1 : master_slot >= 0 ? 2 : 0;
    g_state = state, g_master_slot = state == 2 ? master_slot : -1;
    if (state != was || ENV("MHGU_LOG_EMSYNC")) {
        if (state != was)
            LOG("[emsync] slot %d, area %d, %d player(s) here: small monsters %s\n", me, area, here,
                state == 0 ? "local (as the game does)" : state == 1 ? "run here, sent to the others" : "follow the master");
        was = state;
    }
    if (state == 0) {
        if (g_marked_n) {
            int n = unmark_all(sen, -1);
            if (ENV("MHGU_LOG_EMSYNC"))
                LOG("[emsync] %d small monster(s) given their own marks back (%s)\n", n,
                    leaving ? "this player on its way out of the zone" : !settled ? "this player's zone changing" : "alone in the zone");
        }
        return;
    }
    unmark_all(sen, area);  // (the marked ones of another zone: their own bits back)
    for (int k = 0; k < 10; k++) {
        uint32_t en = LD32(sen + 0x1c + 4u * (uint32_t)k), info;
        if (!is_zako(en, &info) || (int)LD8(en + EN_AREA) != area) continue;
        uint16_t id = LD16(info + INFO_ID);
        Marked *m = find_marked(en, info, id);
        if (!m) {
            if (g_marked_n >= MARKED_MAX) continue;  // (more than the 10 slots hold: never)
            m = &g_marked[g_marked_n++];
            *m = (Marked){en, info, LD32(info + INFO_FLAGS) & (F_MASTER | F_LOCAL), id};
        }
        // the master's: 8 (its actions are sent) over the monster's own 0x80 (some kinds never have it: forcing it on
        // them changes how they act, MHXX's packs); the others': neither, their copies replay what the master sends
        set_bits(info, state == 1 ? (m->bits & F_LOCAL) | F_MASTER : 0);
    }
}

// The patched entry of the per-monster receive (0x2cb120: r0 = monster, r2 = the message's parameters, byte 1 = the
// sender's slot). True: drop the message. The game never sends a small monster's message (it makes none of them its
// master's): each comes from a game that syncs them. Taken only into a copy this file marked to follow, in this
// player's zone, from the master it follows there; any other (the sync off, this game running them, another zone, the
// zone changing, a monster not marked here, a sender out of range) is dropped.
int emsync_filter(Cpu *c) {
    uint32_t info;
    if (!is_zako(c->r[0], &info)) return 0;
    uint32_t en = c->r[0];
    int sender = c->r[2] ? (int)LD8(c->r[2] + 1) : -1;
    bool take = g_state == 2 && sender >= 0 && sender <= 3 && sender == g_master_slot && g_sa[sender].stable == g_area &&
                (int)LD8(en + EN_AREA) == g_area && find_marked(en, info, LD16(info + INFO_ID)) != NULL;
    return !take;
}
