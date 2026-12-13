// Atomic INI persistence and live settings. Cold boot state is never mutated;
// each consumer reads hot values atomically on its own thread.
#include "config.h"
#include "diag.h"
#include "colour_filter.h"
#include "hunt_aids.h"
#include <SDL3/SDL.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif
#include "hle/flexcancel.h"

static Config saved, startup;
static bool have_saved, runtime_ready, runtime_no_msaa, runtime_no_fxaa;
static SDL_AtomicInt volume = {100}, confirm_exit = {1}, language = {0}, mute_in_background, window_focused = {1};
static SDL_AtomicInt live_fps, live_fov, live_mouse, live_draw = {0x3f800000}, live_fxaa = {1}, live_msaa = {1},
                     live_vsync = {1}, live_face, live_menu_confirm, live_background = {1}, live_combo, live_chat_key,
                     live_fxaa_mode, live_smooth, live_discord, live_discord_hunter, live_binds[BINDS][BIND_KEYS],
                     live_touch, live_touch_hud, live_touch_show[TB_COUNT], live_touch_combo[INI_COMBOS], live_touch_combo_pad[TOUCH_COMBOS], live_item_wheel_pad, live_touch_cam, live_touch_opacity, live_lock_on = {1}, live_gyro_aim, live_gyro_sens, live_mouse_menus = {1},
                     live_touch_vibration = {1}, live_phone_rumble = {1}, live_show_stats, live_stats_size, live_pause_bg = {1}, live_pause_menu = {1},
                     live_shadows = {1}, live_bloom = {1}, live_dof = {1}, live_grass = {1}, live_near_leaves, live_tree_reveal, live_effects = {1}, live_reverb = {1},
                     live_online_notice, live_send_all_rewards, live_gather_all, live_touch_cam_smooth, live_camera_shake, live_stick_deadzone = {10}, live_frame_gen,
                     live_upscale_sharp, live_monsters_on_map, live_damage_numbers, live_number_size, live_number_colour,
                     live_number_style, live_monster_bars, live_ps1_filter, live_text_outline;
static void set_float(SDL_AtomicInt *slot, float value) {
    int bits; _Static_assert(sizeof bits == sizeof value, "32-bit float settings");
    memcpy(&bits, &value, sizeof bits); SDL_SetAtomicInt(slot, bits);
}
static float get_float(SDL_AtomicInt *slot) {
    int bits = SDL_GetAtomicInt(slot); float value; memcpy(&value, &bits, sizeof value); return value;
}
static SDL_AtomicInt live_flex_cancel;  // [Comforts] FlexCancel (runtime/hle/flexcancel.h)
static SDL_AtomicInt live_fsr1_sharp;   // [Display] FSR1Sharpness (a float's bits)
float config_live_fsr1_sharpness(void) { return get_float(&live_fsr1_sharp); }
int config_live_flex_cancel(void) { return SDL_GetAtomicInt(&live_flex_cancel); }
// The MT ports' comforts (1.0.2.6): [Comforts] SharpenCancel (runtime/hle/flexcancel.h), RewardsNoTimeLimit
// (runtime/hle/rewards.c), EndWait and EndWaitHold (a float's bits; runtime/hle/questend.c)
static SDL_AtomicInt live_sharpen_cancel, live_rewards_no_limit, live_end_wait, live_end_wait_hold;
int config_live_sharpen_cancel(void) { return SDL_GetAtomicInt(&live_sharpen_cancel); }
int config_live_rewards_no_limit(void) { return SDL_GetAtomicInt(&live_rewards_no_limit); }
int config_live_end_wait(void) { return SDL_GetAtomicInt(&live_end_wait); }
float config_live_end_wait_hold(void) { return get_float(&live_end_wait_hold); }
static SDL_AtomicInt live_gen;  // (each publish: config_live_generation)
// [Display] HUDSize (hud_shrink): the saved one, or while the settings menu is open the one being adjusted there
// (config_hud_preview), so the HUD follows the row at once. Up to the first 1.0.2 builds runtime/hud_parts.h read the
// start's config alone: a size saved took a restart
static SDL_AtomicInt live_hud_shrink, live_hud_draft, live_hud_previewing;
int config_live_hud_shrink(void) {
    return SDL_GetAtomicInt(&live_hud_previewing) ? SDL_GetAtomicInt(&live_hud_draft) : SDL_GetAtomicInt(&live_hud_shrink);
}
bool config_hud_preview(const Config *draft) {
    int before = config_live_hud_shrink();
    if (draft) SDL_SetAtomicInt(&live_hud_draft, draft->hud_shrink);
    SDL_SetAtomicInt(&live_hud_previewing, draft != NULL);
    return config_live_hud_shrink() != before;
}
void config_hud_test(int shrink) { SDL_SetAtomicInt(&live_hud_shrink, shrink); }
// [Colour] as the window image's pass reads it each frame (config_live_colour): the saved values, or the settings menu's
// draft while it is open (config_colour_preview)
static SDL_SpinLock colour_lock;
static ColourAdjust colour_saved, colour_draft;
static int vignette_saved, vignette_draft;  // (v11: [Colour] Vignette, beside the filter: config_live_vignette)
static int hdr_saved[2], hdr_draft[2];  // HDRBrightness, HDRHighlights
static bool colour_previewing;
static bool colour_testing;  // (config_colour_test)
static ColourAdjust colour_test;
static ColourAdjust colour_of(const Config *c) {
    ColourAdjust a = {c->colour_hue, c->colour_temperature, c->colour_tint, c->colour_brightness, c->colour_contrast,
                      c->colour_saturation, c->colour_gamma};
    return a;
}
static void publish_colour(const Config *c) {
    ColourAdjust a = colour_of(c);
    SDL_LockSpinlock(&colour_lock);
    colour_saved = a, hdr_saved[0] = c->hdr_brightness, hdr_saved[1] = c->hdr_highlights;
    vignette_saved = c->vignette;
    SDL_UnlockSpinlock(&colour_lock);
}
void config_live_colour(ColourAdjust *out) {
    SDL_LockSpinlock(&colour_lock);
    *out = colour_testing ? colour_test : colour_previewing ? colour_draft : colour_saved;
    SDL_UnlockSpinlock(&colour_lock);
}
void config_colour_test(const int *v) {
    SDL_LockSpinlock(&colour_lock);
    colour_testing = v != NULL;
    if (v) {
        ColourAdjust a = {v[0], v[1], v[2], v[3], v[4], v[5], v[6]};
        colour_test = a;
    }
    SDL_UnlockSpinlock(&colour_lock);
}
void config_live_hdr(int *brightness, int *highlights) {
    SDL_LockSpinlock(&colour_lock);
    const int *v = colour_previewing ? hdr_draft : hdr_saved;
    *brightness = v[0], *highlights = v[1];
    SDL_UnlockSpinlock(&colour_lock);
}
void config_colour_preview(const Config *draft) {
    ColourAdjust a = {0};
    if (draft) a = colour_of(draft);
    SDL_LockSpinlock(&colour_lock);
    colour_previewing = draft != NULL;
    if (draft) colour_draft = a, hdr_draft[0] = draft->hdr_brightness, hdr_draft[1] = draft->hdr_highlights;
    if (draft) vignette_draft = draft->vignette;
    SDL_UnlockSpinlock(&colour_lock);
}
int config_live_vignette(void) {
    SDL_LockSpinlock(&colour_lock);
    const int v = colour_previewing ? vignette_draft : vignette_saved;
    SDL_UnlockSpinlock(&colour_lock);
    return v < 0 ? 0 : v > 100 ? 100 : v;
}
static SDL_SpinLock live_ldn_lock;  // [Multiplayer] Server / Key: read by the network threads (runtime/net/ldn.c)
static char live_ldn_server[sizeof saved.ldn_server], live_ldn_key[sizeof saved.ldn_key];
static XplayLive live_xplay;  // (under live_ldn_lock too: config_live_crossplay)
// A save updates changed hot fields only. Saving the volume must not silently
// remove an unchanged FOV/FPS override supplied by the development environment.
static void publish_live(const Config *c, bool all) {
    if (all || c->fps != saved.fps) set_float(&live_fps, (float)c->fps);
    if (all || c->fov != saved.fov) set_float(&live_fov, c->fov);
    if (all || c->mouse_sensitivity != saved.mouse_sensitivity) set_float(&live_mouse, c->mouse_sensitivity);
    if (all || c->draw_distance != saved.draw_distance) set_float(&live_draw, c->draw_distance);
    if (all || c->fxaa != saved.fxaa) SDL_SetAtomicInt(&live_fxaa, c->fxaa);
    if (all || c->msaa != saved.msaa) SDL_SetAtomicInt(&live_msaa, c->msaa);
    if (all || c->vsync != saved.vsync) SDL_SetAtomicInt(&live_vsync, c->vsync);
    if (all || c->face_buttons != saved.face_buttons) SDL_SetAtomicInt(&live_face, c->face_buttons);
    if (all || c->menu_confirm != saved.menu_confirm) SDL_SetAtomicInt(&live_menu_confirm, c->menu_confirm);
    if (all || c->background_input != saved.background_input) SDL_SetAtomicInt(&live_background, c->background_input);
    if (all || c->combo_window != saved.combo_window) SDL_SetAtomicInt(&live_combo, c->combo_window);
    if (all || strcmp(c->chat_key, saved.chat_key))
        SDL_SetAtomicInt(&live_chat_key, *c->chat_key ? (int)SDL_GetScancodeFromName(c->chat_key) : 0);
    if (all || c->fxaa_mode != saved.fxaa_mode) SDL_SetAtomicInt(&live_fxaa_mode, c->fxaa_mode);
    if (all || c->smooth_gradients != saved.smooth_gradients) SDL_SetAtomicInt(&live_smooth, c->smooth_gradients);
    if (all || c->discord != saved.discord) SDL_SetAtomicInt(&live_discord, c->discord);
    if (all || c->discord_hunter != saved.discord_hunter) SDL_SetAtomicInt(&live_discord_hunter, c->discord_hunter);
    if (all || c->touch_controls != saved.touch_controls) SDL_SetAtomicInt(&live_touch, c->touch_controls);
    if (all || c->touch_hud != saved.touch_hud) SDL_SetAtomicInt(&live_touch_hud, c->touch_hud);
    for (int i = 0; i < TB_COUNT; i++) SDL_SetAtomicInt(&live_touch_show[i], c->touch_show[i]);
    for (int i = 0; i < INI_COMBOS; i++) SDL_SetAtomicInt(&live_touch_combo[i], (int)config_combo_mask(c->touch_combo[i]));
    for (int i = 0; i < TOUCH_COMBOS; i++) SDL_SetAtomicInt(&live_touch_combo_pad[i], c->touch_combo_pad[i]);
    SDL_SetAtomicInt(&live_item_wheel_pad, c->item_wheel_pad);
    if (all || c->lock_on != saved.lock_on) SDL_SetAtomicInt(&live_lock_on, c->lock_on);
    if (all || c->gyro_aim != saved.gyro_aim) SDL_SetAtomicInt(&live_gyro_aim, c->gyro_aim);
    if (all || c->gyro_sensitivity != saved.gyro_sensitivity) set_float(&live_gyro_sens, c->gyro_sensitivity);
    if (all || c->mouse_menus != saved.mouse_menus) SDL_SetAtomicInt(&live_mouse_menus, c->mouse_menus);
    if (all || c->touch_camera != saved.touch_camera) set_float(&live_touch_cam, c->touch_camera);
    if (all || c->touch_cam_smooth != saved.touch_cam_smooth) SDL_SetAtomicInt(&live_touch_cam_smooth, c->touch_cam_smooth);
    if (all || c->camera_shake != saved.camera_shake) SDL_SetAtomicInt(&live_camera_shake, c->camera_shake);
    if (all || c->stick_deadzone != saved.stick_deadzone) SDL_SetAtomicInt(&live_stick_deadzone, c->stick_deadzone);
    if (all || c->touch_opacity != saved.touch_opacity) set_float(&live_touch_opacity, c->touch_opacity);
    if (all || c->touch_vibration != saved.touch_vibration) SDL_SetAtomicInt(&live_touch_vibration, c->touch_vibration);
    if (all || c->phone_rumble != saved.phone_rumble) SDL_SetAtomicInt(&live_phone_rumble, c->phone_rumble);
    if (all || c->show_stats != saved.show_stats) SDL_SetAtomicInt(&live_show_stats, c->show_stats);
    if (all || c->stats_size != saved.stats_size) SDL_SetAtomicInt(&live_stats_size, c->stats_size);
    if (all || c->pause_background != saved.pause_background) SDL_SetAtomicInt(&live_pause_bg, c->pause_background);
    if (all || c->pause_menu != saved.pause_menu) SDL_SetAtomicInt(&live_pause_menu, c->pause_menu);
    if (all || c->shadows != saved.shadows) SDL_SetAtomicInt(&live_shadows, c->shadows);
    if (all || c->bloom != saved.bloom) SDL_SetAtomicInt(&live_bloom, c->bloom);
    if (all || c->dof != saved.dof) SDL_SetAtomicInt(&live_dof, c->dof);
    if (all || c->frame_gen != saved.frame_gen) SDL_SetAtomicInt(&live_frame_gen, c->frame_gen);
    if (all || c->upscale_sharp != saved.upscale_sharp) SDL_SetAtomicInt(&live_upscale_sharp, c->upscale_sharp);
    if (all || c->fsr1_sharpness != saved.fsr1_sharpness) set_float(&live_fsr1_sharp, c->fsr1_sharpness);
    if (all || c->grass != saved.grass) SDL_SetAtomicInt(&live_grass, c->grass);
    if (all || c->near_leaves != saved.near_leaves) SDL_SetAtomicInt(&live_near_leaves, c->near_leaves);
    if (all || c->weapon_tree_reveal != saved.weapon_tree_reveal) SDL_SetAtomicInt(&live_tree_reveal, c->weapon_tree_reveal);
    if (all || c->flex_cancel != saved.flex_cancel) SDL_SetAtomicInt(&live_flex_cancel, c->flex_cancel);
    if (all || c->sharpen_cancel != saved.sharpen_cancel) SDL_SetAtomicInt(&live_sharpen_cancel, c->sharpen_cancel);
    if (all || c->rewards_no_limit != saved.rewards_no_limit) SDL_SetAtomicInt(&live_rewards_no_limit, c->rewards_no_limit);
    if (all || c->end_wait != saved.end_wait) SDL_SetAtomicInt(&live_end_wait, c->end_wait);
    if (all || c->end_wait_hold != saved.end_wait_hold) set_float(&live_end_wait_hold, c->end_wait_hold);
    if (all || c->effects != saved.effects) SDL_SetAtomicInt(&live_effects, c->effects);
    if (all || c->reverb != saved.reverb) SDL_SetAtomicInt(&live_reverb, c->reverb);
    if (all || c->online_notice != saved.online_notice) SDL_SetAtomicInt(&live_online_notice, c->online_notice);
    if (all || c->send_all_rewards != saved.send_all_rewards) SDL_SetAtomicInt(&live_send_all_rewards, c->send_all_rewards);
    if (all || c->gather_all != saved.gather_all) SDL_SetAtomicInt(&live_gather_all, c->gather_all);
    if (all || c->monsters_on_map != saved.monsters_on_map) SDL_SetAtomicInt(&live_monsters_on_map, c->monsters_on_map);
    if (all || c->damage_numbers != saved.damage_numbers) SDL_SetAtomicInt(&live_damage_numbers, c->damage_numbers);
    if (all || c->number_size != saved.number_size) SDL_SetAtomicInt(&live_number_size, c->number_size);
    if (all || c->number_colour != saved.number_colour) SDL_SetAtomicInt(&live_number_colour, c->number_colour);
    if (all || c->number_style != saved.number_style) SDL_SetAtomicInt(&live_number_style, c->number_style);
    if (all || c->monster_bars != saved.monster_bars) SDL_SetAtomicInt(&live_monster_bars, c->monster_bars);
    if (all || c->ps1_filter != saved.ps1_filter) SDL_SetAtomicInt(&live_ps1_filter, c->ps1_filter);
    if (all || c->text_outline != saved.text_outline) SDL_SetAtomicInt(&live_text_outline, c->text_outline);
    if (all || c->hud_shrink != saved.hud_shrink) SDL_SetAtomicInt(&live_hud_shrink, c->hud_shrink);
    for (int i = 0; i < BINDS; i++)
        for (int k = 0; k < BIND_KEYS; k++)
            if (all || c->binds[i][k] != saved.binds[i][k]) SDL_SetAtomicInt(&live_binds[i][k], c->binds[i][k]);
    if (all || strcmp(c->ldn_server, saved.ldn_server) || strcmp(c->ldn_key, saved.ldn_key)) {
        SDL_LockSpinlock(&live_ldn_lock);
        if (all || strcmp(c->ldn_server, saved.ldn_server)) memcpy(live_ldn_server, c->ldn_server, sizeof live_ldn_server);
        if (all || strcmp(c->ldn_key, saved.ldn_key)) memcpy(live_ldn_key, c->ldn_key, sizeof live_ldn_key);
        SDL_UnlockSpinlock(&live_ldn_lock);
    }
    {  // crossplay (runtime/net/xroom.c, ryuldn.c)
        XplayLive x = {c->crossplay};
        SDL_strlcpy(x.room, c->xroom, sizeof x.room);
        SDL_strlcpy(x.password, c->xroom_password, sizeof x.password);
        SDL_strlcpy(x.nick, c->xnick, sizeof x.nick);
        SDL_strlcpy(x.ryu_server, c->ryu_server, sizeof x.ryu_server);
        SDL_strlcpy(x.ryu_passphrase, c->ryu_passphrase, sizeof x.ryu_passphrase);
        x.host = c->xroom_host, x.host_port = c->xroom_host_port;
        SDL_LockSpinlock(&live_ldn_lock);
        live_xplay = x;
        SDL_UnlockSpinlock(&live_ldn_lock);
    }
    publish_colour(c);
    SDL_AddAtomicInt(&live_gen, 1);
}
// Counts the live settings' publishes (a save, the start): what is drawn from them may change when it moves
int config_live_generation(void) { return SDL_GetAtomicInt(&live_gen); }
void config_store_loaded(const Config *c) {
    publish_live(c, !have_saved);
    saved = *c; have_saved = true;
    SDL_SetAtomicInt(&language, c->language);
    SDL_SetAtomicInt(&volume, c->volume);
    SDL_SetAtomicInt(&mute_in_background, c->mute_in_background);
    SDL_SetAtomicInt(&confirm_exit, c->confirm_exit);
}
void config_runtime_init(const Config *effective) {
    startup = saved; runtime_ready = true;
    // (FSR does the anti-aliasing, and Low-end mode has neither MSAA nor FXAA; a desktop's Low-end mode keeps FXAA, only
    // Toaster and Brick leave it out: config.c)
    runtime_no_msaa = effective->fsr != 0 || effective->low_end;
#ifdef __ANDROID__
    runtime_no_fxaa = runtime_no_msaa;
#else
    runtime_no_fxaa = effective->fsr != 0 || effective->low_end >= LOW_END_TOASTER;
#endif
    publish_live(effective, true);
    const char *override = getenv("MHGU_FRAMERATE");
    if (override && *override) {
        float f = strtof(override, NULL);
        if (!(f >= FPS_MIN)) f = FPS_MIN;
        if (f > FPS_MAX) f = FPS_MAX;
        set_float(&live_fps, f);
    }
}
float config_live_fps(void) { return get_float(&live_fps); }
float config_live_fov(void) { return get_float(&live_fov); }
float config_live_mouse_sensitivity(void) { return get_float(&live_mouse); }
float config_live_draw_distance(void) { return get_float(&live_draw); }
int config_live_fxaa(void) { return runtime_no_fxaa ? 0 : SDL_GetAtomicInt(&live_fxaa); }
int config_live_msaa(void) { return runtime_no_msaa ? 1 : SDL_GetAtomicInt(&live_msaa); }
int config_live_vsync(void) { return SDL_GetAtomicInt(&live_vsync); }
int config_live_menu_confirm(void) { return SDL_GetAtomicInt(&live_menu_confirm); }
int config_live_face_buttons(void) { return SDL_GetAtomicInt(&live_face); }
int config_live_background_input(void) { return SDL_GetAtomicInt(&live_background); }
int config_live_combo_window(void) { return SDL_GetAtomicInt(&live_combo); }
int config_live_chat_key(void) { return SDL_GetAtomicInt(&live_chat_key); }
int config_live_fxaa_mode(void) { return SDL_GetAtomicInt(&live_fxaa_mode); }
int config_live_smooth_gradients(void) { return SDL_GetAtomicInt(&live_smooth); }
int config_live_discord(void) { return SDL_GetAtomicInt(&live_discord); }
int config_live_discord_hunter(void) { return SDL_GetAtomicInt(&live_discord_hunter); }
int config_live_touch_controls(void) { return SDL_GetAtomicInt(&live_touch); }
int config_live_touch_hud(void) { return SDL_GetAtomicInt(&live_touch_hud); }
int config_live_lock_on(void) { return SDL_GetAtomicInt(&live_lock_on); }
int config_live_gyro_aim(void) { return SDL_GetAtomicInt(&live_gyro_aim); }
float config_live_gyro_sensitivity(void) { return get_float(&live_gyro_sens); }
#ifdef __ANDROID__
int config_live_mouse_menus(void) { return 0; }
#else
int config_live_mouse_menus(void) { return SDL_GetAtomicInt(&live_mouse_menus); }
#endif
int config_live_touch_show(int button) { return SDL_GetAtomicInt(&live_touch_show[button]); }
uint32_t config_live_touch_combo(int index) {
    return index >= 0 && index < INI_COMBOS ? (uint32_t)SDL_GetAtomicInt(&live_touch_combo[index]) : 0;
}
int config_live_touch_combo_pad(int index) { return SDL_GetAtomicInt(&live_touch_combo_pad[index]); }
int config_live_item_wheel_pad(void) { return SDL_GetAtomicInt(&live_item_wheel_pad); }

// The names of a combined button's parts, in BTN_* order (hle/input.h)
static const char *const COMBO_NAMES[16] = {"A", "B", "X", "Y", "L3", "R3", "L", "R", "ZL", "ZR", "Plus", "Minus", "Left", "Up", "Right", "Down"};
uint32_t config_combo_mask(const char *text) {
    uint32_t mask = 0;
    while (*text) {
        const char *end = strchr(text, '+');
        size_t n = end ? (size_t)(end - text) : strlen(text);
        bool known = false;
        for (int i = 0; i < 16; i++)
            if (strlen(COMBO_NAMES[i]) == n && !strncmp(text, COMBO_NAMES[i], n)) mask |= 1u << i, known = true;
        if (!known) return 0;
        text += n + (end ? 1 : 0);
    }
    return mask;
}
void config_combo_text(uint32_t mask, char *out, size_t size) {
    size_t n = 0;
    out[0] = 0;
    for (int i = 0; i < 16; i++)
        if (mask >> i & 1) n += (size_t)snprintf(out + n, size - n, "%s%s", n ? "+" : "", COMBO_NAMES[i]);
}
float config_live_touch_camera(void) { return get_float(&live_touch_cam); }
int config_live_touch_cam_smooth(void) { return SDL_GetAtomicInt(&live_touch_cam_smooth); }
int config_live_camera_shake(void) { return SDL_GetAtomicInt(&live_camera_shake); }
int config_live_stick_deadzone(void) { return SDL_GetAtomicInt(&live_stick_deadzone); }
float config_live_touch_opacity(void) { return get_float(&live_touch_opacity); }
int config_live_touch_vibration(void) { return SDL_GetAtomicInt(&live_touch_vibration); }
int config_live_phone_rumble(void) { return SDL_GetAtomicInt(&live_phone_rumble); }
int config_live_show_stats(void) { return SDL_GetAtomicInt(&live_show_stats); }
int config_live_stats_size(void) { return SDL_GetAtomicInt(&live_stats_size); }
int config_live_pause_background(void) { return SDL_GetAtomicInt(&live_pause_bg); }
int config_live_pause_menu(void) { return SDL_GetAtomicInt(&live_pause_menu); }
int config_live_shadows(void) { return SDL_GetAtomicInt(&live_shadows); }
int config_live_bloom(void) { return SDL_GetAtomicInt(&live_bloom); }
int config_live_dof(void) { return SDL_GetAtomicInt(&live_dof); }
int config_live_frame_gen(void) { return SDL_GetAtomicInt(&live_frame_gen); }
int config_live_upscale_sharp(void) { return SDL_GetAtomicInt(&live_upscale_sharp); }
void config_upscale_test(int sharp) { SDL_SetAtomicInt(&live_upscale_sharp, sharp >= 0 && sharp <= UPSCALE_SGSR1 ? sharp : 0); }
int config_live_grass(void) { return SDL_GetAtomicInt(&live_grass); }
int config_live_near_leaves(void) { return SDL_GetAtomicInt(&live_near_leaves); }
int config_live_weapon_tree_reveal(void) { return SDL_GetAtomicInt(&live_tree_reveal); }
int config_live_effects(void) { return SDL_GetAtomicInt(&live_effects); }
int config_live_reverb(void) { return SDL_GetAtomicInt(&live_reverb); }
int config_live_send_all_rewards(void) { return SDL_GetAtomicInt(&live_send_all_rewards); }
int config_live_gather_all(void) { return SDL_GetAtomicInt(&live_gather_all); }
// [Graphics] PS1Filter (nvn/vulkan/exec.c, ps1.c and fsr.c read it each frame)
int config_live_ps1_filter(void) { return SDL_GetAtomicInt(&live_ps1_filter); }
int config_live_text_outline(void) { return SDL_GetAtomicInt(&live_text_outline); }
void config_ps1_test(int on) { SDL_SetAtomicInt(&live_ps1_filter, on ? 1 : 0); }
void config_near_leaves_test(int on) { SDL_SetAtomicInt(&live_near_leaves, on ? 1 : 0); }
void config_text_outline_test(int on) { SDL_SetAtomicInt(&live_text_outline, on ? 1 : 0); }
// [Hunting Aids] (runtime/hunt_aids.h: runtime/hle/huntaids.c and runtime/hunt_overlay.cpp read them each frame)
int config_live_monsters_on_map(void) { return SDL_GetAtomicInt(&live_monsters_on_map); }
int config_live_damage_numbers(void) { return SDL_GetAtomicInt(&live_damage_numbers); }
int config_live_number_size(void) { return SDL_GetAtomicInt(&live_number_size); }
int config_live_number_colour(void) { return SDL_GetAtomicInt(&live_number_colour); }
int config_live_number_style(void) { return SDL_GetAtomicInt(&live_number_style); }
int config_live_monster_bars(void) { return SDL_GetAtomicInt(&live_monster_bars); }
void config_huntaids_test(int map, int numbers, int bars, int size, int colour, int style) {
    SDL_SetAtomicInt(&live_monsters_on_map, map), SDL_SetAtomicInt(&live_damage_numbers, numbers);
    SDL_SetAtomicInt(&live_monster_bars, bars);
    if (size >= 0) SDL_SetAtomicInt(&live_number_size, size);
    if (colour >= 0) SDL_SetAtomicInt(&live_number_colour, colour);
    if (style >= 0) SDL_SetAtomicInt(&live_number_style, style);
}
int config_live_online_notice(void) { return SDL_GetAtomicInt(&live_online_notice); }
// (config.c: a test run's MHGU_SHADOWS, MHGU_BLOOM, MHGU_GRASS, MHGU_FPS_LIMIT, after the file: live, not saved)
void config_live_test(const Config *c) {
    SDL_SetAtomicInt(&live_shadows, c->shadows);
    SDL_SetAtomicInt(&live_bloom, c->bloom);
    SDL_SetAtomicInt(&live_dof, c->dof);
    SDL_SetAtomicInt(&live_grass, c->grass);
    SDL_SetAtomicInt(&live_near_leaves, c->near_leaves);
    SDL_SetAtomicInt(&live_effects, c->effects);
    set_float(&live_fps, (float)c->fps);
}
int config_live_bind(int bind, int slot) { return SDL_GetAtomicInt(&live_binds[bind][slot]); }
void config_live_ldn(char *server, size_t server_size, char *key, size_t key_size) {
    SDL_LockSpinlock(&live_ldn_lock);
    if (server) SDL_strlcpy(server, live_ldn_server, server_size);
    if (key) SDL_strlcpy(key, live_ldn_key, key_size);
    SDL_UnlockSpinlock(&live_ldn_lock);
}
void config_live_crossplay(XplayLive *out) {
    SDL_LockSpinlock(&live_ldn_lock);
    *out = live_xplay;
    SDL_UnlockSpinlock(&live_ldn_lock);
}
int config_language(void) { return SDL_GetAtomicInt(&language); }
Config config_editable(void) { return saved; }
float config_audio_gain(void) {
    if (SDL_GetAtomicInt(&mute_in_background) && !SDL_GetAtomicInt(&window_focused)) return 0.0f;
    return SDL_GetAtomicInt(&volume) / 100.0f;
}
void config_window_focus(bool focused) { SDL_SetAtomicInt(&window_focused, focused); }
bool config_confirm_exit(void) { return SDL_GetAtomicInt(&confirm_exit) != 0; }
bool config_restart_required(const Config *c) {
    if (!runtime_ready) return false;
#ifdef __ANDROID__  // (UpscaleFilter FSR1 without Low-end mode or FSR: the HUD's own picture, made at the start, config.c fsr1_hud)
    if (!c->low_end && !c->fsr && UPSCALE_REBUILDS(c->upscale_sharp) != UPSCALE_REBUILDS(startup.upscale_sharp)) return true;
#endif
    if (c->hp.quests < 0 || c->hp.quests > HP_QUESTS_MAX) return true;
    for (int i = 0; i < g_nsettings; i++) {
        const ConfigSetting *s = &g_settings[i];
        if (s->restart && (!config_valid(s, c) || !config_equal(s, c, &startup))) return true;
    }
    return c->hp.quests != startup.hp.quests ||
        memcmp(c->hp.quest, startup.hp.quest, sizeof c->hp.quest[0] * (size_t)c->hp.quests);
}

static bool fail(char *error, size_t size, const char *message) {
    if (size) snprintf(error, size, "%s", message);
    return false;
}
static bool factor_valid(float f) { return isfinite(f) && f >= HP_SCALE_MIN && f <= HP_SCALE_MAX; }
bool config_validate(const Config *c, char *error, size_t size) {
    for (int i = 0; i < g_nsettings; i++)
        if (!config_valid(&g_settings[i], c)) return fail(error, size, g_settings[i].error);
    if (c->hp.quests < 0 || c->hp.quests > HP_QUESTS_MAX)
        return fail(error, size, "Invalid village HP or quest override count.");
    for (int i = 0; i < c->hp.quests; i++) {
        if (!c->hp.quest[i].quest) return fail(error, size, "Quest IDs must be greater than zero.");
        for (int j = 0; j < i; j++)
            if (c->hp.quest[j].quest == c->hp.quest[i].quest) return fail(error, size, "Duplicate quest ID.");
        for (int j = 0; j < 4; j++)
            if (!factor_valid(c->hp.quest[i].scale[j])) return fail(error, size, "Quest HP factors must be 0.05-20.");
    }
    if (size) *error = 0;
    return true;
}

// What config_save writes: a setting of the table (setting) or a Quest<number>, RecentServer<n> or RecentKey<n> entry
// (setting NULL)
typedef struct { const ConfigSetting *setting; const char *section; char key[64], value[256]; bool seen; } Entry;
// (every setting of g_settings, 172 now, 174 on a desktop (1.0.1: the log says "[settings] N of 174" on a PC), the quests set apart, the servers and keys remembered)
#define ENTRY_MAX (HP_QUESTS_MAX + 256 + 2 * LDN_RECENT)  // (1.0.2: about 30 more: the colour presets, FSR 1, the HUD size, combined buttons 7 to 15...)
// A RecentServer<n> / RecentKey<n> line's key, normalized: what config_save writes again or leaves out
static bool recent_key(const char *normalized) {
    size_t at = !strncmp(normalized, "recentserver", 12) ? 12 : !strncmp(normalized, "recentkey", 9) ? 9 : 0;
    return at && isdigit((unsigned char)normalized[at]);
}
static void normalize(const char *s, char *out, size_t size) {
    size_t n = 0;
    for (; *s && n + 1 < size; s++)
        if (!isspace((unsigned char)*s) && *s != '_' && *s != '-') out[n++] = (char)tolower((unsigned char)*s);
    out[n] = 0;
}
static void flush_section(FILE *out, Entry *entries, int n, const char *section, const char *newline) {
    for (int i = 0; i < n; i++)
        if (!entries[i].seen && !strcasecmp(entries[i].section, section)) {
            fprintf(out, "%s = %s%s", entries[i].key, entries[i].value, newline);
            entries[i].seen = true;
        }
}
// The entry a "key = value" line is for (NULL: none of them)
static Entry *entry_of(Entry *entries, int n, const char *key) {
    const ConfigSetting *s = config_setting(key);
    char normalized[128], other[128];
    normalize(key, normalized, sizeof normalized);
    for (int i = 0; i < n; i++) {
        if (s ? entries[i].setting == s : !entries[i].setting && (normalize(entries[i].key, other, sizeof other),
                                                                   !strcmp(normalized, other)))
            return &entries[i];
    }
    return NULL;
}
// A line that already says what c has (in its own spelling: "21:9", "1.0", "Borderless Window") stays as it is.
static bool line_says(const Entry *e, const char *eq, const Config *c) {
    if (!e->setting) return false;
    char value[256];
    snprintf(value, sizeof value, "%.*s", (int)strcspn(eq + 1, ";#\r\n"), eq + 1);
    char *v = value, *end = value + strlen(value);
    while (isspace((unsigned char)*v)) v++;
    while (end > v && isspace((unsigned char)end[-1])) *--end = 0;
    Config read = *c;
    return config_parse(e->setting, v, &read) && config_equal(e->setting, &read, c);
}
bool config_save(const Config *c, char *error, size_t error_size) {
    if (!config_validate(c, error, error_size)) return false;
    static Entry entries[ENTRY_MAX];  // (big: off the stack)
    int n = 0;
    if (g_nsettings + c->hp.quests + 2 * LDN_RECENT > ENTRY_MAX)
        return fail(error, error_size, "Too many settings to save (ENTRY_MAX).");
    for (int i = 0; i < g_nsettings; i++) {
        Entry *e = &entries[n++];
        e->setting = &g_settings[i], e->section = g_settings[i].section, e->seen = false;
        snprintf(e->key, sizeof e->key, "%.*s", (int)strcspn(g_settings[i].key, "|"), g_settings[i].key);
        config_format(&g_settings[i], c, e->value, sizeof e->value);
    }
    for (int i = 0; i < c->hp.quests; i++) {
        Entry *e = &entries[n++];
        const float *v = c->hp.quest[i].scale;
        e->setting = NULL, e->section = "Monster HP", e->seen = false;
        snprintf(e->key, sizeof e->key, "Quest%u", c->hp.quest[i].quest);
        snprintf(e->value, sizeof e->value, "%g, %g, %g, %g", (double)v[0], (double)v[1], (double)v[2], (double)v[3]);
    }
    for (int list = 0; list < 2; list++)  // (the remembered ones, at the end of [Multiplayer]: only those there are)
        for (int i = 0, kept = 0; i < LDN_RECENT; i++) {
            const char *v = list ? c->ldn_recent_key[i] : c->ldn_recent_server[i];
            if (!*v || strpbrk(v, "\r\n;#")) continue;
            Entry *e = &entries[n++];
            e->setting = NULL, e->section = "Multiplayer", e->seen = false;
            snprintf(e->key, sizeof e->key, "%s%d", list ? "RecentKey" : "RecentServer", ++kept);
            snprintf(e->value, sizeof e->value, "%s", v);
        }
    char path[1100];
    config_path(path, sizeof path);
    char temp[1200];
    if (snprintf(temp, sizeof temp, "%s.settings-%llu.tmp", path, (unsigned long long)SDL_GetTicksNS()) >= (int)sizeof temp)
        return fail(error, error_size, "Settings path is too long.");
    FILE *in = fopen(path, "rb");
    if (!in && errno != ENOENT) return fail(error, error_size, "Cannot read the existing settings file.");
    FILE *out = fopen(temp, "wbx");
    if (!out) { if (in) fclose(in); return fail(error, error_size, "Cannot create a temporary settings file."); }
    char line[4096], section[128] = "";
    const char *newline = "\n";
    bool ok = true, ended_line = true;
    while (in && fgets(line, sizeof line, in)) {
        size_t len = strlen(line);
        if (!strchr(line, '\n') && !feof(in)) { ok = false; break; } // never truncate an unknown line
        if (strstr(line, "\r\n")) newline = "\r\n";
        char *s = line; while (isspace((unsigned char)*s)) s++;
        if (*s == '[' && strchr(s, ']')) {
            flush_section(out, entries, n, section, newline);
            snprintf(section, sizeof section, "%.*s", (int)(strchr(s, ']') - s - 1), s + 1);
        }
        char *eq = (*s && *s != ';' && *s != '#' && *s != '[') ? strchr(s, '=') : NULL;
        bool handled = false;
        if (eq) {
            char key[128];
            snprintf(key, sizeof key, "%.*s", (int)(eq - s), s);
            char *k = key + strlen(key);
            while (k > key && isspace((unsigned char)k[-1])) *--k = 0;
            Entry *e = entry_of(entries, n, key);
            if (e) {
                const char *comment = strpbrk(eq + 1, ";#");
                if (line_says(e, eq, c)) fputs(line, out);
                else if (comment) fprintf(out, "%.*s %s %s", (int)(eq - line + 1), line, e->value, comment);
                else fprintf(out, "%.*s %s%s", (int)(eq - line + 1), line, e->value, newline);
                e->seen = true; handled = true; ended_line = true;
            } else {
                // Removing an override must remove its old value, including duplicate entries.
                char normalized[128];
                normalize(key, normalized, sizeof normalized);
                if (!strncmp(normalized, "quest", 5) && isdigit((unsigned char)normalized[5])) handled = true;
                if (recent_key(normalized)) handled = true;  // (one taken out of its list: its line goes too)
            }
        }
        if (!handled) { fputs(line, out); ended_line = len && line[len - 1] == '\n'; }
    }
    if (in) { if (ferror(in)) ok = false; fclose(in); }
    if (!ended_line) fputs(newline, out);
    flush_section(out, entries, n, section, newline);
    for (int i = 0; i < n; i++) if (!entries[i].seen) {
        fprintf(out, "%s[%s]%s", newline, entries[i].section, newline);
        flush_section(out, entries, n, entries[i].section, newline);
    }
    if (fflush(out) || ferror(out)) ok = false;
#ifdef _WIN32
    if (_commit(_fileno(out))) ok = false;
#else
    if (fsync(fileno(out))) ok = false;
#endif
    if (fclose(out)) ok = false;
    if (ok) {
#ifdef _WIN32
        ok = MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        ok = rename(temp, path) == 0;
#endif
    }
    if (!ok) { remove(temp); return fail(error, error_size, "Could not save settings; the previous file was kept."); }
    if (have_saved) diag_settings_changed(&saved, c);  // (the log: what changed, with the session's time)
    config_store_loaded(c);
    return true;
}
