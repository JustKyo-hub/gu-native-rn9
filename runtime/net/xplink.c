// Crossplay link through the hub server, or straight between the games on the same local network (xplink.h). The same
// file in both ports.
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET xsock;
#define XBAD INVALID_SOCKET
#define xclose closesocket
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
typedef int xsock;
#define XBAD (-1)
#define xclose close
#endif
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "xplink.h"

// A send on a link the other end closed must fail, not raise SIGPIPE (Android's apps and the MHXX port don't ignore it:
// the process would end): MSG_NOSIGNAL on each send, SO_NOSIGPIPE where a system has that instead
#ifdef MSG_NOSIGNAL
#define XSEND_FLAGS MSG_NOSIGNAL
#else
#define XSEND_FLAGS 0
#endif

// ---- the hub server's protocol (server/server.go)
enum { S_LIST = 1, S_HOST, S_ATTACH, S_JOIN, S_UPDATE, S_PING, S_HUBS = 16, S_HOSTED, S_INCOMING, S_SPLICED, S_ERROR };
enum { L_HELLO = 1, L_WELCOME, L_JOIN, L_LEAVE, L_DATA, L_BYE, L_FULL, L_PING, L_AUX };
#define HDR 24
#define PEER_REC 140
#define HELLO_SIZE (4 + PEER_REC + 16)
#define MAX_FRAME (0x10000 + 64)
#define RXQ 256
#define EVQ 64
#define AUXQ 32
#define LINK_VERSION 2
// A link's life: each end sends something (a PING when it has nothing else) at least every LINK_PING_MS, and a link
// that brings nothing for LINK_DEAD_MS is gone (a phone whose Wi-Fi or battery went, with no FIN; 30 s since 1.0.2.7,
// a minute before: the other players' games waited that long for a player who was gone, the owner's 20-30 s; the
// pings come from the link's own thread, so a phone Android holds in the background a while still sends them); a frame
// that can't be sent in SEND_TIMEOUT_MS ends the link too. A connection says HELLO within HELLO_MS.
#define LINK_PING_MS 5000
#define LINK_DEAD_MS 30000
#define SEND_TIMEOUT_MS 8000
#define HELLO_MS 8000
// (host) Links being set up (no HELLO yet), from the LAN and through the server each, from one LAN address, and links
// in all, at most: a connection beyond them is closed at once, with no thread
#define MAX_PENDING 4
#define PENDING_PER_IP 2
#define MAX_LINKS (XPL_MAX_PEERS + 4)

static void (*g_log)(const char *fmt, ...);
#define XLOG(...) do { if (g_log) g_log(__VA_ARGS__); } while (0)
static char g_server[128] = "127.0.0.1";
static uint8_t g_room[16];
// The hub server's last answer to a list, a hub or a join: 0 it answered, XPL_ERR_* (its ERROR frame's code: VERSION,
// a server that doesn't take the crossplay link), or -1 no answer (not reached, closed, timed out)
static volatile int g_srv_err;
static void server_answer(int n, uint8_t type, const uint8_t *buf, uint8_t want) {
    if (n >= 0 && type == want) g_srv_err = 0;
    else if (n >= 4 && type == S_ERROR) memcpy((void *)&g_srv_err, buf, 4);
    else g_srv_err = -1;
}
int xpl_server_error(void) { return g_srv_err; }

// ---- small SHA-256 (the matchmaking key's hash)
typedef struct { uint32_t h[8]; uint8_t b[64]; uint64_t n; } Sha;
static const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98,
    0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
    0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8,
    0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819,
    0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
    0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
    0xc67178f2};
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
static void sha_block(Sha *s, const uint8_t *p) {
    uint32_t w[64], a[8];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | p[4 * i + 1] << 16 | p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    memcpy(a, s->h, sizeof a);
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = a[7] + (ROR(a[4], 6) ^ ROR(a[4], 11) ^ ROR(a[4], 25)) + ((a[4] & a[5]) ^ (~a[4] & a[6])) + K256[i] + w[i];
        uint32_t t2 = (ROR(a[0], 2) ^ ROR(a[0], 13) ^ ROR(a[0], 22)) + ((a[0] & a[1]) ^ (a[0] & a[2]) ^ (a[1] & a[2]));
        memmove(a + 1, a, 7 * sizeof *a);
        a[4] += t1;
        a[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) s->h[i] += a[i];
}
static void sha_init(Sha *s) {
    static const uint32_t h0[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                   0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    memcpy(s->h, h0, sizeof h0);
    s->n = 0;
}
static void sha_update(Sha *s, const void *d, size_t n) {
    const uint8_t *p = d;
    while (n--) {
        s->b[s->n++ % 64] = *p++;
        if (s->n % 64 == 0) sha_block(s, s->b);
    }
}
static void sha_final(Sha *s, uint8_t out[32]) {
    uint64_t bits = s->n * 8;
    uint8_t one = 0x80, zero = 0;
    sha_update(s, &one, 1);
    while (s->n % 64 != 56) sha_update(s, &zero, 1);
    for (int i = 7; i >= 0; i--) {
        uint8_t b = (uint8_t)(bits >> (8 * i));
        sha_update(s, &b, 1);
    }
    for (int i = 0; i < 8; i++) out[4 * i] = s->h[i] >> 24, out[4 * i + 1] = s->h[i] >> 16, out[4 * i + 2] = s->h[i] >> 8, out[4 * i + 3] = s->h[i];
}

// ---- sockets
static uint64_t now_ms(void) {
#ifdef _WIN32
    return GetTickCount64();
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
#endif
}
static void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec t = {ms / 1000, (long)(ms % 1000) * 1000000};
    nanosleep(&t, NULL);
#endif
}
static void net_init(void) {
#ifdef _WIN32
    static bool done;
    if (!done) {
        WSADATA w;
        WSAStartup(MAKEWORD(2, 2), &w);
        done = true;
    }
#endif
}
static void set_opt_ms(xsock s, int opt, int ms) {
#ifdef _WIN32
    DWORD t = (DWORD)ms;
    setsockopt(s, SOL_SOCKET, opt, (const char *)&t, sizeof t);
#else
    struct timeval tv = {ms / 1000, (ms % 1000) * 1000};
    setsockopt(s, SOL_SOCKET, opt, &tv, sizeof tv);
#endif
}
static void set_timeout(xsock s, int ms) { set_opt_ms(s, SO_RCVTIMEO, ms); }  // (a read that waits longer fails; 0 forever)
// Every TCP socket of the link: no SIGPIPE, no small writes held back, room for a few seconds of a hub's traffic both
// ways (a phone's Wi-Fi resting a moment: Android's default send buffer is small), and a send that can't go on fails
static int sock_buf_bytes = 512 << 10;
static void sock_setup(xsock s) {
    int one = 1;
#ifdef SO_NOSIGPIPE
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, (const char *)&one, sizeof one);
#endif
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
    setsockopt(s, SOL_SOCKET, SO_SNDBUF, (const char *)&sock_buf_bytes, sizeof sock_buf_bytes);
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char *)&sock_buf_bytes, sizeof sock_buf_bytes);
    set_opt_ms(s, SO_SNDTIMEO, SEND_TIMEOUT_MS);
}
static void nonblocking(xsock s, bool on) {
#ifdef _WIN32
    u_long nb = on;
    ioctlsocket(s, FIONBIO, &nb);
#else
    fcntl(s, F_SETFL, on ? fcntl(s, F_GETFL) | O_NONBLOCK : fcntl(s, F_GETFL) & ~O_NONBLOCK);
#endif
}
// Ready to read (or to write) within ms: >0 yes, 0 not yet, <0 error. poll() where there is one: select()'s fd_set
// can't hold a descriptor of 1024 or more (Windows' holds sockets by handle, any value)
static int wait_io(xsock s, int ms, bool write) {
#ifdef _WIN32
    fd_set f;
    FD_ZERO(&f);
    FD_SET(s, &f);
    fd_set e;  // (a connect refused shows here, not as writable: a dead LAN host fails at once)
    FD_ZERO(&e);
    FD_SET(s, &e);
    struct timeval tv = {ms / 1000, (ms % 1000) * 1000};
    int k = select(0, write ? NULL : &f, write ? &f : NULL, write ? &e : NULL, &tv);
    return k > 0 && write && FD_ISSET(s, &e) && !FD_ISSET(s, &f) ? -1 : k;
#else
    struct pollfd p = {s, write ? POLLOUT : POLLIN, 0};
    return poll(&p, 1, ms);
#endif
}
static int wait_two(xsock a, xsock b, int ms, bool *ra, bool *rb) {  // (b may be XBAD)
#ifdef _WIN32
    fd_set f;
    FD_ZERO(&f);
    FD_SET(a, &f);
    if (b != XBAD) FD_SET(b, &f);
    struct timeval tv = {ms / 1000, (ms % 1000) * 1000};
    int k = select(0, &f, NULL, NULL, &tv);
    *ra = k > 0 && FD_ISSET(a, &f);
    *rb = k > 0 && b != XBAD && FD_ISSET(b, &f);
    return k;
#else
    struct pollfd p[2] = {{a, POLLIN, 0}, {b, POLLIN, 0}};
    int k = poll(p, b != XBAD ? 2 : 1, ms);
    *ra = k > 0 && p[0].revents;
    *rb = k > 0 && b != XBAD && p[1].revents;
    return k;
#endif
}
static bool send_all(xsock s, const void *b, size_t n) {
    for (const char *p = b; n;) {
        int k = send(s, p, (int)n, XSEND_FLAGS);
        if (k <= 0) return false;
        p += k, n -= (size_t)k;
    }
    return true;
}
static bool recv_all(xsock s, void *b, size_t n) {
    for (char *p = b; n;) {
        int k = recv(s, p, (int)n, 0);
        if (k <= 0) return false;
        p += k, n -= (size_t)k;
    }
    return true;
}
static bool frame_send(xsock s, uint8_t type, const void *a, uint32_t alen, const void *b, uint32_t blen) {
    uint8_t h[5];
    uint32_t size = 1 + alen + blen;
    memcpy(h, &size, 4);
    h[4] = type;
    uint8_t buf[2048];
    if (5 + alen + blen <= sizeof buf) {  // (one send: no small writes on the wire)
        memcpy(buf, h, 5);
        if (alen) memcpy(buf + 5, a, alen);
        if (blen) memcpy(buf + 5 + alen, b, blen);
        return send_all(s, buf, 5 + alen + blen);
    }
    return send_all(s, h, 5) && (!alen || send_all(s, a, alen)) && (!blen || send_all(s, b, blen));
}
static int frame_recv(xsock s, uint8_t *type, uint8_t *buf, uint32_t cap) {  // -1 closed / error / too big
    uint32_t size;
    if (!recv_all(s, &size, 4) || size < 1 || size > cap + 1 || !recv_all(s, type, 1)) return -1;
    return recv_all(s, buf, size - 1) ? (int)size - 1 : -1;
}
// (1.0.2.7) The server's name, looked up within RESOLVE_MS: getaddrinfo has no time limit of its own (a DNS server that
// went quiet on mobile data held a lookup a minute and more), and a search asks from the game's own thread (xpl_list, from
// the game's hook), so the lookup runs on a thread of its own and an answer that comes later is dropped. The last good
// address of the name is used when a lookup fails or is late (a dynamic-DNS name, a DNS that hiccups).
#define RESOLVE_MS 4000
typedef struct { char host[128]; struct in_addr a; int ok, done, refs; } XLookup;
static pthread_mutex_t rs_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t rs_cv = PTHREAD_COND_INITIALIZER;
static char rs_last_host[128];
static struct in_addr rs_last;
static void *lookup_thread(void *arg) {
    XLookup *q = arg;
    struct addrinfo hints = {0}, *res = NULL;
    hints.ai_family = AF_INET;
    int ok = !getaddrinfo(q->host, NULL, &hints, &res) && res;
    struct in_addr a;
    memset(&a, 0, sizeof a);
    if (ok) a = ((struct sockaddr_in *)res->ai_addr)->sin_addr;
    if (res) freeaddrinfo(res);
    pthread_mutex_lock(&rs_mu);
    q->ok = ok, q->a = a, q->done = 1;
    if (ok) snprintf(rs_last_host, sizeof rs_last_host, "%s", q->host), rs_last = a;
    pthread_cond_broadcast(&rs_cv);
    if (--q->refs == 0) free(q);
    pthread_mutex_unlock(&rs_mu);
    return NULL;
}
static bool resolve(const char *text, struct sockaddr_in *out) {
    char host[128];
    int port = 39510;
    snprintf(host, sizeof host, "%s", text);
    char *c = strrchr(host, ':');
    if (c) *c = 0, port = atoi(c + 1);
    memset(out, 0, sizeof *out);
    out->sin_family = AF_INET;
    out->sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, host, &out->sin_addr) == 1) return true;
    XLookup *q = calloc(1, sizeof *q);
    if (!q) return false;
    snprintf(q->host, sizeof q->host, "%s", host);
    q->refs = 2;
    pthread_t th;
    if (pthread_create(&th, NULL, lookup_thread, q)) { free(q); return false; }
    pthread_detach(th);
    struct timespec dl;
    clock_gettime(CLOCK_REALTIME, &dl);
    dl.tv_sec += RESOLVE_MS / 1000;
    dl.tv_nsec += (long)(RESOLVE_MS % 1000) * 1000000;
    if (dl.tv_nsec >= 1000000000) dl.tv_sec++, dl.tv_nsec -= 1000000000;
    pthread_mutex_lock(&rs_mu);
    while (!q->done && pthread_cond_timedwait(&rs_cv, &rs_mu, &dl) != ETIMEDOUT) {}
    bool ok = q->done && q->ok, late = !q->done, cached = false;
    if (ok) out->sin_addr = q->a;
    else if (!strcmp(rs_last_host, host)) out->sin_addr = rs_last, ok = cached = true;
    if (--q->refs == 0) free(q);
    pthread_mutex_unlock(&rs_mu);
    if (cached) XLOG("[xplay] %s: the name lookup %s: its last known address is used\n", host, late ? "is late" : "failed");
    else if (!ok) XLOG("[xplay] %s: the name lookup %s\n", host, late ? "took over 4 s" : "found no address");
    return ok;
}
static xsock connect_addr(const struct sockaddr_in *a, int timeout_ms) {
    net_init();
    xsock s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == XBAD) return XBAD;
    nonblocking(s, true);
    connect(s, (const struct sockaddr *)a, sizeof *a);
    int err = 1;
    socklen_t el = sizeof err;
    if (wait_io(s, timeout_ms, true) <= 0 || getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&err, &el) || err) {
        xclose(s);
        return XBAD;
    }
    nonblocking(s, false);
    sock_setup(s);
    return s;
}
static xsock connect_server(int timeout_ms) {
    net_init();
    struct sockaddr_in a;
    if (!resolve(g_server, &a)) return XBAD;
    return connect_addr(&a, timeout_ms);
}
static void header(uint8_t *h) {
    memcpy(h, "MHGS", 4);
    uint16_t sp = 1, lp = XPL_LINK_PROTO;
    memcpy(h + 4, &sp, 2);
    memcpy(h + 6, &lp, 2);
    memcpy(h + 8, g_room, 16);
}
// An address of a local network (10/8, 172.16/12, 192.168/16, the link's 169.254/16, the shared 100.64/10 some
// networks hand out) or this machine (127/8): the LAN direct mode only answers and takes those (a PC with a public
// address, hosting, isn't open to the internet)
static bool private_addr(const struct sockaddr_in *a) {
    uint32_t ip = ntohl(a->sin_addr.s_addr);
    return (ip >> 24) == 10 || (ip >> 24) == 127 || (ip >> 20) == 0xac1 || (ip >> 16) == 0xc0a8 || (ip >> 16) == 0xa9fe ||
           (ip >> 22) == 0x191;
}

void xpl_config(const char *server, const char *key, void (*log)(const char *fmt, ...)) {
    if (log) g_log = log;
    if (server && (!*server || ((server[0] | 0x20) == 'o' && (server[1] | 0x20) == 'f' && (server[2] | 0x20) == 'f' && !server[3])))
        g_server[0] = 0;  // ("" or "off": no hub server, the local network only)
    else if (server) snprintf(g_server, sizeof g_server, "%s", server);
    memset(g_room, 0, sizeof g_room);
    while (key && *key == ' ') key++;
    if (key && *key) {
        static const char salt[] = "MH crossplay matchmaking key:";
        size_t n = strlen(key);
        while (n && key[n - 1] == ' ') n--;
        Sha s;
        uint8_t d[32];
        sha_init(&s);
        sha_update(&s, salt, sizeof salt - 1);
        sha_update(&s, key, n);
        sha_final(&s, d);
        memcpy(g_room, d, 16);
    }
}
const char *xpl_server(void) { return g_server; }

// ---- the listing
#define LI_MAGIC 0x280
void xpl_listing_encode(const XplListing *l, uint8_t *i) {
    memset(i, 0, XPL_INFO_SIZE);
    i[0x4B] = 2;
    i[0x66] = l->max ? l->max : 4;
    i[0x67] = l->count ? l->count : 1;
    uint8_t *p = i + LI_MAGIC;
    memcpy(p, "XPL1", 4);
    p[4] = l->game, p[5] = l->max, p[6] = l->count, p[7] = l->flags;
    memcpy(p + 8, &l->uid, 8);
    memcpy(p + 0x10, l->name, 63);
    memcpy(p + 0x50, l->nick, 63);
    memcpy(p + 0x90, l->a50, 0x50);
    memcpy(p + 0xe0, l->app, 0x104);  // (to 0x464)
}
bool xpl_listing_decode(const uint8_t *i, XplListing *l) {
    const uint8_t *p = i + LI_MAGIC;
    if (memcmp(p, "XPL1", 4)) return false;
    memset(l, 0, sizeof *l);
    l->game = p[4], l->max = p[5], l->count = p[6], l->flags = p[7];
    memcpy(&l->uid, p + 8, 8);
    memcpy(l->name, p + 0x10, 63);
    memcpy(l->nick, p + 0x50, 63);
    memcpy(l->a50, p + 0x90, 0x50);
    memcpy(l->app, p + 0xe0, 0x104);
    return true;
}

// (1.2) A character for the MHXX game, whose font has ASCII and Japanese but no Latin-1 at all (its English translation's
// and its Spanish patch's font alike: the patch writes Spanish without accents): Latin-1's and Latin Extended-A's letters
// and signs as the nearest ASCII one (U+00A1 as !, U+00BF as ?, an accented letter as its plain one, U+00F1 as n); 0 for
// any other character, kept as it is (Japanese, which the font has). A hub's name from MHGU in Spanish showed in MHXX
// as "?Ap?ntate!"
uint16_t xpl_xx_fold(uint32_t c) {
    if (c >= 0x10000) return '?';  // (past the font's plane: emoji and the like)
    static const char a0[] = " !cLoY|S\"ca\"--r-o+23'uP.,1o\"????";  // (U+00A0 to U+00BF)
    static const char c0[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";  // (U+00C0 to U+00FF)
    static const char ext_a[] =  // (U+0100 to U+017F)
        "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOo"
        "RrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
    typedef char sizes_ok[(sizeof a0 == 33 && sizeof c0 == 65 && sizeof ext_a == 129) ? 1 : -1];
    (void)sizeof(sizes_ok);
    if (c >= 0xa0 && c < 0xc0) return (uint8_t)a0[c - 0xa0];
    if (c >= 0xc0 && c < 0x100) return (uint8_t)c0[c - 0xc0];
    if (c >= 0x100 && c < 0x180) return (uint8_t)ext_a[c - 0x100];
    return 0;
}

// ---- (1.2) UTF-8 and UTF-16 whole: 1 to 4 bytes, surrogate pairs (before, past U+07FF each character was a '?')
uint32_t xpl_utf8_next(const char **s) {
    const uint8_t *p = (const uint8_t *)*s;
    uint32_t c = p[0];
    if (!c) return 0;
    const int n = c < 0x80 ? 0 : c >= 0xf0 && c < 0xf5 ? 3 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xc2 && c < 0xe0 ? 1 : -1;
    if (n < 0) {
        *s = (const char *)(p + 1);
        return 0xfffd;
    }
    c = n == 0 ? c : n == 1 ? c & 0x1f : n == 2 ? c & 0x0f : c & 0x07;
    for (int i = 1; i <= n; i++) {
        if ((p[i] & 0xc0) != 0x80) {
            *s = (const char *)(p + i);
            return 0xfffd;
        }
        c = c << 6 | (p[i] & 0x3f);
    }
    *s = (const char *)(p + n + 1);
    return c;
}
size_t xpl_utf8_put(uint32_t c, char *out, size_t cap, size_t o) {
    uint8_t b[4];
    int n;
    if (c >= 0xd800 && c < 0xe000) c = 0xfffd;
    if (c < 0x80) b[0] = (uint8_t)c, n = 1;
    else if (c < 0x800) b[0] = (uint8_t)(0xc0 | c >> 6), b[1] = (uint8_t)(0x80 | (c & 0x3f)), n = 2;
    else if (c < 0x10000)
        b[0] = (uint8_t)(0xe0 | c >> 12), b[1] = (uint8_t)(0x80 | (c >> 6 & 0x3f)), b[2] = (uint8_t)(0x80 | (c & 0x3f)), n = 3;
    else if (c < 0x110000)
        b[0] = (uint8_t)(0xf0 | c >> 18), b[1] = (uint8_t)(0x80 | (c >> 12 & 0x3f)), b[2] = (uint8_t)(0x80 | (c >> 6 & 0x3f)),
        b[3] = (uint8_t)(0x80 | (c & 0x3f)), n = 4;
    else return o;
    if (o + (size_t)n >= cap) return o;
    for (int i = 0; i < n; i++) out[o + i] = (char)b[i];
    out[o + n] = 0;
    return o + (size_t)n;
}
size_t xpl_utf16_to_utf8(const uint8_t *u, int max_units, char *out, size_t cap) {
    size_t o = 0;
    if (cap) out[0] = 0;
    for (int i = 0; i < max_units; i++) {
        uint32_t c = (uint32_t)(u[2 * i] | u[2 * i + 1] << 8);
        if (!c) break;
        if (c >= 0xd800 && c < 0xdc00 && i + 1 < max_units) {
            const uint32_t d = (uint32_t)(u[2 * i + 2] | u[2 * i + 3] << 8);
            if (d >= 0xdc00 && d < 0xe000) c = 0x10000 + ((c - 0xd800) << 10) + (d - 0xdc00), i++;
            else c = 0xfffd;
        } else if (c >= 0xd800 && c < 0xe000) {
            c = 0xfffd;
        }
        const size_t n = xpl_utf8_put(c, out, cap, o);
        if (n == o) break;
        o = n;
    }
    return o;
}
int xpl_utf8_to_utf16(const char *s, uint8_t *u, int max_units) {
    int i = 0;
    for (uint32_t c; i < max_units - 1 && (c = xpl_utf8_next(&s)) != 0;) {
        if (c >= 0x10000) {
            if (i + 2 > max_units - 1) break;  // (a pair never cut in two)
            const uint32_t v = c - 0x10000, hi = 0xd800 + (v >> 10), lo = 0xdc00 + (v & 0x3ff);
            u[2 * i] = (uint8_t)hi, u[2 * i + 1] = (uint8_t)(hi >> 8), u[2 * i + 2] = (uint8_t)lo, u[2 * i + 3] = (uint8_t)(lo >> 8);
            i += 2;
        } else {
            u[2 * i] = (uint8_t)c, u[2 * i + 1] = (uint8_t)(c >> 8);
            i++;
        }
    }
    for (int k = i; k < max_units; k++) u[2 * k] = u[2 * k + 1] = 0;
    return i;
}
size_t xpl_xx_fold_utf8(const char *s, char *out, size_t cap) {
    size_t o = 0;
    if (!cap) return 0;
    out[0] = 0;
    for (uint32_t c; (c = xpl_utf8_next(&s)) != 0;) {
        const uint16_t f = xpl_xx_fold(c);
        const size_t n = xpl_utf8_put(f ? f : c, out, cap, o);
        if (n == o) break;
        o = n;
    }
    return o;
}

// (1.2) Text for the MHGU game, whose font (the same in its five languages) has ASCII, Latin-1, Latin Extended-A, the CJK
// ideographs, the CJK brackets and ・ ー, but no kana: hiragana and katakana (halfwidth too) as romaji, the fullwidth
// Latin letters and digits as ASCII; the rest kept (kanji: the font has them)
static const char *const KANA_ROMAJI[86] = {
    "a", "a", "i", "i", "u", "u", "e", "e", "o", "o", "ka", "ga",
    "ki", "gi", "ku", "gu", "ke", "ge", "ko", "go", "sa", "za", "shi", "ji",
    "su", "zu", "se", "ze", "so", "zo", "ta", "da", "chi", "ji", "", "tsu",
    "zu", "te", "de", "to", "do", "na", "ni", "nu", "ne", "no", "ha", "ba",
    "pa", "hi", "bi", "pi", "fu", "bu", "pu", "he", "be", "pe", "ho", "bo",
    "po", "ma", "mi", "mu", "me", "mo", "ya", "ya", "yu", "yu", "yo", "yo",
    "ra", "ri", "ru", "re", "ro", "wa", "wa", "wi", "we", "wo", "n", "vu",
    "ka", "ke",
};
static const uint16_t HALF_KANA[56] = {
    0x30f2, 0x30a1, 0x30a3, 0x30a5, 0x30a7, 0x30a9, 0x30e3, 0x30e5, 0x30e7, 0x30c3,
    0x30fc, 0x30a2, 0x30a4, 0x30a6, 0x30a8, 0x30aa, 0x30ab, 0x30ad, 0x30af, 0x30b1,
    0x30b3, 0x30b5, 0x30b7, 0x30b9, 0x30bb, 0x30bd, 0x30bf, 0x30c1, 0x30c4, 0x30c6,
    0x30c8, 0x30ca, 0x30cb, 0x30cc, 0x30cd, 0x30ce, 0x30cf, 0x30d2, 0x30d5, 0x30d8,
    0x30db, 0x30de, 0x30df, 0x30e0, 0x30e1, 0x30e2, 0x30e4, 0x30e6, 0x30e8, 0x30e9,
    0x30ea, 0x30eb, 0x30ec, 0x30ed, 0x30ef, 0x30f3,
};
#define NONE ((size_t)-1)
#define NEXT xpl_utf8_next
#define PUT(c) ((n = xpl_utf8_put((c), out, cap, o)) != o ? (o = n, 1) : 0)
size_t xpl_gu_fold_utf8(const char *s, char *out, size_t cap) {
    size_t o = 0, n;
    if (!cap) return 0;
    out[0] = 0;
    size_t kana_at = NONE;  // (where the last kana's romaji starts in out: a small kana after it changes its vowel)
    int sokuon = 0;         // (a small tsu: the next kana's first consonant doubled)
    for (uint32_t c; (c = NEXT(&s)) != 0;) {
        static const char *const vkana[4] = {"va", "vi", "ve", "vo"};
        if (c >= 0xff66 && c <= 0xff9d) c = HALF_KANA[c - 0xff66];  // (halfwidth katakana)
        const uint32_t h = c >= 0x30a1 && c <= 0x30f6 ? c - 0x60 : c;  // (katakana as hiragana)
        const int k = h >= 0x3041 && h <= 0x3096 ? (int)(h - 0x3041) : -1;
        const char *r = c >= 0x30f7 && c <= 0x30fa ? vkana[c - 0x30f7] : k >= 0 ? KANA_ROMAJI[k] : NULL;
        if (!r) {
            if (c == 0x30fc && kana_at != NONE) c = '-';  // (a long vowel after romaji)
            else if (c >= 0xff01 && c <= 0xff5e) c -= 0xfee0;  // (fullwidth ASCII)
            else if (c == 0xff62 || c == 0xff63) c += 0x300c - 0xff62;  // (halfwidth corner brackets: the font's 「」)
            else if (c == 0xff9e || c == 0xff9f) continue;  // (halfwidth sound marks)
            else if (c >= 0x10000) c = '?';  // (past the fonts' plane: emoji and the like)
            sokuon = 0, kana_at = c == '-' ? kana_at : NONE;
            if (!PUT(c)) break;
            continue;
        }
        if (k == 0x22) {  // (small tsu)
            sokuon = 1;
            continue;
        }
        const int small_y = k == 0x42 || k == 0x44 || k == 0x46, small_v = k == 0 || k == 2 || k == 4 || k == 6 || k == 8;
        if ((small_y || small_v) && kana_at != NONE && o > kana_at && strchr("aiueo", out[o - 1])) {
            o--;  // (the kana before: its vowel replaced - kya, sha, ju, fa, ti, che)
            const int sh = (o >= kana_at + 2 && out[o - 1] == 'h' && (out[o - 2] == 's' || out[o - 2] == 'c')) ||
                           (o >= kana_at + 1 && out[o - 1] == 'j');
            if (small_y && !sh && !PUT('y')) break;
            if (!PUT((uint32_t)(small_y ? r[1] : r[0]))) break;
            continue;
        }
        kana_at = o;
        if (sokuon && r[0] && !strchr("aiueon", r[0]) && !PUT((uint32_t)(r[0] == 'c' ? 't' : r[0]))) break;
        sokuon = 0;
        int full = 0;
        for (const char *t = r; *t; t++)
            if (!PUT((uint32_t)*t)) {
                full = 1;
                break;
            }
        if (full) break;
    }
    out[o] = 0;
    return o;
}
#undef PUT
#undef NEXT
#undef NONE

void xpl_app_convert(int from, int to, const uint8_t *src, uint8_t *dst) {
    if (from == to) {
        memcpy(dst, src, 0x104);
        return;
    }
    const int msg_from = from == XPL_GAME_XX ? 0x1c : 0x24, msg_to = to == XPL_GAME_XX ? 0x1c : 0x24;
    memset(dst, 0, 0x104);
    memcpy(dst, src, 0x18);
    for (int i = 0; i + 2 < msg_to && i + 2 <= msg_from; i += 2) {  // (the last character of the field: 0)
        dst[0x18 + i] = src[0x18 + i], dst[0x18 + i + 1] = src[0x18 + i + 1];
        if (!src[0x18 + i] && !src[0x18 + i + 1]) break;
    }
    const int rest_from = 0x18 + msg_from, rest_to = 0x18 + msg_to;
    const int n = 0x100 - (rest_from > rest_to ? rest_from : rest_to);
    memcpy(dst + rest_to, src + rest_from, (size_t)n);
    memcpy(dst + 0x100, src + 0x100, 4);  // (the data's size: 0xac in both)
    // (1.2) the hub's message and the host's name (0x4c in MHXX's block, 0x54 in MHGU's) as the receiving game's font can
    // show them: MHXX's has no Latin-1 (xpl_xx_fold), MHGU's no kana (xpl_gu_fold_utf8); written again only when changed
    const int at[2] = {0x18, to == XPL_GAME_XX ? 0x4c : 0x54}, units[2] = {msg_to / 2, 10};
    for (int k = 0; k < 2; k++) {
        char t[200], g[200];
        xpl_utf16_to_utf8(dst + at[k], units[k], t, sizeof t);
        if (to == XPL_GAME_XX) xpl_xx_fold_utf8(t, g, sizeof g);
        else xpl_gu_fold_utf8(t, g, sizeof g);
        if (strcmp(t, g)) xpl_utf8_to_utf16(g, dst + at[k], units[k]);
    }
}

// ---- the local network (LAN direct mode): on the same Wi-Fi the games meet with no hub server. A host listens on TCP
// (LAN_TCP, or the next free of 8: several hosts on one machine) and answers a search's UDP broadcast on LAN_UDP with
// its listing; a search sends the probe to every network's broadcast address and to this machine, takes the answers for
// LAN_WAIT_MS while it asks the server (and a little longer if the server took that long), and lists them with the
// server's (one hub found both ways: the LAN's, direct, when the matchmaking key proves it; else the server's); a join
// of a hub found on the LAN connects to the address its answer came from (the server's way if that fails and the server
// listed it too), and both ends speak the link frames above as after a splice. Only the probe's link protocol and
// matchmaking key are answered, from local networks' addresses only, at most LAN_ANSWERS_IP a second to one address
// and LAN_ANSWERS to all, with the probe's own nonce: the port's other games, older versions and the port's own LAN search use other ports and magic, so they never
// see these packets. The probe is padded so an answer is never much bigger than what asked for it.
//   probe  (UDP)  "XPLQ", u16 LAN_VERSION, u16 link protocol, room[16], u64 nonce, zeros to LAN_PROBE
//   answer (UDP)  "XPLA", u16 LAN_VERSION, u16 link protocol, room[16], u16 TCP port, u16 0, u64 hub id, u64 the
//                 probe's nonce, u32 0, the listing
#define LAN_UDP 39519
#define LAN_TCP 39520
#define LAN_VERSION 2
#define LAN_PROBE 256
#define LAN_ANSWER (48 + XPL_INFO_SIZE)
#define LAN_WAIT_MS 900
#define LAN_ANSWERS 32
#define LAN_ANSWERS_IP 4
static struct { uint64_t id, srv_id; struct sockaddr_in a; } lan_found[XPL_MAX_HUBS];  // (the last search's LAN hubs;
static int lan_n;                                                                     // srv_id: the server's id of it)
static pthread_mutex_t lan_mu = PTHREAD_MUTEX_INITIALIZER;
static volatile int lan_searching;  // (searches running now: xpl_lan_wanted)
// (tests) XPL_LAN=0: no LAN hub and no LAN search, the hub server's path alone on one machine
static bool lan_off(void) {
    const char *e = getenv("XPL_LAN");
    return e && *e == '0';
}

static void lan_head(uint8_t *p, const char *magic) {
    uint16_t v = LAN_VERSION, lp = XPL_LINK_PROTO;
    memcpy(p, magic, 4);
    memcpy(p + 4, &v, 2);
    memcpy(p + 6, &lp, 2);
    memcpy(p + 8, g_room, 16);
}
static bool lan_head_ok(const uint8_t *p, const char *magic) {
    uint16_t v, lp;
    memcpy(&v, p + 4, 2);
    memcpy(&lp, p + 6, 2);
    return !memcmp(p, magic, 4) && v == LAN_VERSION && lp == XPL_LINK_PROTO && !memcmp(p + 8, g_room, 16);
}
static bool room_keyed(void) {  // (a matchmaking key is set: a LAN answer with this room knows it)
    for (int i = 0; i < 16; i++)
        if (g_room[i]) return true;
    return false;
}
// The probe to 255.255.255.255 (the default route's network), to each network's own broadcast address (beside a VPN's
// or a virtual machine's adapter 255.255.255.255 can leave by the wrong one; on a phone it can be mobile data) and to
// this machine (127.0.0.1: a host on the same PC whatever the networks)
static int lan_probe(xsock u, const uint8_t *probe) {
    struct sockaddr_in to;
    memset(&to, 0, sizeof to);
    to.sin_family = AF_INET;
    to.sin_port = htons(LAN_UDP);
    int sent = 0;
    to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    sent += sendto(u, (const char *)probe, LAN_PROBE, 0, (struct sockaddr *)&to, sizeof to) == LAN_PROBE;
    to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    sent += sendto(u, (const char *)probe, LAN_PROBE, 0, (struct sockaddr *)&to, sizeof to) == LAN_PROBE;
#ifdef _WIN32
    INTERFACE_INFO list[32];
    DWORD bytes = 0;
    if (WSAIoctl(u, SIO_GET_INTERFACE_LIST, NULL, 0, list, sizeof list, &bytes, NULL, NULL) != SOCKET_ERROR)
        for (DWORD i = 0; i < bytes / sizeof list[0]; i++) {
            const INTERFACE_INFO *f = &list[i];
            if (!(f->iiFlags & IFF_UP) || !(f->iiFlags & IFF_BROADCAST) || (f->iiFlags & IFF_LOOPBACK) ||
                f->iiAddress.Address.sa_family != AF_INET)
                continue;
            to.sin_addr.s_addr = f->iiAddress.AddressIn.sin_addr.s_addr | ~f->iiNetmask.AddressIn.sin_addr.s_addr;
            sent += sendto(u, (const char *)probe, LAN_PROBE, 0, (struct sockaddr *)&to, sizeof to) == LAN_PROBE;
        }
#else
    struct ifaddrs *all = NULL;
    if (!getifaddrs(&all)) {
        for (struct ifaddrs *i = all; i; i = i->ifa_next) {
            if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_BROADCAST) ||
                !(i->ifa_flags & IFF_UP) || !i->ifa_broadaddr)
                continue;
            to.sin_addr = ((struct sockaddr_in *)(void *)i->ifa_broadaddr)->sin_addr;
            sent += sendto(u, (const char *)probe, LAN_PROBE, 0, (struct sockaddr *)&to, sizeof to) == LAN_PROBE;
        }
        freeifaddrs(all);
    }
#endif
    return sent;
}
static xsock lan_search_open(void) {
    net_init();
    xsock u = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (u == XBAD) return XBAD;
    int one = 1;
    setsockopt(u, SOL_SOCKET, SO_BROADCAST, (const char *)&one, sizeof one);
    struct sockaddr_in me;
    memset(&me, 0, sizeof me);
    me.sin_family = AF_INET;
    if (bind(u, (struct sockaddr *)&me, sizeof me)) {  // (any port: the answers come back to it)
        xclose(u);
        return XBAD;
    }
    return u;
}
// The answers to the probe (sent at t0, again 300 ms later) until t0 + LAN_WAIT_MS, and at least 400 ms after this call
// when the server took longer (the answers wait in the socket meanwhile), as hubs after the k already in out (the
// server's are the first nsrv). Returns the new count.
static int lan_collect(xsock u, const uint8_t *probe, uint64_t nonce, uint64_t t0, XplHub *out, int k, int nsrv, int max) {
    static uint8_t a[LAN_ANSWER + 16];
    uint64_t until = t0 + LAN_WAIT_MS, again = t0 + 300, start = now_ms();
    if (start >= again) {  // (late: the second probe now, and time for its answers)
        lan_probe(u, probe);
        again = 0;
        if (until < start + 400) until = start + 400;
    }
    for (;;) {
        uint64_t now = now_ms();
        if (now >= until) break;
        if (again && now >= again) {  // (a second probe: a sleeping phone's Wi-Fi takes a broadcast late)
            lan_probe(u, probe);
            again = 0;
        }
        uint64_t to_ms = (again && again < until ? again : until) - now;
        if (wait_io(u, (int)to_ms, false) <= 0) continue;
        struct sockaddr_in from;
        socklen_t fl = sizeof from;
        int n = recvfrom(u, (char *)a, sizeof a, 0, (struct sockaddr *)&from, &fl);
        if (n != LAN_ANSWER || !lan_head_ok(a, "XPLA")) continue;
        if (!private_addr(&from)) {
            static bool said;
            if (!said) XLOG("[xplay] an answer from outside the local network (%s) passed over\n", inet_ntoa(from.sin_addr));
            said = true;
            continue;
        }
        uint16_t port;
        uint64_t id, echo;
        memcpy(&port, a + 24, 2);
        memcpy(&id, a + 28, 8);
        memcpy(&echo, a + 36, 8);
        XplListing l;
        if (!port || echo != nonce || !id || !xpl_listing_decode(a + 48, &l)) continue;
        int at = -1;
        for (int i = 0; i < k; i++)
            if (out[i].l.uid == l.uid) at = i;  // (the same host: on the server too, or a second answer)
        uint64_t srv_id = 0;
        if (at >= 0 && at < nsrv) {
            if (!room_keyed()) {  // (anyone on the LAN could claim a server's hub: only a matchmaking key proves it)
                continue;
            }
            srv_id = out[at].id;
        }
        pthread_mutex_lock(&lan_mu);
        bool known = false;
        for (int i = 0; i < lan_n; i++)
            if (lan_found[i].id == id) {
                known = true;  // (one host answers each probe it got: a network's address over this machine's loopback)
                if ((ntohl(lan_found[i].a.sin_addr.s_addr) >> 24) == 127 && (ntohl(from.sin_addr.s_addr) >> 24) != 127) {
                    lan_found[i].a = from;
                    lan_found[i].a.sin_port = htons(port);
                }
            }
        if (!known && lan_n < XPL_MAX_HUBS) {
            lan_found[lan_n].id = id;
            lan_found[lan_n].srv_id = srv_id;
            lan_found[lan_n].a = from;
            lan_found[lan_n].a.sin_port = htons(port);
            lan_n++;
        }
        pthread_mutex_unlock(&lan_mu);
        if (at < 0 && k < max) at = k++;
        if (at < 0) continue;
        if (out[at].id != id && !known)
            XLOG("[xplay] found on the local network: %s's hub at %s:%u\n", l.name, inet_ntoa(from.sin_addr), port);
        out[at].id = id, out[at].l = l;
    }
    return k;
}

int xpl_list(XplHub *out, int max) {
    static uint8_t buf[4 + XPL_MAX_HUBS * (8 + XPL_INFO_SIZE) + 64];
    // the LAN's probe first: its answers come while the server is asked
    pthread_mutex_lock(&lan_mu);
    lan_n = 0;
    pthread_mutex_unlock(&lan_mu);
    uint8_t probe[LAN_PROBE];
    memset(probe, 0, sizeof probe);
    lan_head(probe, "XPLQ");
    uint64_t nonce = (now_ms() * 0x9e3779b97f4a7c15ull ^ (uint64_t)(uintptr_t)probe * 0xbf58476d1ce4e5b9ull) | 1;
    memcpy(probe + 24, &nonce, 8);
    lan_searching++;
    xsock u = lan_off() ? XBAD : lan_search_open();
    uint64_t t0 = now_ms();
    if (u != XBAD) lan_probe(u, probe);
    int k = 0;
    bool server_ok = false;
    if (!g_server[0]) {
        g_srv_err = 0;  // (no hub server: the local network only)
    } else {
        xsock s = connect_server(2500);
        if (s == XBAD) {
            g_srv_err = -1;
            XLOG("[xplay] can't reach the hub server %s\n", g_server);
        } else {
            uint8_t h[HDR], type = 0;
            header(h);
            set_timeout(s, 3000);
            int n = frame_send(s, S_LIST, h, HDR, NULL, 0) ? frame_recv(s, &type, buf, sizeof buf) : -1;
            xclose(s);
            server_answer(n, type, buf, S_HUBS);
            if (n < 4 || type != S_HUBS) {
                XLOG("[xplay] the hub server gave no list (%d, type %u%s)\n", n, n >= 0 ? type : 0,
                     g_srv_err == XPL_ERR_VERSION ? ": it doesn't take the crossplay link" : "");
            } else {
                server_ok = true;
                uint32_t count;
                memcpy(&count, buf, 4);
                for (uint32_t i = 0; i < count && k < max && 4 + (i + 1) * (8 + XPL_INFO_SIZE) <= (uint32_t)n; i++) {
                    const uint8_t *e = buf + 4 + i * (8 + XPL_INFO_SIZE);
                    memcpy(&out[k].id, e, 8);
                    if (xpl_listing_decode(e + 8, &out[k].l)) k++;
                }
            }
        }
    }
    if (u != XBAD) {
        k = lan_collect(u, probe, nonce, t0, out, k, k, max);
        xclose(u);
    }
    lan_searching--;
    return k || server_ok || !g_server[0] ? k : -1;
}

// ---- the session
// A link (a player's, on the host; the host's, on a player) is an object of its own: its socket, an outbound queue and
// a writer thread that sends it, a reader thread that reads it. Whatever the game, a relay or the keepalive sends only
// goes into the queue (never waiting, never dropped in normal play); the writer does the waiting send. A link ends when
// its reader sees it close or go quiet, its writer can't send for SEND_TIMEOUT_MS, or its queue passes LINK_QUEUE bytes
// (a peer that stopped reading): it is marked, its station leaves, the others are told. Its lifetime is counted: the
// reader, the writer and the slot that holds it each own one reference (anyone else takes one under mu for as long as it
// uses it); only the last owner closes the socket, and only an owner shuts it down, so no descriptor is ever closed while
// one could still use it, and a link is known by its object, not by its descriptor's number.
#define LINK_QUEUE (1 << 20)
typedef struct QItem { struct QItem *next; uint32_t len; uint8_t data[]; } QItem;
// (what an item takes in memory, counted against LINK_QUEUE: the frame, the item, and the allocator's own share)
#define QITEM_COST(q) ((size_t)(q)->len + sizeof(QItem) + 32)
typedef struct Link {
    xsock s;
    int refs;                 // (atomic)
    pthread_mutex_t qmu;      // the queue (taken after mu, never the other way)
    pthread_cond_t qcv;
    QItem *head, *tail;
    size_t qbytes;
    bool dead, closing;       // dead: ended now; closing: what is queued is sent, then it ends (FULL, BYE)
    uint64_t sent_ms;         // (atomic) the last frame sent (the keepalive's PING after LINK_PING_MS of an empty queue)
    int station;              // (host) its station
} Link;

static Link *link_new(xsock s) {  // (one reference: the caller's, its reader)
    Link *l = calloc(1, sizeof *l);
    if (!l) return NULL;
    l->s = s, l->refs = 1, l->sent_ms = now_ms(), l->station = -1;
    pthread_mutex_init(&l->qmu, NULL);
    pthread_cond_init(&l->qcv, NULL);
    return l;
}
static void link_ref(Link *l) { __atomic_add_fetch(&l->refs, 1, __ATOMIC_ACQ_REL); }
static void link_unref(Link *l) {
    if (__atomic_sub_fetch(&l->refs, 1, __ATOMIC_ACQ_REL)) return;
    for (QItem *q = l->head, *n; q; q = n) n = q->next, free(q);
    pthread_mutex_destroy(&l->qmu);
    pthread_cond_destroy(&l->qcv);
    shutdown(l->s, 2);
    xclose(l->s);
    free(l);
}
// (an owner) the link ends now: its queue dropped, its writer stopped, the socket shut down (its reader wakes where the
// system wakes a read on that)
static void link_end(Link *l) {
    pthread_mutex_lock(&l->qmu);
    bool was = l->dead;
    l->dead = true;
    for (QItem *q = l->head, *n; q; q = n) n = q->next, free(q);
    l->head = l->tail = NULL, l->qbytes = 0;
    pthread_cond_broadcast(&l->qcv);
    pthread_mutex_unlock(&l->qmu);
    if (!was) shutdown(l->s, 2);
}
static void link_close_after(Link *l) {  // (an owner) what is queued goes, then the link ends
    pthread_mutex_lock(&l->qmu);
    l->closing = true;
    pthread_cond_broadcast(&l->qcv);
    pthread_mutex_unlock(&l->qmu);
}
// (an owner, leaving or starting again) what was still queued is dropped, a BYE alone goes, then the link ends: a
// session over isn't held by a backlog to a slow peer
static void link_bye(Link *l) {
    uint32_t size = 1;
    QItem *bye = malloc(sizeof *bye + 5);
    pthread_mutex_lock(&l->qmu);
    if (!l->dead && !l->closing) {
        for (QItem *q = l->head, *n; q; q = n) n = q->next, free(q);
        l->head = l->tail = NULL, l->qbytes = 0;
        if (bye) {
            bye->next = NULL, bye->len = 5;
            memcpy(bye->data, &size, 4);
            bye->data[4] = L_BYE;
            l->head = l->tail = bye, l->qbytes = QITEM_COST(bye), bye = NULL;
        }
    }
    l->closing = true;
    pthread_cond_broadcast(&l->qcv);
    pthread_mutex_unlock(&l->qmu);
    free(bye);
}
// A frame into the link's queue: 0 queued, 1 not (the link ended), 2 the queue is full (the peer stopped reading)
enum { Q_OK, Q_GONE, Q_FULL };
static int link_put(Link *l, uint8_t type, const void *a, uint32_t alen, const void *b, uint32_t blen) {
    uint32_t size = 1 + alen + blen;
    QItem *q = malloc(sizeof *q + 4 + size);
    if (!q) return Q_GONE;
    q->next = NULL, q->len = 4 + size;
    memcpy(q->data, &size, 4);
    q->data[4] = type;
    if (alen) memcpy(q->data + 5, a, alen);
    if (blen) memcpy(q->data + 5 + alen, b, blen);
    pthread_mutex_lock(&l->qmu);
    int r = l->dead || l->closing ? Q_GONE : l->qbytes + QITEM_COST(q) > LINK_QUEUE ? Q_FULL : Q_OK;
    if (r == Q_OK) {
        if (l->tail) l->tail->next = q;
        else l->head = q;
        l->tail = q, l->qbytes += QITEM_COST(q);
        pthread_cond_signal(&l->qcv);
    }
    pthread_mutex_unlock(&l->qmu);
    if (r != Q_OK) free(q);
    return r;
}

typedef struct {
    bool used;
    XplPeer p;
    Link *link;  // (host) the player's link; (player) the host's, at station 0; the slot owns a reference
} Slot;

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static int st = XPL_OFF, role;  // role 1 host, 2 player
static uint32_t gen;            // changes when a session ends: threads of an older one stop
static int me = -1;
static Slot slots[XPL_MAX_PEERS];
static XplPeer self;
static XplListing listing;
static bool relist_due;         // (host) the listing changed: the host thread sends it to the server
static xsock ctl = XBAD;        // (host) the hub's connection to the server (the host thread's: shut down to end it)
static uint64_t join_hub, join_srv;  // (player) the hub, and the server's id of a hub found on the LAN too
static int lan_port;            // (host) the LAN listener's TCP port, 0 none
static uint64_t lan_id;         // (host) the hub's id in the LAN's answers
static struct sockaddr_in join_addr;  // (player) a hub found on the LAN: the host's address
static bool join_lan;
// (host) connections without HELLO yet, from the LAN and through the server (each its own cap, so the LAN's can't keep
// the internet's out), the LAN's by address, and all the links' readers (on Windows a reader whose socket was shut down
// may wait for its deadline before it ends: it holds its place in links_live until then)
static int pending_lan, pending_srv, links_live;
static struct { uint32_t ip; int n; } pending_ip[MAX_PENDING];
static struct { int kind, station; } evq[EVQ];
static int ev_r, ev_w;
typedef struct { uint8_t from; uint16_t len; uint8_t data[XPL_MAX_DATA]; } Rx;
static Rx rxq[RXQ];
static int rx_r, rx_w;
typedef struct { uint8_t from; uint16_t len; uint8_t data[XPL_MAX_AUX]; } Aux;  // (1.2: the ports' own messages)
static Aux auxq[AUXQ];
static int ax_r, ax_w;

static void push_event(int kind, int station) {  // (mu held)
    if (ev_w - ev_r >= EVQ) ev_r++;
    evq[ev_w % EVQ].kind = kind, evq[ev_w % EVQ].station = station;
    ev_w++;
}
static void push_rx(int from, const uint8_t *d, uint32_t n) {  // (mu held)
    if (n > XPL_MAX_DATA) return;
    if (rx_w - rx_r >= RXQ) rx_r++;  // (full: the oldest dropped)
    Rx *r = &rxq[rx_w % RXQ];
    r->from = (uint8_t)from, r->len = (uint16_t)n;
    memcpy(r->data, d, n);
    rx_w++;
}
static void push_aux(int from, const uint8_t *d, uint32_t n) {  // (mu held)
    if (!n || n > XPL_MAX_AUX) return;
    if (ax_w - ax_r >= AUXQ) ax_r++;  // (full: the oldest dropped)
    Aux *a = &auxq[ax_w % AUXQ];
    a->from = (uint8_t)from, a->len = (uint16_t)n;
    memcpy(a->data, d, n);
    ax_w++;
}
static void put_peer(uint8_t *b, const XplPeer *p) {
    memset(b, 0, PEER_REC);
    b[0] = p->station, b[1] = p->game;
    memcpy(b + 4, &p->uid, 8);
    memcpy(b + 12, p->name, 63);
    memcpy(b + 76, p->nick, 63);
}
static void get_peer(const uint8_t *b, XplPeer *p) {
    memset(p, 0, sizeof *p);
    p->station = b[0], p->game = b[1];
    memcpy(&p->uid, b + 4, 8);
    memcpy(p->name, b + 12, 63);
    memcpy(p->nick, b + 76, 63);
}
static bool game_ok(int g) { return g == XPL_GAME_XX || g == XPL_GAME_GU; }

static void host_gone_locked(const char *how) {  // (player, mu held) everyone leaves, then the session ends
    XLOG("[xplay] the host's link %s\n", how);
    for (int i = 0; i < XPL_MAX_PEERS; i++)
        if (slots[i].used && i != me) {
            slots[i].used = false;
            push_event(XPL_EV_LEAVE, i);
        }
    push_event(XPL_EV_ENDED, -1);
    st = XPL_FAILED;
}
static void slot_put_locked(int sta, uint8_t type, const void *a, uint32_t alen, const void *b, uint32_t blen);
// (mu held; the caller owns a reference to l) A link that ended, or must: if it is still its slot's, its station leaves
// now and the others are told (once: the slot no longer holds it after)
static void link_gone_locked(Link *l, const char *why) {
    if (role == 1 && l->station > 0 && l->station < XPL_MAX_PEERS && slots[l->station].link == l) {
        int sta = l->station;
        slots[sta].link = NULL, slots[sta].used = false;
        push_event(XPL_EV_LEAVE, sta);
        relist_due = true;
        XLOG("[xplay] station %d left (%s)\n", sta, why);
        uint8_t b = (uint8_t)sta;
        for (int i = 1; i < XPL_MAX_PEERS; i++)
            if (slots[i].used && i != sta) slot_put_locked(i, L_LEAVE, &b, 1, NULL, 0);
        link_end(l);
        link_unref(l);  // (the slot's)
    } else if (role == 2 && slots[0].link == l) {
        slots[0].link = NULL;
        host_gone_locked(why);
        link_end(l);
        link_unref(l);
    }
}
// (mu held) A frame to a station's link; a full queue ends that link (its peer stopped reading)
static void slot_put_locked(int sta, uint8_t type, const void *a, uint32_t alen, const void *b, uint32_t blen) {
    Link *l = slots[sta].link;
    if (!l || link_put(l, type, a, alen, b, blen) != Q_FULL) return;
    link_ref(l);
    link_gone_locked(l, "too far behind");
    link_unref(l);
}
static void reset_locked(void) {
    for (int i = 0; i < XPL_MAX_PEERS; i++) {
        if (slots[i].link) {
            link_bye(slots[i].link);  // (what was queued dropped, a BYE alone; its writer ends it then)
            link_unref(slots[i].link);
            slots[i].link = NULL;
        }
        slots[i].used = false;
    }
    if (ctl != XBAD) {
        shutdown(ctl, 2);  // (the host thread closes it)
        ctl = XBAD;
    }
    me = -1;
    role = 0;
    lan_port = 0;  // (the LAN thread closes its sockets when it sees the generation change)
    join_lan = false;
    join_srv = 0;
    relist_due = false;
    gen++;
}
static int count_locked(void) {
    int n = 0;
    for (int i = 0; i < XPL_MAX_PEERS; i++) n += slots[i].used;
    return n;
}

// A link's writer: its queue, sent in order, a frame at a time (the waiting send, SEND_TIMEOUT_MS at most); a send that
// fails ends the link. Owns a reference
static void *writer_thread(void *arg) {
    Link *l = arg;
    for (;;) {
        pthread_mutex_lock(&l->qmu);
        while (!l->head && !l->dead && !l->closing) pthread_cond_wait(&l->qcv, &l->qmu);
        QItem *q = l->dead ? NULL : l->head;
        if (q) {
            l->head = q->next;
            if (!l->head) l->tail = NULL;
            l->qbytes -= QITEM_COST(q);
        }
        pthread_mutex_unlock(&l->qmu);
        if (!q) break;  // (ended, or closing with nothing left)
        bool ok = send_all(l->s, q->data, q->len);
        free(q);
        if (!ok) {
            link_end(l);
            pthread_mutex_lock(&mu);
            link_gone_locked(l, "it can't take what is sent");
            pthread_mutex_unlock(&mu);
            break;
        }
        __atomic_store_n(&l->sent_ms, now_ms(), __ATOMIC_RELEASE);
    }
    shutdown(l->s, 2);  // (its reader wakes where the system wakes a read on that; else at its deadline or the FIN)
    link_unref(l);
    return NULL;
}
static bool start_writer(Link *l) {
    link_ref(l);
    pthread_t th;
    if (!pthread_create(&th, NULL, writer_thread, l)) {
        pthread_detach(th);
        return true;
    }
    link_unref(l);
    return false;
}

// (host) a player's link: HELLO; then, at once and under mu, WELCOME first in its queue, the player in the hub's tables
// and JOIN in the others' queues (so a LEAVE of it always comes after its JOIN); then DATA / PING / BYE until it closes,
// goes quiet for LINK_DEAD_MS, ends, or the session ends
typedef struct { xsock s; uint32_t gen, ip; bool lan; } Attach;
static void pending_done_locked(const Attach *a) {
    if (!a->lan) {
        pending_srv--;
        return;
    }
    pending_lan--;
    for (int i = 0; i < MAX_PENDING; i++)
        if (pending_ip[i].n && pending_ip[i].ip == a->ip) {
            pending_ip[i].n--;
            break;
        }
}
static void *guest_thread(void *arg) {
    Attach a = *(Attach *)arg;
    free(arg);
    static __thread uint8_t buf[MAX_FRAME];
    uint8_t type = 0;
    set_timeout(a.s, HELLO_MS);
    int n = frame_recv(a.s, &type, buf, HELLO_SIZE + 64);
    bool hello = n >= HELLO_SIZE && type == L_HELLO && buf[1] == LINK_VERSION && game_ok(buf[0]) &&
                 !memcmp(buf + 4 + PEER_REC, g_room, 16);
    XplPeer p;
    memset(&p, 0, sizeof p);
    if (hello) {
        get_peer(buf + 4, &p);
        p.game = buf[0];
    }
    Link *l = hello ? link_new(a.s) : NULL;
    int sta = -1;
    pthread_mutex_lock(&mu);
    pending_done_locked(&a);
    if (l && a.gen == gen && role == 1)
        for (int i = 1; i < listing.max && i < XPL_MAX_PEERS; i++)
            if (!slots[i].used) { sta = i; break; }
    if (l && sta > 0) {
        uint8_t w[2 + XPL_MAX_PEERS * PEER_REC];
        int k = 0;
        p.station = (uint8_t)sta;
        for (int i = 0; i < XPL_MAX_PEERS; i++)
            if (slots[i].used) put_peer(w + 2 + k++ * PEER_REC, &slots[i].p);
        put_peer(w + 2 + k++ * PEER_REC, &p);
        w[0] = (uint8_t)sta, w[1] = (uint8_t)k;
        link_put(l, L_WELCOME, w, 2 + k * PEER_REC, NULL, 0);  // (first: nothing else is queued for it yet)
        l->station = sta;
        link_ref(l);  // (the slot's)
        slots[sta].link = l, slots[sta].used = true, slots[sta].p = p;
        uint8_t rec[PEER_REC];
        put_peer(rec, &p);
        for (int i = 1; i < XPL_MAX_PEERS; i++)
            if (slots[i].used && i != sta) slot_put_locked(i, L_JOIN, rec, PEER_REC, NULL, 0);
        push_event(XPL_EV_JOIN, sta);
        relist_due = true;
    } else if (l) {
        link_put(l, L_FULL, NULL, 0, NULL, 0);
        link_close_after(l);
    }
    pthread_mutex_unlock(&mu);
    if (!hello) {
        XLOG("[xplay] a player's link gave no hello of this version and key (%d, type %u)\n", n, n >= 0 ? type : 0);
        shutdown(a.s, 2);
        xclose(a.s);
    } else if (!l) {
        shutdown(a.s, 2);
        xclose(a.s);
    } else if (!start_writer(l)) {
        pthread_mutex_lock(&mu);
        link_gone_locked(l, "no thread for it");
        pthread_mutex_unlock(&mu);
        link_end(l);
        link_unref(l);
    } else if (sta <= 0) {
        link_unref(l);  // (the writer sends FULL, then ends it)
    } else {
        XLOG("[xplay] %s (%s, %s) joined as station %d\n", p.name, p.game == XPL_GAME_XX ? "XX" : "GU", p.nick, sta);
        set_timeout(a.s, LINK_DEAD_MS);
        const char *why = "it closed or went quiet";
        for (;;) {
            n = frame_recv(a.s, &type, buf, MAX_FRAME);
            if (n < 0 || type == L_BYE) {
                if (n >= 0) why = "it left";
                break;
            }
            if (type == L_AUX && n > 4 && n <= 4 + XPL_MAX_AUX) {  // (1.2) to the host's own port, on to every other station
                pthread_mutex_lock(&mu);
                bool live = slots[sta].link == l;
                if (live) {
                    buf[0] = (uint8_t)sta;
                    push_aux(sta, buf + 4, (uint32_t)n - 4);
                    for (int i = 1; i < XPL_MAX_PEERS; i++)
                        if (slots[i].used && i != sta) slot_put_locked(i, L_AUX, buf, (uint32_t)n, NULL, 0);
                }
                pthread_mutex_unlock(&mu);
                if (!live) break;
                continue;
            }
            if (type != L_DATA || n < 4) continue;  // (PING: only that the link lives; a frame of a later version: passed over)
            if (n > 4 + XPL_MAX_DATA) {  // (no batch of the engine's is bigger: a link that sends one ends)
                why = "it sent a batch too big";
                break;
            }
            int dst = buf[1];
            pthread_mutex_lock(&mu);
            bool live = slots[sta].link == l;
            if (live && dst == 0) push_rx(sta, buf + 4, (uint32_t)n - 4);
            if (live && dst > 0 && dst < XPL_MAX_PEERS && dst != sta && slots[dst].used) {
                buf[0] = (uint8_t)sta;
                slot_put_locked(dst, L_DATA, buf, (uint32_t)n, NULL, 0);
            }
            pthread_mutex_unlock(&mu);
            if (!live) break;
        }
        pthread_mutex_lock(&mu);
        link_gone_locked(l, why);
        pthread_mutex_unlock(&mu);
        link_end(l);
        link_unref(l);  // (the reader's)
    }
    pthread_mutex_lock(&mu);
    links_live--;
    pthread_mutex_unlock(&mu);
    return NULL;
}
// (host) A new link's thread, if there is room: MAX_PENDING connections without HELLO from the LAN (at most
// PENDING_PER_IP from one address) and as many through the server, MAX_LINKS in all; else the connection is closed at
// once (false). (mu not held)
static bool start_guest(xsock c, uint32_t g, bool lan, uint32_t ip) {
    pthread_mutex_lock(&mu);
    int slot_ip = -1, from_ip = 0;
    if (lan)
        for (int i = 0; i < MAX_PENDING; i++) {
            if (pending_ip[i].n && pending_ip[i].ip == ip) from_ip = pending_ip[i].n, slot_ip = i;
            else if (!pending_ip[i].n && slot_ip < 0) slot_ip = i;
        }
    bool room = g == gen && role == 1 && links_live < MAX_LINKS &&
                (lan ? pending_lan < MAX_PENDING && from_ip < PENDING_PER_IP && slot_ip >= 0 : pending_srv < MAX_PENDING);
    if (room) {
        links_live++;
        if (!lan) {
            pending_srv++;
        } else {
            pending_lan++;
            pending_ip[slot_ip].ip = ip, pending_ip[slot_ip].n++;
        }
    }
    pthread_mutex_unlock(&mu);
    Attach *at = room ? malloc(sizeof *at) : NULL;
    pthread_t th;
    if (at) {
        at->s = c, at->gen = g, at->lan = lan, at->ip = ip;
        if (!pthread_create(&th, NULL, guest_thread, at)) {
            pthread_detach(th);
            return true;
        }
        free(at);
    }
    if (room) {
        Attach none = {c, g, ip, lan};
        pthread_mutex_lock(&mu);
        pending_done_locked(&none);
        links_live--;
        pthread_mutex_unlock(&mu);
    } else {
        static uint64_t said;
        if (now_ms() - said > 10000) {
            said = now_ms();
            XLOG("[xplay] a connection refused: too many at once\n");
        }
    }
    shutdown(c, 2);
    xclose(c);
    return false;
}

// (host) The hub's listing on the server: its players' links come through it (spliced), and the listing goes again
// when it changes; until the session ends or the server's connection closes
static void *host_thread(void *arg) {
    uint32_t g = (uint32_t)(uintptr_t)arg;
    static __thread uint8_t buf[MAX_FRAME];
    uint8_t req[HDR + XPL_INFO_SIZE], type;
    xsock s = connect_server(3000);
    pthread_mutex_lock(&mu);
    if (g != gen) {
        pthread_mutex_unlock(&mu);
        if (s != XBAD) xclose(s);
        return NULL;
    }
    if (s == XBAD) {
        if (!lan_port) st = XPL_FAILED;  // (open on the LAN all the same)
        g_srv_err = -1;
        bool lan = lan_port != 0;
        pthread_mutex_unlock(&mu);
        XLOG("[xplay] can't reach the hub server %s to host%s\n", g_server, lan ? ": the hub is on the local network only" : "");
        return NULL;
    }
    header(req);
    xpl_listing_encode(&listing, req + HDR);
    pthread_mutex_unlock(&mu);
    set_timeout(s, 5000);
    type = 0;
    int n = frame_send(s, S_HOST, req, sizeof req, NULL, 0) ? frame_recv(s, &type, buf, MAX_FRAME) : -1;
    pthread_mutex_lock(&mu);
    server_answer(n, type, buf, S_HOSTED);
    if (n < 8 || type != S_HOSTED || g != gen) {
        bool lan = lan_port != 0;
        if (g == gen && !lan) st = XPL_FAILED;
        pthread_mutex_unlock(&mu);
        xclose(s);
        XLOG("[xplay] the hub server did not list the hub (%d%s)%s\n", n,
             g_srv_err == XPL_ERR_VERSION ? ": it doesn't take the crossplay link" : "",
             lan ? ": the hub is on the local network only" : "");
        return NULL;
    }
    uint64_t id;
    memcpy(&id, buf, 8);
    ctl = s;
    st = XPL_UP;
    pthread_mutex_unlock(&mu);
    XLOG("[xplay] hub listed on %s as %llx (link 0x%x)\n", g_server, (unsigned long long)id, XPL_LINK_PROTO);
    set_timeout(s, 5000);
    uint64_t pinged = now_ms();
    for (;;) {
        uint8_t info[XPL_INFO_SIZE];
        pthread_mutex_lock(&mu);
        bool live = g == gen, relist = live && relist_due, ping = live && now_ms() - pinged > 10000;
        if (relist) {
            relist_due = false;
            listing.count = (uint8_t)count_locked();
            xpl_listing_encode(&listing, info);
        }
        pthread_mutex_unlock(&mu);
        if (!live) break;
        if ((relist && !frame_send(s, S_UPDATE, info, XPL_INFO_SIZE, NULL, 0)) ||
            (ping && !frame_send(s, S_PING, NULL, 0, NULL, 0))) {
            XLOG("[xplay] the hub server's connection closed: the hub is not listed any more\n");
            break;
        }
        if (ping) pinged = now_ms();
        int k = wait_io(s, 1000, false);
        if (k == 0) continue;
        n = k > 0 ? frame_recv(s, &type, buf, MAX_FRAME) : -1;
        if (n < 0) {
            pthread_mutex_lock(&mu);
            live = g == gen;
            pthread_mutex_unlock(&mu);
            if (live) XLOG("[xplay] the hub server's connection closed: the hub is not listed any more\n");
            break;
        }
        if (type != S_INCOMING || n < 8) continue;
        uint8_t att[HDR + 8];
        header(att);
        memcpy(att + HDR, buf, 8);
        xsock a = connect_server(3000);
        if (a == XBAD) continue;
        set_timeout(a, 5000);
        uint8_t t2 = 0;
        uint8_t ans[64];
        int m = frame_send(a, S_ATTACH, att, sizeof att, NULL, 0) ? frame_recv(a, &t2, ans, sizeof ans) : -1;
        if (m < 12 || t2 != S_SPLICED) {
            xclose(a);
            continue;
        }
        start_guest(a, g, false, 0);
    }
    pthread_mutex_lock(&mu);
    if (ctl == s) ctl = XBAD;
    pthread_mutex_unlock(&mu);
    shutdown(s, 2);
    xclose(s);
    return NULL;
}

// (host) The hub on the LAN: its players' TCP connections (each one a link, as a splice gives the host) and the
// answers to the searches' probes (at most LAN_ANSWERS_IP a second to one address, LAN_ANSWERS to all), until the
// session ends (the generation changes)
typedef struct { xsock t, u; uint32_t gen; } LanHost;
static void *lan_thread(void *arg) {
    LanHost h = *(LanHost *)arg;
    free(arg);
    static __thread uint8_t a[LAN_PROBE + 16 > LAN_ANSWER ? LAN_PROBE + 16 : LAN_ANSWER];
    uint64_t window = 0, outside_said = 0;
    int answers = 0;
    struct { uint32_t ip; int n; } by_ip[16];
    memset(by_ip, 0, sizeof by_ip);
    for (;;) {
        pthread_mutex_lock(&mu);
        bool live = h.gen == gen;
        pthread_mutex_unlock(&mu);
        if (!live) break;
        bool rt = false, ru = false;
        if (wait_two(h.t, h.u, 500, &rt, &ru) <= 0) continue;
        if (rt) {
            struct sockaddr_in from;
            socklen_t fl = sizeof from;
            xsock c = accept(h.t, (struct sockaddr *)&from, &fl);
            if (c != XBAD) {
                if (!private_addr(&from)) {  // (only the local networks: a PC with a public address isn't open to all)
                    if (now_ms() - outside_said > 10000) {
                        outside_said = now_ms();
                        XLOG("[xplay] a connection from outside the local network (%s) refused\n", inet_ntoa(from.sin_addr));
                    }
                    xclose(c);
                } else {
                    nonblocking(c, false);
                    sock_setup(c);
                    char ip[32];
                    snprintf(ip, sizeof ip, "%s", inet_ntoa(from.sin_addr));
                    if (start_guest(c, h.gen, true, from.sin_addr.s_addr))
                        XLOG("[xplay] a player comes from the local network (%s)\n", ip);
                }
            }
        }
        if (ru) {
            struct sockaddr_in from;
            socklen_t fl = sizeof from;
            int n = recvfrom(h.u, (char *)a, LAN_PROBE + 16, 0, (struct sockaddr *)&from, &fl);
            if (n != LAN_PROBE || !lan_head_ok(a, "XPLQ")) continue;
            if (!private_addr(&from)) {
                if (now_ms() - outside_said > 10000) {
                    outside_said = now_ms();
                    XLOG("[xplay] a search from outside the local network (%s) not answered\n", inet_ntoa(from.sin_addr));
                }
                continue;
            }
            uint64_t t = now_ms();
            if (t - window >= 1000) window = t, answers = 0, memset(by_ip, 0, sizeof by_ip);
            int at = -1;
            for (int i = 0; i < 16 && at < 0; i++)
                if (by_ip[i].n && by_ip[i].ip == from.sin_addr.s_addr) at = i;
            for (int i = 0; i < 16 && at < 0; i++)
                if (!by_ip[i].n) at = i, by_ip[i].ip = from.sin_addr.s_addr;
            if (answers >= LAN_ANSWERS || at < 0 || by_ip[at].n >= LAN_ANSWERS_IP) continue;
            answers++, by_ip[at].n++;
            uint64_t nonce;
            memcpy(&nonce, a + 24, 8);
            pthread_mutex_lock(&mu);
            bool ok = h.gen == gen && lan_port;
            uint16_t port = (uint16_t)lan_port, zero = 0;
            listing.count = (uint8_t)count_locked();
            lan_head(a, "XPLA");
            memcpy(a + 24, &port, 2);
            memcpy(a + 26, &zero, 2);
            memcpy(a + 28, &lan_id, 8);
            memcpy(a + 36, &nonce, 8);
            memset(a + 44, 0, 4);
            xpl_listing_encode(&listing, a + 48);
            pthread_mutex_unlock(&mu);
            if (ok) sendto(h.u, (const char *)a, LAN_ANSWER, 0, (struct sockaddr *)&from, fl);
        }
    }
    xclose(h.t);
    if (h.u != XBAD) xclose(h.u);
    return NULL;
}
// (host) The LAN's listener (the first free TCP port of LAN_TCP..+7) and the probes' socket (LAN_UDP, shared by the
// hosts of one machine); the thread that serves them. False: no TCP port (no LAN hub); a probes' socket that can't be
// had only means no search finds it (logged). (mu held)
static bool lan_open_locked(void) {
    net_init();
    xsock t = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (t == XBAD) return false;
    struct sockaddr_in me;
    memset(&me, 0, sizeof me);
    me.sin_family = AF_INET;
    int port = 0;
    for (int p = LAN_TCP; p < LAN_TCP + 8 && !port; p++) {
        me.sin_port = htons((uint16_t)p);
        if (!bind(t, (struct sockaddr *)&me, sizeof me) && !listen(t, 8)) port = p;
    }
    if (!port) {
        xclose(t);
        XLOG("[xplay] no TCP port of %d-%d free for a hub on the local network\n", LAN_TCP, LAN_TCP + 7);
        return false;
    }
    xsock u = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (u != XBAD) {
        int one = 1;
        setsockopt(u, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
#ifdef SO_REUSEPORT
        setsockopt(u, SOL_SOCKET, SO_REUSEPORT, (const char *)&one, sizeof one);
#endif
        setsockopt(u, SOL_SOCKET, SO_BROADCAST, (const char *)&one, sizeof one);
        me.sin_port = htons(LAN_UDP);
        if (bind(u, (struct sockaddr *)&me, sizeof me)) {
            xclose(u);
            u = XBAD;
            XLOG("[xplay] UDP port %d is taken: searches on the local network won't find this hub\n", LAN_UDP);
        }
    }
    LanHost *h = malloc(sizeof *h);
    pthread_t th;
    if (!h) {
        xclose(t);
        if (u != XBAD) xclose(u);
        return false;
    }
    h->t = t, h->u = u, h->gen = gen;
    if (pthread_create(&th, NULL, lan_thread, h)) {
        xclose(t);
        if (u != XBAD) xclose(u);
        free(h);
        return false;
    }
    pthread_detach(th);
    lan_port = port;
    lan_id = (now_ms() * 0x9e3779b97f4a7c15ull ^ (uint64_t)(uintptr_t)h * 0xbf58476d1ce4e5b9ull ^ self.uid) | 1;
    XLOG("[xplay] hub open on the local network: TCP port %d, searches on UDP %d\n", port, LAN_UDP);
    return true;
}

// The session's keepalive: a PING into each link whose queue is empty and that sent nothing for LINK_PING_MS (the other
// end's read deadline is LINK_DEAD_MS), until the session ends
static void *keepalive_thread(void *arg) {
    uint32_t g = (uint32_t)(uintptr_t)arg;
    for (;;) {
        sleep_ms(1000);
        pthread_mutex_lock(&mu);
        if (g != gen) {
            pthread_mutex_unlock(&mu);
            break;
        }
        uint64_t t = now_ms();
        for (int i = 0; i < XPL_MAX_PEERS; i++) {
            Link *l = slots[i].link;
            if (!l) continue;
            pthread_mutex_lock(&l->qmu);
            bool idle = !l->head && t - __atomic_load_n(&l->sent_ms, __ATOMIC_ACQUIRE) >= LINK_PING_MS;
            pthread_mutex_unlock(&l->qmu);
            if (idle) slot_put_locked(i, L_PING, NULL, 0, NULL, 0);
        }
        pthread_mutex_unlock(&mu);
    }
    return NULL;
}
static void start_keepalive_locked(void) {
    pthread_t th;
    if (!pthread_create(&th, NULL, keepalive_thread, (void *)(uintptr_t)gen)) pthread_detach(th);
}

static void *join_thread(void *arg) {
    uint32_t g = (uint32_t)(uintptr_t)arg;
    static __thread uint8_t buf[MAX_FRAME];
    uint8_t req[HDR + 8], type;
    pthread_mutex_lock(&mu);
    bool lan = join_lan;
    struct sockaddr_in where = join_addr;
    uint64_t hub = join_hub, srv = join_srv;
    pthread_mutex_unlock(&mu);
    xsock s = lan ? connect_addr(&where, 3000) : connect_server(3000);
    if (s == XBAD && lan) {
        XLOG("[xplay] can't reach the hub's host at %s:%u on the local network%s\n", inet_ntoa(where.sin_addr),
             ntohs(where.sin_port), srv && g_server[0] ? ": through the hub server instead" : "");
        if (srv && g_server[0]) {  // (the LAN passes the search's broadcast but not the connection: the server's way)
            lan = false, hub = srv;
            s = connect_server(3000);
        }
    } else if (s == XBAD) {
        XLOG("[xplay] can't reach the hub server %s to join\n", g_server);
    }
    if (s == XBAD) {
        pthread_mutex_lock(&mu);
        if (g == gen) st = XPL_FAILED;
        pthread_mutex_unlock(&mu);
        return NULL;
    }
    pthread_mutex_lock(&mu);
    XplPeer mine = self;
    pthread_mutex_unlock(&mu);
    int n;
    if (!lan) {  // (through the server: the splice first; on the LAN the connection is the link at once)
        header(req);
        memcpy(req + HDR, &hub, 8);
        set_timeout(s, 12000);
        type = 0;
        n = frame_send(s, S_JOIN, req, sizeof req, NULL, 0) ? frame_recv(s, &type, buf, MAX_FRAME) : -1;
        server_answer(n, type, buf, S_SPLICED);
        if (n < 12 || type != S_SPLICED) {
            xclose(s);
            pthread_mutex_lock(&mu);
            if (g == gen) st = XPL_FAILED;
            pthread_mutex_unlock(&mu);
            XLOG("[xplay] joining through the hub server failed (%d, type %u)\n", n, n >= 0 ? type : 0);
            return NULL;
        }
    }
    uint8_t hello[HELLO_SIZE];
    hello[0] = mine.game, hello[1] = LINK_VERSION, hello[2] = hello[3] = 0;
    put_peer(hello + 4, &mine);
    memcpy(hello + 4 + PEER_REC, g_room, 16);
    type = 0;
    n = frame_send(s, L_HELLO, hello, sizeof hello, NULL, 0) ? 0 : -1;
    // WELCOME (or FULL) first: anything else before it is passed over, within the HELLO's time
    for (uint64_t end = now_ms() + 12000; n >= 0;) {
        int left = (int)(end - now_ms());
        if (left <= 0) {
            n = -1;
            break;
        }
        set_timeout(s, left);
        n = frame_recv(s, &type, buf, MAX_FRAME);
        if (n >= 0 && (type == L_WELCOME || type == L_FULL)) break;
    }
    // (the stations are the host's word: mine one of the players', the others' within the tables)
    bool welcome = n >= 2 && type == L_WELCOME && buf[0] >= 1 && buf[0] < XPL_MAX_PEERS && buf[1] <= XPL_MAX_PEERS;
    Link *l = welcome ? link_new(s) : NULL;
    pthread_mutex_lock(&mu);
    if (g != gen || !l || !start_writer(l)) {
        if (g == gen) st = XPL_FAILED;
        pthread_mutex_unlock(&mu);
        if (l) {
            link_end(l);
            link_unref(l);
        } else {
            xclose(s);
        }
        XLOG("[xplay] the host did not welcome us (%d, type %u%s)\n", n, n >= 0 ? type : 0,
             n >= 0 && type == L_FULL ? ": the hub is full" : "");
        return NULL;
    }
    me = buf[0];
    int k = buf[1];
    push_event(XPL_EV_JOIN, me);  // (as the library does: myself first, then the others)
    for (int i = 0; i < k && 2 + (i + 1) * PEER_REC <= n; i++) {
        XplPeer p;
        get_peer(buf + 2 + i * PEER_REC, &p);
        if (p.station >= XPL_MAX_PEERS || !game_ok(p.game)) continue;
        slots[p.station].used = true;
        slots[p.station].p = p;
        if (p.station != me) push_event(XPL_EV_JOIN, p.station);
    }
    slots[me].used = true;
    l->station = 0;
    link_ref(l);  // (the slot's: the host's link, all data goes through it)
    slots[0].link = l;
    st = XPL_UP;
    pthread_mutex_unlock(&mu);
    XLOG("[xplay] joined hub %llx as station %d (%d in it)%s\n", (unsigned long long)hub, me, k,
         lan ? ", on the local network" : "");
    set_timeout(s, LINK_DEAD_MS);
    const char *why = "closed or went quiet";
    for (;;) {
        n = frame_recv(s, &type, buf, MAX_FRAME);
        if (n < 0 || type == L_BYE) {
            if (n >= 0) why = "closed";
            break;
        }
        pthread_mutex_lock(&mu);
        if (slots[0].link != l) {
            pthread_mutex_unlock(&mu);
            break;
        }
        if (type == L_DATA && n >= 4) {
            int from = buf[0];  // (only a station of the hub's, not mine)
            if (from < XPL_MAX_PEERS && from != me && slots[from].used) push_rx(from, buf + 4, (uint32_t)n - 4);
        } else if (type == L_JOIN && n >= PEER_REC) {
            XplPeer p;
            get_peer(buf, &p);
            if (p.station >= 1 && p.station < XPL_MAX_PEERS && p.station != me && game_ok(p.game)) {
                slots[p.station].used = true, slots[p.station].p = p;
                push_event(XPL_EV_JOIN, p.station);
            }
        } else if (type == L_LEAVE && n >= 1 && buf[0] >= 1 && buf[0] < XPL_MAX_PEERS && buf[0] != me && slots[buf[0]].used) {
            slots[buf[0]].used = false;
            push_event(XPL_EV_LEAVE, buf[0]);
        } else if (type == L_AUX && n > 4 && n <= 4 + XPL_MAX_AUX) {  // (1.2: a port's message, the host's or one it passes on)
            int from = buf[0];
            if (from < XPL_MAX_PEERS && from != me && slots[from].used) push_aux(from, buf + 4, (uint32_t)n - 4);
        }
        pthread_mutex_unlock(&mu);
    }
    pthread_mutex_lock(&mu);
    link_gone_locked(l, why);  // (the host is gone: everyone leaves, then the session ends; once)
    pthread_mutex_unlock(&mu);
    link_end(l);
    link_unref(l);  // (the reader's)
    return NULL;
}

bool xpl_host(const XplListing *l, const XplPeer *mine) {
    pthread_mutex_lock(&mu);
    reset_locked();
    listing = *l;
    if (!listing.max || listing.max > XPL_MAX_PEERS) listing.max = 4;
    listing.count = 1;
    self = *mine;
    self.station = 0;
    me = 0, role = 1;
    slots[0].used = true, slots[0].p = self;
    ev_r = ev_w = rx_r = rx_w = ax_r = ax_w = 0;
    push_event(XPL_EV_JOIN, 0);
    st = XPL_CONNECTING;
    if (!lan_off() && lan_open_locked()) st = XPL_UP;  // (the hub is up on the LAN at once; the server's listing follows)
    bool ok = true;
    if (g_server[0]) {
        pthread_t th;
        ok = !pthread_create(&th, NULL, host_thread, (void *)(uintptr_t)gen);
        if (ok) pthread_detach(th);
        else if (st != XPL_UP) st = XPL_FAILED;
    } else if (st != XPL_UP) {
        st = XPL_FAILED;
        ok = false;
    }
    start_keepalive_locked();
    pthread_mutex_unlock(&mu);
    return ok;
}
bool xpl_join(uint64_t hub, const XplPeer *mine) {
    pthread_mutex_lock(&mu);
    reset_locked();
    self = *mine;
    join_hub = hub;
    pthread_mutex_lock(&lan_mu);
    for (int i = 0; i < lan_n; i++)
        if (lan_found[i].id == hub) {  // (found on the LAN: straight to it; the server's id to fall back on)
            join_lan = true, join_addr = lan_found[i].a, join_srv = lan_found[i].srv_id;
        }
    pthread_mutex_unlock(&lan_mu);
    role = 2;
    ev_r = ev_w = rx_r = rx_w = ax_r = ax_w = 0;
    st = XPL_CONNECTING;
    pthread_t th;
    bool ok = !pthread_create(&th, NULL, join_thread, (void *)(uintptr_t)gen);
    if (ok) pthread_detach(th);
    else st = XPL_FAILED;
    start_keepalive_locked();
    pthread_mutex_unlock(&mu);
    return ok;
}
void xpl_update(const XplListing *l) {
    pthread_mutex_lock(&mu);
    if (role == 1) {
        uint8_t keep = listing.count;
        listing = *l;
        listing.count = keep;
        relist_due = true;
    }
    pthread_mutex_unlock(&mu);
}
void xpl_leave(void) {
    // the session ends at once: each link drops what was queued, sends a BYE alone and ends (reset_locked)
    pthread_mutex_lock(&mu);
    bool was = role != 0;
    for (int i = 0; i < XPL_MAX_PEERS; i++)
    reset_locked();
    ev_r = ev_w = rx_r = rx_w = ax_r = ax_w = 0;
    st = XPL_OFF;
    pthread_mutex_unlock(&mu);
    if (was) XLOG("[xplay] left the hub\n");
}
int xpl_state(void) { return st; }
bool xpl_lan_wanted(void) { return lan_port != 0 || lan_searching > 0; }
int xpl_station(void) { return me; }
int xpl_peers(XplPeer *out, int max) {
    pthread_mutex_lock(&mu);
    int k = 0;
    for (int i = 0; i < XPL_MAX_PEERS && k < max; i++)
        if (slots[i].used) out[k++] = slots[i].p;
    pthread_mutex_unlock(&mu);
    return k;
}
bool xpl_peer(int station, XplPeer *out) {
    if (station < 0 || station >= XPL_MAX_PEERS) return false;
    pthread_mutex_lock(&mu);
    bool ok = slots[station].used;
    if (ok) *out = slots[station].p;
    pthread_mutex_unlock(&mu);
    return ok;
}
bool xpl_event(int *kind, int *station) {
    pthread_mutex_lock(&mu);
    bool ok = ev_r < ev_w;
    if (ok) *kind = evq[ev_r % EVQ].kind, *station = evq[ev_r % EVQ].station, ev_r++;
    pthread_mutex_unlock(&mu);
    return ok;
}
// (the game's thread: only into the link's queue, never waiting)
bool xpl_send(int to, const void *data, uint32_t len) {
    if (len > XPL_MAX_DATA || to < 0 || to >= XPL_MAX_PEERS) return false;
    uint8_t h[4] = {0, (uint8_t)to, 0, 0};
    pthread_mutex_lock(&mu);
    h[0] = (uint8_t)me;
    int sta = role == 1 && to != 0 && slots[to].used ? to : role == 2 && st == XPL_UP ? 0 : -1;
    Link *l = sta >= 0 ? slots[sta].link : NULL;
    int r = l ? link_put(l, L_DATA, h, 4, data, len) : Q_GONE;
    if (r == Q_FULL) {  // (the peer stopped reading: its link ends, the others are told)
        link_ref(l);
        link_gone_locked(l, "too far behind");
        link_unref(l);
    }
    bool ok = r == Q_OK;
    pthread_mutex_unlock(&mu);
    return ok;
}
// (1.2) the ports' own messages: a player's to the host, which passes them on; the host's to every player
bool xpl_send_aux(const void *data, uint32_t len) {
    if (!len || len > XPL_MAX_AUX) return false;
    uint8_t h[4] = {0, 0, 0, 0};
    bool ok = false;
    pthread_mutex_lock(&mu);
    if (st == XPL_UP && me >= 0) {
        h[0] = (uint8_t)me;
        if (role == 2) {
            Link *l = slots[0].link;
            int r = l ? link_put(l, L_AUX, h, 4, data, len) : Q_GONE;
            if (r == Q_FULL) {  // (the host stopped reading: as xpl_send)
                link_ref(l);
                link_gone_locked(l, "too far behind");
                link_unref(l);
            }
            ok = r == Q_OK;
        } else if (role == 1) {
            for (int i = 1; i < XPL_MAX_PEERS; i++)
                if (slots[i].used) slot_put_locked(i, L_AUX, h, 4, data, len);
            ok = true;
        }
    }
    pthread_mutex_unlock(&mu);
    return ok;
}
int xpl_recv_aux(int *from, void *buf, uint32_t cap) {
    pthread_mutex_lock(&mu);
    int n = -1;
    if (ax_r < ax_w) {
        Aux *a = &auxq[ax_r % AUXQ];
        n = a->len <= cap ? a->len : (int)cap;
        memcpy(buf, a->data, (size_t)n);
        *from = a->from;
        ax_r++;
    }
    pthread_mutex_unlock(&mu);
    return n;
}
int xpl_recv(int *from, void *buf, uint32_t cap) {
    pthread_mutex_lock(&mu);
    int n = -1;
    if (rx_r < rx_w) {
        Rx *r = &rxq[rx_r % RXQ];
        n = r->len <= cap ? r->len : (int)cap;
        memcpy(buf, r->data, (size_t)n);
        *from = r->from;
        rx_r++;
    }
    pthread_mutex_unlock(&mu);
    return n;
}
