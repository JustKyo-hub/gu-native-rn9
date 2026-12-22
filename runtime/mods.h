// Mods: folders under mods/ (beside mhgurecomp.exe in the standalone build, else in the current folder;
// MHGU_MODS_DIR overrides). Dropping a mod's folder in installs it, removing the folder uninstalls it: everything is
// layered over the game's own files at start, nothing is changed on disk. A mod folder may hold:
//   romfs/   loose files layered over the game's RomFS (same paths as in the game's romfs/ folder; a bare nativeNX/
//            folder counts as romfs/nativeNX/)
//   exefs/   IPSwitch patches (*.pchtxt) and IPS / IPS32 patches (<build id>.ips) for the game's code modules, and
//            code modules of the mod's own (subsdk0..subsdk9 NSOs, as Atmosphere and the emulators load them). The
//            port runs the game's code compiled ahead of time (tools/gen.py), which never reads its instructions:
//            every function a patch changes runs in the interpreter instead (from the patched code in memory, as a
//            cheat's), and so does a subsdk's code (runtime/loader.c places it; mods_patch_code).
// These folders are found up to three levels down, so a mod unpacked as Mod/Mod/romfs or with an emulator or
// Atmosphere layout (atmosphere/contents/0100770008DD8000/romfs) works as it is.
// Mods load in name order; a file in a later mod wins. mods/load_order.txt (one folder name per line, '#'
// comments) picks and orders them instead; a folder whose name starts with '_' is skipped. A list the Mods tab of the
// settings menu wrote also loads a folder it doesn't mention (a mod added since), after the listed ones.
#pragma once
#include <stdbool.h>
#include <stdint.h>

struct Module;

#include "modorder.h"

void mods_make_dir(void);  // creates an empty mods/ (standalone: shows players where mods go)
int mods_romfs_layers(const char **out, int max);  // host folders to layer over the RomFS, in order
void mods_patch_module(struct Module *m, const uint8_t build_id[32]);  // exefs patches for a loaded module
void mods_patch_code(void);  // then the patches of main's and sdk's code: once the dispatch tables are set up
bool mods_code_word(uint32_t pc, uint32_t *w);  // (Frost9) saltos retargeteados compatibles con plugins Forge
// Bytes of a mod's whole module that differ from the game's (loader.c), applied as a patch; counts: data, code, outside
void mods_patch_bytes(struct Module *m, const char *mod, const char *file, uint32_t off, const uint8_t *bytes, uint32_t len,
                      int counts[3]);
void mods_note_refused(const char *mod, const char *what);  // a part of a mod the port can't use (modorder.h mods_refused_part)
// The mods' exefs/<name> (a subsdk): its path in path, and the mod's name (the last mod that has one); NULL: none.
// skip: a file to pass over (and its mod's name), else NULL.
const char *mods_exefs_file(const char *name, char *path, size_t n, bool (*skip)(const char *path, const char *mod));
void forge_init(void);  // Forge plugins from the mods' RomFS (runtime/forge.c): before the game starts
void hpscale_init(void);  // large monster HP by the number of hunters (runtime/hle/hpscale.c)
void villagehub_init(void);  // Village quests at the Hub / Pub counter (runtime/hle/villagehub.c)
void gather_init(void);   // [Gathering] GatherAll: a gathering point's every item at once (runtime/hle/gather.c)
void rewards_init(void);  // [Quest Rewards] SendAllRewards: every quest reward to the item box at once (runtime/hle/rewards.c)
void questend_init(void);  // [Comforts] EndWait: the wait after a quest ended with buttons held (runtime/hle/questend.c)
void supplybox_init(void);  // the Supply Box without the wait between items (runtime/hle/supplybox.c)
void mashrate_init(void);  // mashing out of a stun at the Switch's rate at high frame rates (runtime/hle/mashrate.c)
void grass_init(void);  // [Performance] Grass: the game's grass unit (uGrass2) not drawn while Off (runtime/hle/grass.c)
void effects_init(void);  // [Performance] Effects: the game's particle effects not drawn while Off (runtime/hle/effects.c)
void guimark_init(void);  // the HUD's markers over the world (bubbles, quest icons) tested against the canvas (runtime/hle/guimark.c)
void limiter_init(void);  // (MHGU_PERF_LIMITER, on by default) the engine's frame limiter sleeps to its frame's time (runtime/hle/limiter.c)
void inflate_init(void);
void fastload_init(void);  // (RN9: cargas rapidas en solitario, de morerokk)  // zlib's inflate_fast as host code: archives decompress faster (runtime/hle/inflate.c)
void partmodel_init(void);  // (Frost9: reintento automatico de carga de archivos y armaduras, de morerokk)
void movelog_init(void);  // (debug) MHGU_LOG_MOVES: the player's command table changes (runtime/hle/movelog.c)
void quickhunt_init(void);  // (debug) MHGU_QUICKHUNT: start-up straight into a quest (runtime/hle/quickhunt.c)
void emtrace_init(void);  // (debug) MHGU_EMTRACE: large monster actions and their durations (runtime/hle/emtrace.c)
void kotrace_init(void);  // (debug) MHGU_KOTRACE: large monster KO (stun) events (runtime/hle/kotrace.c)

// Cheat codes (Atmosphere's format) from the .txt files in cheats/, beside mods/ (runtime/cheats.c)
const char *cheats_dir(void);
void cheats_make_dir(void);  // creates an empty cheats/ (standalone: shows players where cheats go)
void cheats_init(void);      // loads them and runs them once: before the game starts
void cheats_frame(void);     // runs them for a frame the game presented (the window loop, each pass)
