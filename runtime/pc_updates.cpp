// MHGU for PC: the update notice and the in-app update (1.2): runtime/pc_updates.h says what it does. The same steps and
// words as the other ports' PC programs (app_native/pc/pc_updates.cpp), in MHGU's: the settings file is mhgurecomp.ini
// ([Application] Updates), the screens are the folder screen's (runtime/launcher.cpp), the files sit beside MHGU.exe.
//
// The updater's test build only (PC_UPDATER_TEST): it asks its own server and every start checks; MHGU_TEST_UPDATE_ANSWERS
// = "0,1,0..." answers its screens in turn as a player would, each one saved first to MHGU_TEST_SHOT_DIR as NN_<name>.png
// (the download's screen saved once and left to run to its end). A release build has none of this.

#include "pc_updates.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "gamefolder.h"
#include "pc_update.h"
#include "platform.h"

#include <windows.h>
#include <shellapi.h>

#ifndef MHGU_VERSION
#define MHGU_VERSION "dev"
#endif

namespace fs = std::filesystem;

namespace {

constexpr const char *kRepo = "gu-native";
constexpr long long kDay = 24LL * 60 * 60;
std::mutex g_lock;
std::string g_home, g_file, g_notes;
bool g_es;

void Log(const std::string &line) { std::fprintf(stderr, "[updates] %s\n", line.c_str()); }
[[maybe_unused]] std::string Env(const char *name) {
    const char *v = std::getenv(name);
    return v ? v : "";
}
long long Now() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}
bool Testing() {
#ifdef PC_UPDATER_TEST
    return true;
#else
    return false;
#endif
}
fs::path P(const std::string &utf8) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    std::wstring w(n > 0 ? n - 1 : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, w.data(), n);
    return fs::path(w);
}
// [Application] Updates in mhgurecomp.ini (Off, never or 0: off; anything else, or none, on)
bool UpdatesOn() {
    std::ifstream in("mhgurecomp.ini");
    std::string section;
    for (std::string line; std::getline(in, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (!line.empty() && line[0] == '[') {
            section = line;
            continue;
        }
        if (section != "[Application]" || line.compare(0, 7, "Updates") != 0) continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string v = line.substr(eq + 1);
        v.erase(0, v.find_first_not_of(' '));
        std::transform(v.begin(), v.end(), v.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        return !(v == "off" || v == "never" || v == "0");
    }
    return true;
}
std::map<std::string, std::string> Read() {
    std::map<std::string, std::string> kv;
    std::ifstream in(P(g_file));
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (const size_t eq = line.find('='); eq != std::string::npos) kv[line.substr(0, eq)] = line.substr(eq + 1);
    }
    return kv;
}
void WriteFile(const std::string &file, const std::string &text) {
    {
        std::ofstream out(P(file + ".tmp"), std::ios::binary | std::ios::trunc);
        out << text;
        if (!out) return;
    }
    std::error_code ec;
    fs::rename(P(file + ".tmp"), P(file), ec);
}
void Write(const std::map<std::string, std::string> &kv) {
    std::string text;
    for (const auto &[k, v] : kv) text += k + '=' + v + '\n';
    WriteFile(g_file, text);
}
long long Number(const std::map<std::string, std::string> &kv, const char *key) {
    auto it = kv.find(key);
    return it == kv.end() ? 0 : std::atoll(it->second.c_str());
}
bool WithinADay(long long then) {
    const long long now = Now();
    return now >= then && now - then < kDay;
}
std::string Mb(uint64_t bytes) {
    char t[32];
    std::snprintf(t, sizeof t, "%.1f MB", bytes / 1048576.0);
    std::string s = t;
    if (g_es) std::replace(s.begin(), s.end(), '.', ',');
    return s;
}
const char *L(const char *en, const char *es) { return g_es ? es : en; }
#ifdef PC_UPDATER_TEST
int g_shot_n = 0;
size_t g_answer_at = 0;
std::vector<int> Answers() {
    std::vector<int> out;
    std::stringstream ss(Env("MHGU_TEST_UPDATE_ANSWERS"));
    for (std::string a; std::getline(ss, a, ',');)
        if (!a.empty()) out.push_back(std::atoi(a.c_str()));
    return out;
}
std::string NextShot(const char *name) {
    const std::string dir = Env("MHGU_TEST_SHOT_DIR");
    if (dir.empty()) return "";
    char n[8];
    std::snprintf(n, sizeof n, "%02d_", ++g_shot_n);
    return dir + "/" + MHGU_VERSION + "_" + n + name + ".png";  // (the version: the program the update opens again saves its own)
}
// (the program the update opens again goes on with the answers left: the helper hands it this environment)
void PassOnScript() {
    const std::vector<int> script = Answers();
    std::string rest;
    for (size_t i = g_answer_at; i < script.size(); ++i) rest += (rest.empty() ? "" : ",") + std::to_string(script[i]);
    SetEnvironmentVariableA("MHGU_TEST_UPDATE_ANSWERS", rest.empty() ? "-1" : rest.c_str());
    _putenv_s("MHGU_TEST_UPDATE_ANSWERS", rest.empty() ? "-1" : rest.c_str());
}
#endif
// One of the update's screens: the button chosen (-1: closed)
int Screen(const std::string &title, const std::string &text, const std::vector<std::string> &buttons, const char *name = "screen") {
#ifdef PC_UPDATER_TEST
    const std::vector<int> script = Answers();
    if (!script.empty()) {
        const std::string shot = NextShot(name);
        if (!shot.empty()) launcher_message(title, text, buttons, nullptr, shot.c_str());
        const int answer = g_answer_at < script.size() ? script[g_answer_at++] : -1;
        Log(std::string("test: ") + name + " answered " + std::to_string(answer));
        return answer;
    }
#else
    (void)name;
#endif
    return launcher_message(title, text, buttons);
}

void DownloadScreen() {
    const PcUpdate u = pc_update_get();
    const std::string title = g_es ? "DESCARGANDO LA " + u.version : "DOWNLOADING " + u.version;
    const std::string text = g_es ? std::string("Desde github.com/khorne-hub/") + kRepo + ". Puedes cancelar cuando quieras: no se cambia nada hasta el final."
                                  : std::string("From github.com/khorne-hub/") + kRepo + ". You can cancel at any time: nothing changes until the end.";
    bool cancelled = false;
    const std::function<bool(std::string *, float *)> poll = [&](std::string *line, float *fill) {
        const PcUpdate now = pc_update_get();
        if (now.stage == PcUpdate::Downloading) {
            *fill = now.total > 0 ? (float)now.done / now.total : 0;
            *line = cancelled ? L("Cancelling...", "Cancelando...")
                              : Mb(now.done) + L(" of ", " de ") + Mb(now.total) +
                                    (now.total > 0 ? " (" + std::to_string(now.done * 100 / now.total) + " %)" : "");
            return true;
        }
        if (now.stage == PcUpdate::Verifying) {
            *fill = 1, *line = L("Checking the download (SHA-256) and unpacking it...", "Comprobando la descarga (SHA-256) y descomprimiéndola...");
            return true;
        }
        return false;
    };
    for (;;) {
        std::string shot;
#ifdef PC_UPDATER_TEST
        static bool shot_taken = false;
        if (!Answers().empty() && !shot_taken) shot = NextShot("download"), shot_taken = true;
#endif
        if (launcher_message(title, text, {L("Cancel", "Cancelar")}, &poll, shot.empty() ? nullptr : shot.c_str()) == -2) return;
#ifdef PC_UPDATER_TEST
        if (!Answers().empty()) continue;  // (a test's shot: the screen again until the download is over)
#endif
        cancelled = true;
        pc_update_cancel();
        const PcUpdate now = pc_update_get();
        if (now.stage != PcUpdate::Downloading && now.stage != PcUpdate::Verifying) return;
    }
}

}  // namespace

extern "C" void pc_updates_start(void) {
    char exe[1024];
    if (!plat_exe_path(exe, sizeof exe)) return;
    std::string dir = exe;
    for (char &c : dir)
        if (c == '\\') c = '/';
    dir = dir.substr(0, dir.find_last_of('/'));
    g_home = dir, g_file = dir + "/notices.txt", g_notes = dir + "/notices_notes.txt";
    g_es = gamefolder_language() == 1;
    pc_update_init({kRepo, "MHGU", MHGU_VERSION, dir, dir, "MHGU.exe"});
    // what the last update did, once
    if (pc_update_on()) {
        const std::string last = pc_update_result();
        if (!last.empty()) {
            const bool ok = last.rfind("ok ", 0) == 0;
            const std::string what = last.substr(last.find(' ') == std::string::npos ? last.size() : last.find(' ') + 1);
            if (ok)
                Screen(g_es ? "ACTUALIZADO A LA " + what : "UPDATED TO " + what,
                       g_es ? "Ya tienes la versión " + what + ". Tus partidas, tus ajustes, tus mods y el código del juego que creaste siguen como "
                              "estaban. Si esta versión necesita el código del juego otra vez, la pantalla de la carpeta del juego lo dice y lo crea."
                            : "You now have version " + what + ". Your saves, your settings, your mods and the game code you made are as they were. "
                              "If this version needs the game code again, the game folder screen says so and makes it.",
                       {L("Continue", "Continuar")}, "after");
            else
                Screen(L("THE UPDATE DIDN'T GO IN", "LA ACTUALIZACIÓN NO SE INSTALÓ"),
                       g_es ? "No se pudo poner la versión nueva: " + pc_update_failure_text(last, true) + ". Así que se dejó todo como "
                              "estaba: sigues con la " MHGU_VERSION ". Cierra lo que use la carpeta del juego y prueba otra vez desde F1, "
                              "Sistema, Buscar ahora."
                            : "The new version couldn't be put in: " + pc_update_failure_text(last, false) + ". So everything was left as "
                              "it was: you still have " MHGU_VERSION ". Close whatever uses the program's folder and try again from F1, "
                              "System, Check now.",
                       {L("Continue", "Continuar")}, "after");
        }
    }
    // the day's check
    if (!UpdatesOn()) return;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        auto kv = Read();
        if (!Testing() && WithinADay(Number(kv, "checked_at"))) return;
        kv["checked_at"] = std::to_string(Now());
        Write(kv);
    }
    std::thread([] {
        std::string tag, notes, error;
        uint64_t size = 0;
        if (!pc_update_fetch(&tag, &size, &notes, &error)) {
            Log("no answer (" + error + ")");
            return;
        }
        std::lock_guard<std::mutex> hold(g_lock);
        auto kv = Read();
        kv["latest"] = tag, kv["latest_size"] = std::to_string(size);
        Write(kv);
        WriteFile(g_notes, notes);
        Log("the latest release is " + tag + (size ? " (zip " + std::to_string(size) + " bytes)" : ""));
    }).detach();
}

extern "C" bool pc_update_notice(void) {
    if (g_file.empty() || !UpdatesOn()) return false;
    std::string latest, notes;
    uint64_t size = 0;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        auto kv = Read();
        latest = kv.count("latest") ? kv["latest"] : "";
        size = (uint64_t)Number(kv, "latest_size");
        if (latest.empty() || !pc_update_newer(latest, MHGU_VERSION) || (WithinADay(Number(kv, "shown_at")) && !Testing())) return false;
        kv["shown_at"] = std::to_string(Now());
        Write(kv);
        std::ifstream in(P(g_notes), std::ios::binary);
        std::stringstream ss;
        ss << in.rdbuf();
        notes = ss.str();
    }
    const std::string v = latest[0] == 'v' || latest[0] == 'V' ? latest.substr(1) : latest, mine = MHGU_VERSION;
    Log("notice: " + latest + " is newer than " + mine);
    if (!pc_update_on()) {  // (a build of anyone else's: the page)
        const int answer = Screen(L("A NEW VERSION IS OUT", "HAY UNA VERSIÓN NUEVA"),
                                  g_es ? "La versión " + v + " ya está disponible (tienes la " + mine + "). Para actualizar, cierra el juego, descomprime "
                                         "el zip nuevo y copia sus archivos sobre los de esta carpeta: tu partida y tus ajustes se quedan como están."
                                       : "Version " + v + " is out (you have " + mine + "). To update, close the game, unzip the new zip and copy its files "
                                         "over the ones in this folder: your save and your settings stay as they are.",
                                  {L("View", "Ver"), L("Later", "Más tarde")}, "notice");
        if (answer == 0) pc_update_open_page(latest);
        return false;
    }
    pc_update_offer(latest, size, notes);
    for (;;) {
        const PcUpdate u = pc_update_get();
        std::string title, text;
        std::vector<std::string> buttons;
        if (u.stage == PcUpdate::Available) {
            title = L("A NEW VERSION IS OUT", "HAY UNA VERSIÓN NUEVA");
            text = g_es ? "Versión " + u.version + " (tienes la " + mine + "). Descarga: " + Mb(u.size) + ".\n\nActualizar la descarga de "
                          "github.com/khorne-hub/" + kRepo + " y comprueba que sea la oficial; después el juego se cierra, se actualiza y se "
                          "vuelve a abrir. Tus partidas, tus ajustes, tus mods y el código del juego que creaste se quedan como están."
                        : "Version " + u.version + " (you have " + mine + "). Download: " + Mb(u.size) + ".\n\nUpdate downloads it from "
                          "github.com/khorne-hub/" + kRepo + " and checks that it is the official one; then the game closes, updates and "
                          "opens again. Your saves, your settings, your mods and the game code you made stay as they are.";
            buttons = {L("Update", "Actualizar"), L("See changes", "Ver cambios"), L("Not now", "Ahora no")};
        } else if (u.stage == PcUpdate::Ready) {
            title = L("READY TO INSTALL", "LISTA PARA INSTALAR");
            text = g_es ? "La versión " + u.version + " se descargó y se comprobó. El juego se cierra ahora, pone los archivos nuevos y se vuelve a abrir solo (unos segundos)."
                        : "Version " + u.version + " was downloaded and checked. The game closes now, puts the new files in and opens again by itself (a few seconds).";
            buttons = {L("Install now", "Instalar ahora"), L("When the game closes", "Al cerrar el juego")};
        } else if (u.stage == PcUpdate::Failed) {
            title = L("NOT INSTALLED", "NO SE INSTALÓ");
            text = g_es ? u.error_es : u.error_en;
            buttons = {L("Try again", "Reintentar"), L("Not now", "Ahora no")};
        } else {
            title = L("A NEW VERSION IS OUT", "HAY UNA VERSIÓN NUEVA");
            text = g_es ? "La versión " + v + " ya está publicada, pero todavía no trae el zip para PC. Prueba más tarde."
                        : "Version " + v + " is out, but it doesn't have its PC zip yet. Try later.";
            buttons = {L("View the page", "Ver la página"), L("Not now", "Ahora no")};
        }
        const int answer = Screen(title, text, buttons, u.stage == PcUpdate::Available ? "card" : u.stage == PcUpdate::Ready ? "ready"
                                                        : u.stage == PcUpdate::Failed ? "failed" : "nozip");
        if (u.stage == PcUpdate::Available) {
            if (answer == 1) {
                Screen(g_es ? "CAMBIOS DE LA " + u.version : "WHAT'S NEW IN " + u.version,
                       u.notes.empty() ? L("The release has no text.", "La versión no trae texto.") : u.notes, {L("Back", "Volver")}, "changes");
                continue;
            }
            if (answer != 0) return false;
            pc_update_start();
            DownloadScreen();
            continue;
        }
        if (u.stage == PcUpdate::Ready) {
            if (answer != 0) return false;
#ifdef PC_UPDATER_TEST
            if (!Answers().empty()) PassOnScript();
#endif
            if (pc_update_apply()) return true;
            continue;
        }
        if (u.stage == PcUpdate::Failed) {
            if (answer != 0) return false;
            pc_update_start();
            DownloadScreen();
            continue;
        }
        if (answer == 0) pc_update_open_page(latest);
        return false;
    }
}

extern "C" bool pc_update_ready(void) { return pc_update_on() && pc_update_get().stage == PcUpdate::Ready; }

extern "C" bool pc_update_at_exit(void) { return pc_update_ready() && pc_update_apply(); }
