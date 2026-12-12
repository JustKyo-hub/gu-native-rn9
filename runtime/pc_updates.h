// MHGU for PC: the update notice and the in-app update (1.2), runtime/pc_updates.cpp, as the other ports' PC programs'
// (their app_native/pc/pc_updates.cpp): at most once a day GitHub's latest release asked on a thread of its own
// ([Application] Updates), and before the game a newer one said at most once a day. Our release build updates itself
// (runtime/pc_update.h): the card with the version, its size and See changes, Update and Not now, the download's screen,
// then the program closes, MHGU-updater.exe puts the new files in and opens it again. Any other build: View opens the
// release page. Windows only.
#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
// At the start (the folder beside MHGU.exe is the current one): the day's check, and what the last update did (said once)
void pc_updates_start(void);
// Before the game: the notice, or the official program's card. true: the program must end now (the update goes in)
bool pc_update_notice(void);
// An update downloaded and checked, waiting for the program to close (F1, System, Check now)
bool pc_update_ready(void);
// At the program's end (runtime/ui.c leave): a ready update goes in now (the helper started); true: it did
bool pc_update_at_exit(void);
#ifdef __cplusplus
}
#include <functional>
#include <string>
#include <vector>
// The folder screen's look for a message in a window of its own (runtime/launcher.cpp): the title in the band, the text,
// the buttons side by side at the bottom; with `poll`, a bar and its line under the text while poll() says the work goes on
// (then -2). The button chosen, -1 when the window was closed. shot (a test): the screen saved to that PNG, then -1.
int launcher_message(const std::string &title, const std::string &text, const std::vector<std::string> &buttons,
                     const std::function<bool(std::string *, float *)> *poll = nullptr, const char *shot = nullptr);
#endif
