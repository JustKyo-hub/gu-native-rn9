// Crossplay link (the same file in the MHXX port, native/src/net/xplink.h): players of this port's MHGU and of the
// MHXX port in one hub, through the hub server (server/, any instance) under its link protocol 0x3800, or straight on
// the same local network with no server (the LAN direct mode, xplink.c: a host also listens on TCP 39520.. and answers
// the searches' UDP broadcasts on 39519; a search lists the LAN's hubs with the server's and joins them directly).
//
// The two games' engines drive their P2P library through one engine object, a command queue (docs/research/
// crossplay.md). Each port answers the few commands of a local hub itself (create, search, join, leave), the data
// calls and the station tables, over this link: a star around the hub's host, as the server splices it.
//
// The server lists a hub as 0x480 bytes shaped like a NetworkInfo (its five checks); the listing below carries what a
// game's Join Hub list shows (the hub's own data block, the same in both games) and the host's names.
//
// After a splice (or a LAN connection), both ends speak link frames: u32 size (of what follows), u8 type, payload (little endian):
//   HELLO   (player -> host)  u8 game, u8 version (2), u16 0, peer record without the station, room[16] (the
//                             matchmaking key's hash: the host's must match)
//   WELCOME (host -> player)  u8 your station (1..), u8 count, count x peer record (everyone, the player too)
//   JOIN    (host -> players) peer record: a player joined
//   LEAVE   (host -> players) u8 station: a player left
//   DATA    (both ways)       u8 from, u8 to, u16 0, the engine's batch (up to 0x48c bytes); the host passes on what
//                             is not for it
//   BYE     (both ways)       leaving
//   FULL    (host -> player)  no place
//   PING    (both ways)       nothing: sent after 5 s without another frame; a link quiet for 60 s is gone (a phone
//                             whose Wi-Fi or battery went sends no FIN), and so is one that can't take a frame for 8 s
//   AUX     (both ways)       (1.2) u8 from, u8 0, u16 0, a message of the ports' own (up to XPL_MAX_AUX bytes: the
//                             chat's hub lines); the host takes it and passes it on to every other player. A game of an
//                             older version passes over a frame type it doesn't know: its players just don't get them
// Each link has its own queue and writer: the game's sends, the relays and the PINGs only go into it (never waiting,
// nothing dropped); a link whose queue passes 1 MB (its peer stopped reading) ends. Leaving drops what is still queued
// and sends a BYE alone.
// WELCOME is the first frame a player gets (it passes over anything before it). The stations and the senders a player
// gets are checked against the hub's tables; a host takes at most 4 connections without HELLO from the LAN (2 from one
// address) and 4 through the server, 12 links in all, and on the LAN only from local networks' addresses.
// A peer record: u8 station, u8 game, u16 0, u64 user id, char name[64], char nick[64] (UTF-8, zero padded).
// The host is station 0, the players 1.. in the order they come (the lowest free one).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define XPL_LINK_PROTO 0x3800  // the hub server's link protocol of the crossplay hubs
#define XPL_INFO_SIZE 0x480
#define XPL_MAX_HUBS 18
#define XPL_MAX_PEERS 8
#define XPL_MAX_DATA 0x600
#define XPL_MAX_AUX 1024

enum { XPL_GAME_XX = 1, XPL_GAME_GU = 2 };
enum { XPL_OFF, XPL_CONNECTING, XPL_UP, XPL_FAILED };       // xpl_state
enum { XPL_EV_JOIN = 0, XPL_EV_LEAVE = 1, XPL_EV_ENDED = 2 };  // xpl_event (ENDED: the link is gone, station -1)

typedef struct {
    uint8_t station, game;
    uint64_t uid;
    char name[64];  // the hunter's name
    char nick[64];  // the player's account nickname
} XplPeer;

typedef struct {
    uint8_t game, max, count, flags;
    uint64_t uid;          // the host's
    char name[64], nick[64];
    uint8_t a50[0x50];     // the host's session block (as its game gave it)
    uint8_t app[0x104];    // the hub's own data block (the same layout in both games)
} XplListing;

typedef struct {
    uint64_t id;  // the server's, or the host's own for a hub found on the local network
    XplListing l;
} XplHub;

// Settings: the server ("host" or "host:port", default port 39510; "" or "off": none, the local network only; NULL: as
// it was) and the matchmaking key ("" none). Logging: a printf-like function of the port's.
void xpl_config(const char *server, const char *key, void (*log)(const char *fmt, ...));
const char *xpl_server(void);

// The listing as the server keeps it, and back (false: not a crossplay hub of this link).
void xpl_listing_encode(const XplListing *l, uint8_t info[XPL_INFO_SIZE]);
bool xpl_listing_decode(const uint8_t info[XPL_INFO_SIZE], XplListing *l);

// The hub block of one game as the other game's (the same fields; the hub's message is 0x24 bytes in MHGU, 0x1c in
// MHXX, and what follows it 8 bytes earlier in MHXX).
void xpl_app_convert(int from_game, int to_game, const uint8_t src[0x104], uint8_t dst[0x104]);
// (1.2) A character as MHXX's font can show it: Latin-1's and Latin Extended-A's as the nearest ASCII one, 0 for any other
// (kept). xpl_app_convert uses it for a hub's name going to MHXX.
uint16_t xpl_xx_fold(uint32_t c);
// (1.2) UTF-8 and UTF-16 whole (1 to 4 bytes, surrogate pairs): the next character of UTF-8 text (0 at its end, U+FFFD
// for a broken byte); a character appended at out[o] if it fits with the final 0 (the new length, o when it doesn't);
// UTF-16 units (little endian, as the games keep them) to UTF-8; UTF-8 into at most max_units units with the final 0
// (the rest of them 0)
uint32_t xpl_utf8_next(const char **s);
size_t xpl_utf8_put(uint32_t c, char *out, size_t cap, size_t o);
size_t xpl_utf16_to_utf8(const uint8_t *u, int max_units, char *out, size_t cap);
int xpl_utf8_to_utf16(const char *s, uint8_t *u, int max_units);
// (1.2) Text as MHXX's game font can show it (xpl_xx_fold for each character), and as MHGU's can (kana as romaji, the
// fullwidth ASCII as ASCII, the rest kept)
size_t xpl_xx_fold_utf8(const char *s, char *out, size_t cap);
size_t xpl_gu_fold_utf8(const char *s, char *out, size_t cap);

int xpl_list(XplHub *out, int max);  // blocking (up to ~3 s): the server's hubs and the LAN's, or -1 (neither answered)

bool xpl_host(const XplListing *l, const XplPeer *me);  // starts hosting (async); xpl_state says how it goes
bool xpl_join(uint64_t hub, const XplPeer *me);         // starts joining (async)
void xpl_update(const XplListing *l);                    // (host) the hub's data changed: listed again
void xpl_leave(void);                                     // ends hosting / leaves (BYE), at once

int xpl_state(void);
// The hub server's last answer to a list, a hub or a join: 0 it answered, XPL_ERR_* its refusal, -1 no answer
enum { XPL_ERR_NOT_FOUND = 1, XPL_ERR_NO_ANSWER, XPL_ERR_BUSY, XPL_ERR_VERSION };  // (XPL_ERR_VERSION: it doesn't take 0x3800)
int xpl_server_error(void);
// A hub open on the local network (it must hear the searches' broadcasts) or a search running now: on Android the
// apps hold the Wi-Fi's multicast lock only then (the answers to a search are unicast)
bool xpl_lan_wanted(void);
int xpl_station(void);                       // mine, -1 none
int xpl_peers(XplPeer *out, int max);        // everyone in the hub (me too)
bool xpl_peer(int station, XplPeer *out);
bool xpl_event(int *kind, int *station);     // the next station event, in order
bool xpl_send(int to, const void *data, uint32_t len);
int xpl_recv(int *from, void *buf, uint32_t cap);  // the next batch's length, -1 none
// (1.2) A message of the ports' own (the chat's hub lines) to everyone else in the hub: reliable and in order, through
// the host; false when not in a hub. The next one that came (from: its station), its length, -1 none
bool xpl_send_aux(const void *data, uint32_t len);
int xpl_recv_aux(int *from, void *buf, uint32_t cap);

#ifdef __cplusplus
}
#endif
