// Crossplay (docs/research/crossplay.md): [Multiplayer] PlayWithMHXX = On (1.0.2.6; with Crossplay Off), or MHGU_XPLAY=1
// for tests, makes the game's local hubs crossplay hubs: on the hub server of [Multiplayer] Server (config.h
// XPLAY_DEFAULT_SERVER when it is empty; no key; MHGU_XPLAY_SERVER and MHGU_XPLAY_KEY instead, tests) and on the local
// network (Server Off: only there): the engine's P2P-library wrapper (the object at *(*0x1b1eee8)+0x2c, a command queue
// run by its own thread) gets the commands of a hub answered here, over the hub server's link 0x3800 or straight between
// the games on the same Wi-Fi (xplink.c), with the players of the MHXX port and of this port alike.
//
// Replaced (fnhook_set, the game library as it is): the executors of create (0x25), search (0x26), join (0x27) and leave
// (0x28), the two data calls, and the station events of the worker's own step (0x2b, a163b0). Start and stop (1, 0x23,
// 0x24) stay the library's: it runs with no session. The engine, the network objects above the wrapper and their
// state machines are the game's. Fields: LOG.md of the crossplay work (crossplay3) and the docs.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <wchar.h>
#endif

#include "../config.h"
#include "../hle.h"
#include "../overlay.h"
#include "../settings_panel.h"
#include "net.h"
#include "xplink.h"

// the wrapper's fields (offsets from the wrapper)
#define W_MUTEX   0x158u
#define W_CMD     0x184u
#define W_SUB     0x18cu
#define W_RES     0x198u
#define W_SR_N    0x21d88u   // search results: count, then 0x21c-byte entries
#define W_SR      0x21d8cu
#define SR_SIZE   0x21cu
#define W_A50     0x24384u   // the host's 0x50 block
#define W_APP     0x243d4u   // the host's 0x104 hub block
#define W_COUNT   0x244d8u   // stations in the session
#define W_MAXP    0x244dcu
#define W_CHOICE  0x244fcu   // the join's choice (the result's +0x178)
#define W_INSESS  0x24509u   // byte: in a session
#define W_TIME    0x245b8u   // u64: the last station change / packet
#define W_MYST    0x2c8fcu   // u8 mine, +1 the host's (0xfd none)
#define W_STTAB   0x2c900u   // u64 a station, by station
#define W_INFO    0x2ca00u   // 0x98 a station
#define W_INFO2   0x2dd00u   // 0xa8 a station
#define W_LEFT    0x3be71u   // byte: the session was left
#define W_QLOCK   0x3be74u
#define W_QN      0x3be90u   // the station event queue: count, 16 x (u8 station, u32 event at +4)
#define W_Q       0x3be94u

#define FN_LOCK   0x15efe00u
#define FN_UNLOCK 0x15efe0cu
#define FN_TICKS  0xa103b8u
#define TICKS_ARG 0x1b1ec48u

#define FN_EXE25  0xa1b938u
#define FN_EXE26  0xa1bf6cu
#define FN_EXE27  0xa1c7b4u
#define FN_EXE28  0xa1cb74u
#define FN_STEP2B 0xa163b0u
#define FN_PSEND  0xa1e384u
#define FN_PRECV  0xa1e430u
#define FN_UID    0xa15024u
#define FN_CHAT_WRITE 0x422a78u  // nFestaNetwork::netChatTextData's writer (vtable slot 6; r0 the message)
#define CHAT_TEXT 0x32u          // its chatText: 120 bytes here, 96 in MHXX
#define CHAT_TEXT_XX 96u

#define FN_RPC_SEND 0xdbabf4u   // sRemoteProcedure's send: r1 the message, r2 the destination, r3 the flags
#define VT_SYSINFO 0x1945080u    // nFestaNetwork::netPlayerSystemInfoRequestData (the platform's: MHXX's has other fields)
#define VT_DLCIMG  0x1944e88u    // nFestaNetwork::netDLCQuestImage (MHXX's is bigger, and its DLC is not this game's)

#define RES_NOTHING 0x2c09u
#define RES_FAIL    0x2c26u

static bool on;
static uint64_t my_uid;
static volatile int sess;      // 0 none, 1 hosting / joining, 2 in a session
static int pending;             // the executor waiting for the link: 0x25 / 0x27
static uint32_t choice_ptr[XPL_MAX_HUBS];
static uint64_t found_id[XPL_MAX_HUBS];
static int found_n;
static uint8_t listed_app[0x104];

static void xlog(const char *fmt, ...) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    LOG("%s", b);
}

typedef struct { uint32_t r[16]; } Regs;
static void save(Cpu *c, Regs *s) { memcpy(s->r, c->r, sizeof s->r); }
static void restore(Cpu *c, const Regs *s) { memcpy(c->r, s->r, sizeof s->r); }
static void lock(Cpu *c, uint32_t m) { c->r[0] = m; guest_call(c, FN_LOCK); }
static void unlock(Cpu *c, uint32_t m) { c->r[0] = m; guest_call(c, FN_UNLOCK); }
static uint64_t ticks(Cpu *c) {
    c->r[0] = TICKS_ARG;
    guest_call(c, FN_TICKS);
    return (uint64_t)c->r[1] << 32 | c->r[0];
}

// the command done: its result, the queue free again
static void finish(Cpu *c, uint32_t w, uint32_t res) {
    Regs s;
    save(c, &s);
    lock(c, w + W_MUTEX);
    ST32(w + W_RES, res);
    ST32(w + W_CMD, 0);
    ST32(w + W_SUB, 0);
    unlock(c, w + W_MUTEX);
    restore(c, &s);
}

static void put_str(uint32_t at_len, uint32_t at_chars, const char *s, uint32_t cap) {
    uint32_t n = (uint32_t)strlen(s);
    if (n > cap) n = cap;
    ST32(at_len, n);
    ST32(at_len + 4, 1);
    for (uint32_t i = 0; i < cap; i++) ST8(at_chars + i, i < n ? (uint8_t)s[i] : 0);
}

static void queue_event(Cpu *c, uint32_t w, int station, int ev) {
    Regs s;
    save(c, &s);
    lock(c, w + W_QLOCK);
    uint32_t n = LD32(w + W_QN);
    if (n < 16) {
        ST8(w + W_Q + 8 * n, station);
        ST32(w + W_Q + 8 * n + 4, ev);
    }
    ST32(w + W_QN, n + 1);
    unlock(c, w + W_QLOCK);
    restore(c, &s);
}

// what the library's station callback (a1e878) leaves for a station that joined / left
static void station_join(Cpu *c, uint32_t w, const XplPeer *p) {
    int st = p->station;
    uint64_t cid = (uint64_t)(0xa9fe8700u + st + 1) << 32 | (uint32_t)(p->uid ^ (p->uid >> 32)) | 1;
    ST64(w + W_STTAB + 8 * st, cid);
    uint32_t in = w + W_INFO + 0x98 * st, in2 = w + W_INFO2 + 0xa8 * st;
    memset(G2H(in), 0, 0x98);
    memset(G2H(in2), 0, 0xa8);
    char name[0x21], nick[0x21];  // (1.2: as MHGU's font can show them, whole characters within the game's 0x20 bytes)
    xpl_gu_fold_utf8(p->name, name, sizeof name);
    xpl_gu_fold_utf8(p->nick[0] ? p->nick : p->name, nick, sizeof nick);
    put_str(in + 0xc, in + 0x14, name, 0x20);
    ST8(in + 0x68, 1);
    ST64(in + 0x80, p->uid);
    ST32(in2 + 4, st + 1);
    put_str(in2 + 0x14, in2 + 0x1c, nick, 0x20);
    ST64(in2 + 0xa0, cid);
    ST32(w + W_COUNT, LD32(w + W_COUNT) + 1);
    Regs s;
    save(c, &s);
    uint64_t t = ticks(c);
    restore(c, &s);
    ST64(w + W_TIME, t);
    queue_event(c, w, st, 0);
    xlog("[xplay] station %d: %s joined (%s)\n", st, p->name, p->game == XPL_GAME_XX ? "MHXX" : "MHGU");
    if (p->game == XPL_GAME_XX) {  // (1.0.2.6: who of the hub plays MHXX, over the game)
        bool es = config_language() == 1;
        char text[160];
        if (strcmp(p->name, "Hunter"))  // (the MHXX port names its players only when they host: "Hunter" otherwise)
            snprintf(text, sizeof text, es ? "%s juega MHXX." : "%s plays MHXX.", name);
        else
            snprintf(text, sizeof text, "%s", es ? "Entró un jugador de MHXX." : "A player of MHXX joined.");
        overlay_notice(es ? "Jugar con jugadores de MHXX" : "Play with MHXX players", text);
    }
}
static void station_leave(Cpu *c, uint32_t w, int st) {
    if (st < 0 || st >= 32 || !LD64(w + W_STTAB + 8 * st)) return;
    ST64(w + W_STTAB + 8 * st, 0);
    if (LD32(w + W_COUNT)) ST32(w + W_COUNT, LD32(w + W_COUNT) - 1);
    queue_event(c, w, st, 1);
    xlog("[xplay] station %d left\n", st);
}
static void drain_events(Cpu *c, uint32_t w) {
    int kind, st;
    while (xpl_event(&kind, &st)) {
        XplPeer p;
        if (kind == XPL_EV_JOIN && xpl_peer(st, &p)) station_join(c, w, &p);
        else if (kind == XPL_EV_LEAVE) station_leave(c, w, st);
    }
}

// UTF-16 (the hub block's names) to UTF-8, whole (1.2: past U+07FF each character was a '?')
static void u16_to_utf8(uint32_t a, int max, char *out, size_t cap) { xpl_utf16_to_utf8((const uint8_t *)G2H(a), max, out, cap); }
// (tests, 1.2) MHGU_TEST_XPLAY_HUB=<UTF-8>: the hub's message as listed (the game's own left as it is): a hub's name in a
// script the game can't type, for the crossplay's names
static void test_hub_name(uint8_t *app) {
#ifdef _WIN32  // (the environment's UTF-16: getenv's is the ANSI page's, where Japanese is '?')
    const wchar_t *w = _wgetenv(L"MHGU_TEST_XPLAY_HUB");
    char t[200];
    if (!w || !*w) return;
    xpl_utf16_to_utf8((const uint8_t *)w, (int)wcslen(w), t, sizeof t);
#else
    const char *t = getenv("MHGU_TEST_XPLAY_HUB");
    if (!t || !*t) return;
#endif
    xpl_utf8_to_utf16(t, app + 0x18, 0x24 / 2);
}
static void me_peer(uint32_t w, XplPeer *p, bool host) {
    memset(p, 0, sizeof *p);
    p->game = XPL_GAME_GU;
    p->uid = my_uid;
    if (host) u16_to_utf8(w + W_APP + 0x54, 16, p->name, sizeof p->name);
    if (!p->name[0]) snprintf(p->name, sizeof p->name, "Hunter");
    snprintf(p->nick, sizeof p->nick, "%s", p->name);
}

// (1.0.2.6) The hub server: the setting's as it is now ([Multiplayer] Server: when it is empty, crossplay's own default,
// config.h XPLAY_DEFAULT_SERVER, as the port's default server doesn't take the crossplay link; Off: none, the hubs on
// the local network only, xplink.c's LAN direct mode, which works beside a server too), unless the tests' environment
// gave one (env_server). No matchmaking key: the MHXX port has none to type, so crossplay hubs are all in one list
// (MHGU_XPLAY_KEY for tests)
static bool env_server;
static void live_server(void) {
    if (env_server) return;
    char srv[256], name[256];
    config_live_ldn(srv, sizeof srv, NULL, 0);
    if (!srv[0]) snprintf(name, sizeof name, "%s", XPLAY_DEFAULT_SERVER);  // (the default: crossplay's own)
    else if (!ldn_server_name(srv, name, sizeof name)) snprintf(name, sizeof name, "off");  // (Off: the local network only)
    xpl_config(name, getenv("MHGU_XPLAY_KEY"), NULL);
}
// (1.0.2.6) No hub server is asked until the notice about playing online is closed, as for the port's own hubs (ldn.c
// online_ok): until then a hub or a search stays on the local network, which doesn't reach the internet, and the notice
// is asked for (settings_panel_online_ok shows it once)
static void online_or_lan(void) {
    if (env_server || !xpl_server()[0]) return;  // (no hub server: nothing to ask about)
    if (settings_panel_online_ok(xpl_server())) return;
    xlog("[xplay] hub server %s: not asked until the notice about playing online is closed: the local network only for now\n",
         xpl_server());
    xpl_config("off", getenv("MHGU_XPLAY_KEY"), NULL);
}

// (1.0.2.6) A hub server that answers but doesn't take the crossplay link (its ERROR "version": an older server that
// only lists MHGU's own hubs) is told apart from one that doesn't answer: a notice says so, and the menu's row too
// (only of the port's default community server, LDN_DEFAULT_SERVER, is it known that it lists MHGU's hubs alone: that
// one only when typed as Server, crossplay's default being XPLAY_DEFAULT_SERVER; of another one, what it answered)
static volatile bool refused, refused_default;
bool xpia_server_refused(void) { return refused; }
bool xpia_server_refused_default(void) { return refused_default; }
static bool default_server(void) {
    const char *s = xpl_server();
    size_t n = strlen(LDN_DEFAULT_SERVER);
    return !strncmp(s, LDN_DEFAULT_SERVER, n) && (!s[n] || s[n] == ':');
}
static void server_refusal(void) {
    bool now = xpl_server_error() == XPL_ERR_VERSION;
    if (now && !refused) {
        bool es = config_language() == 1, def = default_server();
        refused_default = def;
        overlay_notice(es ? "Jugar con jugadores de MHXX" : "Play with MHXX players",
                       def ? (es ? "Este servidor de salas todavía no aloja salas de juego cruzado (solo lista las de MHGU). "
                                   "Elige otro servidor en Servidor de salas."
                                 : "This hub server doesn't host crossplay hubs yet (it only lists MHGU's). Choose another "
                                   "server in Hub server.")
                           : (es ? "Este servidor de salas no aloja salas de juego cruzado (respondió: otra versión). Elige "
                                   "otro servidor en Servidor de salas."
                                 : "This hub server doesn't host crossplay hubs (it answered: another version). Choose another "
                                   "server in Hub server."));
        xlog("[xplay] the hub server %s doesn't take the crossplay link (it answered: another version)\n", xpl_server());
    }
    if (xpl_server_error() >= 0) refused = now;  // (no answer: as it was)
}

// (1.0.2.6, Android) The Wi-Fi's multicast lock only while a hub is open on the local network (it must hear the searches'
// broadcasts) or a search runs (xplink.c xpl_lan_wanted), as the port's own LAN search does: not in menus or alone
static int lock_held = -1;
static void lan_lock_set(bool on) {
    if ((int)on != lock_held) ldn_lan_wifi_xplay(on), lock_held = on;
}
static void lan_lock_update(void) { lan_lock_set(xpl_lan_wanted()); }

// ---- the executors
static void exe_host(Cpu *c) {
    uint32_t w = c->r[0];
    if (pending != 0x25) {
        live_server();
        online_or_lan();
        XplListing l;
        memset(&l, 0, sizeof l);
        l.game = XPL_GAME_GU;
        l.max = (uint8_t)(LD32(w + W_MAXP) ? LD32(w + W_MAXP) : 4);
        l.count = 1;
        l.uid = my_uid;
        XplPeer me;
        me_peer(w, &me, true);
        memcpy(l.name, me.name, sizeof l.name);
        memcpy(l.nick, me.nick, sizeof l.nick);
        memcpy(l.a50, G2H(w + W_A50), 0x50);
        memcpy(l.app, G2H(w + W_APP), 0x104);
        memcpy(listed_app, l.app, sizeof listed_app);
        test_hub_name(l.app);
        ST8(w + W_LEFT, 0);
        pending = 0x25;
        sess = 1;
        xpl_host(&l, &me);
        lan_lock_update();
        xlog("[xplay] creating a crossplay hub on %s (up to %u)\n", xpl_server(), l.max);
        return;  // (the worker runs the command again next pass)
    }
    int s = xpl_state();
    if (s == XPL_CONNECTING) return;
    pending = 0;
    if (s != XPL_UP) {
        sess = 0;
        server_refusal();
        xpl_leave();
        lan_lock_update();
        xlog("[xplay] the hub could not be created\n");
        finish(c, w, RES_FAIL);
        return;
    }
    drain_events(c, w);  // (station 0: me)
    ST8(w + W_MYST, 0);
    ST8(w + W_MYST + 1, 0);
    ST8(w + W_INSESS, 1);
    sess = 2;
    finish(c, w, 0);
}

static void exe_search(Cpu *c) {
    uint32_t w = c->r[0];
    static XplHub hubs[XPL_MAX_HUBS];
    live_server();
    lan_lock_set(true);  // (before the probe: the search's own window; lan_lock_update puts it back after)
    online_or_lan();
    int n = xpl_list(hubs, XPL_MAX_HUBS);
    lan_lock_update();
    server_refusal();
    if (n < 0) n = 0;
    uint32_t max = LD32(w + 0x21cecu);  // (the search's maximum, req26's r1)
    if (max && (uint32_t)n > max) n = (int)max;
    for (int i = 0; i < n; i++) {
        const XplListing *l = &hubs[i].l;
        uint32_t e = w + W_SR + SR_SIZE * i;
        memset(G2H(e), 0, SR_SIZE);
        ST32(e + 0xc, 1);
        ST32(e + 0x10, 1);
        uint8_t app[0x104];
        xpl_app_convert(l->game, XPL_GAME_GU, l->app, app);
        memcpy(G2H(e + 0x50), app, 0x104);
        uint32_t cnt = l->count ? l->count : 1, mx = l->max ? l->max : 4;
        ST32(e + 0x154, cnt);
        ST32(e + 0x158, mx);
        ST32(e + 0x164, cnt);
        ST32(e + 0x168, mx);
        ST32(e + 0x178, choice_ptr[i]);
        char nick[0x20];  // (1.2: as MHGU's font can show it)
        xpl_gu_fold_utf8(l->nick, nick, sizeof nick);
        for (int k = 0; k < 0x1f && nick[k]; k++) ST8(e + 0x184 + k, nick[k]);
        ST32(e + 0x1a4 + 0x34, 0x40);
        ST32(e + 0x1a4 + 0x38, 0x13);
        ST32(e + 0x1a4 + 0x3c, 0x0e000000);
        ST32(e + 0x1a4 + 0x40, 0xfd000000);
        for (int k = 0; k < 8; k++) ST8(e + 0x1a4 + 0x5c + k, (uint8_t)(l->uid >> (56 - 8 * k)));
        found_id[i] = hubs[i].id;
        xlog("[xplay] found hub %llx: %s's (%s, %u of %u)\n", (unsigned long long)hubs[i].id, l->name,
             l->game == XPL_GAME_XX ? "MHXX" : "MHGU", cnt, mx);
    }
    found_n = n;
    xlog("[xplay] search on %s: %d crossplay hub(s)\n", xpl_server(), n);
    ST32(w + W_SR_N, n);
    finish(c, w, 0);
}

static void exe_join(Cpu *c) {
    uint32_t w = c->r[0];
    if (pending != 0x27) {
        uint32_t ch = LD32(w + W_CHOICE);
        int idx = -1;
        for (int i = 0; i < found_n; i++)
            if (choice_ptr[i] == ch) idx = i;
        if (idx < 0) {
            xlog("[xplay] join: not a hub of the last search (%x)\n", ch);
            finish(c, w, RES_FAIL);
            return;
        }
        XplPeer me;
        me_peer(w, &me, false);
        ST8(w + W_LEFT, 0);
        pending = 0x27;
        sess = 1;
        xpl_join(found_id[idx], &me);
        xlog("[xplay] joining hub %llx\n", (unsigned long long)found_id[idx]);
        return;
    }
    int s = xpl_state();
    if (s == XPL_CONNECTING) return;
    pending = 0;
    if (s != XPL_UP) {
        sess = 0;
        xpl_leave();
        lan_lock_update();
        finish(c, w, RES_FAIL);
        return;
    }
    drain_events(c, w);  // (me first, then the host and the others)
    ST8(w + W_MYST, xpl_station());
    ST8(w + W_MYST + 1, 0);
    ST8(w + W_INSESS, 1);
    sess = 2;
    finish(c, w, 0);
}

static void exe_leave(Cpu *c) {
    uint32_t w = c->r[0];
    int mine = LD8(w + W_MYST);
    sess = 0;
    pending = 0;
    xpl_leave();
    lan_lock_update();
    ST8(w + W_MYST, 0xfd);
    ST8(w + W_INSESS, 0);
    for (int st = 0; st < 32; st++)
        if (st != mine) station_leave(c, w, st);
    station_leave(c, w, mine);
    ST8(w + W_LEFT, 1);
    finish(c, w, 0);
}

// the worker's own step (0x2b): the library's, then the link's station events
static void step2b(Cpu *c) {
    uint32_t w = c->r[0];
    fnhook_call_original(c, FN_STEP2B);
    // (a hub open on the local network is up before the server answers its listing: a refusal that comes later)
    if (sess == 2 && xpl_server_error() == XPL_ERR_VERSION && !refused) server_refusal();
    lan_lock_update();  // (a hub that ended by itself: the lock goes)
    if (sess == 2) {
        Regs s;
        save(c, &s);
        drain_events(c, w);
        if (xpl_station() == 0 && memcmp(listed_app, G2H(w + W_APP), 0x104)) {  // (the game changed the hub's data)
            XplListing l;
            memset(&l, 0, sizeof l);
            l.game = XPL_GAME_GU;
            l.max = (uint8_t)(LD32(w + W_MAXP) ? LD32(w + W_MAXP) : 4);
            l.uid = my_uid;
            XplPeer me;
            me_peer(w, &me, true);
            memcpy(l.name, me.name, sizeof l.name);
            memcpy(l.nick, me.nick, sizeof l.nick);
            memcpy(l.a50, G2H(w + W_A50), 0x50);
            memcpy(l.app, G2H(w + W_APP), 0x104);
            memcpy(listed_app, l.app, sizeof listed_app);
            test_hub_name(l.app);
            xpl_update(&l);
        }
        restore(c, &s);
    }
}

static void psend(Cpu *c) {
    if (sess != 2) {
        fnhook_call_original(c, FN_PSEND);
        return;
    }
    uint32_t res = c->r[1], buf = c->r[2], len = c->r[3];
    int to = (int)(LD32(c->r[13]) & 0xff);
    bool ok = xpl_send(to, G2H(buf), len);
    if (!ok) {  // (research: what the link did not take, by destination)
        static int said;
        if (said++ < 60) LOG("[xplay] a send to station 0x%x (%u bytes) not taken\n", to, len);
    }
    if (res) ST32(res, ok ? 0 : RES_FAIL);
}

static void precv(Cpu *c) {
    if (sess != 2) {
        fnhook_call_original(c, FN_PRECV);
        return;
    }
    uint32_t w = c->r[0], res = c->r[1], buf = c->r[2], cap = c->r[3];
    uint32_t plen = LD32(c->r[13]), pst = LD32(c->r[13] + 4);
    int from = 0;
    int n = xpl_recv(&from, G2H(buf), cap);
    if (n < 0) {
        if (res) ST32(res, RES_NOTHING);
        if (plen) ST32(plen, 0);
        return;
    }
    if (plen) ST32(plen, (uint32_t)n);
    if (pst) ST8(pst, from);
    if (res) ST32(res, 0);
    (void)w;
}

// a chat line to a hub with MHXX players: at most what MHXX's message holds (95 bytes and the end), cut between two
// UTF-8 characters
static bool xx_in_hub(void) {
    XplPeer ps[XPL_MAX_PEERS];
    int n = xpl_peers(ps, XPL_MAX_PEERS);
    for (int i = 0; i < n; i++)
        if (ps[i].game == XPL_GAME_XX) return true;
    return false;
}
bool xpia_mhxx_in_hub(void) { return on && sess == 2 && xx_in_hub(); }
static void chat_write(Cpu *c) {
    uint32_t m = c->r[0];
    if (sess == 2 && m && xx_in_hub()) {
        uint32_t t = m + CHAT_TEXT, n = 0;
        while (n < 120 && LD8(t + n)) n++;
        if (n >= CHAT_TEXT_XX) {
            uint32_t cut = CHAT_TEXT_XX - 1;
            while (cut && (LD8(t + cut) & 0xc0) == 0x80) cut--;
            for (uint32_t k = cut; k < 120; k++) ST8(t + k, 0);
            LOG("[xplay] a chat line cut to %u bytes for the MHXX players\n", cut);
        }
    }
    if (sess == 2 && m) {
        static int said;
        if (said++ < 20) {
            char nm[41], tx[121];
            for (int k = 0; k < 40; k++) nm[k] = (char)LD8(m + 0xa + k);
            for (int k = 0; k < 120; k++) tx[k] = (char)LD8(m + CHAT_TEXT + k);
            nm[40] = tx[120] = 0;
            LOG("[xplay] chat out: attr %u group %u, a text of %d characters (not logged)\n", LD8(m + 8), LD8(m + 9),
                (int)strlen(tx));
            (void)nm;
        }
    }
    fnhook_call_original(c, FN_CHAT_WRITE);
}

// the messages MHXX writes another way, not sent to a hub with MHXX players (MHXX's port does the same the other way):
// netDLCQuestImage, and the kinds of netPlayerSystemInfoRequestData whose fields differ (its reader picks the fields by
// the kind, +8: 0 the approach context, 2 bytes here and 512 there; 3 the room settings, 54 / 46; 4 the screen name,
// 12 / 24; 5 this game's own; 1 and 2, the kind alone or with the UGC id, are the same in both)
static int rpclog = -1;  // MHGU_XPLAY_RPCLOG=1: every message sent in a session (but the hub's positions), by vtable
static void rpc_send(Cpu *c) {
    uint32_t m = c->r[1];
    if (rpclog < 0) rpclog = getenv("MHGU_XPLAY_RPCLOG") && *getenv("MHGU_XPLAY_RPCLOG") == '1';
    if (rpclog && (sess == 2 || !on) && m) {  // (without MHGU_XPLAY: the real local play's messages)
        static uint32_t last_vt, said;
        uint32_t vt = LD32(m);
        // (not the positions: netPlPositionLobby/Quest/QuestBlend/QuestBubble/QuestHang, netOtPosition; the first
        // fields as words, +8 on)
        bool pos = vt == 0x194317cu || vt == 0x19423e4u || vt == 0x19424ecu || vt == 0x194243cu || vt == 0x1942494u ||
                   vt == 0x1941f18u;
        if (!pos && said++ < 4000)
            LOG("[xplay] rpc out vt %08x to %x flags %x hdr %x: %08x %08x %08x %08x %08x %08x\n", vt, c->r[2], c->r[3],
                LD32(c->r[13]), LD32(m + 8), LD32(m + 12), LD32(m + 16), LD32(m + 20), LD32(m + 24), LD32(m + 28));
        last_vt = vt;
    }
    if (sess == 2 && m) {
        uint32_t vt = LD32(m);
        if (vt == VT_SYSINFO || vt == VT_DLCIMG) {
            int kind = vt == VT_SYSINFO ? LD8(m + 8) : -1;
            bool drop = (vt == VT_DLCIMG || (kind != 1 && kind != 2)) && xx_in_hub();
            static int said;
            if (said++ < 40)
                LOG("[xplay] %s%s%d to %x flags %x%s\n", vt == VT_SYSINFO ? "netPlayerSystemInfoRequestData" : "netDLCQuestImage",
                    " kind ", kind, c->r[2], c->r[3], drop ? ": not sent (MHXX players in the hub)" : "");
            if (drop) return;
        }
    }
    fnhook_call_original(c, FN_RPC_SEND);
}

// the player's id for the network objects (the account's is the same for every player of the port)
static void uid(Cpu *c) {
    uint32_t lr = c->r[14];
    if (lr >= 0xa50000u && lr < 0xa62000u) {
        c->r[0] = (uint32_t)my_uid;
        c->r[1] = (uint32_t)(my_uid >> 32);
        return;
    }
    fnhook_call_original(c, FN_UID);
}

bool xpia_on(void) { return on; }

void xpia_init(void) {
    const char *e = getenv("MHGU_XPLAY");
    bool env = e && *e && *e != '0';
    if (!env && g_config.play_with_mhxx && g_config.crossplay != XPLAY_OFF)
        LOG("[xplay] Play with MHXX players is on, but Play online with is not this app's hubs: off\n");
    if (!env && !(g_config.play_with_mhxx && g_config.crossplay == XPLAY_OFF)) {
        // (research) MHGU_XPLAY_RPCLOG=1 alone: the messages of the real local play logged the same way
        const char *r = getenv("MHGU_XPLAY_RPCLOG");
        if (r && *r == '1') fnhook_set(FN_RPC_SEND, hle_register("xplay:rpc", rpc_send));
        return;
    }
    const char *srv = getenv("MHGU_XPLAY_SERVER");
    env_server = srv && *srv;
    xpl_config(env_server ? srv : NULL, getenv("MHGU_XPLAY_KEY"), xlog);
    live_server();
    uint64_t t = (uint64_t)time(NULL) * 0x9e3779b97f4a7c15ull ^ (uint64_t)(uintptr_t)&on * 0xbf58476d1ce4e5b9ull;
    t ^= t >> 31;
    my_uid = (t & 0x00ffffffffffffffull) | 0x4700000000000000ull;  // (high byte 0x47: a player of this port)
    for (int i = 0; i < XPL_MAX_HUBS; i++) choice_ptr[i] = hle_alloc(0x40);
    fnhook_set(FN_EXE25, hle_register("xplay:host", exe_host));
    fnhook_set(FN_EXE26, hle_register("xplay:search", exe_search));
    fnhook_set(FN_EXE27, hle_register("xplay:join", exe_join));
    fnhook_set(FN_EXE28, hle_register("xplay:leave", exe_leave));
    fnhook_set(FN_STEP2B, hle_register("xplay:step", step2b));
    fnhook_set(FN_PSEND, hle_register("xplay:send", psend));
    fnhook_set(FN_PRECV, hle_register("xplay:recv", precv));
    fnhook_set(FN_UID, hle_register("xplay:uid", uid));
    fnhook_set(FN_CHAT_WRITE, hle_register("xplay:chat", chat_write));
    fnhook_set(FN_RPC_SEND, hle_register("xplay:rpc", rpc_send));
    on = true;
    LOG("[xplay] crossplay hubs on (%s): hub server %s, link 0x%x, player id %016llx\n",
        env ? "MHGU_XPLAY" : "Play with MHXX players", xpl_server(), XPL_LINK_PROTO, (unsigned long long)my_uid);
}
