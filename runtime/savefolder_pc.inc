// 1.2: a desktop's Save folder and its start (included by runtime/savefolder.c, after its own helpers). Android's
// SaveFolderActivity, its start gate and SaveFolder.java, with the same rules and texts:
//   - the menu's Save folder (savefolder_pc_menu, on a thread of its own: the questions are the system's message boxes):
//     Use khorne-ports (sync), Choose folder, Sync between devices, Back to the game's own folder. A change waits in
//     save_folder_pending.txt and the game restarts (savefolder_apply_pending copies, checks and backs up first).
//   - khorne-ports: one folder for every port's saves, <base>/khorne-ports/MHGU here (system and system_backup, flat),
//     which the player's sync app carries between their PCs and phones. %APPDATA%\khorne-ports.txt names the
//     khorne-ports folder the ports of this PC use (KHORNE_PORTS_REGISTRY: a test's file); the sync apps' folders are
//     offered first: Google Drive for desktop's My Drive (Mi unidad), OneDrive, Dropbox (KHORNE_PORTS_CLOUDS=
//     <label>=<folder>;...: a test's).
//   - the start (savefolder_init): the card when another port made khorne-ports (khorne_offer.txt: answer=no|never,
//     ports=: asked once, whatever the answer; khorne_lift.txt too), another device's in-use mark asked about,
//     the sync app's copies told (sync_copies_seen.txt: once each, never deleted), the save updated from another device
//     (save_folder_seen.txt: the save as this PC last left it, written at a clean exit and every 5 minutes; a short
//     notice over the game).
// Tests: MHGU_TEST_ANSWER=<n>[;<m>...] answers the questions in turn, unshown; MHGU_TEST_PICK=<folder> the folder
// dialog.
#ifndef __ANDROID__
#include "app_actions.h"  // (ui_request_action: the restart)
#define KP "khorne-ports"
#define KP_PORT "MHGU"
static const char *const kp_ports[] = {"MHGU", "MHXX", "MH4U", "MH3U", "NFSC"};
static const char kp_readme_en[] =
    "khorne-ports: the saves of the KHORNE Native Ports (MHGU, MHXX, MH4U, MH3U, NFSC), a folder for each game.\r\n\r\n"
    "To carry them between your devices, sync this whole folder with the app you like:\r\n"
    "- PC: Google Drive for desktop. Keep khorne-ports in My Drive (G:\\My Drive\\khorne-ports) and make it\r\n"
    "  \"Available offline\" (right click in File Explorer).\r\n"
    "- Android: a folder sync app (for example Autosync for Google Drive, or FolderSync) syncing\r\n"
    "  /sdcard/khorne-ports both ways with the same folder of your cloud.\r\n\r\n"
    "Rules:\r\n"
    "- Play on one device at a time.\r\n"
    "- Before you open a game on another device, wait until the sync app has uploaded the save.\r\n"
    "- A copy the sync app leaves (\"system (1)\", \"... conflicted copy ...\") is shown at the game's start; nothing is\r\n"
    "  deleted.\r\n\r\n"
    "Each game copies your save here before it uses this folder, and keeps the save it replaces in its own\r\n"
    "save_backups. The games ask for no account and upload nothing: the sync app you choose does that.\r\n";
static const char kp_readme_es[] =
    "khorne-ports: las partidas de los KHORNE Native Ports (MHGU, MHXX, MH4U, MH3U, NFSC), una carpeta por juego.\r\n\r\n"
    "Para llevarlas entre tus dispositivos, sincroniza esta carpeta entera con la app que prefieras:\r\n"
    "- PC: Google Drive para PC. Deja khorne-ports en Mi unidad (G:\\Mi unidad\\khorne-ports) y márcala\r\n"
    "  \"Disponible sin conexión\" (clic derecho en el Explorador de archivos).\r\n"
    "- Android: una app de sincronización de carpetas (por ejemplo Autosync for Google Drive o FolderSync)\r\n"
    "  con /sdcard/khorne-ports en los dos sentidos, con la misma carpeta de tu nube.\r\n\r\n"
    "Reglas:\r\n"
    "- Juega en un dispositivo a la vez.\r\n"
    "- Antes de abrir un juego en otro dispositivo, espera a que la app de sincronización haya subido la partida.\r\n"
    "- Si la app de sincronización deja una copia (\"system (1)\", \"... conflicted copy ...\"), el juego lo avisa al\r\n"
    "  empezar; no se borra nada.\r\n\r\n"
    "Cada juego copia tu partida aquí antes de usar esta carpeta, y guarda la que reemplaza en sus propios\r\n"
    "save_backups. Los juegos no piden cuentas ni suben nada: eso lo hace la app de sincronización que elijas.\r\n";

#define L(en, es_) (es() ? (es_) : (en))
#define PATHMAX 1100

static void test_env_set(const char *name, const char *value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value) setenv(name, value, 1);
    else unsetenv(name);
#endif
}

// ---- small things in UTF-8 (SDL's file functions take it on every system)
static bool u_type(const char *utf8, SDL_PathType type) {
    SDL_PathInfo i;
    return SDL_GetPathInfo(utf8, &i) && i.type == type;
}
static uint64_t u_size(const char *utf8) {
    SDL_PathInfo i;
    return SDL_GetPathInfo(utf8, &i) && i.type == SDL_PATHTYPE_FILE ? i.size : 0;
}
static bool u_write(const char *utf8, const char *text) { return SDL_SaveFile(utf8, text, strlen(text)); }
static void u_join(char *out, size_t size, const char *dir, const char *name) { join(out, size, dir, name); }
static const char *u_name(const char *p) {
    const char *a = strrchr(p, '/'), *b = strrchr(p, '\\');
    const char *s = a > b ? a : b;
    return s ? s + 1 : p;
}
static void u_parent(const char *p, char *out, size_t size) {
    snprintf(out, size, "%s", p);
    char *a = strrchr(out, '/'), *b = strrchr(out, '\\');
    char *s = a > b ? a : b;
    if (s) *s = 0;
}
// A variable of the process, UTF-8
static bool u_env(const char *name, char *out, size_t size) {
#ifdef _WIN32
    wchar_t wname[64], v[1024];
    MultiByteToWideChar(CP_UTF8, 0, name, -1, wname, 64);
    DWORD n = GetEnvironmentVariableW(wname, v, 1024);
    if (n == 0 || n >= 1024) return false;
    return WideCharToMultiByte(CP_UTF8, 0, v, -1, out, (int)size, NULL, NULL) > 0 && out[0];
#else
    const char *v = getenv(name);
    if (!v || !*v) return false;
    snprintf(out, size, "%s", v);
    return true;
#endif
}

// ---- a question: the system's message box (Windows' task dialog where it can be had: its buttons as wide as their words)
#ifdef _WIN32
#include <commctrl.h>
typedef HRESULT(WINAPI *TaskDialogFn)(const TASKDIALOGCONFIG *, int *, int *, BOOL *);
static int task_dialog(const char *title, const char *text, const char *const *buttons, int n) {
    static TaskDialogFn fn;
    static bool looked;
    if (!looked) {
        looked = true;
        HMODULE m = LoadLibraryW(L"comctl32.dll");
        fn = m ? (TaskDialogFn)(void *)GetProcAddress(m, "TaskDialogIndirect") : NULL;
    }
    if (!fn || n > 8) return -2;
    wchar_t wt[256], wx[4096], wb[8][300];
    TASKDIALOG_BUTTON b[8];
    MultiByteToWideChar(CP_UTF8, 0, title, -1, wt, 256);
    MultiByteToWideChar(CP_UTF8, 0, text, -1, wx, 4096);
    for (int i = 0; i < n; i++) {
        MultiByteToWideChar(CP_UTF8, 0, buttons[i], -1, wb[i], 300);
        b[i].nButtonID = 100 + i;
        b[i].pszButtonText = wb[i];
    }
    TASKDIALOGCONFIG c;
    memset(&c, 0, sizeof c);
    c.cbSize = sizeof c;
    SDL_Window *w = ui_window();
    if (w) c.hwndParent = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(w), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    c.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | (c.hwndParent ? TDF_POSITION_RELATIVE_TO_WINDOW : 0);
    c.pszWindowTitle = L"MHGU";
    c.pszMainInstruction = wt;
    c.pszContent = wx;
    c.pButtons = b;
    c.cButtons = (UINT)n;
    c.nDefaultButton = 100;
    int pressed = 0;
    if (FAILED(fn(&c, &pressed, NULL, NULL))) return -2;
    return pressed >= 100 && pressed < 100 + n ? pressed - 100 : n - 1;  // (Esc: the last one)
}
#endif
static int sf_ask(const char *title, const char *text, const char *const *buttons, int n) {
    LOG("[save folder] asked: %s: %s\n", title, text);
    char forced[256];
    if (u_env("MHGU_TEST_ANSWER", forced, sizeof forced)) {
        int a = atoi(forced);
        char *semi = strchr(forced, ';');
        if (semi) test_env_set("MHGU_TEST_ANSWER", semi + 1);
        LOG("[save folder] answered by MHGU_TEST_ANSWER: %d\n", a);
        return a < n ? a : n - 1;
    }
    int hit = -2;
#ifdef _WIN32
    hit = task_dialog(title, text, buttons, n);
#endif
    if (hit == -2) {
        SDL_MessageBoxButtonData b[8];
        if (n > 8) n = 8;
        for (int i = 0; i < n; i++) {
            b[i].flags = (i == 0 ? SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT : 0) | (i == n - 1 ? SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT : 0);
            b[i].buttonID = i;
            b[i].text = buttons[i];
        }
        SDL_MessageBoxData m = {SDL_MESSAGEBOX_INFORMATION | SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT, ui_window(), title, text, n, b, NULL};
        if (!SDL_ShowMessageBox(&m, &hit)) hit = -1;
    }
    LOG("[save folder] answer: %d\n", hit);
    return hit;
}

// ---- a save folder's save, and its line ("KHORNE · saved 2026-12-12 18:30 · 9.8 MB")
typedef struct {
    int valid;
    char names[200];
    int64_t time;
    uint64_t size;
} SaveDesc;
static SaveDesc describe_utf8(const char *utf8) {
    SaveDesc d;
    memset(&d, 0, sizeof d);
    char native[PATHMAX], f[PATHMAX];
    native_path(utf8, native, sizeof native);
    d.valid = savefolder_describe(native, d.names, sizeof d.names, &d.time);
    if (d.valid) {
        u_join(f, sizeof f, utf8, "system");
        d.size = u_size(f);
        u_join(f, sizeof f, utf8, "system_backup");
        d.size += u_size(f);
    }
    return d;
}
static void save_line(const SaveDesc *d, char *out, size_t size) {
    if (!d->valid) {
        snprintf(out, size, "%s", L("no save", "sin partida"));
        return;
    }
    char when[32] = "?";
    time_t t = (time_t)d->time;
    struct tm tm;
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    strftime(when, sizeof when, "%Y-%m-%d %H:%M", &tm);
    snprintf(out, size, "%s%s%s · %.1f MB", d->names[0] ? d->names : L("a save", "una partida"), L(" · saved ", " · guardada el "), when,
             d->size / 1048576.0);
}

// ---- 1.2: a file's CRC-32, the copy checked, and the save's fingerprint
static uint32_t crc32_file(const char *path, uint64_t *size) {
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t n = 0; n < 256; n++) {
            uint32_t c = n;
            for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[n] = c;
        }
    uint32_t c = 0xFFFFFFFFu;
    uint64_t total = 0;
    FILE *f = fopen(path, "rb");
    if (f) {
        static unsigned char buf[1 << 16];
        for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) {
            total += n;
            for (size_t i = 0; i < n; i++) c = table[(c ^ buf[i]) & 0xFF] ^ (c >> 8);
        }
        fclose(f);
    }
    if (size) *size = total;
    return c ^ 0xFFFFFFFFu;
}
// The save in a folder (native) as one number: system and system_backup, their sizes and contents; "" none
static void fingerprint(const char *native, char *out, size_t size) {
    uint64_t h = 1469598103934665603ull;
    bool any = false;
    static const char *const files[] = {"system", "system_backup"};
    for (int i = 0; i < 2; i++) {
        char p[PATHMAX];
        join(p, sizeof p, native, files[i]);
        if (access(p, F_OK)) continue;
        uint64_t n = 0;
        uint64_t v = ((uint64_t)crc32_file(p, &n) << 32) ^ n ^ (uint64_t)i;
        for (int s = 0; s < 64; s += 8) h = (h ^ ((v >> s) & 0xFF)) * 1099511628211ull;
        any = true;
    }
    if (any) snprintf(out, size, "%016llx", (unsigned long long)h);
    else out[0] = 0;
}

static void fingerprint_utf8(const char *utf8, char *out, size_t size) {
    char native[PATHMAX];
    native_path(utf8, native, sizeof native);
    fingerprint(native, out, size);
}

// ---- khorne-ports
// (1.2) A test's run (a home of its own, MHGU_HOME, or any MHGU_TEST_ variable) never sees the player's khorne-ports: two
// PC test runs of 1.2 found %APPDATA%\khorne-ports.txt, their scripted keys took the start's card, and the player's
// synced save was used. There khorne-ports is off (no registry, no sync app's folder, so no card) unless the test
// names its own (KHORNE_PORTS_REGISTRY, KHORNE_PORTS_CLOUDS)
static bool kp_test_run(void) {
    static int known = -1;  // (once: a test's MHGU_TEST_ANSWER is used up as it answers)
    if (known >= 0) return known != 0;
    char v[PATHMAX];  // (u_env gives nothing when the value is longer than its buffer)
    bool test = u_env("MHGU_HOME", v, sizeof v);
#ifdef _WIN32
    wchar_t *env = test ? NULL : GetEnvironmentStringsW();
    for (const wchar_t *e = env; env && *e; e += wcslen(e) + 1)
        if (!_wcsnicmp(e, L"MHGU_TEST_", 10)) {
            test = true;
            break;
        }
    if (env) FreeEnvironmentStringsW(env);
#else
    extern char **environ;
    for (char **e = environ; e && *e && !test; e++) test = !strncmp(*e, "MHGU_TEST_", 10);
#endif
    known = test;
    return test;
}
static bool kp_registry(char *out, size_t size) {
    if (u_env("KHORNE_PORTS_REGISTRY", out, size)) return true;
    char base[PATHMAX];
    if (kp_test_run()) return false;  // (a test without its own: none, khorne-ports off)
#ifdef _WIN32
    if (!u_env("APPDATA", base, sizeof base)) return false;
#else
    if (!u_env("HOME", base, sizeof base)) return false;
    strncat(base, "/.config", sizeof base - strlen(base) - 1);
#endif
    u_join(out, size, base, "khorne-ports.txt");
    return true;
}
static bool kp_uses(void) {
    char parent[PATHMAX];
    u_parent(g_chosen_utf8, parent, sizeof parent);
    return g_chosen_utf8[0] && !SDL_strcasecmp(u_name(g_chosen_utf8), KP_PORT) && !SDL_strcasecmp(u_name(parent), KP);
}
typedef struct {
    char label[40], path[PATHMAX];
} Place;
static int place_add(Place *out, int n, int max, const char *label, const char *path) {
    if (n >= max || !path[0] || !u_type(path, SDL_PATHTYPE_DIRECTORY)) return n;
    for (int i = 0; i < n; i++)
        if (!SDL_strcasecmp(out[i].path, path)) return n;
    snprintf(out[n].label, sizeof out[n].label, "%s", label);
    snprintf(out[n].path, sizeof out[n].path, "%s", path);
    return n + 1;
}
// The sync apps' folders on this PC
static int clouds(Place *out, int max) {
    int n = 0;
    char t[4096];
    if (u_env("KHORNE_PORTS_CLOUDS", t, sizeof t)) {
        for (char *one = strtok(t, ";"); one; one = strtok(NULL, ";")) {
            char *eq = strchr(one, '=');
            if (!eq) continue;
            *eq = 0;
            n = place_add(out, n, max, one, eq + 1);
        }
        return n;
    }
    if (kp_test_run()) return 0;  // (a test without its own: none, kp_test_run)
#ifdef _WIN32
    DWORD drives = GetLogicalDrives();
    for (int d = 2; d < 26; d++) {
        if (!(drives & (1u << d))) continue;
        wchar_t root[4] = {(wchar_t)(L'A' + d), L':', L'\\', 0};
        UINT type = GetDriveTypeW(root);
        if (type != DRIVE_FIXED && type != DRIVE_REMOVABLE) continue;
        static const char *const names[] = {"My Drive", "Mi unidad"};
        for (int k = 0; k < 2; k++) {
            char p[64];
            snprintf(p, sizeof p, "%c:\\%s", 'A' + d, names[k]);
            n = place_add(out, n, max, "Google Drive", p);
        }
    }
    static const char *const one[] = {"OneDrive", "OneDriveConsumer", "OneDriveCommercial"};
    for (int k = 0; k < 3; k++) {
        char p[PATHMAX];
        if (u_env(one[k], p, sizeof p)) n = place_add(out, n, max, "OneDrive", p);
    }
    static const char *const bases[] = {"APPDATA", "LOCALAPPDATA"};
    for (int k = 0; k < 2; k++) {  // (Dropbox's info.json names its folder)
        char b[PATHMAX], info[PATHMAX];
        if (!u_env(bases[k], b, sizeof b)) continue;
        snprintf(info, sizeof info, "%s\\Dropbox\\info.json", b);
        size_t len = 0;
        char *json = SDL_LoadFile(info, &len);
        if (!json) continue;
        char *at = strstr(json, "\"path\""), *q1 = at ? strchr(strchr(at, ':') ? strchr(at, ':') : at, '"') : NULL;
        char *q2 = q1 ? strchr(q1 + 1, '"') : NULL;
        if (q2) {
            char p[PATHMAX];
            size_t o = 0;
            for (char *c = q1 + 1; c < q2 && o + 1 < sizeof p; c++) {
                if (*c == '\\' && c[1] == '\\') c++;
                p[o++] = *c;
            }
            p[o] = 0;
            n = place_add(out, n, max, "Dropbox", p);
        }
        SDL_free(json);
    }
    char home[PATHMAX], p[PATHMAX];
    if (u_env("USERPROFILE", home, sizeof home)) {
        snprintf(p, sizeof p, "%s\\Dropbox", home);
        n = place_add(out, n, max, "Dropbox", p);
    }
#else
    char home[PATHMAX], p[PATHMAX];
    if (u_env("HOME", home, sizeof home)) {
        snprintf(p, sizeof p, "%s/Dropbox", home);
        n = place_add(out, n, max, "Dropbox", p);
    }
#endif
    return n;
}
// The khorne-ports folder already there: this PC's ports' (the registry), else one in a sync app's folder
static bool kp_found(char *out, size_t size) {
    char reg[PATHMAX];
    if (kp_registry(reg, sizeof reg)) {
        size_t len = 0;
        char *t = SDL_LoadFile(reg, &len);
        if (t) {
            t[strcspn(t, "\r\n")] = 0;
            bool ok = t[0] && u_type(t, SDL_PATHTYPE_DIRECTORY);
            if (ok) snprintf(out, size, "%s", t);
            SDL_free(t);
            if (ok) return true;
        }
    }
    Place p[12];
    int n = clouds(p, 12);
    for (int i = 0; i < n; i++) {
        char k[PATHMAX];
        u_join(k, sizeof k, p[i].path, KP);
        if (u_type(k, SDL_PATHTYPE_DIRECTORY)) {
            snprintf(out, size, "%s", k);
            return true;
        }
    }
    return false;
}
static SDL_EnumerationResult SDLCALL any_entry(void *ud, const char *dir, const char *name) {
    (void)dir, (void)name;
    *(bool *)ud = true;
    return SDL_ENUM_SUCCESS;
}
// The other ports with a folder (not empty) in khorne-ports, "A,B"
static void kp_others(const char *root, char *out, size_t size) {
    out[0] = 0;
    for (int i = 0; i < 5; i++) {
        if (!strcmp(kp_ports[i], KP_PORT)) continue;
        char d[PATHMAX];
        u_join(d, sizeof d, root, kp_ports[i]);
        bool any = false;
        if (u_type(d, SDL_PATHTYPE_DIRECTORY)) SDL_EnumerateDirectory(d, any_entry, &any);
        if (any) snprintf(out + strlen(out), size - strlen(out), "%s%s", out[0] ? "," : "", kp_ports[i]);
    }
}
// khorne-ports/MHGU made, the README beside it (only when missing: a sync app carries each change), written down as this
// PC's; false: it couldn't be made
static bool kp_make(const char *root) {
    char mine[PATHMAX], f[PATHMAX];
    u_join(mine, sizeof mine, root, KP_PORT);
    SDL_CreateDirectory(mine);
    u_join(f, sizeof f, mine, ".khorne_write_test");
    if (!u_write(f, "0")) return false;
    SDL_RemovePath(f);
    u_join(f, sizeof f, root, "README.txt");
    if (!u_type(f, SDL_PATHTYPE_FILE)) u_write(f, kp_readme_en);
    u_join(f, sizeof f, root, "LEEME.txt");
    if (!u_type(f, SDL_PATHTYPE_FILE)) u_write(f, kp_readme_es);
    char reg[PATHMAX], line[PATHMAX + 4];
    if (kp_registry(reg, sizeof reg)) {
        snprintf(line, sizeof line, "%s\n", root);
        u_write(reg, line);
    }
    return true;
}
// What happens to the saves when `to` (UTF-8) is used: 1 its save kept, 0 the one in use now copied there, -1 cancelled
static int keep_which(const char *to, bool khorne, bool restarts) {
    char now_utf8[PATHMAX], own_native[PATHMAX];
    snprintf(own_native, sizeof own_native, "%s/save_0", g_save_dir);
    if (g_chosen_utf8[0]) snprintf(now_utf8, sizeof now_utf8, "%s", g_chosen_utf8);
    else if (!plat_path_to_utf8(own_native, now_utf8, sizeof now_utf8)) snprintf(now_utf8, sizeof now_utf8, "%s", own_native);
    SaveDesc there = describe_utf8(to), here = describe_utf8(now_utf8);
    char a[300], b[300], text[1600];
    save_line(&there, a, sizeof a);
    save_line(&here, b, sizeof b);
    const char *restart = restarts ? L("\n\nThe game restarts: save first if you have progress to keep.",
                                       "\n\nEl juego se reinicia: guarda antes lo que no quieras perder.") : "";
    char tf[64] = "", th[64] = "";
    if (there.valid && here.valid) {
        fingerprint_utf8(to, tf, sizeof tf);
        fingerprint_utf8(now_utf8, th, sizeof th);
    }
    if (there.valid && here.valid && strcmp(tf, th)) {
        const char *mark = L(" (the newer)", " (la más nueva)");
        snprintf(text, sizeof text, "%s%s%s\n%s%s%s\n\n%s%s", khorne ? L("In khorne-ports: ", "En khorne-ports: ") : L("In the folder: ", "En la carpeta: "),
                 a, there.time > here.time ? mark : "", L("On this PC: ", "En esta PC: "), b, here.time > there.time ? mark : "",
                 L("Choose the one to go on with. The other is kept in a copy, in save_backups: neither is lost.",
                   "Elige con cuál seguir. La otra queda guardada en una copia, en save_backups: no se pierde ninguna."), restart);
        const char *buttons[] = {khorne ? L("Use the one in khorne-ports", "Usar la de khorne-ports") : L("Use the folder's", "Usar la de la carpeta"),
                                 L("Use this PC's", "Usar la de esta PC"), L("Cancel", "Cancelar")};
        int k = sf_ask(khorne ? L("KHORNE-PORTS ALREADY HAS AN MHGU SAVE", "KHORNE-PORTS YA TIENE UNA PARTIDA DE MHGU")
                              : L("THIS FOLDER ALREADY HAS A SAVE", "ESTA CARPETA YA TIENE UNA PARTIDA"), text, buttons, 3);
        return k == 0 ? 1 : k == 1 ? 0 : -1;
    }
    const char *where = khorne ? "khorne-ports\\" KP_PORT : to;
    if (there.valid)
        snprintf(text, sizeof text, es() ? "%s ya tiene %s (%s): el juego la usa desde ahí.%s" : "%s has %s (%s): the game uses it from there.%s",
                 where, here.valid ? L("this same save", "esta misma partida") : L("a save, maybe from another device", "una partida, quizá de otro dispositivo"), a, restart);
    else if (here.valid)
        snprintf(text, sizeof text, es() ? "Tu partida (%s) se copia a %s, se comprueba y queda además una copia en save_backups; después el juego la usa desde ahí.%s"
                                         : "Your save (%s) is copied to %s, checked, and kept in a copy in save_backups too; then the game uses it from there.%s",
                 b, where, restart);
    else
        snprintf(text, sizeof text, es() ? "El juego guardará tu partida en %s.%s" : "The game will keep your save in %s.%s", where, restart);
    const char *buttons[] = {restarts ? L("Use it and restart", "Usar y reiniciar") : L("Use it", "Usar"), L("Cancel", "Cancelar")};
    return sf_ask(khorne ? "KHORNE-PORTS" : L("SAVE FOLDER", "CARPETA DE PARTIDAS"), text, buttons, 2) == 0 ? (there.valid ? 1 : 0) : -1;
}
static void kp_failed(const char *root) {
    char text[PATHMAX + 200];
    snprintf(text, sizeof text, es() ? "No se pudo crear %s\\%s. No se cambió nada." : "Couldn't make %s\\%s. Nothing was changed.", root, KP_PORT);
    const char *ok[] = {L("OK", "Entendido")};
    sf_ask("KHORNE-PORTS", text, ok, 1);
}
// Use khorne-ports in `root` (the game running: it restarts to use it)
static void kp_use(const char *root) {
    if (!kp_make(root)) {
        kp_failed(root);
        return;
    }
    char to[PATHMAX];
    u_join(to, sizeof to, root, KP_PORT);
    int keep = keep_which(to, true, true);
    if (keep < 0) return;
    if (savefolder_set_pending(to, keep == 1)) ui_request_action(true);
}
static void kp_root_of(const char *picked, char *out, size_t size) {  // (picked one level off: itself, a port's folder in it)
    char parent[PATHMAX];
    u_parent(picked, parent, sizeof parent);
    if (!SDL_strcasecmp(u_name(picked), KP)) snprintf(out, size, "%s", picked);
    else if (!SDL_strcasecmp(u_name(parent), KP)) snprintf(out, size, "%s", parent);
    else u_join(out, size, picked, KP);
}

// ---- the folder dialog (the main thread's), its answer on its own thread
static void (*g_pick_then)(const char *utf8);
static int SDLCALL picked_thread(void *ud) {
    g_pick_then((const char *)ud);
    SDL_free(ud);
    return 0;
}
static void SDLCALL folder_picked_cb(void *ud, const char *const *list, int filter) {
    (void)ud, (void)filter;
    if (!list || !list[0]) return;
    SDL_DetachThread(SDL_CreateThread(picked_thread, "savefolder-pick", SDL_strdup(list[0])));
}
static void SDLCALL open_dialog(void *ud) {
    (void)ud;
    SDL_ShowOpenFolderDialog(folder_picked_cb, NULL, ui_window(), NULL, false);
}
static void pick_folder(void (*then)(const char *utf8)) {
    g_pick_then = then;
    char forced[PATHMAX];
    if (u_env("MHGU_TEST_PICK", forced, sizeof forced)) {
        test_env_set("MHGU_TEST_PICK", NULL);
        LOG("[save folder] picked by MHGU_TEST_PICK: %s\n", forced);
        then(forced);
        return;
    }
    SDL_RunOnMainThread(open_dialog, NULL, false);
}
static void khorne_picked(const char *utf8) {
    char root[PATHMAX];
    kp_root_of(utf8, root, sizeof root);
    kp_use(root);
}
static void folder_picked(const char *utf8) {
    char to[PATHMAX], native[PATHMAX], sys[PATHMAX], parent[PATHMAX];
    u_parent(utf8, parent, sizeof parent);
    if (!SDL_strcasecmp(u_name(utf8), KP) || (!SDL_strcasecmp(u_name(utf8), KP_PORT) && !SDL_strcasecmp(u_name(parent), KP))) {
        khorne_picked(utf8);  // (1.2: khorne-ports, or its MHGU: as the button, never an "MHGU save" inside it)
        return;
    }
    native_path(utf8, native, sizeof native);
    join(sys, sizeof sys, native, "system");
    if (is_save(sys)) snprintf(to, sizeof to, "%s", utf8);  // (a folder with the save in it, as it is; else its "MHGU save")
    else u_join(to, sizeof to, utf8, "MHGU save");
    if (g_chosen_utf8[0] && !SDL_strcasecmp(to, g_chosen_utf8)) return;
    SDL_CreateDirectory(to);
    int keep = keep_which(to, false, true);
    if (keep >= 0 && savefolder_set_pending(to, keep == 1)) ui_request_action(true);
}

static void khorne_action(void) {
    if (kp_uses()) {
        char text[PATHMAX + 80];
        snprintf(text, sizeof text, es() ? "Tu partida ya está en %s." : "Your save is in %s already.", g_chosen_utf8);
        const char *ok[] = {L("OK", "Entendido")};
        sf_ask("KHORNE-PORTS", text, ok, 1);
        return;
    }
    static Place places[10];
    int n = 0;
    char found[PATHMAX];
    if (kp_found(found, sizeof found)) n = place_add(places, n, 10, L("Your other ports' one", "La de tus otros ports"), found);
    Place c[8];
    int m = clouds(c, 8);
    for (int i = 0; i < m && n < 8; i++) {
        char k[PATHMAX];
        u_join(k, sizeof k, c[i].path, KP);
        bool dup = false;
        for (int j = 0; j < n; j++) dup |= !SDL_strcasecmp(places[j].path, k);
        if (dup) continue;
        snprintf(places[n].label, sizeof places[n].label, "%s", c[i].label);
        snprintf(places[n].path, sizeof places[n].path, "%s", k);
        n++;
    }
    static char labels[10][PATHMAX + 48];
    const char *buttons[10];
    for (int i = 0; i < n; i++) {
        snprintf(labels[i], sizeof labels[i], "%s: %s", places[i].label, places[i].path);
        buttons[i] = labels[i];
    }
    buttons[n] = L("Choose another folder...", "Elegir otra carpeta...");
    buttons[n + 1] = L("Cancel", "Cancelar");
    char text[1200];
    snprintf(text, sizeof text, "%s\n\n%s",
             L("khorne-ports is one folder for the saves of every KHORNE port, a folder for each game. Synced with your cloud, your hunt goes on on your other devices.",
               "khorne-ports es una carpeta para las partidas de todos los ports de KHORNE, con una carpeta por juego. Si la sincronizas con tu nube, tu cacería sigue en tus otros dispositivos."),
             n ? L("Where does it go? It is made if it isn't there.", "¿Dónde va? Se crea si no está.")
               : L("Google Drive for desktop, OneDrive or Dropbox weren't found: choose the folder your sync app syncs (khorne-ports is made in it).",
                   "No encontré Google Drive para PC, OneDrive ni Dropbox: elige la carpeta que sincroniza tu app (khorne-ports se crea adentro)."));
    int a = sf_ask(L("USE KHORNE-PORTS (SYNC)", "USAR KHORNE-PORTS (SINCRONIZAR)"), text, buttons, n + 2);
    if (a >= 0 && a < n) kp_use(places[a].path);
    else if (a == n) pick_folder(khorne_picked);
}
static void sync_help(void) {
    const char *ok[] = {L("OK", "Entendido")};
    sf_ask(L("SYNC BETWEEN DEVICES", "SINCRONIZAR ENTRE DISPOSITIVOS"),
           L("- PC: install Google Drive for desktop. In the game, Save folder, Use khorne-ports: choose Google Drive "
             "(G:\\My Drive\\khorne-ports). In File Explorer, right click khorne-ports: Available offline.\n"
             "- Android: with a folder sync app (for example Autosync for Google Drive, or FolderSync), sync /sdcard/khorne-ports "
             "both ways with that same folder of your cloud.\n"
             "- Play on one device at a time, and wait until the app has uploaded the save before opening the game on another.\n\n"
             "The game asks for no account and uploads nothing: the sync app you choose does the syncing.",
             "- PC: instala Google Drive para PC. En el juego, Carpeta de partidas, Usar khorne-ports: elige Google Drive "
             "(G:\\Mi unidad\\khorne-ports). En el Explorador, clic derecho en khorne-ports: Disponible sin conexión.\n"
             "- Android: con una app de sincronización de carpetas (por ejemplo Autosync for Google Drive o FolderSync), "
             "sincroniza /sdcard/khorne-ports en los dos sentidos con esa misma carpeta de tu nube.\n"
             "- Juega en un dispositivo a la vez, y espera a que la app suba la partida antes de abrir el juego en otro.\n\n"
             "El juego no pide cuentas ni sube nada: la sincronización la hace la app que elijas."),
           ok, 1);
}
static void back_to_own(void) {
    char own_native[PATHMAX], own[PATHMAX], a[300], b[300], text[900];
    snprintf(own_native, sizeof own_native, "%s/save_0", g_save_dir);
    if (!plat_path_to_utf8(own_native, own, sizeof own)) snprintf(own, sizeof own, "%s", own_native);
    SaveDesc there = describe_utf8(g_chosen_utf8), here = describe_utf8(own);
    save_line(&there, a, sizeof a);
    save_line(&here, b, sizeof b);
    int keep;
    if (there.valid && here.valid) {
        snprintf(text, sizeof text, "%s%s\n%s%s\n\n%s", L("In the folder: ", "En la carpeta: "), a, L("In the game's own folder: ", "En la carpeta propia: "), b,
                 L("Which one goes on? The other one is kept in save_backups. The game restarts.",
                   "¿Cuál sigue? La otra queda en save_backups. El juego se reinicia."));
        const char *buttons[] = {L("The chosen folder's", "La de la carpeta elegida"), L("The own folder's", "La de la carpeta propia"), L("Cancel", "Cancelar")};
        int k = sf_ask(L("TWO SAVES", "DOS PARTIDAS"), text, buttons, 3);
        if (k != 0 && k != 1) return;
        keep = k == 0;
    } else {
        snprintf(text, sizeof text, "%s", L("The game keeps its save in its own folder again; the files in the save folder stay as they are. The game restarts.",
                                            "El juego vuelve a guardar en su propia carpeta; los archivos de la carpeta de partidas quedan como están. El juego se reinicia."));
        const char *buttons[] = {L("Use it and restart", "Usar y reiniciar"), L("Cancel", "Cancelar")};
        if (sf_ask(L("USE THE GAME'S OWN FOLDER", "USAR LA CARPETA PROPIA DEL JUEGO"), text, buttons, 2) != 0) return;
        keep = there.valid;
    }
    if (savefolder_set_pending(NULL, keep)) ui_request_action(true);
}
static int SDLCALL menu_thread(void *ud) {
    (void)ud;
    char now[PATHMAX], own_native[PATHMAX], line[300], text[2000];
    snprintf(own_native, sizeof own_native, "%s/save_0", g_save_dir);
    if (g_chosen_utf8[0]) snprintf(now, sizeof now, "%s", g_chosen_utf8);
    else if (!plat_path_to_utf8(own_native, now, sizeof now)) snprintf(now, sizeof now, "%s", own_native);
    SaveDesc d = describe_utf8(now);
    save_line(&d, line, sizeof line);
    bool khorne = !kp_uses(), chosen = g_chosen_utf8[0] != 0;
    snprintf(text, sizeof text, es() ? "La partida está en %s (%s).\n\nPuedes elegir otra carpeta, por ejemplo una que una app de sincronización comparte "
                                       "con tus otros equipos. Nada se pisa sin preguntar: la partida que no sigue queda en save_backups.\n\n%s"
                                     : "The save is kept in %s (%s).\n\nYou can choose another folder, for example one a sync app shares with your other "
                                       "devices. Nothing is overwritten without asking: the save that doesn't go on is kept in save_backups.\n\n%s",
             now, line, khorne ? L("khorne-ports: one folder for the saves of every KHORNE port, a folder for each game, to sync with your cloud.",
                                   "khorne-ports: una carpeta para las partidas de todos los ports de KHORNE, con una carpeta por juego, para sincronizar con tu nube.")
                               : L("It is in khorne-ports: sync that folder to take it to your other devices.",
                                   "Está en khorne-ports: sincroniza esa carpeta para llevarla a tus otros dispositivos."));
    const char *buttons[5];
    int n = 0, use = -1, pick, help, back = -1;
    if (khorne) use = n, buttons[n++] = L("Use khorne-ports (sync)", "Usar khorne-ports (sincronizar)");
    pick = n, buttons[n++] = L("Choose folder", "Elegir carpeta");
    help = n, buttons[n++] = L("Sync between devices", "Sincronizar entre dispositivos");
    if (chosen) back = n, buttons[n++] = L("Back to the game's own folder", "Volver a la carpeta propia");
    buttons[n++] = L("Cancel", "Cancelar");
    int a = sf_ask(L("SAVE FOLDER", "CARPETA DE PARTIDAS"), text, buttons, n);
    if (a < 0) return 0;
    if (a == use) khorne_action();
    else if (a == pick) pick_folder(folder_picked);
    else if (a == help) sync_help();
    else if (a == back) back_to_own();
    return 0;
}
void savefolder_pc_menu(void) { SDL_DetachThread(SDL_CreateThread(menu_thread, "savefolder-menu", NULL)); }

// ---- the start
// 1.1 made "MHGU save" in an empty khorne-ports/MHGU (Android's Choose folder): the save goes up to khorne-ports/MHGU,
// where every device looks (asked as the button asks; the old copy stays as it is). 1.2: no save in it, nothing to lose:
// done unasked; with one, asked once and the answer kept (khorne_lift.txt: Cancel doesn't ask again; Save folder's "Use
// khorne-ports" still does it). true: the folder is such a one (in khorne-ports already: the card isn't for it)
static bool kp_legacy(void) {
    char port[PATHMAX], root[PATHMAX];
    u_parent(g_chosen_utf8, port, sizeof port);
    u_parent(port, root, sizeof root);
    if (!g_chosen_utf8[0] || SDL_strcasecmp(u_name(g_chosen_utf8), "MHGU save") || SDL_strcasecmp(u_name(port), KP_PORT) ||
        (SDL_strcasecmp(u_name(root), KP) && SDL_strcasecmp(u_name(root), KP "-test")))
        return false;
    char answer[16] = "", folder[PATHMAX] = "", state[PATHMAX + 40];
    if (read_key("khorne_lift.txt", "answer", answer, sizeof answer) && answer[0] &&
        read_key("khorne_lift.txt", "folder", folder, sizeof folder) && !SDL_strcasecmp(folder, g_chosen_utf8))
        return true;  // (answered: not again)
    LOG("[save folder] %s is 1.1's, inside khorne-ports' own: up to it\n", g_chosen_utf8);
    int keep;
    SaveDesc here = describe_utf8(g_chosen_utf8);
    if (!here.valid) {
        keep = describe_utf8(port).valid ? 1 : 0;
        LOG("[save folder] no save in it: up by itself%s\n", keep ? " (khorne-ports' own save kept)" : "");
        snprintf(state, sizeof state, "answer=auto\nfolder=%s\n", g_chosen_utf8);
    } else {
        keep = keep_which(port, true, false);
        snprintf(state, sizeof state, "answer=%s\nfolder=%s\n", keep >= 0 ? "yes" : "cancel", g_chosen_utf8);
    }
    write_file("khorne_lift.txt", state);
    if (keep >= 0) savefolder_set_pending(port, keep == 1);
    return true;
}
// The card (as Android's): khorne-ports is there with another port's saves and this port doesn't use it. Once, whatever
// the answer (1.2; Save folder's button stays for later). Yes: the change waits in save_folder_pending.txt (applied next).
static void kp_offer(void) {
    if (kp_uses()) return;
    char root[PATHMAX], used[64], answer[16] = "", ports[64] = "";
    if (!kp_found(root, sizeof root)) return;
    kp_others(root, used, sizeof used);
    if (!used[0]) return;
    (void)ports;
    if (read_key("khorne_offer.txt", "answer", answer, sizeof answer) && answer[0]) return;  // (1.2: answered once, whatever the answer)
    char list[200] = "", text[1800];
    char copy[64];
    snprintf(copy, sizeof copy, "%s", used);
    for (char *p = strtok(copy, ","); p; p = strtok(NULL, ","))
        snprintf(list + strlen(list), sizeof list - strlen(list), "\n- %s%s", p, L(": has saves there", ": con partidas ahí"));
    snprintf(text, sizeof text, "%s\n\n%s%s\n\n%s",
             L("I found khorne-ports from your other ports: keep MHGU's saves there too?", "Encontré khorne-ports de tus otros ports: ¿guardar acá también las partidas de MHGU?"),
             root, list, L("Your save is copied there before anything changes, and a copy is kept in save_backups. Asked only once: "
                           "later it is in Save folder.",
                           "Tu partida se copia ahí antes de cambiar nada, y queda una copia en save_backups. Se pregunta una sola "
                           "vez: después está en Carpeta de partidas."));
    const char *buttons[] = {L("Yes", "Sí"), "No"};
    int a = sf_ask("KHORNE-PORTS", text, buttons, 2);
    char state[120];
    snprintf(state, sizeof state, "answer=%s\nports=%s\n", a == 0 ? "yes" : "no", used);
    write_file("khorne_offer.txt", state);
    if (a != 0) return;
    if (!kp_make(root)) {
        kp_failed(root);
        return;
    }
    char to[PATHMAX];
    u_join(to, sizeof to, root, KP_PORT);
    int keep = keep_which(to, true, false);
    if (keep >= 0) savefolder_set_pending(to, keep == 1);
}
static bool sync_copy(const char *name) {
    char n[300];
    snprintf(n, sizeof n, "%s", name);
    for (char *c = n; *c; c++) *c = (char)SDL_tolower((unsigned char)*c);
    if (strstr(n, "-in-use") || !strncmp(n, "readme", 6) || !strncmp(n, "leeme", 5)) return false;  // (a mark's, the README's)
    if (strstr(n, "conflict")) return true;
    char *close = strrchr(n, ')');
    if (!close || (close[1] && (close[1] != '.' || strpbrk(close + 2, " .")))) return false;
    char *open = NULL;
    for (char *c = close; c > n; c--)
        if (c[-1] == ' ' && c[0] == '(') { open = c; break; }
    if (!open || open + 1 == close) return false;
    for (char *c = open + 1; c < close; c++)
        if (*c < '0' || *c > '9') return false;
    return true;
}
typedef struct {
    char list[4096];  // every copy found, one a line
    int depth;
} Copies;
static SDL_EnumerationResult SDLCALL copies_entry(void *ud, const char *dir, const char *name) {
    Copies *c = ud;
    if (name[0] == '.') return SDL_ENUM_CONTINUE;
    char p[PATHMAX];
    snprintf(p, sizeof p, "%s%s", dir, name);  // (SDL gives the folder with its separator at the end)
    if (sync_copy(name)) {
        snprintf(c->list + strlen(c->list), sizeof c->list - strlen(c->list), "%s\n", p);
    } else if (c->depth < 8 && u_type(p, SDL_PATHTYPE_DIRECTORY)) {
        c->depth++;
        SDL_EnumerateDirectory(p, copies_entry, c);
        c->depth--;
    }
    return SDL_ENUM_CONTINUE;
}
static SDL_EnumerationResult SDLCALL beside_entry(void *ud, const char *dir, const char *name) {
    Copies *c = ud;
    const char *mine = u_name(g_chosen_utf8);
    if (SDL_strcasecmp(name, mine) && !SDL_strncasecmp(name, mine, strlen(mine)) && sync_copy(name))
        snprintf(c->list + strlen(c->list), sizeof c->list - strlen(c->list), "%s%s\n", dir, name);
    return SDL_ENUM_CONTINUE;
}
static void remember(void) {  // (the save as this PC leaves it)
    if (!g_chosen[0] || !is_dir(g_chosen)) return;
    char sum[64], text[PATHMAX + 100];
    fingerprint(g_chosen, sum, sizeof sum);
    snprintf(text, sizeof text, "folder=%s\nsum=%s\n", g_chosen_utf8, sum);
    write_file("save_folder_seen.txt", text);
}
// Before the game, the folder chosen and this device known (savefolder_init): false: the player chose to leave
static bool start_gate(void) {
    if (!is_dir(g_chosen)) return true;
    char path[1200], id[40] = "", name[128] = "?", t[32] = "";
    bool shut = false;  // (1.2: that one closed at a clean exit there, mark_closed)
    static const char *const names[] = {MARK_FILE, MARKER};  // (1.2: the visible one and 1.1's: the newer one)
    for (int i = 0; i < 2; i++) {
        char id2[40] = "", name2[128] = "?", t2[32] = "";
        join(path, sizeof path, g_chosen, names[i]);
        if (!read_key(path, "time", t2, sizeof t2) || atoll(t2) <= atoll(t)) continue;
        read_key(path, "id", id2, sizeof id2);
        read_key(path, "name", name2, sizeof name2);
        snprintf(id, sizeof id, "%s", id2), snprintf(name, sizeof name, "%s", name2), snprintf(t, sizeof t, "%s", t2);
        shut = mark_closed(path);
    }
    long long when = atoll(t), now = (long long)time(NULL);
    if (when > 0 && !shut && now - when < 15 * 60 && now >= when - 60 && id[0] && strcmp(id, g_dev_id)) {
        char at[16], text[600];
        time_t tt = (time_t)when;
        struct tm tm;
#ifdef _WIN32
        localtime_s(&tm, &tt);
#else
        localtime_r(&tt, &tm);
#endif
        strftime(at, sizeof at, "%H:%M", &tm);
        snprintf(text, sizeof text, es() ? "%s la abrió a las %s y no la cerró. Cierra el juego ahí y deja que termine la sincronización, o se perderá una de las dos partidas."
                                         : "%s opened it at %s and hasn't closed it. Close the game there and let the sync finish, or one of the two saves will be lost.",
                 name, at);
        const char *buttons[] = {L("Play anyway", "Jugar igual"), L("Exit", "Salir")};
        if (sf_ask(L("THE SAVE IS OPEN ON ANOTHER DEVICE", "LA PARTIDA ESTÁ ABIERTA EN OTRO DISPOSITIVO"), text, buttons, 2) != 0) return false;
    }
    // the save updated from another device: changed since this PC last left it, and the last run on it wasn't this PC's
    char folder[PATHMAX] = "", seen[64] = "", sum[64];
    read_key("save_folder_seen.txt", "folder", folder, sizeof folder);
    read_key("save_folder_seen.txt", "sum", seen, sizeof seen);
    if (!SDL_strcasecmp(folder, g_chosen_utf8) && seen[0] && (strcmp(id, g_dev_id) || shut)) {
        fingerprint(g_chosen, sum, sizeof sum);
        if (sum[0] && strcmp(sum, seen)) {
            SaveDesc d = describe_utf8(g_chosen_utf8);
            char when[32] = "?";
            time_t tt = (time_t)d.time;
            struct tm tm;
#ifdef _WIN32
            localtime_s(&tm, &tt);
#else
            localtime_r(&tt, &tm);
#endif
            strftime(when, sizeof when, "%Y-%m-%d %H:%M", &tm);
            // (both languages: the settings' may not be known yet here; savefolder_tick says it in theirs)
            snprintf(g_note_en, sizeof g_note_en, "Save updated from another device (saved %s).", when);
            snprintf(g_note_es, sizeof g_note_es, "Partida actualizada desde otro dispositivo (guardada el %s).", when);
            LOG("[save folder] the save was updated from another device\n");
        }
    }
    // the sync app's copies, of the save's files or folders or of the folder itself beside it: told once each
    static Copies c;
    memset(&c, 0, sizeof c);
    SDL_EnumerateDirectory(g_chosen_utf8, copies_entry, &c);
    char parent[PATHMAX];
    u_parent(g_chosen_utf8, parent, sizeof parent);
    SDL_EnumerateDirectory(parent, beside_entry, &c);
    size_t told_len = 0;
    char *told = SDL_LoadFile("sync_copies_seen.txt", &told_len);
    char fresh[1200] = "";
    int n = 0;
    char copy[sizeof c.list];
    snprintf(copy, sizeof copy, "%s", c.list);
    for (char *l = strtok(copy, "\n"); l; l = strtok(NULL, "\n")) {
        char needle[PATHMAX + 2];
        snprintf(needle, sizeof needle, "%s\n", l);
        if (told && strstr(told, needle)) continue;
        if (++n <= 5) snprintf(fresh + strlen(fresh), sizeof fresh - strlen(fresh), "\n- %s", l + (strlen(l) > strlen(parent) ? strlen(parent) + 1 : 0));
    }
    SDL_free(told);
    write_file("sync_copies_seen.txt", c.list);
    if (n > 0) {
        char text[2000];
        snprintf(text, sizeof text, "%s%s%s\n\n%s", L("Your sync app left conflict copies in the save folder:", "Tu app de sincronización dejó copias de conflicto en la carpeta de partidas:"),
                 fresh, n > 5 ? "\n- ..." : "",
                 L("Nothing was deleted: the game goes on with the save as it is. If a copy is the right one, look at it with your sync app.",
                   "No se borró nada: el juego sigue con la partida de siempre. Si alguna copia es la buena, revísala con tu app de sincronización."));
        const char *ok[] = {L("Continue", "Continuar")};
        sf_ask(L("THE SYNC APP'S COPIES", "COPIAS DE LA APP DE SINCRONIZACIÓN"), text, ok, 1);
    }
    return true;
}
#endif  // !__ANDROID__
