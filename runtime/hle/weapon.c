// Whether the local hunter has the weapon out (the touch controls: running with the thumb past the stick's rim is R,
// which with the weapon out is some weapons' guard: runtime/touch.cpp runs only sheathed).
// main v1.4.0: the game's own question is a virtual of the hunter, slot 94, FN_DRAWN (0x4a2444): bit 0 of the byte
// +0x2749. The hunter has a class per weapon (0x1949a88..0x19515ec, on 0x19491bc) and each of them has that same
// function in that slot, so the slot tells a hunter of any weapon, and nothing else needs to know which one it is.
// The local player's slot (sGameControl *0x1a8ca48 +0x30 its number; sPlayer *0x1a85b58 +0x1c the 4 slots) has held
// the hunter, or on some hunts an object of another class (vtable 0x198bf48, no place in the world) that points to the
// hunter at +0x15b0 or +0x3010: both seen on a Galaxy S25. No fixed address or layout of a session is kept here.
// Which weapon: the classes are uPlayerQuest00 .. 15, in the order of the game's weapon numbers (no 05; 15 the Prowler):
// 04 the heavy bowgun, 06 the light one, 10 the bow. Checked on a Motorola g06 with a heavy bowgun: 0x194bdc4.
#include "../hle.h"
#include "mousecam.h"

#define G_SPLAYER     0x1a85b58u
#define G_GAMECONTROL 0x1a8ca48u
#define VT_DRAWN      94u          // the slot of the vtable
#define FN_DRAWN      0x4a2444u
#define PL_FLAGS      0x2749u      // (bit 0: the weapon is out, drawing included)
#define PL_ACT_ST     0x2506u      // the current action (u16 act_st, act_no: hle/movelog.c)
#define PL_ACT_NO     0x250au
#define VT_HEAVY      0x194bdc4u   // those classes' vtables
#define VT_LIGHT      0x194c694u
#define VT_BOW        0x194e9e0u
#define VT_PROWLER    0x19515ecu   // (uPlayerQuest15: the last of the sixteen vtables with FN_DRAWN in slot 94, the base
                                   // class first; a Prowler is a hunter to the rest of this file)
#define LINK_A        0x15b0u
#define LINK_B        0x3010u
#define MAIN_LO       0x00200000u  // (main's image: a vtable is in it)
#define MAIN_HI       0x02347000u

static bool sane(uint32_t a) { return a >= 0x08000000u && a < 0xF0000000u && !(a & 3); }

static bool is_hunter(uint32_t p) {
    if (!sane(p)) return false;
    uint32_t vt = LD32(p);
    return vt >= MAIN_LO && vt < MAIN_HI && !(vt & 3) && LD32(vt + 4 * VT_DRAWN) == FN_DRAWN;
}

// The local hunter, 0 if there is none now (a menu, a town's loading, a Prowler)
uint32_t weapon_hunter(void) {
    uint32_t gc = LD32(G_GAMECONTROL), sp = LD32(G_SPLAYER);
    if (!sane(gc) || !sane(sp)) return 0;
    uint32_t slot = LD32(gc + 0x30);
    if (slot > 3) return 0;
    uint32_t pl = LD32(sp + 0x1c + 4u * slot), h = 0;
    if (!sane(pl)) return 0;
    if (is_hunter(pl)) h = pl;
    else if (is_hunter(LD32(pl + LINK_A))) h = LD32(pl + LINK_A);
    else if (is_hunter(LD32(pl + LINK_B))) h = LD32(pl + LINK_B);
    static uint32_t seen_pl = 1, seen_h = 1;
    if ((pl != seen_pl || h != seen_h) && ENV("MHGU_TOUCH_LOG"))
        LOG("[weapon] player slot %08x (vtable %08x): hunter %08x\n", pl, LD32(pl), h);
    seen_pl = pl, seen_h = h;
    return h;
}

// The game's option Bow Controls (sGameControl +0x6c, the options copied there from the save): 0 Type 1, X draws and R
// enters the aiming mode; 1 Type 2, R draws and X enters it (X then stays in it until pressed again). Measured on a
// Motorola g06 by writing it: the next press of X went from the aiming mode to a shot.
int weapon_bow_type(void) {
    uint32_t gc = LD32(G_GAMECONTROL);
    return sane(gc) ? LD8(gc + 0x6c) == 1 : 0;
}

// 1 the weapon is out, 0 sheathed, -1 not known
int weapon_drawn(void) {
    uint32_t h = weapon_hunter();
    return h ? LD8(h + PL_FLAGS) & 1 : -1;
}

// WEAPON_*: of a hunter (0: none, or another weapon)
int weapon_ranged(uint32_t h) {
    uint32_t vt = h ? LD32(h) : 0;
    return vt == VT_BOW ? WEAPON_BOW : vt == VT_HEAVY || vt == VT_LIGHT ? WEAPON_BOWGUN : 0;
}

// the hunter is in the common actions of aiming with a gun or a bow (R held: 0001:045 going in, 046 held, 048 back from
// walking; 0002:016 walking so). 046 stays the hunter's action after the aim or the scope is over, standing, until the
// next action (an RG406V with a heavy bowgun, 2026-11-10: the hunt camera's handler ran again, the view was the hunt's,
// for minutes): standing, it counts only while the gun's or the bow's own camera is up, the hunt camera's stopped. No
// action of a quick aim, the scope (046 with the weapon's command table 43), a shot (0010:005 then 124; an empty
// magazine's 0010:004), a reload (0010:001) or crouching fire (0010:026, 028, 029, 033; 053 its dodge) had bit 15 set
// there
bool weapon_aiming(uint32_t h) {
    if (!h || !weapon_ranged(h)) return false;
    uint32_t st = LD16(h + PL_ACT_ST), no = LD16(h + PL_ACT_NO);
    return (st == 1 && no >= 45 && no <= 48 && !mousecam_hunt_camera()) || (st == 2 && no == 16);
}

// the hunter in an aim's own actions, whatever camera is up: 0.1.8's weapon_aiming, which its locked shot went by (the
// one standing still keeps it: runtime/touch.cpp touch_lock_shot)
bool weapon_aim_action(uint32_t h) {
    if (!h || !weapon_ranged(h)) return false;
    uint32_t st = LD16(h + PL_ACT_ST), no = LD16(h + PL_ACT_NO);
    return (st == 1 && no >= 45 && no <= 48) || (st == 2 && no == 16);
}

// A bow's own aim: its aiming mode (0010:012; with Bow Controls Type 1, R held, 0010:011 until a shot, 012 after it)
// and a draw or a shot from it (0010:002 the draw, 000, 001, 003, 005, 013 as in weapon_gyro_aiming), with the bow's
// camera up: the hunt camera's handler stopped (a draw from the stance runs it, and there the right stick turns the hunt
// camera). There the game turns the aim by the right stick: its up and down the aim's pitch (hunter +0x14b8 and +0x14bc,
// -100 .. 100; +0x2714 stays 0), its across the hunter's heading (+0x14a0), each axis past a dead zone of its own of
// about half a tilt, and past it at once at half its speed (the PC, 2026-12-12, a bow, Bow Controls Type 2: a tilt of
// 0.50 across nothing, 0.52 the heading 162 a 30 fps update, 1.0 312 - in between as the tilt; up, 0.45 nothing and 0.55
// the pitch's): a tilt within 30 degrees of an axis turned the aim along that axis alone, and a slow turn not at all.
// The game's camera invert option doesn't turn it (sGameControl +0x64 and the hunt camera's +0x97c set to 3: the same)
bool weapon_bow_aiming(uint32_t h) {
    if (weapon_ranged(h) != WEAPON_BOW || !(LD8(h + PL_FLAGS) & 1) || mousecam_hunt_camera()) return false;
    uint32_t st = LD16(h + PL_ACT_ST), no = LD16(h + PL_ACT_NO);
    return st == 0x10 && (no == 12 || no == 11 || no <= 3 || no == 5 || no == 13);
}

// (next) A bowgun's own aim, which the port turns as a bow's (hle/mousecam.c aim_turn): its quick aim and its scope
// (weapon_aiming: 0001:045-048 with the gun's own camera up, 0002:016) and, R still held, the aim after a shot, a reload or
// the empty magazine's click from it (0010:xxx, then 0001:000 with the gun's camera still up), until the hunt camera is
// back (R let go) or another action comes. The game turns it as a bow's: up and down the pitch (+0x14b8 and +0x2714),
// across the heading, each axis past a dead zone of half a tilt (the PC, 2026-12-12, a light and a heavy bowgun alike:
// the quick aim across 0.52 209 a 30 fps update, 0.70 282, 1.0 403 - at once at half its speed -, up 2.0, 2.75, 3.9 aim
// units; the same in the 0001:000 after a shot; the scope faster, 512 across and 6.0 up at a full tilt, 192 across at
// 0.70). The 1.1 (A2) turned the pitch itself from the drag, the gyro and the mouse; across went on through the stick, so
// a slow drag across, or the gyro's small turns, moved nothing. 1 the quick aim, 2 the scope (the weapon's command table
// 40 a light bowgun's, 43 a heavy one's, 0 their quick aim: the player's +0x24ac, 2000 + n for its table n;
// hle/movelog.c), 0 none. The hunter's update asks (aim_turn); the other threads read its answer (weapon_gun_aim_now)
#define PL_CMD_TABLE 0x24acu
static volatile int g_gun_aim;
int weapon_gun_aiming(uint32_t h) {
    static bool seen;  // (an aim of the gun's own since its camera came up)
    int on = 0;
    if (weapon_ranged(h) != WEAPON_BOWGUN || !(LD8(h + PL_FLAGS) & 1) || mousecam_hunt_camera()) {
        seen = false;
    } else {
        uint32_t st = LD16(h + PL_ACT_ST), no = LD16(h + PL_ACT_NO);
        if (weapon_aiming(h)) seen = true, on = 1;
        else if (seen && (st == 0x10 || (st == 1 && no == 0))) on = 1;
        else seen = false;
        if (on && LD32(h + PL_CMD_TABLE) == (LD32(h) == VT_LIGHT ? 2040u : 2043u)) on = 2;
    }
    g_gun_aim = on;
    return on;
}
int weapon_gun_aim_now(void) { return g_gun_aim; }

// Aiming a bow or a bowgun, for the gyro (runtime/host_input.c gyro_update): a gun's quick aim and its scope (their own
// camera up: weapon_aiming), its crouching fire (0010:026, 028, 029, 033); a bow's aiming mode (0010:012 a while: a shot
// from the stance passes through it for a moment on its way back) and a shot taken from it (its draw 0010:002 and its
// shot 001, back to 012 after). Seen on a Moto g06 and an RG406V, 2026-11-10. 1.0.2 (S4, Discord: the gyro stopped as the
// bow charged): a draw begun in the aiming mode keeps it as long as it lasts, its charge too (0010:002 for as long as
// Fire is held: 4 s seen on the PC), not only its first 1.5 s. 1.1 (Discord 1580596432895741992): the bow's draw walked
// (0010:005, the gyro went off there) and stopped again is still that draw; a bowgun's shot from its aim (0010:112 seen,
// off at each shot) keeps it, and its aim's own actions count whatever camera is up (back from a shot, 0001:048 with the
// hunt camera's handler running: off, and on again only after a walk or another shot). The bow's draw, every action of
// it seen on an RG406V with Fire held (2026-12-11, the gyro went off on the walk): 002 the draw standing, 013 walked (the
// charge goes on while walking, 005 and 001 by turns as it walks on), 003 as the walk stops with Fire still held, then
// 0010:000 for half a second and 005 again; 001 the shot. A dodge is 0001:006 or 056, never one of these.
// (next) With Bow Controls Type 1 the aiming mode is R held, 0010:011 until its first shot (012 after it): the gyro was off
// there until a draw (the PC, 2026-12-12: R held 5 s, 011 throughout, the bow's own camera up)
bool weapon_gyro_aiming(uint32_t h, uint64_t now_ns) {
    static uint64_t in_012, aim_ns, gun_ns;  // (0010:012 since then; the aiming mode last seen; a bowgun's aim last seen)
    static uint64_t stop_ns;         // (0010:003, a walked draw stopping, last seen: its 0010:000 after it is still the draw)
    static bool drawing;             // (a draw or its shot begun from the aiming mode, going on)
    static bool shot_aim;            // (a bowgun's shot from its aim: the aim going on after it, its own camera still up)
    int ranged = weapon_ranged(h);
    if (!ranged || !(LD8(h + PL_FLAGS) & 1)) return drawing = shot_aim = false;
    uint32_t st = LD16(h + PL_ACT_ST), no = LD16(h + PL_ACT_NO);
    if (ranged == WEAPON_BOWGUN) {
        // (1.1) the aim's actions with the hunt camera up (0001:045-048) count only within 1.5 s of a real aim or shot:
        // 046 stays the hunter's action after an aim let go without a shot, for minutes, and the gyro turned the hunt
        // camera all that while (an RG406V lying still: from level to straight down in 20 s, 2026-12-11). Only an aim
        // with its own camera up (weapon_aiming: 1.0.2.7's), crouching fire or a shot renews that time; the empty
        // magazine's click (0010:004) and a reload (001) never do. A shot from the aim (R held, on the RG406V: 0010:005,
        // 124) goes back to 0001:000 with the gun's own camera still up while the aim goes on: that is the aim too,
        // until the hunt camera is back (R let go: the same 0001:000 with the hunt camera) or another action comes
        bool own = weapon_aiming(h) || (st == 0x10 && (no == 26 || no == 28 || no == 29 || no == 33));
        bool fired = st == 0x10 && (no == 5 || no == 112 || no == 124);
        bool after = st == 1 && no == 0 && !mousecam_hunt_camera();
        if (fired) shot_aim = true;
        else if (!own && !after) shot_aim = false;
        bool aim = own || fired || (after && shot_aim);
        if (aim) gun_ns = now_ns;
        bool recent = gun_ns && now_ns - gun_ns < 1500000000ull;
        return aim || (recent && (weapon_aim_action(h) || st == 0x10));  // (a shot from the aim: its move)
    }
    bool mode = st == 0x10 && (no == 12 || no == 11);
    bool shot = st == 0x10 && (no == 1 || no == 2 || no == 3 || no == 5 || no == 13);
    if (st == 0x10 && no == 3) stop_ns = now_ns;
    if (st == 0x10 && no == 0 && stop_ns && now_ns - stop_ns < 1000000000ull) shot = true;  // (the stop's pause, Fire held)
    if (!mode) in_012 = 0;
    else if (!in_012) in_012 = now_ns;
    if (mode && now_ns - in_012 >= 150000000ull) aim_ns = now_ns;
    if (!shot) drawing = false;
    else drawing = true;  // (1.1, A5: any draw, from the aiming mode or not, walked or standing: kept while it goes on)
    return (mode && now_ns - in_012 >= 150000000ull) || drawing || (mode && now_ns - aim_ns < 1500000000ull);
}

// (1.1) The weapon class of a hunter, the game's weapon number (0 the great sword, 1 sword and shield, 2 hammer, 3 lance,
// 4 heavy bowgun, 6 light bowgun, 7 long sword, 8 switch axe, 9 gunlance, 10 bow, 11 dual blades, 12 hunting horn, 13
// insect glaive, 14 charge blade, 15 a Prowler; no 5), -1 not known: its vtable's place among the sixteen that have
// FN_DRAWN in slot 94 (the base class first, then uPlayerQuest00 .. 15 in that order), found once in main's data and
// checked against the four this file knows (the touch buttons' pictures for a weapon: runtime/touch.cpp)
// (1.2) The Hunter Arts' gauges, for the touch controls' art buttons (runtime/touch.cpp art_ring): s16[3] at +0x2758,
// art 1's to art 3's as the game fills them, and s16[3] at +0x275e, each one's full value (0: no art in that slot). As
// MHXX's (its hunter's +0x23b8 and +0x23be, mhxn docs/research/mhxx-arts.md), 0x3a0 later, as PL_FLAGS is (MHXX's
// +0x23a8's bits). Found on the PC, quest 101 with a Great Sword and one art (Lion's Maw I): +0x2758 0, +0x275e 290
// (0x122) at the quest's start; 0x91 written at +0x2758, the HUD's gauge for that art half full, 0x122 full, the art
// ready. Ready: the gauge at its full value. The number of arts with a full value, 0 none (no hunter, a Prowler, values
// that can't be a gauge's)
#define PL_ARTS_GAUGE 0x2758u
#define PL_ARTS_FULL  0x275eu
int weapon_arts(uint32_t h, int gauge[3], int full[3]) {
    int n = 0;
    for (int k = 0; k < 3; k++) gauge[k] = full[k] = 0;
    if (!h || weapon_prowler(h)) return 0;
    for (int k = 0; k < 3; k++) {
        int g = (int16_t)LD16(h + PL_ARTS_GAUGE + 2u * k), f = (int16_t)LD16(h + PL_ARTS_FULL + 2u * k);
        if (f < 0 || f > 30000 || g < 0 || g > 30000) return 0;  // (not a gauge's: a hunter's layout not as known)
        gauge[k] = g, full[k] = f;
        n += f > 0;
    }
    return n;
}

int weapon_class(uint32_t h) {
    static uint32_t vts[16];
    static int n = -1;
    if (n < 0) {
        n = 0;
        for (uint32_t a = 0x19491bcu; a <= VT_PROWLER && n < 16; a += 4)
            if (LD32(a + 4 * VT_DRAWN) == FN_DRAWN) vts[n++] = a;
        if (n != 16 || vts[5] != VT_HEAVY || vts[6] != VT_LIGHT || vts[10] != VT_BOW || vts[15] != VT_PROWLER) {
            LOG("[weapon] the weapon classes' vtables not as known (%d found): no weapon class\n", n);
            n = 0;
        }
    }
    uint32_t vt = h ? LD32(h) : 0;
    for (int i = 1; i < n; i++)
        if (vts[i] == vt) return i <= 5 ? i - 1 : i;
    return -1;
}

// the local player is a Prowler (a Palico played): its item bar holds Support Moves, chosen with L + Y / A
bool weapon_prowler(uint32_t h) { return h && LD32(h) == VT_PROWLER; }

// the hunter's current action, st << 16 | no (the log of a shot that found no aim it knew)
unsigned weapon_action(uint32_t h) { return h ? (unsigned)LD16(h + PL_ACT_ST) << 16 | LD16(h + PL_ACT_NO) : 0; }

// the hunter is in a move of the weapon's own (a shot, a reload), not a roll or a stagger
bool weapon_moving(uint32_t h) { return h && (LD16(h + PL_ACT_ST) & 0x7fff) == 0x10; }

// (1.1) The hunter sheathes: 0001:276, and in Valor style's Valor State its stance after it, 0001:278 (the Valor
// Sheathe), before standing sheathed (0001:000). R pressed meanwhile is the Long Sword's Reverse Rising Slash, 0010:102
// (PC, quest 30260 with the Valor gauge filled: Y then R at once, the slash; R once standing sheathed, the dash)
bool weapon_sheathing(uint32_t h) {
    if (!h || (LD16(h + PL_ACT_ST) & 0x7fff) != 0x01) return false;
    const uint32_t no = LD16(h + PL_ACT_NO);
    return no == 276 || no == 278;
}

// A bow or a bowgun out in a normal stance, standing or walking: in no move of the weapon's own (a shot, a reload,
// crouching fire, a style's move), not aiming, and the hunt camera's handler still running (a gun aimed, a bow drawn,
// the scope have a camera of their own: an aim of a style's that weapon_aiming doesn't know stops it too). Only a press
// from here is a locked shot's (runtime/touch.cpp touch_lock_shot, hle/mousecam.c mousecam_lock_shot)
bool weapon_stance(uint32_t h) {
    return weapon_ranged(h) && (LD8(h + PL_FLAGS) & 1) && !weapon_moving(h) && !weapon_aiming(h) && mousecam_hunt_camera();
}

// The local player's place in the world, x and z (its slot's object, as the control file's plpos: a town's walker too,
// which is no hunter of weapon_hunter's), false if there is none
bool player_place(float *x, float *z) {
    uint32_t gc = LD32(G_GAMECONTROL), sp = LD32(G_SPLAYER);
    if (!sane(gc) || !sane(sp)) return false;
    uint32_t slot = LD32(gc + 0x30), pl = slot <= 3 ? LD32(sp + 0x1c + 4u * slot) : 0;
    if (!sane(pl)) return false;
    float px = LDF(pl + 0xa0), pz = LDF(pl + 0xa8);
    if (!(px > -1e7f && px < 1e7f && pz > -1e7f && pz < 1e7f)) return false;  // (not a number either)
    *x = px, *z = pz;
    return true;
}

// ...and its heading (+0x14a0, the camera's units: 0..65535), or -1 if there is none
int player_heading(void) {
    uint32_t gc = LD32(G_GAMECONTROL), sp = LD32(G_SPLAYER);
    if (!sane(gc) || !sane(sp)) return -1;
    uint32_t slot = LD32(gc + 0x30), pl = slot <= 3 ? LD32(sp + 0x1c + 4u * slot) : 0;
    return sane(pl) ? (int)(LD32(pl + 0x14a0) & 0xffffu) : -1;
}
