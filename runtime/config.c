// Player settings (config.h): mhgurecomp.ini in the game folder (next to the executable, or MHGU_HOME; with a game
// folder argument, the current folder). A missing file is written with the defaults, so
// deleting it resets everything; keys that are missing or not understood keep their defaults (the log says which).
//   MHGU_CONFIG=<path>   another settings file
//   MHGU_WINDOW=WxH      windowed at that size, MHGU_RENDER=WxH  3D resolution, MHGU_MSAA=1|2|4|8, MHGU_FXAA=0|1,
//                        MHGU_RT16=0|1 (SmoothGradients), MHGU_PAD_POSITIONAL=0|1 (test runs; override the file)
#include <ctype.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <SDL3/SDL.h>

#include "config.h"
#include "colour_filter.h"
#include "rt.h"

#include "keymap.h"

// (by BIND_*: one left out has no key, as the combined buttons'. A PC's, for playing on the keyboard alone too: Left
// Shift is R, running while moving, E is Y, sheathing and using items, F is A, talking, opening, gathering and confirming
// in the game's menus (where the move keys are the d-pad: host_input.c), first so that A's name is F wherever one is
// shown; a right click is A too, but outside the game's menus and dialogs only with the weapon out, an attack
// (host_input.c mouse_a_ok). R is X too (in the game's menus a left click is A, runtime/hle/mousemenu.c, and some ask
// for X: Create Hub), M is the left stick's click, the minimap, and Left Ctrl walks; a phone's keyboard as before.
// [Keybinds] in DEFAULT_INI says the same)
#ifdef __ANDROID__
#define DEFAULT_WALK_KEY {SDL_SCANCODE_LSHIFT}
#define DEFAULT_A_KEYS {KEY_MOUSE + SDL_BUTTON_RIGHT}
#define DEFAULT_X_KEYS {KEY_MOUSE + SDL_BUTTON_LEFT}
#define DEFAULT_Y_KEYS {SDL_SCANCODE_R, KEY_MOUSE + SDL_BUTTON_MIDDLE}
#define DEFAULT_R_KEYS {SDL_SCANCODE_E}
#define DEFAULT_L3_KEYS {SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL}
#else
#define DEFAULT_WALK_KEY {SDL_SCANCODE_LCTRL}
#define DEFAULT_A_KEYS {SDL_SCANCODE_F, KEY_MOUSE + SDL_BUTTON_RIGHT}
#define DEFAULT_X_KEYS {KEY_MOUSE + SDL_BUTTON_LEFT, SDL_SCANCODE_R}
#define DEFAULT_Y_KEYS {SDL_SCANCODE_E, KEY_MOUSE + SDL_BUTTON_MIDDLE}
#define DEFAULT_R_KEYS {SDL_SCANCODE_LSHIFT}
#define DEFAULT_L3_KEYS {SDL_SCANCODE_M, SDL_SCANCODE_RCTRL}
#endif
#define DEFAULT_BINDS {[BIND_MOVE_UP] = {SDL_SCANCODE_W}, [BIND_MOVE_DOWN] = {SDL_SCANCODE_S},                         \
    [BIND_MOVE_LEFT] = {SDL_SCANCODE_A}, [BIND_MOVE_RIGHT] = {SDL_SCANCODE_D}, [BIND_WALK] = DEFAULT_WALK_KEY,         \
    [BIND_CAM_UP] = {SDL_SCANCODE_I}, [BIND_CAM_DOWN] = {SDL_SCANCODE_K}, [BIND_CAM_LEFT] = {SDL_SCANCODE_J},          \
    [BIND_CAM_RIGHT] = {SDL_SCANCODE_L}, [BIND_A] = DEFAULT_A_KEYS, [BIND_B] = {SDL_SCANCODE_SPACE},                   \
    [BIND_X] = DEFAULT_X_KEYS, [BIND_Y] = DEFAULT_Y_KEYS,                                                              \
    [BIND_L] = {SDL_SCANCODE_Q}, [BIND_R] = DEFAULT_R_KEYS, [BIND_ZL] = {SDL_SCANCODE_TAB},                           \
    [BIND_ZR] = {SDL_SCANCODE_T}, [BIND_PLUS] = {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER},                        \
    [BIND_MINUS] = {SDL_SCANCODE_BACKSPACE}, [BIND_DPAD_UP] = {SDL_SCANCODE_UP}, [BIND_DPAD_DOWN] = {SDL_SCANCODE_DOWN}, \
    [BIND_DPAD_LEFT] = {SDL_SCANCODE_LEFT}, [BIND_DPAD_RIGHT] = {SDL_SCANCODE_RIGHT},                                 \
    [BIND_LSTICK] = DEFAULT_L3_KEYS, [BIND_RSTICK] = {SDL_SCANCODE_LALT, SDL_SCANCODE_RALT},                          \
    [BIND_ITEM_LEFT] = {KEY_WHEEL_UP}, [BIND_ITEM_RIGHT] = {KEY_WHEEL_DOWN}, [BIND_ITEM_WHEEL] = {SDL_SCANCODE_G}}
_Static_assert(BIND_COMBO15 - BIND_COMBO1 + 1 == TOUCH_COMBOS, "a keybind for each combined button");
// (the screen's own size, full screen, on a phone and on a PC: the game at the display's resolution, not a smaller
// picture made bigger)
#define CONFIG_DEFAULT_SIZE 0, 0
#ifdef __ANDROID__
#define CONFIG_DEFAULT_FXAA 0  // (as the new mhgurecomp.ini says: the first run, before that file is read, too)
#else
#define CONFIG_DEFAULT_FXAA 1
#endif
#define CONFIG_DEFAULT_VALUES DISPLAY_BORDERLESS, CONFIG_DEFAULT_SIZE, 0, 0, 60, 1, 1, CONFIG_DEFAULT_FXAA, FACE_POSITION, 39500, "", 0, 1, 1, {{1, 1, 1, 1}, 2}, 1.0f, 0.0f, 1.0f, UI_CENTER, 1, 100, 0, 0, 100, MENU_CONFIRM_ORIGINAL, 1, 0, FSR_NATIVE, 0.8f, 0.8f, 1, 0.9f, 1, FSR_UP_3, UPDATES_ON, 1, 1.0f, 0, COMBO_LENIENT, "", "", "/", FXAA_ORIGINAL, 0, DEFAULT_BINDS, THEME_BLUE, 1, 1, 1, TOUCH_AUTO, 1, 1.0f, 0.8f, 100, 1, 1, 0, 1, 0, 1, \
    1, 0, 1, 1, TOUCH_SHOW_DEFAULT, 0, {{0}}, {PADB_NONE}, "Auto", 0, 1, 1, 1, 0, 1, {{0}}, {{0}}, 0, 1.0f, 1, .end_wait_hold = 1.0f, .dof = 1, \
    .mods_warning = 1, .stick_deadzone = 10
// (in Config's order, config.h: a new field there needs its value here, in its place - shadows, adreno_fix, bloom, reverb before
// touch_show: without them the touch buttons' defaults moved two places and most buttons were off; after touch_show the
// thank-you not shown yet, then the combined buttons, none, gpu, the menu's hint not seen yet, the mouse in the game's
// menus, the grass, the lock-on's buttons shown, the notice about playing online not shown yet, the pause in the menu, and
// no hub server or matchmaking key remembered yet; the gyro's aim off, at its usual sensitivity; the effects drawn. The fields
// after it are zero by default, with no value here: crossplay off, the rewards sent one at a time, as the game does, no
// smoothing of a drag's turn and no camera shake; but the end of the wait's hold, 1 s, by its name: config.h; so 1.1's depth
// of field drawn, the notice about mods on, and a controller's dead zone of 10 %)
Config g_config = {CONFIG_DEFAULT_VALUES};
Config config_defaults(void) { Config c = {CONFIG_DEFAULT_VALUES}; return c; }
uint32_t g_render_size[2] = {1920, 1080};
float g_render_aspect = 16.0f / 9.0f;
float g_fov_scale = 1.0f;
uint32_t g_ui_size[2] = {1280, 720};
float g_ui_anchor_aspect = 16.0f / 9.0f;
uint32_t g_fsr_output[2];
int g_scaled_3d;
const char *g_fsr_unavailable;
float g_fsr_lod_bias;
const char *g_fsr4_fallback;
const char *g_xess_fallback;

static const char DEFAULT_INI[] =
    "; MHGU Recomp settings. Delete this file to reset to default settings, the file is regenerated.\n"
    "\n"
    "[Display]\n"
    "; Fullscreen, Windowed, Borderless\n"
    "Mode = Borderless\n"
    "\n"
    "; Resolution (WxH), or Desktop: the screen's own\n"
    "Resolution = Desktop\n"
    "\n"
    "; Rendering resolution (WxH)\n"
    "; Higher = sharper (for supersampling)\n"
    "; Default: Auto\n"
    "RenderResolution = Auto\n"
    "\n"
    "; With RenderResolution Auto: the 3D picture's resolution, in percent of the screen's (lower = faster, softer)\n"
#ifndef __ANDROID__  // (config_load: below 100, fsr.c's plain scaling with the HUD at the screen's size)
    "; Below 100 the HUD and the text stay sharp: they are drawn at the screen's full resolution over the 3D picture\n"
#endif
    "; Between 10 and 200 (any percent; the 3D picture is never smaller than 320x180). Above 100 it is drawn bigger than\n"
    "; the screen and scaled down to it: smoother edges, for much more GPU and memory; it can lower the FPS, heat the\n"
    "; device or close the game, at your own risk. FSR and the upscale filter are not used above 100\n"
    "; Default: 100\n"
    "RenderScale = 100\n"
    "\n"
    "; How a 3D picture smaller than the screen (RenderScale below 100, a smaller RenderResolution) is scaled up to it:\n"
    "; Smooth (blended, softer), Sharp (nearest: each of its pixels a sharp block), FSR1 (AMD FidelityFX Super\n"
    "; Resolution 1: edges rebuilt and sharpened, the HUD drawn sharp over the 3D picture) or SGSR1 (Snapdragon Game\n"
    "; Super Resolution 1: the same in one pass, lighter). Not used with FSR\n"
    "; Default: Smooth\n"
    "UpscaleFilter = Smooth\n"
    "; With UpscaleFilter FSR1 or SGSR1: how much it sharpens, between 0.0 and 1.0\n"
    "; Default: 0.8\n"
    "FSR1Sharpness = 0.8\n"
    "\n"
    "; Set to 16:9 to preserve the game's native aspect ratio\n"
    "; Default: Auto\n"
    "AspectRatio = Auto\n"
    "\n"
    "; Field of view\n"
    "; Between 0.5 and 2\n"
    "; Default: 1.0\n"
    "FOV = 1.0\n"
    "\n"
#ifdef __ANDROID__
    "; At resolutions wider than 16:9, determines where the HUD goes\n"
    "; Center, Edges\n"
#else  // (all four of the menu's, its 16:9 being Center; the menu's own help names them as it shows them)
    "; On a picture wider than 16:9, how wide the HUD is laid out: Center (the middle 16:9), 21:9, 32:9 or Edges (the\n"
    "; whole width)\n"
#endif
    "; Default: Center\n"
    "UIAnchor = Center\n"
    "\n"
    "; On a screen wider than 16:9, movies and the menus' backdrops fill it (a little is cut above and below) instead\n"
    "; of showing bars at the sides\n"
    "; Default: On\n"
    "FillScreen = On\n"
    "\n"
    "; The graphics card the game runs on: Auto (a dedicated card if there is one), or a card's name as the log's\n"
    "; [vk] gpu lines show it\n"
    "; Default: Auto\n"
    "GPU = Auto\n"
    "\n"
    "[Anti-aliasing]\n"
    "; Multi-Sample Anti Aliasing, cycle modes with F7 key\n"
    "; Off, 2x, 4x, 8x\n"
    "; Default: Off\n"
    "MSAA = Off\n"
    "\n"
    "; GU's default FXAA\n"
    "; Default: On\n"
#ifdef __ANDROID__  // (off on phones: a fifth of the frame rate on a Mali, and a green line at the screen's edges there)
    "FXAA = Off\n"
#else
    "FXAA = On\n"
#endif
    "\n"
    "; Which FXAA: Original is GU's own, 3_11 is FXAA 3.11, which keeps textures sharper\n"
    "; Original, 3_11\n"
    "; Default: Original\n"
    "FXAAMode = Original\n"
    "\n"
    "[Upscaler]\n"
    "; FSR temporal upscaling\n"
#ifndef __ANDROID__  // (measured on an RX 6800 XT: FSR 3.1 Quality 3.7 ms a frame, without it and with FXAA 1.8 to 2.3)
    "; FSR costs GPU time of its own: about 2 ms a frame on a fast graphics card, more on integrated graphics. For\n"
    "; speed on a weak GPU, lower RenderScale or use LowEnd instead\n"
#endif
    "; Default: Off\n"
    "FSR = Off\n"
    "\n"
    "; Which upscaler to use (FSR3 is FSR 3.1)\n"
#ifdef _WIN32  // (XeSS-SR: libxess.dll beside MHGU.exe, nvn/vulkan/xess.c)
    "; XeSS is XeSS-SR, for Intel Iris Xe or Arc graphics, or another card with DP4a (RX 6000, RTX 3000 or newer), where\n"
    "; it costs more than FSR 3.1. It needs the Visual C++ Redistributable (x64). Where it can't run, FSR 3.1 is used\n"
    "; FSR3, FSR4, XeSS\n"
#else
    "; FSR3, FSR4\n"
#endif
    "; Default: FSR3\n"
    "Upscaler = FSR3\n"
    "\n"
    "; FSR quality\n"
#ifndef __ANDROID__  // (config_load: FSRQuality's ratio; NativeAA renders at the output's size)
    "; NativeAA draws the 3D picture at full size: it only improves the picture, and costs more than FSR Off. Quality,\n"
    "; Balanced, Performance and UltraPerformance draw it at 67%, 59%, 50% and 33% and rebuild it\n"
#endif
    "; NativeAA, Quality, Balanced, Performance, UltraPerformance\n"
    "; Default: NativeAA\n"
    "FSRQuality = NativeAA\n"
    "\n"
    "; FSR's sharpening filter strength\n"
    "; Between 0 to 1\n"
    "; Default: 0.8\n"
    "Sharpness = 0.8\n"
    "\n"
    "; FSR Object Motion, reduces smearing\n"
    "; Default: On\n"
    "ObjectMotion = On\n"
    "\n"
    "; Reactive anti-ghosting\n"
    "; Between 0 and 1\n"
    "; Default: 0.9\n"
    "Reactive = 0.9\n"
    "\n"
    "; Animated surface textures skip FSR's frame history to avoid smearing\n"
    "; Default: On\n"
    "AnimSurf = On\n"
    "\n"
    "[Graphics]\n"
    "; How far away people in the villages and the Hubs are still drawn: 1 is the game's distance, 2 twice as far,\n"
    "; 0.5 half as far, 0 no limit\n"
    "; Between 0 and 10\n"
    "; Default: 1.0\n"
    "DrawDistance = 1.0\n"
    "\n"
    "; Renders the picture with 16 bits per colour instead of 8, so dark skies and soft glows show no colour bands.\n"
    "; Costs GPU time: about 1 ms a frame at 1600x1000, more at higher resolutions\n"
    "; Default: Off\n"
    "SmoothGradients = Off\n"
    "\n"
    "; Frame generation: a made-up picture between each two of the game's, so 30 FPS show as 60. Only when the FPS\n"
    "; limit is half the screen's refresh rate or less, and not in the game's menus. Adds a little input delay, fast\n"
    "; movement can show artifacts, and it costs GPU time. The HUD is never warped\n"
    "; Default: Off\n"
    "FrameGen = Off\n"
    "\n"
    "; Full-size textures: on a phone with little memory (under 5 GB) the game's 3D textures leave out their largest\n"
    "; size (under 3.5 GB, their two largest), so it doesn't run out of memory and close. On: they keep them, sharper up\n"
    "; close, but the game can close for lack of memory; at your own risk. Low-end mode still makes them smaller. Needs a\n"
    "; restart\n"
    "; Default: Off\n"
    "FullTextures = Off\n"
    "\n"
    "; PS1 filter: the look of the 3D games of the late 90s, style only (no other setting changes): the 3D world's\n"
    "; textures in sharp blocks, the 3D picture at about 240 lines with a TV of then's stronger colours, in 15-bit colour\n"
    "; with a pattern of dots, wobbly polygons, and scanlines that flicker as on an old TV. The HUD stays readable and this\n"
    "; port's own controls and menus never change\n"
    "; Default: Off\n"
    "PS1Filter = Off\n"
    "\n"
    "; Text outline: a dark outline round the letters of the dialogue and help boxes at the bottom left, so their words\n"
    "; read well over a bright picture (the red ones most). Off: the letters as the game draws them\n"
    "; Default: Off\n"
    "TextOutline = Off\n"
    "\n"
    "[Colour]\n"
    "; The colour of the game's picture: the 3D, its HUD and its menus (not the touch controls or this port's menu).\n"
    "; Every one is 0 by default: the picture exactly as the game draws it\n"
    "; Hue: the colours turned round, in degrees, between -180 and 180\n"
    "Hue = 0\n"
    "; Temperature: warmer (+) or cooler (-); Tint: magenta (+) or green (-); between -100 and 100\n"
    "Temperature = 0\n"
    "Tint = 0\n"
    "; Brightness, Contrast, Saturation (-100: grey) and Gamma (+: brighter mid-tones), between -100 and 100\n"
    "Brightness = 0\n"
    "Contrast = 0\n"
    "Saturation = 0\n"
    "Gamma = 0\n"
    "; Vignette: the picture's corners and edges darker, as a camera's lens, between 0 (off) and 100. Not in the presets\n"
    "Vignette = 0\n"
    "; Presets (the menu's Colour page: Use, Save the current colour here, Clear): the seven above kept to come back to,\n"
    "; in their order (Hue, Temperature, Tint, Brightness, Contrast, Saturation, Gamma) separated by commas, as in\n"
    "; 10,-15,0,0,5,-20,0. Empty: nothing kept. Not the HDR output\n"
    "Preset1 =\n"
    "Preset2 =\n"
    "Preset3 =\n"
    "; HDR output, on a screen that can show it: the game's picture made brighter where it is bright. Needs a restart;\n"
    "; where the screen or the driver can't, the picture stays as it is and the log says why\n"
    "; Default: Off\n"
    "HDR = Off\n"
    "; With HDR: the picture's white (0: 203 nits; 100 twice as bright, -100 half) and how far its brightest parts go\n"
    "; towards the screen's peak (-100: not at all, 100: all the way), between -100 and 100\n"
    "HDRBrightness = 0\n"
    "HDRHighlights = 0\n"
    "\n"
    "[Performance]\n"
#ifdef __ANDROID__
    "; Framerate cap\n"
    "; Between 15 and 240\n"
#else
    "; Framerate cap. Unlimited: as many frames as the PC can draw, with VSync Off (with VSync On, the monitor's\n"
    "; refresh rate is the most)\n"
    "; Between 15 and 240, or Unlimited (a number up to 1000 is taken too)\n"
#endif
    "; Default: 60\n"
    "FPS = 60\n"
    "\n"
    "; VSync\n"
    "VSync = On\n"
    "\n"
    "; Translate all of the game's shaders in the background at startup, so fewer things are drawn black the first time\n"
    "; they appear. The first start does this in about 20 seconds while the logos play; it needs about 340 MB in the cache folder.\n"
    "; Default: On\n"
    "ShaderPrewarm = On\n"
    "\n"
#ifdef __ANDROID__
    "; Off, On, Toaster or Brick. On, for a weak phone: no bloom or depth of field, cheaper and smaller textures, and the HUD\n"
    "; stays sharp over a smaller 3D picture. Toaster: all of that and more, for speed and the battery before looks: the HUD\n"
    "; at most 540 lines tall and lighter textures still. Brick, for the weakest phones: all of Toaster's, and the 3D\n"
    "; world's textures in big sharp blocks (less to read from memory), a retro look. It does not change the resolution,\n"
    "; the frame rate, Shadows, Grass, Bloom or Reverb by itself: the menu's switch does that\n"
#else  // (a PC's GPU takes the game's BC textures as they are: textures.c makes smaller only those it decodes, a Mali's)
    "; Off, On, Toaster or Brick, for a weak GPU such as integrated graphics. On: no MSAA or FSR (FXAA, texture filtering\n"
    "; and the rest stay as set). Toaster, for the weakest: no FXAA either, and cheaper texture filtering. Brick: all of\n"
    "; Toaster's, and the 3D world's textures in big sharp blocks (less to read from memory), a retro look. The menu's\n"
    "; switch also sets RenderScale for a 3D picture about 720 lines tall at the Resolution of the moment (Toaster: 540,\n"
    "; Brick: 360) and Bloom off, and with Toaster or Brick 30 FPS and Shadows off; written here by hand, it changes none\n"
    "; of those\n"
#endif
    "; Default: Off\n"
    "LowEnd = Off\n"
    "\n"
#ifdef __ANDROID__
    "; With LowEnd On and the 3D resolution below 100%: the size the HUD and the text are drawn at over the smaller 3D\n"
    "; picture. Screen: sharp, at the screen's size (up to 720 lines or twice the 3D picture's). 720: at most 720 lines,\n"
    "; lighter on a weak GPU with a big screen. With3D: in the 3D picture itself, as with LowEnd Off (the lightest, softer\n"
    "; text). From the next start\n"
    "; Default: Screen\n"
    "LowEndHUD = Screen\n"
    "\n"
#endif
    "; The shadows of the hunters, monsters and scenery. Off: none, a little faster on a weak GPU\n"
    "; Default: On\n"
    "Shadows = On\n"
    "\n"
    "; The glow around lights (bloom). Off: a little faster on a weak GPU\n"
    "; Default: On\n"
    "Bloom = On\n"
    "\n"
    "; The blur of what is far away and out of focus (depth of field). Off: a little faster on a weak GPU; with Bloom off\n"
    "; too, the passes both share are left out, faster still\n"
    "; Default: On\n"
    "DepthOfField = On\n"
    "\n"
    "; The grass fields of the maps, as the tall grass of the Marshland's area 8 (the plants that are part of a map's\n"
    "; ground stay). Off: faster where there is a lot of it on a weak GPU\n"
    "; Default: On\n"
    "Grass = On\n"
    "\n"
    "; The see-through plants right at the camera (leaves, ferns, grass). On: they fade away there and are not drawn, so\n"
    "; a bush between the camera and the hunter no longer slows the game down on a weak GPU\n"
    "; Default: Off\n"
    "NearLeaves = Off\n"
    "\n"
    "; The game's particle effects: hits, sparks, fire, breath, dust, rain. Off: faster on a weak GPU, but the effects\n"
    "; that warn of a monster's attack go too\n"
    "; Default: On\n"
    "Effects = On\n"
    "\n"
    "; An Adreno GPU with a Vulkan 1.1 driver can show the 3D picture repeated in a grid below 720 lines without MSAA.\n"
    "; Auto keeps 2x MSAA there; Off leaves MSAA as set (faster, and some of those drivers look better without it)\n"
    "; With a system driver older than Vulkan 1.1.128 Auto also draws the 3D picture at least 720 lines tall\n"
    "; Auto, Off\n"
    "AdrenoFix = Auto\n"
    "\n"
#ifdef __ANDROID__
    "; Shows the frame rate, the frame time and the device's temperature in a corner of the screen\n"
#else  // (a desktop: Off, On or Full, runtime/perfstats.cpp; "On" as before, for files of older versions)
    "; Shows the frame rate and the frame time at the top of the screen. On: with the GPU's temperature. Full: also a\n"
    "; line on the GPU (use, temperature, clock, video memory) and one on the CPU (the game's use and memory, the time\n"
    "; its game and render threads take per frame, the CPU's clock). The CPU's temperature is not shown: Windows lets\n"
    "; no program read it without installing a driver\n"
    "; Off, On, Full\n"
#endif
    "; Default: Off\n"
    "ShowStats = Off\n"
    "\n"
    "; The FPS counter's size: Small, Medium or Large (its text 1.8, 2.6 or 3.4 % of the screen's height)\n"
    "; Default: Medium\n"
    "StatsSize = Medium\n"
    "\n"
    "[Controls]\n"
    "; Controller face button layout. Set to \"Label\" to reverse A/B and X/Y on XBox controllers to match the button prompts (not recommended)\n"
    "; Position, Label\n"
    "; Default: Position\n"
    "FaceButtons = Position\n"
    "\n"
    "; Confirm button in the settings menu (F1, or Minus + Plus on a controller). The game's own menus are unchanged.\n"
    "; Original, South (bottom button), East (right button)\n"
    "; Default: Original\n"
    "MenuConfirm = Original\n"
    "\n"
    "; Controller input is also registered if the window is out of focus\n"
    "; Default: On\n"
    "BackgroundInput = On\n"
    "\n"
    "; How long the game waits for a second button after the first, for inputs like X+A. Lenient: as long as at 30 fps\n"
    "; (on the Switch) at any frame rate. Strict: a fixed number of frames, so the higher the frame rate, the closer\n"
    "; together both buttons have to be pressed\n"
    "; Lenient, Strict\n"
    "; Default: Lenient\n"
    "ComboInputWindow = Lenient\n"
    "\n"
    "; The key that opens a line of chat, anywhere (in a quest too): a key's name as the settings menu shows it, or\n"
    "; nothing for none\n"
    "; Default: /\n"
    "ChatKey = /\n"
    "\n"
    "; The game's rumble also on the phone's own vibrator (with or without a controller)\n"
    "; Default: On\n"
    "PhoneRumble = On\n"
    "\n"
    "; The hunt camera shakes while the game rumbles (a roar, a heavy blow, a monster landing), as strongly as the\n"
    "; rumble times this. 0: off, the camera as the game moves it\n"
    "; Between 0 and 100\n"
    "; Default: 0\n"
    "CameraShake = 0\n"
    "\n"
    "; How far a controller's stick has to move before it counts (round, each stick scaled from there): more if your\n"
    "; controller's sticks drift, less to feel the smallest movement. 0 to 30 (%). The MHXX, MH4U and MH3U ports' the same\n"
    "; Default: 10\n"
    "Deadzone = 10\n"
    "\n"
    "; The lock-on, as in the newer games: the camera keeps turning to the monster the game's Target Cam has chosen (or\n"
    "; the nearest), and a bow's or a bowgun's shot from a normal stance goes to it (the player's own aim, crouching fire\n"
    "; and the styles' moves are left alone). The Lock-on button on the screen (the port's own: it presses none of the\n"
    "; game's buttons) turns it on and off, as the right stick's click does (held, with the game's Control Type 3, whose\n"
    "; click changes the target)\n"
    "; Default: On\n"
    "LockOn = On\n"
    "\n"
    "; Aiming a bow or a bowgun (a gun's aim, its scope, crouching fire; a bow's aiming mode), turning the phone turns the\n"
    "; aim too, from where it was as the aim began, with what the fingers or the sticks do; a controller with a gyro is\n"
    "; read instead of the phone. The gyroscope is read only while aiming. Sensitivity: 0.2 to 3.0\n"
    "; Default: Off, 1.0\n"
    "GyroAim = Off\n"
    "GyroSensitivity = 1.0\n"
#ifndef __ANDROID__  // (runtime/hle/mousemenu.c)
    "\n"
    "; In the game's menus (the item box, the pouch, the pause menu) and while someone talks to you or the game asks\n"
    "; something, the mouse works as in the newer games: the pointer shows, the cursor goes where it points, left click\n"
    "; is A (it confirms, or goes on with a talk), right click is B (back), the wheel scrolls lists and turns pages, and\n"
    "; the side buttons turn pages too. Off: the mouse turns the camera there too, and its buttons press what Keybinds says\n"
    "; Default: On\n"
    "MouseMenus = On\n"
#endif
    "\n"
    "[Mouse]\n"
    "; Mouse sensitivity\n"
    "; Default: 1.0\n"
    "MouseSensitivity = 1.0\n"
    "\n"
    "[Touch]\n"
#ifdef __ANDROID__
    "; The controls on the screen (a phone): Auto shows them while no controller is connected\n"
#else  // (runtime/touch.cpp: a desktop's Auto waits for a finger on the screen)
    "; The controls on a touch screen: Auto shows them once a finger touches it, while no controller is connected\n"
#endif
    "; Auto, On, Off\n"
    "; Default: Auto\n"
    "Controls = Auto\n"
    "\n"
    "; On: with the touch controls the HUD has an arrangement of its own, out of your thumbs' way. Off: the same HUD as\n"
    "; without them\n"
    "; Default: On\n"
    "MoveHUD = On\n"
    "\n"
    "; Which of the game's buttons are on the screen in a hunt. A hunt needs none of those off by default\n"
    "ShowAttacks = On\n"
    "ShowDodge = On\n"
    "ShowGuard = On\n"
    "ShowSheathe = On\n"
    "ShowPlus = On\n"
    "ShowMinus = Off\n"
    "ShowDpad = Off\n"
    "ShowL = On\n"
    "ShowZL = On\n"
    "ShowZR = Off\n"
    "ShowL3 = Off\n"
    "ShowR3 = Off\n"
    "ShowStick = On\n"
    "\n"
    "; On: push the movement stick past its edge to run, as before. Slide it up onto the small circle with a padlock that\n"
    "; shows above it, which lights up, and lift your thumb there: the run locks and the hunter keeps running forward\n"
    "; (steer with the camera), until you touch the stick or the circle again, draw the weapon or open a menu. Off: the\n"
    "; stick only walks, and a Run button shows above the attacks instead: it runs while held\n"
    "; Default: On\n"
    "StickRun = On\n"
    "\n"
    "; On: with the weapon out, a thumb that lands on Guard and slides onto the attacks keeps guarding (R held), for the\n"
    "; moves that need R and an attack together, like a lance's counter or a shield's thrust; slid onto the item bar, it\n"
    "; presses R and Y together. Off: the slide lets go of R\n"
    "; Default: Off\n"
    "GuardSlide = Off\n"
    "\n"
    "; On: a thumb that slides from one button onto another keeps both pressed, as two fingers would: Guard onto the\n"
    "; attacks or Evade, Evade onto an attack, one attack onto the other, any of A, B, X, Y and the shoulder buttons onto\n"
    "; another, the combined buttons too; slid back onto the button it started on, that one alone again. Never in the\n"
    "; game's menus. Off: the slides of 1.0 (a thumb from Guard or Evade slid onto the attacks becomes that attack)\n"
    "; Default: On\n"
    "SlideBoth = On\n"
    "\n"
    "; The Lock-on button: a tap turns the lock-on on or off (Controls' LockOn), and the target button (ZL) moves it to\n"
    "; another monster. It is the port's own, not one of the game's buttons\n"
    "; Default: On\n"
    "ShowLockOn = On\n"
    "\n"
    "; The weapon tree's button, in the Smithy while it shows a weapon: a tap opens that weapon's tree (what you have, the\n"
    "; weapons before it, the next ones as ?). The right stick's click opens it too; Off, the click is the game's (and a\n"
    "; mod's). It is the port's own, not one of the game's buttons\n"
    "; Default: On\n"
    "ShowWeaponTree = On\n"
    "\n"
    "; The Hunter Arts' own buttons in a quest (1, 2, 3, as many as you have): a tap performs that art as a tap on its\n"
    "; row of the HUD's panel does, with the controls of your Control Type. A ring round each one fills with its charge;\n"
    "; until it is full the button is faded and does nothing, ready the ring is green (1.2). Move them in Customize\n"
    "; controls and HUD\n"
    "; Default: Off\n"
    "ShowArtButtons = Off\n"
    "\n"
    "; With ShowArtButtons On: the game's own Hunter Arts panel off the screen, for those who use the buttons (1.2)\n"
    "; Default: Off\n"
    "HideArtsPanel = Off\n"
    "\n"
    "; With StickRun On: the sprint lock's circle shown as a button of its own while you can run, where it is (above the\n"
    "; stick, or where Customize controls and HUD put it). A tap starts the run by itself, forward where the camera\n"
    "; looks; another tap, the stick, drawing the weapon or a menu end it. The MHXX, MH4U and MH3U ports' the same\n"
    "; Default: Off\n"
    "AutoRunButton = Off\n"
    "\n"
    "; The item wheel in a quest: your Item Pouch as a ring of eight, page by page as the pouch keeps it (each item always\n"
    "; in the same direction: arrange the pouch to arrange the wheel). Its button (move it in Customize controls and HUD)\n"
    "; held and slid to an item picks it on the item bar as you let go, a tap leaves it open for a tap on an item, and a\n"
    "; long press on the item bar does the same as its button. With a keyboard, ItemWheelKey held (Keybinds): the mouse\n"
    "; points; with a controller, ItemWheelPad's button held: the right stick points. Letting go picks\n"
    "; Default: Off\n"
    "ItemWheel = Off\n"
    "\n"
    "; With ItemWheel On: the item picked on the wheel is also used, as a tap on the item bar uses it (Y: with the weapon\n"
    "; out, most weapons sheathe it first)\n"
    "; Default: Off\n"
    "ItemWheelUse = Off\n"
    "\n"
    "; With ItemWheel On: a controller's button that, held, opens the item wheel; the right stick points, L and R turn its\n"
    "; page, letting go picks. That button is the wheel's then, not the game's. None, L3, R3, Minus, Guide, Misc,\n"
    "; Paddle1 to Paddle4, Touchpad, A, B, X, Y, L, R, ZL, ZR, Plus, Up, Down, Left, Right\n"
    "; Default: None\n"
    "ItemWheelPad = None\n"
    "\n"
    "; On: the movement stick comes to where your thumb lands near it, and goes back to its place when you lift it. Off:\n"
    "; it stays where it is\n"
    "; Default: Off\n"
    "FloatingStick = Off\n"
    "\n"
    "; On: a long press (about 0.75 seconds, the finger still) where no control is hides the touch controls, to watch a\n"
    "; cutscene or the scenery; another long press anywhere shows them again. A drag turns the camera as always\n"
    "; Default: On\n"
    "HoldToHide = On\n"
    "\n"
    "; L and the target button (ZL) were turned on once for the lock-on (up to 0.1.9.2 a long press on L turned it on and\n"
    "; off; the target button moves it to another monster). Written by the app; Off, a file of an older version (where\n"
    "; both were off by default) gets them on at the next start\n"
    "; Default: On\n"
    "LockOnButtons = On\n"
    "\n"
    "; While a menu of the game's is open, a small pad shows that moves its cursor, with the page buttons above it (L and R,\n"
    "; or ZL and ZR if the game's options turn pages with them). The movement stick keeps walking and the other buttons stay\n"
    "; where they are; where the hunter can't walk (a town's item box, a shop) it moves the cursor too. If the pad covers a\n"
    "; combined button, move it with Customize controls and HUD. Off: no pad in the menus; a drag on the screen moves their\n"
    "; cursor, and the movement stick where the hunter doesn't walk (a shop, the item box; in a hunt it walks).\n"
    "; Default: On\n"
    "ShowMenuPad = On\n"
    "\n"
    "; The menu pad's L and R tabs above it, which turn the menus' pages (ZL and ZR when the game's options turn pages\n"
    "; with them). Off: the menu pad without them\n"
    "; Default: On\n"
    "ShowMenuLR = On\n"
    "\n"
    "; On: the D-pad (ShowDpad) stays on the screen in the game's menus too, beside the menu pad, and moves their cursor.\n"
    "; Off: the menu pad takes its place while a menu is open\n"
    "; Default: Off\n"
    "DpadInMenus = Off\n"
    "\n"
    "; With a controller connected (the touch controls hidden), a tap on a Hunter Art's panel performs it, with what your\n"
    "; Control Type uses for it. Off: the panel takes no taps then\n"
    "; Default: On\n"
    "ArtsWithController = On\n"
    "\n"
    "; With a bow or a bowgun in hand, a layout of their own in a hunt, and which of its buttons show\n"
    "ShowRanged = On\n"
    "ShowFire = On\n"
    "ShowSecond = On\n"
    "ShowAim = On\n"
    "ShowRangedSpecial = On\n"
    "ShowAmmo = On\n"
    "\n"
    "; Arrows beside the item bar. A swipe on the bar turns it too\n"
    "; Default: On\n"
    "ShowItemArrows = On\n"
    "\n"
    "; Buttons of your own, each pressing several of the game's together: A+X, ZL+R, L+Up...\n"
    "; A B X Y L R ZL ZR Plus Minus Up Down Left Right L3 R3, joined by +\n"
    "; ComboNPad: a controller's button that does the same: None, L3, R3, Minus, Guide, Misc, Paddle1 to Paddle4, Touchpad\n"
    "Combo1 =\n"
    "Combo1Pad = None\n"
    "Combo2 =\n"
    "Combo2Pad = None\n"
    "Combo3 =\n"
    "Combo3Pad = None\n"
    "Combo4 =\n"
    "Combo4Pad = None\n"
    "Combo5 =\n"
    "Combo5Pad = None\n"
    "Combo6 =\n"
    "Combo6Pad = None\n"
    "\n"
    "; How far a drag turns the camera (1: about 90 degrees for a drag the screen's height)\n"
    "; Between 0.2 and 5\n"
    "; Default: 1.0\n"
    "CameraSpeed = 1.0\n"
    "\n"
    "; A drag's turn of the camera spread over a moment, smoother and a little behind the finger: 0 off (the camera\n"
    "; follows the finger at once), 100 the smoothest. The whole turn always comes\n"
    "; Between 0 and 100\n"
    "; Default: 0\n"
    "CameraSmoothing = 0\n"
    "\n"
    "; How solid the controls are drawn\n"
    "; Between 0.2 and 1\n"
    "; Default: 0.8\n"
    "Opacity = 0.8\n"
    "\n"
    "; A short vibration when a touch control is pressed\n"
    "; Default: On\n"
    "Vibration = On\n"
    "\n"
    "[Keybinds]\n"
    "; The keys or mouse buttons for each Switch button, for moving (the left stick), for the camera (the right stick)\n"
    "; and for turning the item bar (ItemLeft / ItemRight: one item per press, in a hunt, without holding L).\n"
    "; Combo1Key to Combo6Key press the buttons of [Touch] Combo1 to Combo6, the combined buttons, while held.\n"
    "; Up to two each, separated by a comma, or None.\n"
    "; Mouse buttons: Mouse Left, Mouse Right, Mouse Middle, Mouse 4, Mouse 5, Wheel Up, Wheel Down.\n"
#ifndef __ANDROID__  // (runtime/host_input.c mod_spent: a phone's keyboard as before)
    "; Ctrl, Alt and the Windows key press a button when tapped alone: with another key they are a shortcut\n"
    "; (Alt+Tab, Alt+Enter) and press nothing. Shift is held as any key. For moving and the camera they all work as held.\n"
    "; A mouse button on A presses it out of the game's menus and talks only with the weapon out, an attack: talking,\n"
    "; opening, gathering and picking up are a key's (F).\n"
#endif
    "; Esc, Insert, F1 and F7 to F12 are the recomp's own keys.\n"
    "MoveUp = W\n"
    "MoveDown = S\n"
    "MoveLeft = A\n"
    "MoveRight = D\n"
#ifdef __ANDROID__  // (a phone's keyboard as before; a PC's: Shift runs, E sheathes and uses items, Ctrl walks)
    "Walk = Left Shift\n"
#else
    "Walk = Left Ctrl\n"
#endif
    "CameraUp = I\n"
    "CameraDown = K\n"
    "CameraLeft = J\n"
    "CameraRight = L\n"
#ifdef __ANDROID__
    "A = Mouse Right\n"
#else
    "A = F, Mouse Right\n"
#endif
    "B = Space\n"
#ifdef __ANDROID__
    "X = Mouse Left\n"
    "Y = R, Mouse Middle\n"
    "L = Q\n"
    "R = E\n"
#else
    "X = Mouse Left, R\n"
    "Y = E, Mouse Middle\n"
    "L = Q\n"
    "R = Left Shift\n"
#endif
    "ZL = Tab\n"
    "ZR = T\n"
    "Plus = Return, Keypad Enter\n"
    "Minus = Backspace\n"
    "DpadUp = Up\n"
    "DpadDown = Down\n"
    "DpadLeft = Left\n"
    "DpadRight = Right\n"
#ifdef __ANDROID__
    "LeftStickClick = Left Ctrl, Right Ctrl\n"
#else
    "LeftStickClick = M, Right Ctrl\n"
#endif
    "RightStickClick = Left Alt, Right Alt\n"
    "ItemLeft = Wheel Up\n"
    "ItemRight = Wheel Down\n"
    "ItemWheelKey = G\n"
    "Combo1Key = None\n"
    "Combo2Key = None\n"
    "Combo3Key = None\n"
    "Combo4Key = None\n"
    "Combo5Key = None\n"
    "Combo6Key = None\n"
    "\n"
    "[Multiplayer]\n"
    "; Which port to host/join hubs on (TCP and UDP)\n"
    "; Default: 39500\n"
    "Port = 39500\n"
    "\n"
    "; IP Address of the host to join. Use IP:Port if it doesn't match the port above.\n"
    "; Can be multiple IP addresses, comma-separated\n"
    "; Default:\n"
    "Join =\n"
    "\n"
    "; Hub server for playing over the internet without port forwarding: hubs you create are listed there, and\n"
    "; Search Hubs shows its hubs next to the LAN's. host or host:port (default port 39510).\n"
    "; Empty: the default, " LDN_DEFAULT_SERVER ", a server run by players, not by this project.\n"
    "; Off: no internet hubs, only your local network.\n"
    "; The servers you type and save stay in the menu's list, the last one first (up to 24: RecentServer1 and on).\n"
    "; Default:\n"
    "Server =\n"
    "\n"
    "; Matchmaking key: hubs are only seen by players with the same key, so friends who all enter the same key\n"
    "; only see each other's hubs. Empty: public, your hubs are seen by (and you see) everyone without a key.\n"
    "; The keys you type and save stay in the menu's list, the last one first (up to 24: RecentKey1 and on).\n"
    "; Default:\n"
    "Key =\n"
    "\n"
    "; Sync small monsters between players in multiplayer.\n"
    "; (Currently off by default, pending a bug investigation where small monsters may refuse to attack players)\n"
    "; Default: Off\n"
    "SyncSmallMonsters = Off\n"
    "\n"
    "; Once a session, as the game first reaches the hub server, a notice names the mods and cheats on (the other hunters\n"
    "; in the hub see what they change) and can turn the cheats off at once. It never stops you from going online\n"
    "; Default: On\n"
    "ModsWarning = On\n"
    "\n"
    "; Crossplay with emulators, PC and phones: Off plays in this app's hubs (above). Rooms: the multiplayer rooms of\n"
    "; Eden, Citron, Sudachi, Suyu and yuzu (Room below). Ryujinx: Ryujinx's LDN servers (RyujinxServer below).\n"
    "; Everyone needs the game's version 1.4.0. While it is on the game plays as the original: no small monster\n"
    "; sync, monster HP settings or Village quests in the Hub.\n"
    "; Default: Off\n"
    "Crossplay = Off\n"
    "\n"
    "; Play with MHXX players (with Crossplay = Off): On makes the hubs you create and search crossplay hubs on the hub\n"
    "; server above (no Key: MHXX has none), with the players of the MHXX port (Monster Hunter XX 1.4, phones and PCs)\n"
    "; and of this app who have it on. Players who have it Off don't see these hubs, and you don't see theirs. While it is\n"
    "; on the game plays as the original: no small monster sync, monster HP settings or Village quests in the Hub. On\n"
    "; the same Wi-Fi these hubs also meet with no server; with Server = Off, only there. From the next start.\n"
    "; Default: Off\n"
    "PlayWithMHXX = Off\n"
    "\n"
    "; The room (Crossplay = Rooms): host or host:port (default port 24872), its password if it has one, and your\n"
    "; nickname in it (4 to 20 letters, digits, spaces, '.', '_', '-'; empty: Hunter-<4 digits>)\n"
    "Room =\n"
    "RoomPassword =\n"
    "Nickname =\n"
    "\n"
    "; Host the room on this device (On): others join it at this device's address and RoomHostPort (0: 24872), with\n"
    "; RoomPassword; from the internet, that UDP port must be forwarded to this device. Room is not used then.\n"
    "RoomHost = Off\n"
    "RoomHostPort = 0\n"
    "\n"
    "; Ryujinx's LDN server (Crossplay = Ryujinx): host or host:port (default port 30456). None is set: you choose one.\n"
    "; The official server's rules say it is for Ryujinx players only and other programs may get their IP banned\n"
    "; there; a server of your own (ldn-server) works for both. Which server you join is your own responsibility.\n"
    "; A passphrase (Ryujinx-<8 of 0-9, a-f>) makes your games private: only players with the same one see them.\n"
    "RyujinxServer =\n"
    "RyujinxPassphrase =\n"
    "\n"
    "[Monster HP]\n"
    "; Playercount-specific HP multipliers for monsters in Hub quests.\n"
    "; Only affects large monster health.\n"
    "; When joining a hub, the host's scaling settings are always used.\n"
    "; Default: 1.0\n"
    "1Player = 1.0\n"
    "2Players = 1.0\n"
    "3Players = 1.0\n"
    "4Players = 1.0\n"
    "\n"
    "; (Optional: quest-specific HP multipliers go here. Comma-separated per playercount, 1 line per quest. Example:)\n"
    "; Quest10107 = 1.0, 1.0, 1.0, 1.0\n"
    "\n"
    "[Village Quests]\n"
    "; Press L/R in the Hub while selecting a quest to swap to the Village Quest list instead, letting you play Village quests in multiplayer.\n"
    "; Default: On\n"
    "VillageQuestsInHub = On\n"
    "\n"
    "; When playing a Village Quest from the Hub, first multiply the monster HP by this amount.\n"
    "; This amount is then scaled again by the [Monster HP] settings.\n"
    "; Default: 2.0\n"
    "HubHP = 2.0\n"
    "\n"
    "[Comforts]\n"
    "; After a drink or a meal (a potion, a steak...), pushing the stick or pressing A, B, X or Y ends the flex at once,\n"
    "; as in the newer games, and does what it does when standing: walk, roll, draw, use an item. What was drunk or eaten\n"
    "; still works; standing still, the flex plays whole. Off: the whole flex, as the game does\n"
    "; Default: Off\n"
    "FlexCancel = Off\n"
    "\n"
    "; B while sharpening ends it at once and rolls, as in the newer games (the weapon is sharpened at the stone's last\n"
    "; stroke: not before it). Off: the whole sharpening, as the game does\n"
    "; Default: Off\n"
    "SharpenCancel = Off\n"
    "\n"
    "; The rewards screen after a quest doesn't count down: take your time choosing. Off: it counts down, as the game\n"
    "; does\n"
    "; Default: Off\n"
    "RewardsNoTimeLimit = Off\n"
    "\n"
    "; Buttons held together to end the wait before the return after a quest (the carving time), as if it had run out.\n"
    "; Online it ends once every player with the port has held them. ZL+ZR, L+R or Off\n"
    "; Default: ZL+ZR\n"
    "EndWait = ZL+ZR\n"
    "\n"
    "; How long they are held, in seconds (0.5 to 5), so nobody ends the quest by accident\n"
    "; Default: 1.0\n"
    "EndWaitHold = 1.0\n"
    "\n"
    "[Quest Rewards]\n"
    "; At the end of a quest, choosing Send to the Item Box in the Quest Rewards menu sends every reward at once, through\n"
    "; the game's own steps for each one (what doesn't fit in the box stays in the list, to take or sell). Off: one at a\n"
    "; time, with A on each, as the game does. Alfonso's idea\n"
    "; Default: Off\n"
    "SendAllRewards = Off\n"
    "\n"
    "[Gathering]\n"
    "; One gather at a gathering point (herbs, mushrooms, honey, bugs, bones, ore...) or one carve gives everything it had\n"
    "; left at once, through the game's own steps for each one: the gathering and carving skills, the pickaxes and bug nets\n"
    "; that can break. It stops when the pouch is full (the rest stays). Off: one item a gather or carve, as the game does\n"
    "; Default: Off\n"
    "GatherAll = Off\n"
    "\n"
    "[Hunting Aids]\n"
    "; In a quest you hunt alone, the large monsters show on the game's maps from the start, as if they were marked\n"
    "; Default: Off\n"
    "MonstersOnMap = Off\n"
    "\n"
    "; Each hit on a large monster shows its damage as a number over the monster, which rises and fades in a second\n"
    "; Default: Off\n"
    "DamageNumbers = Off\n"
    "\n"
    "; In the weapon tree (the Smithy's button), every upgrade of the line shows with its name, stats and materials,\n"
    "; instead of only the next step as \"?\". Off: as the series does it, the upgrades you haven't reached hidden\n"
    "; Default: Off\n"
    "WeaponTreeReveal = Off\n"
    "\n"
    "; How big the damage numbers are: Small, Medium or Large (4, 7.5 or 10 % of the screen's height)\n"
    "; Default: Medium\n"
    "DamageNumberSize = Medium\n"
    "\n"
    "; The damage numbers' colour, always with a dark outline: White, Yellow, Red, LightBlue, Green or ByHit (each hit's\n"
    "; own: a weak point orange, a hard part grey, fixed damage blue-green, a critical hit's red mark, the element's own\n"
    "; smaller number)\n"
    "; Default: White\n"
    "DamageNumberColour = White\n"
    "\n"
    "; How the damage numbers look: Classic, Outlined, Compact or Burst (a run of hits on one monster adds up in one\n"
    "; number)\n"
    "; Default: Classic\n"
    "DamageNumberStyle = Classic\n"
    "\n"
    "; In a quest, a thin bar at the top of the screen for each large monster, with its name and its health\n"
    "; Default: Off\n"
    "MonsterHealthBars = Off\n"
    "\n"
    "[Discord]\n"
    "; Show what you're doing in the game on your Discord profile (Discord must be running on this computer):\n"
    "; where you are, the quest's monsters and how many hunters are with you\n"
    "; Default: On\n"
    "RichPresence = On\n"
    "\n"
    "; Show your hunter's name and Hunter Rank there too\n"
    "; Default: On\n"
    "ShowHunter = On\n"
    "\n"
    "[Bonus Content]\n"
    "; If enabled, the free online downloadable content (Event Quests, item packs, Palicoes) are automatically copied from the provided savegame inside the `bonus/` folder into your own savegame.\n"
    "; This only happens if your savegame hasn't received any downloadable content yet.\n"
    "; Default: On\n"
    "BonusContent = On\n"
    "\n"
    "[Audio]\n"
    "; Volume of the whole game\n"
    "; Between 0 (mute) and 100\n"
    "; Default: 100\n"
    "Volume = 100\n"
    "\n"
    "; Mute the game while its window is in the background (not focused)\n"
    "; Default: Off\n"
    "MuteInBackground = Off\n"
    "\n"
#ifdef __ANDROID__
    "; The echo of caves and rooms (the game's reverb). Off: the sound is dry, and a weak phone's processor does less\n"
#else
    "; The echo of caves and rooms (the game's reverb). Off: the sound is dry, and a weak processor does less\n"
#endif
    "; Default: On\n"
    "Reverb = On\n"
    "\n"
#ifdef __ANDROID__
    "; The phone's screen recorder records the game's sound too: the sound goes through the phone's usual path instead of\n"
    "; its fastest one, so it may come a little later. From the next start\n"
    "; Default: Off\n"
    "ScreenRecording = Off\n"
    "\n"
#endif
    "[Application]\n"
    "; The game stops while the app is in the background (a phone: another app or the home screen; a PC: its window\n"
    "; minimized), so it uses no battery there; it goes on where it was when you come back\n"
    "; Default: On\n"
    "PauseInBackground = On\n"
#ifdef __ANDROID__  // (runtime/overlay.cpp)
    "\n"
    "; The game waits while the settings menu is open, when you play alone (with others it goes on)\n"
    "; Default: On\n"
    "PauseInMenu = On\n"
#endif
    "\n"
    "; Ask before the game window closes (closing does not save the game)\n"
    "; Default: On\n"
    "ConfirmExit = On\n"
    "\n"
    "; Language of the settings menu (F1, or Minus + Plus on a controller)\n"
    "; English, Spanish\n"
    "; Default: English\n"
    "Language = English\n"
    "\n"
    "; Button icons in the settings menu\n"
    "; Xbox, Switch, PlayStation\n"
    "; Default: Xbox\n"
    "ButtonIcons = Xbox\n"
    "\n"
    "; Colours of the settings menu\n"
    "; Gold, Blue, Hunter\n"
    "; Default: Hunter\n"
    "Theme = Hunter\n"
    "\n"
    "; Size of the settings menu, in percent\n"
    "; Between 50 and 200\n"
    "; Default: 100\n"
    "MenuScale = 100\n"
    "\n"
    "; The thank-you shown once, after the credits, the first time the game opens (the settings menu's Credits & Licenses\n"
    "; shows it again). On once it has been closed\n"
    "; Default: Off\n"
    "ThanksShown = Off\n"
    "\n"
    "; Android: at most once a day, the app asks GitHub for the latest release of khorne-hub/gu-native (nothing else is\n"
    "; sent) and says so at the next start when there is a newer version. It never downloads or installs anything.\n"
    "; On, Off\n"
    "; Default: On\n"
    "Updates = On\n"
#ifndef __ANDROID__  // (runtime/overlay.cpp menu_hint; settings_panel.cpp turns it On)
    "\n"
    "; The notice at the start that says F1 (or Minus + Plus on a controller) opens the settings menu shows until the menu\n"
    "; has been opened once, which turns this On\n"
    "; Default: Off\n"
    "MenuHintSeen = Off\n"
#endif
    ;

// (v11, 1.2) heat_limit.txt beside the settings file (config.h config_heat_limit)
static void heat_limit_path(char *buf, size_t size) {
    char ini[1024];
    config_path(ini, sizeof ini);
    const char *slash = strrchr(ini, '/'), *back = strrchr(ini, '\\');
    if (back && (!slash || back > slash)) slash = back;
    snprintf(buf, size, "%.*sheat_limit.txt", slash ? (int)(slash - ini + 1) : 0, ini);
}
int config_heat_limit(void) {
    char path[1100], word[16] = {0};
    heat_limit_path(path, sizeof path);
    FILE *f = fopen(path, "r");
    if (!f) return HEAT_NORMAL;
    const int n = fscanf(f, "%15s", word);
    fclose(f);
    if (n != 1) return HEAT_NORMAL;
    for (char *c = word; *c; c++) *c = (char)tolower((unsigned char)*c);
    return !strcmp(word, "high") ? HEAT_HIGH : !strcmp(word, "none") ? HEAT_NONE : HEAT_NORMAL;
}
int config_heat_limit_store(int level) {
    char path[1100];
    heat_limit_path(path, sizeof path);
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    const int ok = fputs(level == HEAT_HIGH ? "high\n" : level == HEAT_NONE ? "none\n" : "normal\n", f) >= 0;
    return fclose(f) == 0 && ok;
}
static void bt_shield_path(char *buf, size_t size) {
    char ini[1024];
    config_path(ini, sizeof ini);
    const char *slash = strrchr(ini, '/'), *back = strrchr(ini, '\\');
    if (back && (!slash || back > slash)) slash = back;
    snprintf(buf, size, "%.*sfrost9_bt_shield.txt", slash ? (int)(slash - ini + 1) : 0, ini);
}
int config_bt_shield(void) {
    char path[1100], word[16] = {0};
    bt_shield_path(path, sizeof path);
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    const int n = fscanf(f, "%15s", word);
    fclose(f);
    return n == 1 && (word[0] == '1' || !strcasecmp(word, "on"));
}
int config_bt_shield_store(int on) {
    char path[1100];
    bt_shield_path(path, sizeof path);
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    const int ok = fputs(on ? "on\n" : "off\n", f) >= 0;
    return fclose(f) == 0 && ok;
}
void config_path(char *buf, size_t size) {
    const char *e = getenv("MHGU_CONFIG");
    if (e && *e) { snprintf(buf, size, "%s", e); return; }
    snprintf(buf, size, "mhgurecomp.ini");  // (started on its own the game runs in its folder, or MHGU_HOME: main.c)
}

// lower case, spaces and '_' / '-' removed: "Borderless Window" == "borderlesswindow"
static void squash(char *s) {
    char *d = s;
    for (; *s; s++) if (!isspace((unsigned char)*s) && *s != '_' && *s != '-') *d++ = (char)tolower((unsigned char)*s);
    *d = 0;
}

// A number's value: lower case and spaces removed, its '-' kept ("-15" stays -15; squash made it 15, so every negative
// [Colour] value came back positive at the next start: 1.0.2, GU#268)
static void squash_number(char *s) {
    char *d = s;
    for (; *s; s++) if (!isspace((unsigned char)*s) && *s != '_') *d++ = (char)tolower((unsigned char)*s);
    *d = 0;
}

static bool parse_size(const char *v, int *w, int *h) {
    int a, b;
    char x;
    if (sscanf(v, "%d %c %d", &a, &x, &b) != 3 || (x != 'x' && x != 'X' && x != '*')) return false;
    if (a < 320 || b < 180 || a > 16384 || b > 16384) return false;
    *w = a, *h = b;
    return true;
}

// [Monster HP] factors: "0.6", "0.6x", or a comma separated list of up to four (squashed: no spaces). The count read,
// 0 when one is not a number in HP_SCALE_MIN..HP_SCALE_MAX.
static int parse_factors(const char *v, float f[4]) {
    int n = 0;
    while (*v && n < 4) {
        char *end;
        float x = strtof(v, &end);
        if (end == v || !(x >= HP_SCALE_MIN && x <= HP_SCALE_MAX)) return 0;
        f[n++] = x;
        v = end + (*end == 'x');
        if (*v == ',') v++;
        else if (*v) return 0;
    }
    return *v ? 0 : n;
}

// The vertical field of view (radians) a camera of this aspect gets (tools/gen.py PATCHES: the three callers of the
// perspective matrix that load a camera's). One made for the screen (its 16:9 aspect replaced with g_render_aspect)
// gets the FOV factor and, on a picture narrower than 16:9 (16:10), the height that keeps 16:9's width (Vert+): more
// above and below instead of less to the sides. Other cameras keep their own.
float camera_fovy(float fovy, float aspect) {
    // (near enough: a small 3D picture's size is rounded to whole pixels, and at 33% its shape came out a little off the
    // screen's - the FOV setting did nothing there, and did at 50%)
    if (!(fabsf(aspect / g_render_aspect - 1.0f) < 0.006f)) return fovy;
    fovy *= config_live_fov();
    if (aspect < 16.0f / 9.0f) fovy = 2.0f * atanf(tanf(fovy * 0.5f) * (16.0f / 9.0f) / aspect);
    return fovy;
}

// (a desktop) The window resized, or went full screen or back (host_input.c, SDL's pixel size): with AspectRatio = Auto
// the picture takes the window's shape at once, as config_load gives it at the start (16:10 at the narrowest; near 16:9
// is 16:9). The 3D picture keeps the size it was made at: the game's cameras take the new shape (gen.py PATCHES read
// g_render_aspect at each projection), the HUD is placed for it (nvn/vulkan/exec.c, in fractions of the picture) and the
// window shows the picture in that shape, stretched to it (nvn/vulkan/device.c backend_present).
void config_window_shape(int w, int h) {
#ifndef __ANDROID__
    if (w <= 0 || h <= 0 || g_config.aspect_ratio > 0) return;
    float a = (float)w / (float)h;
    if (a < 1.6f) a = 1.6f;
    if (fabsf(a - 16.0f / 9.0f) < 0.01f) a = 16.0f / 9.0f;  // (1366x768 and the like)
    if (fabsf(a - g_render_aspect) < 0.001f) return;
    __atomic_store(&g_render_aspect, &a, __ATOMIC_RELAXED);  // (read by the game's thread and the renderer's)
    LOG("[config] window %dx%d: the picture's shape is %.3f now\n", w, h, (double)a);
#else
    (void)w, (void)h;
#endif
}

// Town NPCs (uLobbyNpc: villages, Hubs) fade in within a distance from the game's table (2500 units, 1800 for some)
// and out beyond it; tools/gen.py PATCHES hands its square here. [Graphics] DrawDistance scales it, 0 is no limit.
float npc_fade_dist2(float d2) {
    float m = config_live_draw_distance();
    return m > 0 ? d2 * m * m : FLT_MAX;
}

// A picture shape: "Auto" (0), "21:9" / "21/9", or a number (0.5 .. 10).
static bool parse_aspect(const char *v, float *out) {
    float n, d, a;
    char sep, *end;
    if (!strcasecmp(v, "auto")) { *out = 0; return true; }
    if (sscanf(v, "%f %c %f", &n, &sep, &d) == 3 && (sep == ':' || sep == '/') && n > 0 && d > 0) {
        a = n / d;
    } else {
        a = strtof(v, &end);
        if (end == v || *end) return false;
    }
    if (a < 0.5f || a > 10.0f) return false;
    *out = a;
    return true;
}

// ---- the settings of the file (config.h ConfigSetting): one row each, in the file's order
// config_validate's messages (settings_locale.h has them in Spanish; tests/test_settings_locale.py checks)
#define ERR_SIZE "Resolution must be Desktop/Auto or 320x180 to 16384x16384."
#define ERR_ASPECT "Aspect ratio must be Auto or between 0.5 and 10."
#define ERR_VIEW "FOV must be 0.5-2.0 and mouse sensitivity 0.1-10."
#define ERR_MISC "Invalid frame cap, anti-aliasing, controller, HUD or volume setting."
#define ERR_TOGGLE "Invalid On/Off value."
#define ERR_FSR "Invalid FSR quality, provider, sharpness or reactive mask."
#define ERR_NET "Invalid port or Join address list (no newlines, ';' or '#')."
#define ERR_SERVER "Invalid hub server or matchmaking key (no newlines, ';' or '#')."
#define ERR_XPLAY "Invalid crossplay setting, room, password, nickname or server (no newlines, ';' or '#')."
#define ERR_HP "HP factors must be 0.05-20."
#define ERR_VILLAGE "Invalid village HP or quest override count."
#define ERR_CONFIRM "Invalid menu confirmation policy."
#define ERR_SCALE "Invalid interface scale."
#define ERR_ICONS "Invalid button icon layout."
#define ERR_LANGUAGE "Invalid menu language."
#define ERR_UPDATES "Invalid update setting."
#define ERR_DRAW "Draw distance must be 0-10 (0: no limit)."
#define ERR_KEYS "Invalid keybind."
#define ERR_COLOUR "Colour values must be -100 to 100 (Hue -180 to 180)."
#define F(x) offsetof(Config, x)
#define ON_OFF(section, key, field, restart) {section, key, SET_BOOL, F(field), 0, 0, 0, NULL, NULL, restart, ERR_TOGGLE}
#define KEYS(key, bind) {"Keybinds", key, SET_KEYS, F(binds[bind]), 0, 0, 0, NULL, NULL, false, ERR_KEYS}
static const int anchor_values[] = {UI_CENTER, UI_21_9, UI_32_9, UI_EDGES}, msaa_values[] = {1, 2, 4, 8};
static const int number_size_values[] = {1, 0, 2};
static const int hud_shrink_values[] = {0, 5, 10, 15, 20, 25, 30, 35, 40};  // (HUDSize 100 .. 60: the field's 100 - size)  // (Small, Medium, Large: Medium 0, the default of a field left 0)
const ConfigSetting g_settings[] = {
    {"Display", "Mode", SET_CHOICE, F(display_mode), 0, 0, 0,
     "Windowed|window,Fullscreen|exclusive|exclusivefullscreen,Borderless|borderless*", NULL, true, ERR_SIZE},
    {"Display", "Resolution", SET_SIZE, F(width), F(height), 0, 0, "Desktop|auto", NULL, true, ERR_SIZE},
    {"Display", "RenderResolution", SET_SIZE, F(render_w), F(render_h), 0, 0, "Auto", NULL, true, ERR_SIZE},
    {"Display", "RenderScale", SET_INT, F(render_scale), 0, RENDER_SCALE_MIN, RENDER_SCALE_MAX, NULL, NULL, true, ERR_SIZE},
    {"Display", "UpscaleFilter", SET_CHOICE, F(upscale_sharp), 0, 0, 0, "Smooth|linear|bilinear,Sharp|nearest|point,FSR1|easu,SGSR1|sgsr", NULL,
     false, ERR_MISC},
    {"Display", "FSR1Sharpness", SET_FLOAT, F(fsr1_sharpness), 0, 0.0f, 1.0f, NULL, NULL, false, ERR_MISC},
    {"Display", "AspectRatio", SET_ASPECT, F(aspect_ratio), 0, 0.5f, 10.0f, NULL, NULL, true, ERR_ASPECT},
    {"Display", "FOV", SET_FLOAT, F(fov), 0, 0.5f, 2.0f, NULL, NULL, false, ERR_VIEW},
    {"Display", "UIAnchor", SET_CHOICE, F(ui_anchor), 0, 0, 0, "Center|1|16:9,21:9|2,32:9|3,Edges", anchor_values, true,
     ERR_MISC},
    ON_OFF("Display", "FillScreen", fill_screen, true),
    // (1.0.2) the HUD's size, in percent: the field keeps 100 minus it (0, the default: 100 %)
    {"Display", "HUDSize", SET_CHOICE, F(hud_shrink), 0, 0, 0, "100,95,90,85,80,75,70,65,60", hud_shrink_values, false,
     ERR_MISC},
    {"Display", "GPU", SET_TEXT, F(gpu), sizeof g_config.gpu, 0, 0, NULL, NULL, true, ERR_MISC},
    {"Anti-aliasing", "MSAA", SET_CHOICE, F(msaa), 0, 0, 0, "Off|none|0|1|1x,2x|2,4x|4,8x|8", msaa_values, false, ERR_MISC},
    ON_OFF("Anti-aliasing", "FXAA", fxaa, false),
    {"Anti-aliasing", "FXAAMode", SET_CHOICE, F(fxaa_mode), 0, 0, 0, "Original,3_11", NULL, false, ERR_MISC},
    ON_OFF("Upscaler", "FSR", fsr, true),
    {"Upscaler", "Upscaler", SET_CHOICE, F(fsr_upscaler), 0, 0, 0, "FSR3|fsr3.1|3,FSR4|4,XeSS|xesssr", NULL, true, ERR_FSR},
    {"Upscaler", "FSRQuality", SET_CHOICE, F(fsr_quality), 0, 0, 0,
     "NativeAA|native|aa,Quality,Balanced,Performance,UltraPerformance|ultraperf", NULL, true, ERR_FSR},
    {"Upscaler", "Sharpness", SET_FLOAT, F(fsr_sharpness), 0, 0.0f, 1.0f, NULL, NULL, true, ERR_FSR},
    ON_OFF("Upscaler", "ObjectMotion", fsr_objmotion, true),
    {"Upscaler", "Reactive", SET_FLOAT, F(fsr_reactive), 0, 0.0f, 1.0f, NULL, NULL, true, ERR_FSR},
    ON_OFF("Upscaler", "AnimSurf", fsr_animsurf, true),
    {"Graphics", "DrawDistance", SET_FLOAT, F(draw_distance), 0, 0.0f, 10.0f, NULL, NULL, false, ERR_DRAW},
    ON_OFF("Graphics", "SmoothGradients", smooth_gradients, false),
    ON_OFF("Graphics", "FrameGen", frame_gen, false),
    ON_OFF("Graphics", "FullTextures", full_textures, true),
    ON_OFF("Graphics", "PS1Filter", ps1_filter, false),
    ON_OFF("Graphics", "TextOutline", text_outline, false),
    {"Colour", "Hue", SET_INT, F(colour_hue), 0, -180, 180, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Temperature", SET_INT, F(colour_temperature), 0, -100, 100, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Tint", SET_INT, F(colour_tint), 0, -100, 100, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Brightness", SET_INT, F(colour_brightness), 0, -100, 100, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Contrast", SET_INT, F(colour_contrast), 0, -100, 100, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Saturation", SET_INT, F(colour_saturation), 0, -100, 100, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Gamma", SET_INT, F(colour_gamma), 0, -100, 100, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Vignette", SET_INT, F(vignette), 0, 0, 100, NULL, NULL, false, "Vignette must be 0 to 100."},  // (v11)
    {"Colour", "Preset1", SET_TEXT, F(colour_preset[0]), sizeof g_config.colour_preset[0], 0, 0, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Preset2", SET_TEXT, F(colour_preset[1]), sizeof g_config.colour_preset[1], 0, 0, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "Preset3", SET_TEXT, F(colour_preset[2]), sizeof g_config.colour_preset[2], 0, 0, NULL, NULL, false, ERR_COLOUR},
    ON_OFF("Colour", "HDR", hdr, true),
    {"Colour", "HDRBrightness", SET_INT, F(hdr_brightness), 0, -100, 100, NULL, NULL, false, ERR_COLOUR},
    {"Colour", "HDRHighlights", SET_INT, F(hdr_highlights), 0, -100, 100, NULL, NULL, false, ERR_COLOUR},
    {"Performance", "FPS|FrameRate", SET_INT, F(fps), 0, FPS_MIN, FPS_MAX, NULL, NULL, false, ERR_MISC},
    ON_OFF("Performance", "VSync", vsync, false),
    ON_OFF("Performance", "ShaderPrewarm", shader_prewarm, true),
    {"Performance", "LowEnd", SET_CHOICE, F(low_end), 0, 0, 0, "Off|false|no|0,On|true|yes|1,Toaster|tostadora|2,Brick|ladrillo|3", NULL, true,
     ERR_MISC},
    // (fix1208) Low-end mode's HUD: at the screen's size (as before), at most 720 lines, or in the 3D picture (lowend_hud)
    {"Performance", "LowEndHUD", SET_CHOICE, F(lowend_hud), 0, 0, 0, "Screen|sharp|full,720|light,With3D|3d|game", NULL, true,
     ERR_MISC},
    ON_OFF("Performance", "Shadows", shadows, false),
    ON_OFF("Performance", "Grass", grass, false),
    ON_OFF("Performance", "NearLeaves", near_leaves, false),  // (fix1208)
    ON_OFF("Performance", "Effects", effects, false),
    ON_OFF("Performance", "Bloom", bloom, false),
    ON_OFF("Performance", "DepthOfField", dof, false),  // (v11, B4)
    {"Performance", "AdrenoFix", SET_CHOICE, F(adreno_fix), 0, 0, 0, "Auto,Off", NULL, true, ERR_MISC},
#ifdef __ANDROID__
    ON_OFF("Performance", "ShowStats", show_stats, false),
#else  // (a desktop: On is the menu's Basic, as an older file has it; Full adds the GPU's and the CPU's lines)
    {"Performance", "ShowStats", SET_CHOICE, F(show_stats), 0, 0, 0, "Off|false|no|0,On|true|yes|1|basic,Full|2", NULL,
     false, ERR_MISC},
#endif
    {"Controls", "FaceButtons", SET_CHOICE, F(face_buttons), 0, 0, 0, "Position|positional,Label|labels|xbox",
     NULL, false, ERR_MISC},
    {"Controls", "MenuConfirm", SET_CHOICE, F(menu_confirm), 0, 0, 0, "Original,South,East", NULL, false, ERR_CONFIRM},
    ON_OFF("Controls", "BackgroundInput", background_input, false),
    {"Controls", "ComboInputWindow", SET_CHOICE, F(combo_window), 0, 0, 0, "Lenient,Strict", NULL, false, ERR_MISC},
    {"Controls", "ChatKey", SET_TEXT, F(chat_key), sizeof g_config.chat_key, 0, 0, NULL, NULL, false, ERR_MISC},
    {"Mouse", "MouseSensitivity", SET_FLOAT, F(mouse_sensitivity), 0, 0.1f, 10.0f, NULL, NULL, false, ERR_VIEW},
    ON_OFF("Controls", "PhoneRumble", phone_rumble, false),
    {"Controls", "CameraShake", SET_INT, F(camera_shake), 0, 0, 100, NULL, NULL, false, ERR_MISC},
    {"Controls", "Deadzone", SET_INT, F(stick_deadzone), 0, 0, 30, NULL, NULL, false, ERR_MISC},
    ON_OFF("Controls", "LockOn", lock_on, false),
    ON_OFF("Controls", "GyroAim", gyro_aim, false),
    {"Controls", "GyroSensitivity", SET_FLOAT, F(gyro_sensitivity), 0, 0.2f, 3.0f, NULL, NULL, false, ERR_VIEW},
#ifndef __ANDROID__
    ON_OFF("Controls", "MouseMenus", mouse_menus, false),
#endif
    {"Touch", "Controls", SET_CHOICE, F(touch_controls), 0, 0, 0, "Auto,On,Off", NULL, false, ERR_MISC},
    ON_OFF("Touch", "MoveHUD", touch_hud, false),
    ON_OFF("Touch", "ShowAttacks", touch_show[TB_ATTACKS], false),
    ON_OFF("Touch", "ShowDodge", touch_show[TB_DODGE], false),
    ON_OFF("Touch", "ShowGuard", touch_show[TB_GUARD], false),
    ON_OFF("Touch", "ShowSheathe", touch_show[TB_SHEATHE], false),
    ON_OFF("Touch", "ShowPlus", touch_show[TB_PLUS], false),
    ON_OFF("Touch", "ShowMinus", touch_show[TB_MINUS], false),
    ON_OFF("Touch", "ShowDpad", touch_show[TB_DPAD], false),
    ON_OFF("Touch", "ShowL", touch_show[TB_L], false),
    ON_OFF("Touch", "ShowZL", touch_show[TB_ZL], false),
    ON_OFF("Touch", "ShowZR", touch_show[TB_ZR], false),
    ON_OFF("Touch", "ShowMenuZL", touch_show[TB_MENU_ZL], false),
    ON_OFF("Touch", "ShowMenuZR", touch_show[TB_MENU_ZR], false),
    ON_OFF("Touch", "ShowMenuPad", touch_show[TB_MENU_PAD], false),
    ON_OFF("Touch", "ShowL3", touch_show[TB_L3], false),
    ON_OFF("Touch", "ShowR3", touch_show[TB_R3], false),
    ON_OFF("Touch", "ShowStick", touch_show[TB_STICK], false),
    ON_OFF("Touch", "LockOnButtons", lock_buttons, false),  // (written by the app: config_load)
    ON_OFF("Touch", "ShowRanged", touch_show[TB_RANGED], false),
    ON_OFF("Touch", "ShowFire", touch_show[TB_FIRE], false),
    ON_OFF("Touch", "ShowSecond", touch_show[TB_SECOND], false),
    ON_OFF("Touch", "ShowAim", touch_show[TB_AIM], false),
    ON_OFF("Touch", "ShowRangedSpecial", touch_show[TB_RSPECIAL], false),
    ON_OFF("Touch", "ShowAmmo", touch_show[TB_AMMO], false),
    ON_OFF("Touch", "ShowItemArrows", touch_show[TB_ITEM_ARROWS], false),
    ON_OFF("Touch", "StickRun", touch_show[TB_STICK_RUN], false),
    ON_OFF("Touch", "GuardSlide", touch_show[TB_GUARD_SLIDE], false),
    ON_OFF("Touch", "ShowLockOn", touch_show[TB_LOCKON], false),
    ON_OFF("Touch", "ShowMapButton", touch_show[TB_MAP_BUTTON], false),  // (1.0.2)
    ON_OFF("Touch", "FloatingStick", touch_show[TB_FLOAT_STICK], false),
    ON_OFF("Touch", "ShowMenuLR", touch_show[TB_MENU_LR], false),
    ON_OFF("Touch", "DpadInMenus", touch_show[TB_DPAD_MENUS], false),
    ON_OFF("Touch", "ArtsWithController", touch_show[TB_ARTS_PAD], false),
    ON_OFF("Touch", "HoldToHide", touch_show[TB_HOLD_HIDE], false),
    ON_OFF("Touch", "SlideBoth", touch_show[TB_SLIDE_BOTH], false),
    ON_OFF("Touch", "CameraRightHalf", touch_show[TB_CAM_RIGHT], false),  // (1.0.2, S-CAM)
    ON_OFF("Touch", "ShowWeaponTree", touch_show[TB_WEAPON_TREE], false),  // (1.0.2: runtime/weapon_tree.h)
    ON_OFF("Touch", "ShowArtButtons", touch_show[TB_ART_BUTTONS], false),  // (1.1, A13: runtime/touch.cpp C_ART1..3)
    ON_OFF("Touch", "HideArtsPanel", touch_show[TB_HIDE_ARTS_HUD], false),  // (1.2: nvn/vulkan/exec.c)
    ON_OFF("Touch", "AutoRunButton", touch_show[TB_RUN_BUTTON], false),     // (1.1, A15: runtime/touch.cpp)
    ON_OFF("Touch", "ItemWheel", touch_show[TB_ITEM_WHEEL], false),         // (1.2: runtime/item_wheel.h)
    ON_OFF("Touch", "ItemWheelUse", touch_show[TB_WHEEL_USE], false),
// (Combo<n>Pad: PADB_*'s order, config.h; 1.0.1.1's names first, as it wrote them; a version that doesn't know a name
// reads None)
#define COMBO_PADS "None,L3,R3,Minus,Guide,Misc,Paddle1,Paddle2,Paddle3,Paddle4,Touchpad,A,B,X,Y,L,R,ZL,ZR,Plus,Up,Down,Left,Right," \
    "Raw0,Raw1,Raw2,Raw3,Raw4,Raw5,Raw6,Raw7,Raw8,Raw9,Raw10,Raw11,Raw12,Raw13,Raw14,Raw15,Raw16,Raw17,Raw18,Raw19,Raw20,Raw21,Raw22,Raw23,Raw24,Raw25,Raw26,Raw27,Raw28,Raw29,Raw30,Raw31,Raw32,Raw33,Raw34,Raw35,Raw36,Raw37,Raw38,Raw39,Raw40,Raw41,Raw42,Raw43,Raw44,Raw45,Raw46,Raw47,Raw48,Raw49,Raw50,Raw51,Raw52,Raw53,Raw54,Raw55,Raw56,Raw57,Raw58,Raw59,Raw60,Raw61,Raw62,Raw63"
#define COMBO(n) {"Touch", "Combo" #n, SET_TEXT, F(touch_combo[n - 1]), sizeof g_config.touch_combo[0], 0, 0, NULL, NULL, false, ERR_MISC}, \
    {"Touch", "Combo" #n "Pad", SET_CHOICE, F(touch_combo_pad[n - 1]), 0, 0, 0, COMBO_PADS, NULL, false, ERR_MISC}
    COMBO(1), COMBO(2), COMBO(3), COMBO(4), COMBO(5), COMBO(6),
#define COMBO_PAD(n) {"Touch", "Combo" #n "Pad", SET_CHOICE, F(touch_combo_pad[n - 1]), 0, 0, 0, COMBO_PADS, NULL, false, ERR_MISC}
    COMBO_PAD(7), COMBO_PAD(8), COMBO_PAD(9), COMBO_PAD(10), COMBO_PAD(11), COMBO_PAD(12), COMBO_PAD(13), COMBO_PAD(14),
    COMBO_PAD(15),  // (1.0.2: the buttons of 7 to 15 are only in the layout profiles)
    {"Touch", "ItemWheelPad", SET_CHOICE, F(item_wheel_pad), 0, 0, 0, COMBO_PADS, NULL, false, ERR_MISC},  // (1.2)
    {"Touch", "CameraSpeed", SET_FLOAT, F(touch_camera), 0, 0.2f, 5.0f, NULL, NULL, false, ERR_VIEW},
    {"Touch", "CameraSmoothing", SET_INT, F(touch_cam_smooth), 0, 0, 100, NULL, NULL, false, ERR_MISC},
    {"Touch", "Opacity", SET_FLOAT, F(touch_opacity), 0, 0.2f, 1.0f, NULL, NULL, false, ERR_VIEW},
    ON_OFF("Touch", "Vibration", touch_vibration, false),
    KEYS("MoveUp", BIND_MOVE_UP), KEYS("MoveDown", BIND_MOVE_DOWN), KEYS("MoveLeft", BIND_MOVE_LEFT),
    KEYS("MoveRight", BIND_MOVE_RIGHT), KEYS("Walk", BIND_WALK), KEYS("CameraUp", BIND_CAM_UP),
    KEYS("CameraDown", BIND_CAM_DOWN), KEYS("CameraLeft", BIND_CAM_LEFT), KEYS("CameraRight", BIND_CAM_RIGHT),
    KEYS("A", BIND_A), KEYS("B", BIND_B), KEYS("X", BIND_X),
    KEYS("Y", BIND_Y), KEYS("L", BIND_L), KEYS("R", BIND_R), KEYS("ZL", BIND_ZL), KEYS("ZR", BIND_ZR),
    KEYS("Plus", BIND_PLUS), KEYS("Minus", BIND_MINUS), KEYS("DpadUp", BIND_DPAD_UP), KEYS("DpadDown", BIND_DPAD_DOWN),
    KEYS("DpadLeft", BIND_DPAD_LEFT), KEYS("DpadRight", BIND_DPAD_RIGHT), KEYS("LeftStickClick", BIND_LSTICK),
    KEYS("RightStickClick", BIND_RSTICK), KEYS("ItemLeft", BIND_ITEM_LEFT), KEYS("ItemRight", BIND_ITEM_RIGHT),
    KEYS("ItemWheelKey", BIND_ITEM_WHEEL),  // (1.2)
    // (not "Combo1": [Touch] has that key, and a key names one setting whatever its section)
    KEYS("Combo1Key", BIND_COMBO1), KEYS("Combo2Key", BIND_COMBO2), KEYS("Combo3Key", BIND_COMBO3),
    KEYS("Combo4Key", BIND_COMBO4), KEYS("Combo5Key", BIND_COMBO5), KEYS("Combo6Key", BIND_COMBO6),
    KEYS("Combo7Key", BIND_COMBO7), KEYS("Combo8Key", BIND_COMBO8), KEYS("Combo9Key", BIND_COMBO9),
    KEYS("Combo10Key", BIND_COMBO10), KEYS("Combo11Key", BIND_COMBO11), KEYS("Combo12Key", BIND_COMBO12),
    KEYS("Combo13Key", BIND_COMBO13), KEYS("Combo14Key", BIND_COMBO14), KEYS("Combo15Key", BIND_COMBO15),
    {"Multiplayer", "Port", SET_INT, F(ldn_port), 0, 1, 65535, NULL, NULL, true, ERR_NET},
    {"Multiplayer", "Join", SET_TEXT, F(ldn_join), sizeof g_config.ldn_join, 0, 0, NULL, NULL, true, ERR_NET},
    {"Multiplayer", "Server", SET_TEXT, F(ldn_server), sizeof g_config.ldn_server, 0, 0, NULL, NULL, false, ERR_SERVER},
    {"Multiplayer", "Key", SET_TEXT, F(ldn_key), sizeof g_config.ldn_key, 0, 0, NULL, NULL, false, ERR_SERVER},
    ON_OFF("Multiplayer", "SyncSmallMonsters", sync_small_monsters, true),
    ON_OFF("Multiplayer", "OnlineNoticeShown", online_notice, false),  // (written as the notice closes: settings_panel.cpp)
    ON_OFF("Multiplayer", "ModsWarning", mods_warning, true),  // (1.1: the card about mods on, before going online)
    // crossplay with emulators (runtime/net/net.h: XPLAY_*, xroom.c, ryuldn.c)
    {"Multiplayer", "Crossplay", SET_CHOICE, F(crossplay), 0, 0, 0,
     "Off|no|false|0,Rooms|yuzu|eden|citron|sudachi|suyu|1,Ryujinx|ryubing|ldn|2", NULL, false, ERR_XPLAY},
    ON_OFF("Multiplayer", "PlayWithMHXX", play_with_mhxx, true),  // (crossplay with MHXX: runtime/net/xpia.c, at the start)
    {"Multiplayer", "Room", SET_TEXT, F(xroom), sizeof g_config.xroom, 0, 0, NULL, NULL, false, ERR_XPLAY},
    {"Multiplayer", "RoomPassword", SET_TEXT, F(xroom_password), sizeof g_config.xroom_password, 0, 0, NULL, NULL, false,
     ERR_XPLAY},
    {"Multiplayer", "Nickname", SET_TEXT, F(xnick), sizeof g_config.xnick, 0, 0, NULL, NULL, false, ERR_XPLAY},
    ON_OFF("Multiplayer", "RoomHost", xroom_host, false),
    {"Multiplayer", "RoomHostPort", SET_INT, F(xroom_host_port), 0, 0, 65535, NULL, NULL, false, ERR_XPLAY},
    {"Multiplayer", "RyujinxServer", SET_TEXT, F(ryu_server), sizeof g_config.ryu_server, 0, 0, NULL, NULL, false,
     ERR_XPLAY},
    {"Multiplayer", "RyujinxPassphrase", SET_TEXT, F(ryu_passphrase), sizeof g_config.ryu_passphrase, 0, 0, NULL, NULL,
     false, ERR_XPLAY},
    {"Monster HP", "1Player|1Players", SET_FACTOR, F(hp.scale[0]), 0, HP_SCALE_MIN, HP_SCALE_MAX, NULL, NULL, true, ERR_HP},
    {"Monster HP", "2Players|2Player", SET_FACTOR, F(hp.scale[1]), 0, HP_SCALE_MIN, HP_SCALE_MAX, NULL, NULL, true, ERR_HP},
    {"Monster HP", "3Players|3Player", SET_FACTOR, F(hp.scale[2]), 0, HP_SCALE_MIN, HP_SCALE_MAX, NULL, NULL, true, ERR_HP},
    {"Monster HP", "4Players|4Player", SET_FACTOR, F(hp.scale[3]), 0, HP_SCALE_MIN, HP_SCALE_MAX, NULL, NULL, true, ERR_HP},
    ON_OFF("Village Quests", "VillageQuestsInHub", village_in_hub, true),
    {"Village Quests", "HubHP", SET_FACTOR, F(hp.village), 0, HP_SCALE_MIN, HP_SCALE_MAX, NULL, NULL, true, ERR_VILLAGE},
    ON_OFF("Quest Rewards", "SendAllRewards", send_all_rewards, false),  // (runtime/hle/rewards.c reads it as it acts)
    ON_OFF("Gathering", "GatherAll", gather_all, false),  // (runtime/hle/gather.c reads it as it acts)
    {"Performance", "StatsSize", SET_CHOICE, F(stats_size), 0, 0, 0, "Small,Medium,Large", number_size_values, false,
     ERR_MISC},
    ON_OFF("Hunting Aids", "MonstersOnMap", monsters_on_map, false),  // (runtime/hle/huntaids.c, each frame)
    ON_OFF("Hunting Aids", "DamageNumbers", damage_numbers, false),
    ON_OFF("Hunting Aids", "WeaponTreeReveal", weapon_tree_reveal, false),  // (v11, D4)
    {"Hunting Aids", "DamageNumberSize", SET_CHOICE, F(number_size), 0, 0, 0, "Small,Medium,Large", number_size_values,
     false, ERR_MISC},
    {"Hunting Aids", "DamageNumberColour", SET_CHOICE, F(number_colour), 0, 0, 0,
     "White,Yellow,Red,LightBlue|light blue|blue,Green,ByHit|by hit|hit", NULL, false, ERR_MISC},
    {"Hunting Aids", "DamageNumberStyle", SET_CHOICE, F(number_style), 0, 0, 0, "Classic,Outlined,Compact,Burst", NULL,
     false, ERR_MISC},
    ON_OFF("Hunting Aids", "MonsterHealthBars", monster_bars, false),
    ON_OFF("Discord", "RichPresence", discord, false),
    ON_OFF("Discord", "ShowHunter", discord_hunter, false),
    ON_OFF("Bonus Content", "BonusContent", bonus_content, true),
    ON_OFF("Comforts", "FlexCancel", flex_cancel, false),  // (runtime/hle/flexcancel.c reads it as it acts)
    ON_OFF("Comforts", "SharpenCancel", sharpen_cancel, false),  // (flexcancel.c reads it as it acts too)
    ON_OFF("Comforts", "RewardsNoTimeLimit", rewards_no_limit, false),  // (runtime/hle/rewards.c reads it as it acts)
    {"Comforts", "EndWait", SET_CHOICE, F(end_wait), 0, 0, 0, "ZL+ZR|zlzr,L+R|lr,Off|none", NULL, false, ERR_MISC},
    {"Comforts", "EndWaitHold", SET_FLOAT, F(end_wait_hold), 0, END_WAIT_HOLD_MIN, END_WAIT_HOLD_MAX, NULL, NULL, false,
     ERR_MISC},  // (runtime/hle/questend.c reads both as it acts)
    {"Audio", "Volume", SET_INT, F(volume), 0, 0, 100, NULL, NULL, false, ERR_MISC},
    ON_OFF("Audio", "MuteInBackground", mute_in_background, false),
    ON_OFF("Audio", "Reverb", reverb, false),
    ON_OFF("Audio", "ScreenRecording", rec_audio, false),
    ON_OFF("Application", "PauseInBackground", pause_background, false),
    ON_OFF("Application", "PauseInMenu", pause_menu, false),
    ON_OFF("Application", "ConfirmExit", confirm_exit, false),
    {"Application", "Language", SET_CHOICE, F(language), 0, 0, 0, "English|en,Spanish|es", NULL, false, ERR_LANGUAGE},
    {"Application", "ButtonIcons", SET_CHOICE, F(button_icons), 0, 0, 0, "Xbox,Switch,PlayStation", NULL, false, ERR_ICONS},
    {"Application", "Theme", SET_CHOICE, F(menu_theme), 0, 0, 0, "Gold,Blue,Hunter", NULL, false, ERR_MISC},
    {"Application", "MenuScale", SET_INT, F(menu_scale), 0, 50, 200, NULL, NULL, false, ERR_SCALE},
    ON_OFF("Application", "ThanksShown", thanks_shown, false),  // (written as the thank-you closes: settings_panel.cpp)
    {"Application", "Updates", SET_CHOICE, F(updates), 0, 0, 0, "Off|never|0,On|ask|auto|automatic|1", NULL, false, ERR_UPDATES},
#ifndef __ANDROID__  // (a phone's settings button is always on the screen: no notice, no key)
    ON_OFF("Application", "MenuHintSeen", menu_hint_seen, false),
#endif
};
#undef ON_OFF
#undef KEYS
const int g_nsettings = (int)(sizeof g_settings / sizeof g_settings[0]);

const ConfigSetting *config_bind_setting(int bind) {
    for (int i = 0; i < g_nsettings; i++)
        if (g_settings[i].kind == SET_KEYS && g_settings[i].field == F(binds[bind])) return &g_settings[i];
    return NULL;
}
#undef F

// [Keybinds] names: SDL's for a key, but its own for the ones whose name has a ',' (the list's separator) or a
// ';' / '#' (a comment in the file), and for the mouse buttons and wheel
static const struct { int code; const char *name; } key_names[] = {
    {SDL_SCANCODE_COMMA, "Comma"}, {SDL_SCANCODE_KP_COMMA, "Keypad Comma"}, {SDL_SCANCODE_SEMICOLON, "Semicolon"},
    {SDL_SCANCODE_KP_HASH, "Keypad Hash"}, {KEY_MOUSE + SDL_BUTTON_LEFT, "Mouse Left"},
    {KEY_MOUSE + SDL_BUTTON_RIGHT, "Mouse Right"}, {KEY_MOUSE + SDL_BUTTON_MIDDLE, "Mouse Middle"},
    {KEY_MOUSE + SDL_BUTTON_X1, "Mouse 4"}, {KEY_MOUSE + SDL_BUTTON_X2, "Mouse 5"}, {KEY_WHEEL_UP, "Wheel Up"},
    {KEY_WHEEL_DOWN, "Wheel Down"},
};
const char *config_key_name(int code) {
    for (size_t i = 0; i < sizeof key_names / sizeof *key_names; i++)
        if (key_names[i].code == code) return key_names[i].name;
    const char *n = code > 0 && code < SDL_SCANCODE_COUNT ? SDL_GetScancodeName((SDL_Scancode)code) : "";
    return n && !strpbrk(n, ",;#") ? n : "";
}
int config_key_code(const char *name) {
    if (!*name) return 0;
    for (size_t i = 0; i < sizeof key_names / sizeof *key_names; i++)
        if (!strcasecmp(key_names[i].name, name)) return key_names[i].code;
    SDL_Scancode sc = SDL_GetScancodeFromName(name);
    return sc != SDL_SCANCODE_UNKNOWN && *config_key_name((int)sc) ? (int)sc : 0;
}
// One of a [Keybinds] row's keys: a key or button with a name, not one the recomp keeps for itself (keymap.h)
static bool bind_key_valid(int code) { return !code || (*config_key_name(code) && !key_reserved(code)); }

// Is name (squashed) one of the '|'-separated spellings in list (from list, up to its end or a ',')? With *index, the
// number of the ','-separated item it matched.
static bool spelled(const char *list, const char *name, int *index) {
    int item = 0;
    for (const char *p = list; *p;) {
        size_t n = strcspn(p, "|,");
        char one[64];
        snprintf(one, sizeof one, "%.*s", (int)n, p);
        squash(one);
        size_t len = strlen(one);
        bool prefix = len && one[len - 1] == '*';
        if (prefix ? !strncmp(name, one, len - 1) : !strcmp(name, one)) {
            if (index) *index = item;
            return true;
        }
        p += n;
        if (*p == ',') item++;
        if (*p) p++;
    }
    return false;
}

const ConfigSetting *config_setting(const char *key) {
    char k[64];
    snprintf(k, sizeof k, "%s", key);
    squash(k);
    for (int i = 0; i < g_nsettings; i++)
        if (spelled(g_settings[i].key, k, NULL)) return &g_settings[i];
    return NULL;
}

// The first spelling of a choice (as the file writes it)
static void choice_name(const char *list, int index, char *buf, size_t size) {
    const char *p = list;
    for (int i = 0; i < index && p; i++) if ((p = strchr(p, ','))) p++;
    if (!p) p = list;
    snprintf(buf, size, "%.*s", (int)strcspn(p, "|,"), p);
}

static int *field_int(const Config *c, size_t at) { return (int *)((char *)c + at); }
static float *field_float(const ConfigSetting *s, const Config *c) { return (float *)((char *)c + s->field); }
static int choice_value(const ConfigSetting *s, int index) { return s->values ? s->values[index] : index; }
static int nchoices(const ConfigSetting *s) {
    int n = 1;
    for (const char *p = s->choices; *p; p++) n += *p == ',';
    return n;
}

static bool parse_bool(const char *v, int *out) {
    if (!strcmp(v, "on") || !strcmp(v, "1") || !strcmp(v, "true") || !strcmp(v, "yes")) *out = 1;
    else if (!strcmp(v, "off") || !strcmp(v, "0") || !strcmp(v, "false") || !strcmp(v, "no")) *out = 0;
    else return false;
    return true;
}

bool config_parse(const ConfigSetting *s, const char *value, Config *c) {
    char v[256], *end;
    snprintf(v, sizeof v, "%s", value);
    if (s->kind == SET_INT || s->kind == SET_FLOAT) squash_number(v);
    else squash(v);
    int index;
    float f[4];
    switch (s->kind) {
    case SET_BOOL: return parse_bool(v, field_int(c, s->field));
    case SET_INT: {
#if FPS_MAX == FPS_UNLIMITED  // (a desktop's FPS = Unlimited, as config_format writes it)
        if (s->field == offsetof(Config, fps) && !strcasecmp(v, "Unlimited")) {
            *field_int(c, s->field) = FPS_UNLIMITED;
            return true;
        }
#endif
        double d = strtod(v, &end);
        if (end == v || *end || !(d >= s->min && d <= s->max)) return false;
        *field_int(c, s->field) = (int)d;
        return true;
    }
    case SET_FLOAT: {
        float x = strtof(v, &end);
        if (end == v || *end || !(x >= s->min && x <= s->max)) return false;
        *field_float(s, c) = x;
        return true;
    }
    case SET_FACTOR:
        if (parse_factors(v, f) != 1) return false;
        *field_float(s, c) = f[0];
        return true;
    case SET_CHOICE:
        if (!spelled(s->choices, v, &index)) return false;
        *field_int(c, s->field) = choice_value(s, index);
        return true;
    case SET_SIZE:
        if (spelled(s->choices, v, NULL)) {
            *field_int(c, s->field) = *field_int(c, s->field2) = 0;
            return true;
        }
        return parse_size(v, field_int(c, s->field), field_int(c, s->field2));
    case SET_ASPECT: return parse_aspect(v, field_float(s, c));
    case SET_TEXT:  // (as written: host names keep their dashes)
        snprintf((char *)c + s->field, s->field2, "%s", value);
        return true;
    case SET_KEYS: {  // names separated by ',' ("Return, Keypad Enter"), or None
        int keys[BIND_KEYS] = {0}, n = 0;
        if (strcmp(v, "none") && *v)
            for (const char *p = value;; p++) {
                size_t len = strcspn(p, ",");
                char one[64];
                snprintf(one, sizeof one, "%.*s", (int)len, p);
                char *a = one, *b = one + strlen(one);
                while (isspace((unsigned char)*a)) a++;
                while (b > a && isspace((unsigned char)b[-1])) *--b = 0;
                int code = config_key_code(a);
                if (!code || !bind_key_valid(code) || n == BIND_KEYS) return false;
                if (!n || keys[0] != code) keys[n++] = code;
                p += len;
                if (!*p) break;
            }
        memcpy(field_int(c, s->field), keys, sizeof keys);
        return true;
    }
    }
    return false;
}

void config_format(const ConfigSetting *s, const Config *c, char *buf, size_t size) {
    int iv = s->kind == SET_FLOAT || s->kind == SET_FACTOR || s->kind == SET_ASPECT || s->kind == SET_TEXT
                 ? 0 : *field_int(c, s->field);
    float fv = s->kind == SET_FLOAT || s->kind == SET_FACTOR || s->kind == SET_ASPECT ? *field_float(s, c) : 0;
    switch (s->kind) {
    case SET_BOOL: snprintf(buf, size, "%s", iv ? "On" : "Off"); break;
    case SET_INT:
#if FPS_MAX == FPS_UNLIMITED
        if (s->field == offsetof(Config, fps) && iv >= FPS_UNLIMITED) {
            snprintf(buf, size, "Unlimited");
            break;
        }
#endif
        snprintf(buf, size, "%d", iv);
        break;
    case SET_FLOAT:
    case SET_FACTOR: snprintf(buf, size, "%g", (double)fv); break;
    case SET_CHOICE:
        for (int i = 0, n = nchoices(s); i < n; i++)
            if (choice_value(s, i) == iv) { choice_name(s->choices, i, buf, size); return; }
        choice_name(s->choices, 0, buf, size);
        break;
    case SET_SIZE:
        if (iv) snprintf(buf, size, "%dx%d", iv, *field_int(c, s->field2));
        else choice_name(s->choices, 0, buf, size);
        break;
    case SET_ASPECT:
        if (fv == 0) snprintf(buf, size, "Auto");
        else snprintf(buf, size, "%g", (double)fv);
        break;
    case SET_TEXT: snprintf(buf, size, "%s", (const char *)c + s->field); break;
    case SET_KEYS: {
        const int *k = field_int(c, s->field);
        size_t n = 0;
        if (size) *buf = 0;
        for (int i = 0; i < BIND_KEYS; i++)
            if (k[i] && n < size) n += (size_t)snprintf(buf + n, size - n, "%s%s", n ? ", " : "", config_key_name(k[i]));
        if (!n) snprintf(buf, size, "None");
        break;
    }
    }
}

bool config_valid(const ConfigSetting *s, const Config *c) {
    switch (s->kind) {
    case SET_BOOL: {
        int v = *field_int(c, s->field);
        return v == 0 || v == 1;
    }
    case SET_INT: {
        int v = *field_int(c, s->field);
        return v >= s->min && v <= s->max;
    }
    case SET_FLOAT:
    case SET_FACTOR: {
        float v = *field_float(s, c);
        return isfinite(v) && v >= s->min && v <= s->max;
    }
    case SET_CHOICE:
        for (int i = 0, n = nchoices(s); i < n; i++)
            if (choice_value(s, i) == *field_int(c, s->field)) return true;
        return false;
    case SET_SIZE: {
        int w = *field_int(c, s->field), h = *field_int(c, s->field2);
        return (!w && !h) || (w >= 320 && w <= 16384 && h >= 180 && h <= 16384);
    }
    case SET_ASPECT: {
        float v = *field_float(s, c);
        return isfinite(v) && (v == 0 || (v >= s->min && v <= s->max));
    }
    case SET_TEXT: {  // (one line, and no comment character: the file would read it back cut short)
        const char *t = (const char *)c + s->field;
        return memchr(t, 0, s->field2) && !strpbrk(t, "\r\n;#");
    }
    case SET_KEYS: {
        const int *k = field_int(c, s->field);
        for (int i = 0; i < BIND_KEYS; i++)
            if (!bind_key_valid(k[i])) return false;
        return true;
    }
    }
    return false;
}

bool config_equal(const ConfigSetting *s, const Config *a, const Config *b) {
    switch (s->kind) {
    case SET_FLOAT:
    case SET_FACTOR:
    case SET_ASPECT: return *field_float(s, a) == *field_float(s, b);
    case SET_SIZE:
        return *field_int(a, s->field) == *field_int(b, s->field) &&
               *field_int(a, s->field2) == *field_int(b, s->field2);
    case SET_TEXT: return !strcmp((const char *)a + s->field, (const char *)b + s->field);
    case SET_KEYS: return !memcmp(field_int(a, s->field), field_int(b, s->field), sizeof(int) * BIND_KEYS);
    default: return *field_int(a, s->field) == *field_int(b, s->field);
    }
}

bool config_restart_key(const char *key) {
    const ConfigSetting *s = config_setting(key);
    return s && s->restart;
}

bool config_range(const char *key, float *min, float *max) {
    const ConfigSetting *s = config_setting(key);
    if (!s || (s->kind != SET_INT && s->kind != SET_FLOAT && s->kind != SET_FACTOR && s->kind != SET_ASPECT)) return false;
    *min = s->min, *max = s->max;
    return true;
}

// What DEFAULT_INI says of a setting: the comment lines above its key (keys right below one another, 1Player..4Players,
// share them). A line wrapped in the file is joined to the one before (that one long, not ending a sentence);
// "Default: x" goes last, left out when x is empty.
bool config_help(const char *key, char *buf, size_t size) {
    const char *p = DEFAULT_INI, *block = NULL;  // block: the comment lines that go with the next key
    bool after_key = false;
    size_t klen = strlen(key);
    while (*p) {
        const char *end = strchr(p, '\n');
        if (!end) end = p + strlen(p);
        if (*p == ';') {
            if (!block || after_key) block = p;
            after_key = false;
        } else if (p == end || *p == '[') {
            block = NULL, after_key = false;
        } else {
            after_key = true;
            if (block && (size_t)(end - p) > klen && !strncmp(p, key, klen) && (p[klen] == ' ' || p[klen] == '=')) break;
        }
        p = *end ? end + 1 : end;
    }
    if (!*p || !block || !size) return false;
    size_t n = 0;
    char dflt[128] = "", prev[256] = "";
    *buf = 0;
    for (const char *l = block; *l == ';';) {
        const char *end = strchr(l, '\n');
        char line[256];
        snprintf(line, sizeof line, "%.*s", (int)(end - l - 1), l + 1);
        const char *t = line + (*line == ' ');
        if (!strncmp(t, "Default:", 8)) {
            snprintf(dflt, sizeof dflt, "%s", t + 8 + (t[8] == ' '));
        } else {
            size_t pl = strlen(prev);
            bool list = strchr(t, ',') != NULL;  // (the values it takes, "Off, 2x, 4x": a line of its own)
            for (const char *c = t; *c && list; c++) list = *c != ' ' || c[-1] == ',';
            bool join = pl >= 80 && !strchr(".!?:)", prev[pl - 1]) && strncmp(t, "Between ", 8) && !list;
            if (n) n += (size_t)snprintf(buf + n, n < size ? size - n : 0, "%s", join ? " " : "\n");
            n += (size_t)snprintf(buf + n, n < size ? size - n : 0, "%s", t);
            snprintf(prev, sizeof prev, "%s", line);
        }
        l = end + 1;
    }
    if (*dflt) n += (size_t)snprintf(buf + n, n < size ? size - n : 0, "%sDefault: %s", n ? "\n" : "", dflt);
    return n > 0;
}

static int desktop_w, desktop_h;
static bool render_auto = true;
static bool g_shadows_set, g_bloom_set, g_dof_set;  // (the file says Shadows / Bloom: an older one doesn't, and LowEnd then takes them off)
static bool g_lock_buttons_set;          // (it says LockOnButtons: one of 0.1.8 or before doesn't)

static void set_key(const char *key, char *val, int line) {
    char k[64], v[256];
    snprintf(k, sizeof k, "%s", key);
    snprintf(v, sizeof v, "%s", val);
    squash(k);
    squash(v);
    if (!strncmp(k, "quest", 5) && isdigit((unsigned char)k[5])) {  // [Monster HP] Quest<number> = factors
        HpScale *h = &g_config.hp;
        char *end;
        unsigned long q = strtoul(k + 5, &end, 10);
        float f[4];
        int n = parse_factors(v, f);
        if (*end || !q || (n != 1 && n != 4)) {
            LOG("[config] line %d: \"%s\" is not a value %s takes; using the default\n", line, val, key);
            return;
        }
        int i = 0;
        while (i < h->quests && h->quest[i].quest != q) i++;
        if (i == HP_QUESTS_MAX) { LOG("[config] line %d: more than %d quests set apart\n", line, HP_QUESTS_MAX); return; }
        h->quest[i].quest = (uint32_t)q;
        for (int j = 0; j < 4; j++) h->quest[i].scale[j] = f[n == 4 ? j : 0];
        if (i == h->quests) h->quests++;
        return;
    }
    // [Multiplayer] RecentServer<n> / RecentKey<n> = a hub server or a matchmaking key typed and saved (1: the last one)
    size_t at = !strncmp(k, "recentserver", 12) ? 12 : !strncmp(k, "recentkey", 9) ? 9 : 0;
    if (at && isdigit((unsigned char)k[at])) {
        char *end;
        unsigned long n = strtoul(k + at, &end, 10);
        if (*end || n < 1 || n > LDN_RECENT) {
            LOG("[config] line %d: %s is not one of the %d remembered (ignored)\n", line, key, LDN_RECENT);
            return;
        }
        if (at == 12) snprintf(g_config.ldn_recent_server[n - 1], sizeof g_config.ldn_recent_server[0], "%s", val);
        else snprintf(g_config.ldn_recent_key[n - 1], sizeof g_config.ldn_recent_key[0], "%s", val);
        return;
    }
    const ConfigSetting *s = config_setting(key);
    if (!s) { LOG("[config] line %d: unknown setting \"%s\" (ignored)\n", line, key); return; }
    if (s->field == offsetof(Config, shadows)) g_shadows_set = true;
    if (s->field == offsetof(Config, bloom)) g_bloom_set = true;
    if (s->field == offsetof(Config, dof)) g_dof_set = true;
    if (s->field == offsetof(Config, lock_buttons)) g_lock_buttons_set = true;
    if (!config_parse(s, val, &g_config))
        LOG("[config] line %d: \"%s\" is not a value %s takes; using the default\n", line, val, key);
}

static int recent_same(const char *a, const char *b, bool nocase) { return nocase ? !strcasecmp(a, b) : !strcmp(a, b); }
void config_recent_add(char *list, int n, size_t width, const char *value, bool nocase) {
    if (!value || !*value || strlen(value) >= width || strpbrk(value, "\r\n;#")) return;  // (the file couldn't read it back)
    char keep[256];
    snprintf(keep, sizeof keep, "%s", value);  // (value may be one of the list's own)
    config_recent_remove(list, n, width, keep, nocase);
    memmove(list + width, list, width * (size_t)(n - 1));
    snprintf(list, width, "%s", keep);
}
bool config_recent_remove(char *list, int n, size_t width, const char *value, bool nocase) {
    for (int i = 0; i < n; i++) {
        if (!list[width * i] || !recent_same(list + width * i, value, nocase)) continue;
        memmove(list + width * i, list + width * (i + 1), width * (size_t)(n - 1 - i));
        memset(list + width * (n - 1), 0, width);
        return true;
    }
    return false;
}
// A hub server the player typed: not the default (empty), not Off, none of the short list's (settings_panel.cpp's
// typed_server)
static bool typed_server(const char *s) {
    static const char *const presets[] = LDN_SERVERS;
    if (!*s || !strcasecmp(s, "off")) return false;
    for (size_t i = 0; i < sizeof presets / sizeof *presets; i++)
        if (!strcasecmp(s, presets[i])) return false;
    return true;
}
// A remembered list as the file had it: its empty places, doubles and what the file can't hold left out, the rest in order
static void recent_tidy(char *list, int n, size_t width, bool nocase) {
    int kept = 0;
    for (int i = 0; i < n; i++) {
        const char *v = list + width * i;
        bool twice = false;
        for (int j = 0; j < kept && !twice; j++) twice = recent_same(list + width * j, v, nocase);
        if (!*v || twice || strpbrk(v, "\r\n;#")) continue;
        if (kept != i) memmove(list + width * kept, v, width);
        kept++;
    }
    memset(list + width * kept, 0, width * (size_t)(n - kept));
}

static char *trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}

// The largest size inside w x h matching the given aspect ratio, even numbers.
static void fit_aspect(int w, int h, float aspect, int *rw, int *rh) {
    if (aspect <= 0.0f) aspect = 16.0f / 9.0f;
    if ((float)w / (float)h > aspect)
        w = (int)((float)h * aspect + 0.5f);
    else
        h = (int)((float)w / aspect + 0.5f);
    *rw = w & ~1, *rh = h & ~1;
}

#ifdef __ANDROID__
// (a phone's Low-end mode below 100 %, a percent's or an exact size's 3D picture h lines tall: the HUD stays sharp over it,
// fsr.c vk_fsr_init: at the screen's size up to 720 lines or twice the 3D's, whichever is more. At a 2712x1220 screen's
// whole size it drew 9 times the pixels of the 3D at 33%, and a phone with an Adreno 710 was slower with LowEnd than
// without; Toaster: at most TOASTER_HUD_LINES, for the HUD, the game's last draw and the window's copy)
// (fix1208) LowEndHUD: 720, at most 720 lines (Toaster's cap stays where lower); With3D, no HUD picture of its own: the
// HUD is drawn into the 3D picture as without Low-end mode, and the whole frame is scaled up as it is shown (no pass)
static void lowend_hud(int h, int tw, int th, float aspect) {
    if (g_config.lowend_hud == LOWEND_HUD_3D) {
        LOG("[lowend] LowEndHUD With3D: the HUD in the %d-line 3D picture, as without Low-end mode\n", h);
        return;
    }
    int ow, oh, cap = g_config.low_end >= LOW_END_TOASTER ? TOASTER_HUD_LINES : h * 2 > 720 ? h * 2 : 720;
    if (g_config.lowend_hud == LOWEND_HUD_720 && cap > 720) cap = 720;
    if (th > cap) fit_aspect(tw * cap / th, cap, aspect, &ow, &oh);
    else fit_aspect(tw, th, aspect, &ow, &oh);
    g_fsr_output[0] = (uint32_t)ow, g_fsr_output[1] = (uint32_t)oh;
}
// (1.0.2: a phone's UpscaleFilter FSR1 without Low-end mode: the 3D picture w x h scaled up by FSR 1 to the screen's size,
// in the picture's shape, with the HUD drawn there over it as on a desktop, fsr.c; without it the HUD and the letters are
// part of the small picture, which FSR 1 would then sharpen too. The HUD's picture at the screen's size costs some GPU:
// the player's choice, off by default)
static void fsr1_hud(int w, int h, int tw, int th, float aspect) {
    int ow, oh;
    fit_aspect(tw, th, aspect, &ow, &oh);
    if (ow <= w && oh <= h) return;
    g_fsr_output[0] = (uint32_t)ow, g_fsr_output[1] = (uint32_t)oh;
    LOG("[config] UpscaleFilter FSR1: the HUD at %dx%d over the %dx%d 3D picture\n", ow, oh, w, h);
}
#endif

#ifndef __ANDROID__
// (a desktop) What the menu's Low-end mode (1), Toaster (LOW_END_TOASTER) or Brick (LOW_END_BRICK) sets RenderScale to: the
// 3D picture about LOW_END_LINES, TOASTER_LINES or BRICK_LINES tall whatever the screen - Low-end 66% at 1080p, 50% at
// 1440p, 33% at 4K, 93% at 768p; Toaster 50%, 37%, 25%, 70%; Brick 33%, 25%, 16%, 46% - never under 33% (Toaster: 25%,
// Brick: BRICK_SCALE) nor over 100%. Of the height config_load fits the 3D
// picture to: Resolution's (Desktop: the desktop's; Borderless at most the desktop's), in the picture's shape.
static int fitted_height(const Config *c) {
    int dw = desktop_w > 0 ? desktop_w : 1920, dh = desktop_h > 0 ? desktop_h : 1080;
    bool own = c->width > 0 && c->height > 0;
    int tw = own ? c->width : dw, th = own ? c->height : dh;
    if (c->display_mode == DISPLAY_BORDERLESS) tw = tw < dw ? tw : dw, th = th < dh ? th : dh;
    float aspect = c->aspect_ratio > 0 ? c->aspect_ratio : (float)tw / (float)th;
    if (aspect < 1.6f - 0.005f) aspect = 1.6f;  // (config_load's narrowest on a desktop)
    if (fabsf(aspect - 16.0f / 9.0f) < 0.01f) aspect = 16.0f / 9.0f;
    int w, h;
    fit_aspect(tw, th, aspect, &w, &h);
    return h;
}
int config_lowend_scale(const Config *c, int mode) {
    int h = fitted_height(c);
    int lines = mode == LOW_END_BRICK ? BRICK_LINES : mode == LOW_END_TOASTER ? TOASTER_LINES : LOW_END_LINES;
    int least = mode == LOW_END_BRICK ? BRICK_SCALE : mode == LOW_END_TOASTER ? 25 : 33, s = h > 0 ? lines * 100 / h : 100;
    return s < least ? least : s > 100 ? 100 : s;
}
#endif

// Sections of DEFAULT_INI the file lacks (written by an older build) are added with their defaults at its end; the
// player's own settings stay as they are.
static void append_missing_sections(const char *path, const char *seen) {
    FILE *o = NULL;
    for (const char *p = strstr(DEFAULT_INI, "\n["); p;) {
        const char *start = p + 1, *end = strstr(start, "\n["), *close = strchr(start, ']');
        p = end;
        char name[64], key[70];
        snprintf(name, sizeof name, "%.*s", (int)(close - start - 1), start + 1);
        for (char *q = name; *q; q++) *q = (char)tolower((unsigned char)*q);
        snprintf(key, sizeof key, "|%s|", name);
        if (strstr(seen, key)) continue;
        if (!o && !(o = fopen(path, "a"))) return;
        fprintf(o, "\n%.*s", (int)(end ? end - start : (long)strlen(start)), start);
        LOG("[config] added the [%s] section to %s\n", name, path);
    }
    if (o) fclose(o);
}

#ifdef __ANDROID__
// [Performance] AdrenoFix (Auto) on an Adreno whose system driver is older than Vulkan 1.1.128 (an Adreno 512 on 1.1.87,
// a Redmi Note 7): the 3D picture at least 720 lines tall (the screen's height on a shorter one). Below that whole frames
// came out in one colour (white, black, blue, magenta) under the HUD, with 2x MSAA too (msaa_floor, device.c, is for the
// 1.1.128 drivers' repeated picture); the MH4U and MH3U ports' Adreno fix draws those drivers at 3x the console's for the
// same reason (coloured flashes below 720 lines on an Adreno 630 on 1.1.87, 4u-native #7). The size is set before the
// device is made, so the GPU is the one the last start used (cache/gpu_last.txt, device.c pick_device): the first start on
// such a phone says so in the log and the next one has it. A driver of the player's own (Turnip) has none of it.
static bool g_adreno_floor_wanted, g_adreno_floor_applied;
// (1.1) Also an Adreno 610 or 618 on its V@05xx system driver (Vulkan 1.1.128, a Qualcomm driver 512.502.0): the GPU device
// lost below 720 lines, at 396x182 and 1200x540 in this port's logs, and in the MH4U, MH3U and MHXX ports' at 1x and 2x the
// console's (27 logs, all on V@0502), never at their 3x floor (720 lines); none on its V@0615 drivers
static bool adreno_old_driver(uint32_t vendor, uint32_t device, uint32_t api, uint32_t driver, bool custom) {
    if (vendor != 0x5143u || custom) return false;
    if (api < ((1u << 22) | (1u << 12) | 128u)) return true;
    bool lost_below_720 = (device >> 8) == 0x060100u || (device >> 8) == 0x060108u;  // (the 610's 0x6010001, the 618's 0x6010800)
    return lost_below_720 && api < (1u << 22 | 2u << 12) && (driver >> 22) == 512u && ((driver >> 12) & 0x3ffu) < 600u;
}
static void adreno_floor(int tw, int th, float aspect, int *w, int *h) {
    int target = th < 720 ? th : 720;
    if (g_config.adreno_fix || *h >= target) return;  // (AdrenoFix Off, or tall enough already)
    g_adreno_floor_wanted = true;
    unsigned vendor = 0, device = 0, api = 0, driver = 0;
    int custom = 1;
    FILE *f = fopen("cache/gpu_last.txt", "r");
    bool known = f && fscanf(f, "%x %x %x %d %x", &vendor, &device, &api, &custom, &driver) >= 4;  // (the driver: 1.1 on)
    if (f) fclose(f);
    if (!known || !adreno_old_driver(vendor, device, api, driver, custom != 0)) return;
    int sw = *w, sh = *h;
    fit_aspect(tw * target / th, target, aspect, w, h);
    g_adreno_floor_applied = true;
    LOG("[config] AdrenoFix: the 3D picture at %dx%d, not %dx%d: an Adreno (%x) on its system driver (Vulkan %u.%u.%u, V@%04u) "
        "shows whole frames in one colour or loses the GPU below 720 lines\n", *w, *h, sw, sh, device, api >> 22,
        (api >> 12) & 0x3ffu, api & 0xfffu, (driver >> 12) & 0x3ffu);
}
// (device.c) this start's GPU wants the floor and this start's size was set without it (the first start, or another GPU)
bool config_adreno_floor_missed(uint32_t vendor, uint32_t device, uint32_t api, uint32_t driver, bool custom) {
    return adreno_old_driver(vendor, device, api, driver, custom) && g_adreno_floor_wanted && !g_adreno_floor_applied;
}
#endif

void config_load(void) {
    char path[1100];
    config_path(path, sizeof path);
    FILE *f = fopen(path, "r");
    if (!f) {
        FILE *o = fopen(path, "w");
        const char *ini = DEFAULT_INI, *lang = NULL;
        // (a phone or a PC set to Spanish: the settings menu in Spanish from the start)
        int nloc = 0;
        SDL_Locale **loc = SDL_GetPreferredLocales(&nloc);
        bool spanish = loc && nloc > 0 && loc[0]->language && !SDL_strncasecmp(loc[0]->language, "es", 2);
        SDL_free(loc);
        if (spanish) lang = strstr(ini, "Language = English\n");
        if (o && lang) {
            fwrite(ini, 1, (size_t)(lang - ini), o);
            fputs("Language = Spanish\n", o);
            fputs(lang + strlen("Language = English\n"), o);
            fclose(o);
            g_config.language = 1;
            LOG("[config] wrote the default settings to %s (the menu in Spanish, as the system)\n", path);
        } else if (o) {
            fputs(ini, o);
            fclose(o);
            LOG("[config] wrote the default settings to %s\n", path);
        } else {
            LOG("[config] %s is missing and could not be written; using the defaults\n", path);
        }
    } else {
        char buf[512], seen[512] = "|";
        int line = 0;
        while (fgets(buf, sizeof buf, f)) {
            line++;
            char *s = trim(buf);
            if (*s == '[' && strchr(s, ']') && strlen(seen) + strlen(s) + 2 < sizeof seen) {
                for (char *q = s + 1; *q != ']'; q++) {
                    size_t n = strlen(seen);
                    seen[n] = (char)tolower((unsigned char)*q), seen[n + 1] = 0;
                }
                strcat(seen, "|");
            }
            if (!*s || *s == ';' || *s == '#' || *s == '[') continue;
            char *eq = strchr(s, '=');
            if (!eq) { LOG("[config] line %d: no '=' (ignored)\n", line); continue; }
            *eq = 0;
            char *val = trim(eq + 1), *cmt = strpbrk(val, ";#");
            if (cmt) *cmt = 0;
            set_key(trim(s), trim(val), line);
        }
        fclose(f);
        append_missing_sections(path, seen);
    }
    for (int i = 0; i < COLOUR_PRESETS; i++) {  // (1.0.2: a preset that isn't seven whole numbers stays empty, said once)
        ColourAdjust a;
        if (*g_config.colour_preset[i] && !colour_preset_parse(g_config.colour_preset[i], &a)) {
            LOG("[config] [Colour] Preset%d \"%s\" is not seven whole numbers: left empty\n", i + 1, g_config.colour_preset[i]);
            g_config.colour_preset[i][0] = 0;
        }
    }
    recent_tidy(g_config.ldn_recent_server[0], LDN_RECENT, sizeof g_config.ldn_recent_server[0], true);
    recent_tidy(g_config.ldn_recent_key[0], LDN_RECENT, sizeof g_config.ldn_recent_key[0], false);

    // (a file of an older version, with LowEnd on and no Shadows: off, as the menu's Low-end mode now sets them; a
    // desktop's Low-end mode keeps the shadows, and only Toaster turns them off)
#ifdef __ANDROID__
    if (f && !g_shadows_set && g_config.low_end) g_config.shadows = 0;
#else
    if (f && !g_shadows_set && g_config.low_end >= LOW_END_TOASTER) g_config.shadows = 0;
#endif
    if (f && !g_bloom_set && g_config.low_end) g_config.bloom = 0;  // (LowEnd alone left the bloom out up to 0.1.6)
    if (f && !g_dof_set) g_config.dof = g_config.bloom;  // (v11: up to 1.0.2.7 one switch, Bloom, was both)
    // (L and the target button, off by default up to 0.1.8, when a tap on the target camera's icon turned the lock-on: the
    // icons take no taps now, so a file of then gets both, once; the next save writes LockOnButtons and keeps the choice)
    if (f && (!g_lock_buttons_set || !g_config.lock_buttons)) {
        g_config.touch_show[TB_L] = g_config.touch_show[TB_ZL] = 1, g_config.lock_buttons = 1;
        LOG("[config] L and the target button shown for the lock-on (a file of an older version)\n");
    }
    // (the item bar's arrows, off by default up to 0.1.8 and written so by its first start: on, as now, once for a file
    // of then, the one without LockOnButtons; the next save keeps the choice)
    if (f && !g_lock_buttons_set && !g_config.touch_show[TB_ITEM_ARROWS]) {
        g_config.touch_show[TB_ITEM_ARROWS] = 1;
        LOG("[config] the item bar's arrows shown, as by default now (a file of an older version)\n");
    }
    // (the hub server and the matchmaking key typed in an older version, the ones in use: in the menu's lists, as if typed
    // and saved now, once for a file of then, the one without LockOnButtons; the next save writes LockOnButtons and the
    // lists, and from then on only what is typed and saved goes in - one taken out stays out)
    if (f && !g_lock_buttons_set && (typed_server(g_config.ldn_server) || *g_config.ldn_key)) {
        if (typed_server(g_config.ldn_server))
            config_recent_add(g_config.ldn_recent_server[0], LDN_RECENT, sizeof g_config.ldn_recent_server[0],
                              g_config.ldn_server, true);
        if (*g_config.ldn_key)
            config_recent_add(g_config.ldn_recent_key[0], LDN_RECENT, sizeof g_config.ldn_recent_key[0], g_config.ldn_key,
                              false);
        LOG("[config] the hub server and key in use listed in the menu (a file of an older version)\n");
    }
    // Keep Auto/Desktop and file values, rather than persisting temporary environment overrides.
    render_auto = !g_config.render_w;
    config_store_loaded(&g_config);
    const SDL_DisplayMode *dm = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    desktop_w = dm ? dm->w : 1920, desktop_h = dm ? dm->h : 1080;
#ifdef __ANDROID__
    // (the game is always landscape, but a phone that is locked or still upright says otherwise: the 3D picture and the
    // HUD would be laid out for that shape, narrow, with black at the sides, until the next start)
    if (desktop_h > desktop_w) {
        int upright = desktop_w;
        desktop_w = desktop_h, desktop_h = upright;
    }
#endif
    if (!g_config.width) g_config.width = desktop_w, g_config.height = desktop_h;

    const char *e = getenv("MHGU_WINDOW");
    int w, h;
    if (e && parse_size(e, &w, &h)) g_config.display_mode = DISPLAY_WINDOWED, g_config.width = w, g_config.height = h;
    if (getenv("MHGU_HIDDEN")) g_config.display_mode = DISPLAY_WINDOWED;
    if ((e = getenv("MHGU_MSAA"))) g_config.msaa = atoi(e) >= 8 ? 8 : atoi(e) >= 4 ? 4 : atoi(e) >= 2 ? 2 : 1;
    if ((e = getenv("MHGU_FXAA"))) g_config.fxaa = atoi(e) != 0;
    if ((e = getenv("MHGU_RT16"))) g_config.smooth_gradients = atoi(e) != 0;
    if ((e = getenv("MHGU_BACKGROUND_INPUT"))) g_config.background_input = atoi(e) != 0;
    if ((e = getenv("MHGU_PAD_POSITIONAL"))) g_config.face_buttons = atoi(e) ? FACE_POSITION : FACE_LABEL;
    if ((e = getenv("MHGU_LDN_PORT")) && atoi(e) > 0) g_config.ldn_port = atoi(e);
    if ((e = getenv("MHGU_SYNC_ZAKO"))) g_config.sync_small_monsters = atoi(e) != 0;
    if ((e = getenv("MHGU_LDN_JOIN"))) snprintf(g_config.ldn_join, sizeof g_config.ldn_join, "%s", e);
    if ((e = getenv("MHGU_LDN_SERVER"))) snprintf(g_config.ldn_server, sizeof g_config.ldn_server, "%s", e);
    if ((e = getenv("MHGU_LDN_KEY"))) snprintf(g_config.ldn_key, sizeof g_config.ldn_key, "%s", e);
    if ((e = getenv("MHGU_ONLINE_NOTICE"))) g_config.online_notice = atoi(e) != 0;  // (test runs: 0 shows it again; not saved)
    if ((e = getenv("MHGU_ASPECT"))) parse_aspect(e, &g_config.aspect_ratio);
    if ((e = getenv("MHGU_FOV")) && strtof(e, NULL) >= 0.5f && strtof(e, NULL) <= 2.0f) g_config.fov = strtof(e, NULL);
    if ((e = getenv("MHGU_UI_ANCHOR"))) config_parse(config_setting("UIAnchor"), e, &g_config);
    e = getenv("MHGU_RENDER");
    if (e && parse_size(e, &w, &h)) render_auto = false, g_config.render_w = w, g_config.render_h = h;
    // (test runs, the device's own settings left as they are: MHGU_LOWEND=0|1|2 (Toaster)|3 (Brick), MHGU_SCALE=<percent>,
    // MHGU_SHADOWS=0|1, MHGU_BLOOM=0|1, MHGU_GRASS=0|1, MHGU_FPS_LIMIT=<fps>; not saved)
    if ((e = getenv("MHGU_LOWEND"))) g_config.low_end = atoi(e) < 0 ? 0 : atoi(e) > LOW_END_BRICK ? LOW_END_BRICK : atoi(e);
    if ((e = getenv("MHGU_BLOOM"))) g_config.bloom = atoi(e) != 0, config_live_test(&g_config);
    if ((e = getenv("MHGU_DOF"))) g_config.dof = atoi(e) != 0, config_live_test(&g_config);  // (v11, tests)
    if ((e = getenv("MHGU_GRASS"))) g_config.grass = atoi(e) != 0, config_live_test(&g_config);
    if ((e = getenv("MHGU_NEARLEAVES"))) g_config.near_leaves = atoi(e) != 0, config_live_test(&g_config);  // (tests)
    if ((e = getenv("MHGU_EFFECTS"))) g_config.effects = atoi(e) != 0, config_live_test(&g_config);
    if ((e = getenv("MHGU_FPS_LIMIT")) && atoi(e) >= FPS_MIN && atoi(e) <= FPS_MAX) g_config.fps = atoi(e), config_live_test(&g_config);
    if ((e = getenv("MHGU_SCALE")) && atoi(e) >= 10 && atoi(e) <= RENDER_SCALE_MAX) g_config.render_scale = atoi(e);
    if ((e = getenv("MHGU_SHADOWS"))) g_config.shadows = atoi(e) != 0, config_live_test(&g_config);
    if ((e = getenv("MHGU_FSR"))) g_config.fsr = atoi(e) != 0;  // (test runs: MHGU_FSR=0|1, MHGU_FSR_QUALITY=quality...)
#ifdef __ANDROID__
    if (g_config.low_end) g_config.fsr = 0, g_config.fxaa = 0, g_config.msaa = 1;  // (none of them on a weak GPU)
#else  // (a desktop's Low-end mode keeps FXAA, one pass over a small picture: only Toaster turns it off too)
    if (g_config.low_end) g_config.fsr = 0, g_config.msaa = 1;
    if (g_config.low_end >= LOW_END_TOASTER) g_config.fxaa = 0;
#endif
    if ((e = getenv("MHGU_FSR_UPSCALER")))  // (4 or fsr4, xess, anything else FSR 3.1)
        g_config.fsr_upscaler = !strcmp(e, "4") || !strcasecmp(e, "fsr4") ? FSR_UP_4 : !strncasecmp(e, "xess", 4) ? FSR_UP_XESS : FSR_UP_3;
    if ((e = getenv("MHGU_FSR_QUALITY"))) config_parse(config_setting("FSRQuality"), e, &g_config);
    if ((e = getenv("MHGU_FSR_OBJMOTION"))) g_config.fsr_objmotion = atoi(e) != 0;
    if ((e = getenv("MHGU_FSR_ANIMSURF"))) g_config.fsr_animsurf = atoi(e) != 0;
    if ((e = getenv("MHGU_FSR_SHARPNESS")) && strtof(e, NULL) >= 0.0f && strtof(e, NULL) <= 1.0f) g_config.fsr_sharpness = strtof(e, NULL);
    if ((e = getenv("MHGU_FSR_REACTIVE")) && strtof(e, NULL) >= 0.0f && strtof(e, NULL) <= 1.0f) g_config.fsr_reactive = strtof(e, NULL);

    int tw = g_config.width, th = g_config.height;  // (Borderless shows the image at the desktop size)
    if (g_config.display_mode == DISPLAY_BORDERLESS) tw = tw < desktop_w ? tw : desktop_w, th = th < desktop_h ? th : desktop_h;
    // The picture's shape: the window's or AspectRatio's. The game lays its HUD out for 16:9; on a narrower picture it keeps
    // that shape, smaller, its parts at the top and bottom edges (nvn/vulkan/exec.c). Android: down to 5:4, a console's 4:3
    // screen filled. Wider than 16:9 shows more to the sides, narrower more above and below (camera_fovy, gen.py PATCHES).
    float aspect = g_config.aspect_ratio > 0 ? g_config.aspect_ratio : (float)tw / (float)th;
#ifdef __ANDROID__
    const float narrowest = 1.25f;
#else
    const float narrowest = 1.6f;
#endif
    if (aspect < narrowest - 0.005f) {
        if (g_config.aspect_ratio > 0)
            LOG("[config] AspectRatio %.3f is narrower than the HUD allows: using %.2f\n", aspect, narrowest);
        aspect = narrowest;
    }
    if (fabsf(aspect - 16.0f / 9.0f) < 0.01f) aspect = 16.0f / 9.0f;  // (1366x768 and the like)
    if (render_auto && g_config.fsr && g_config.display_mode == DISPLAY_BORDERLESS && (tw < desktop_w || th < desktop_h)) {
        // FSR, Borderless: it upscales straight to the size the picture is shown at (the screen, in the picture's shape)
        // instead of to Resolution, which the window would then stretch again (blurring what FSR rebuilt)
        fit_aspect(desktop_w, desktop_h, aspect, &w, &h);
        LOG("[config] FSR, Borderless: upscaling to %dx%d (the screen, in the picture's shape) instead of Resolution %dx%d\n",
            w, h, tw, th);
    } else if (render_auto) {
        // RenderScale: a smaller 3D picture (phones), stretched to the screen; not with FSR (FSRQuality sets that)
        int s = g_config.fsr ? 100 : g_config.render_scale;
        int least = 32000 / tw + 1 > 18000 / th + 1 ? 32000 / tw + 1 : 18000 / th + 1;  // (320x180)
        if (s < 100 && s < least) {
            s = least < 100 ? least : 100;
            LOG("[config] RenderScale %d%% would be below 320x180: using %d%%\n", g_config.render_scale, s);
        }
        fit_aspect(tw * s / 100, th * s / 100, aspect, &w, &h);
        if (w > RENDER_SIDE_MAX || h > RENDER_SIDE_MAX) {  // (1.0.2: above 100%, never past what a GPU's images allow)
            int sw = w, sh = h;
            fit_aspect(w > h ? RENDER_SIDE_MAX : RENDER_SIDE_MAX * w / h, w > h ? RENDER_SIDE_MAX * h / w : RENDER_SIDE_MAX,
                       aspect, &w, &h);
            LOG("[config] RenderScale %d%% would be %dx%d, more than %d a side: using %dx%d\n", s, sw, sh, RENDER_SIDE_MAX, w, h);
        }
#ifdef __ANDROID__
        // (a 3D picture a few lines under 720 is 720 lines tall instead, the game's own HUD canvas height: 66% of a
        // 1080-line screen gave 1582x712, and an Adreno on a Vulkan 1.1 driver got AdrenoFix's 2x MSAA for those 8 lines
        // (device.c msaa_floor: under 720 lines): 15-20 FPS on a Galaxy M55's Adreno 644 against 30 at 1600x720,
        // gu-native #190. At most 2.3% more pixels, on every GPU)
        if (s < 100 && h >= 720 - 16 && h < 720 && th > 720) {
            int sw = w, sh = h;
            fit_aspect(tw * 720 / th, 720, aspect, &w, &h);
            if (h != 720) w = sw, h = sh;  // (the picture's shape gave another height: as it was)
        }
        adreno_floor(tw, th, aspect, &w, &h);
#endif
        if (s < 100) LOG("[config] RenderScale %d%%: the 3D picture at %dx%d (screen %dx%d)\n", s, w, h, tw, th);
        if (s > 100)  // (1.0.2, S11: the whole frame drawn bigger and scaled down as it is shown; no HUD of its own, FSR or filter)
            LOG("[config] RenderScale %d%%: the picture at %dx%d, scaled down to the screen %dx%d as it is shown (above 100%%: "
                "the player's own risk)\n", s, w, h, tw, th);
#ifdef __ANDROID__
        if (g_config.low_end && !g_config.fsr && s < 100) lowend_hud(h, tw, th, aspect);
        else if (UPSCALE_REBUILDS(g_config.upscale_sharp) && !g_config.fsr && s < 100) fsr1_hud(w, h, tw, th, aspect);
#else
        // (a desktop, any RenderScale below 100 with or without Low-end mode: the HUD and the text stay sharp over the
        // smaller 3D picture, drawn at the screen's whole size (fsr.c's plain scaling, vk_fsr_init). A PC's GPU affords
        // that size, where a phone's took the caps above; without it the whole frame, HUD and letters too, was drawn
        // small and stretched)
        // (Borderless with a Resolution smaller than the screen: at the size the picture is shown at, the screen in the
        // picture's shape, as FSR's above, instead of at Resolution's for the window to stretch again; the 3D picture
        // stays RenderScale of Resolution's)
        int ow, oh;
        bool screen = g_config.display_mode == DISPLAY_BORDERLESS && (tw < desktop_w || th < desktop_h);
        fit_aspect(screen ? desktop_w : tw, screen ? desktop_h : th, aspect, &ow, &oh);
        if (!g_config.fsr && s < 100 && (ow != w || oh != h)) {
            g_fsr_output[0] = (uint32_t)ow, g_fsr_output[1] = (uint32_t)oh;
            LOG("[config] the HUD at %dx%d over the 3D picture%s\n", ow, oh,
                screen ? " (Borderless: the screen, in the picture's shape, instead of Resolution)" : "");
        }
#endif
    } else {
        int rw = g_config.render_w, rh = g_config.render_h;
#ifdef __ANDROID__
        // (a phone's exact size, the menu's 3D resolution "Exact size": 320x180 to the screen's own; 1.0.2, S11: to twice it,
        // RenderScale's 200%)
        int mw = tw * RENDER_SCALE_MAX / 100, mh = th * RENDER_SCALE_MAX / 100;
        if (mw > RENDER_SIDE_MAX) mw = RENDER_SIDE_MAX;
        if (mh > RENDER_SIDE_MAX) mh = RENDER_SIDE_MAX;
        rw = rw < 320 ? 320 : rw > mw ? mw : rw;
        rh = rh < 180 ? 180 : rh > mh ? mh : rh;
#endif
        fit_aspect(rw, rh, aspect, &w, &h);
        if (w != g_config.render_w || h != g_config.render_h)
            LOG("[config] RenderResolution %dx%d is not the picture's shape (%.3f): using %dx%d\n", g_config.render_w,
                g_config.render_h, aspect, w, h);
#ifdef __ANDROID__
        adreno_floor(tw, th, aspect, &w, &h);
        LOG("[config] RenderResolution: the 3D picture at %dx%d (screen %dx%d)\n", w, h, tw, th);
        if (g_config.low_end && !g_config.fsr && h < th) lowend_hud(h, tw, th, aspect);  // (as a percent's)
        else if (UPSCALE_REBUILDS(g_config.upscale_sharp) && !g_config.fsr && h < th) fsr1_hud(w, h, tw, th, aspect);
#endif
    }
    {   // ([Display] UpscaleFilter's: FSR off and a 3D picture smaller than at 100%, what the filter scales up; the HUD at
        // the screen's size over it (fsr.c's plain scaling) or in it (a phone without Low-end mode, a smaller
        // RenderResolution: exec.c vk_present_draw))
        int fw, fh;
        fit_aspect(tw, th, aspect, &fw, &fh);
        g_scaled_3d = !g_config.fsr && (w < fw || h < fh);
        if (g_scaled_3d && g_config.upscale_sharp == UPSCALE_SHARP)
            LOG("[config] UpscaleFilter Sharp: the %dx%d 3D picture scaled up by its nearest pixels\n", w, h);
        if (g_scaled_3d && UPSCALE_REBUILDS(g_config.upscale_sharp))
            LOG("[config] UpscaleFilter FSR1: the %dx%d 3D picture scaled up by FSR 1 (EASU, then RCAS at %.2f) under the "
                "HUD\n", w, h, g_config.fsr1_sharpness);
    }
    if (render_auto && g_config.fsr && g_config.render_scale < 100)
        LOG("[config] RenderScale %d%% not used: FSR is on (FSRQuality sets the 3D size)\n", g_config.render_scale);
    if (g_config.fsr) {  // FSR: that size is its output; the game renders smaller (runtime/nvn/vulkan/fsr.c)
        static const float ratio[] = {1.0f, 1.5f, 1.7f, 2.0f, 3.0f};
        static const char *const names[] = {"NativeAA", "Quality", "Balanced", "Performance", "UltraPerformance"};
        g_fsr_output[0] = (uint32_t)w, g_fsr_output[1] = (uint32_t)h;
        float r = ratio[g_config.fsr_quality];
        fit_aspect((int)(w / r + 0.5f), (int)(h / r + 0.5f), aspect, &w, &h);
#ifdef _WIN32
        if (g_config.fsr_upscaler == FSR_UP_XESS) {
            // XeSS-SR: output / render never above the preset's ratio, where XeSS's input range ends for Ultra
            // Performance (x3.0; nvn/vulkan/xess.c). fit_aspect rounds down to even sizes, which can go past it (1600x900
            // Quality: 1066 wide, x1.5009): the next even size at or above output / ratio instead
            int mw = (int)ceil(g_fsr_output[0] / (double)r), mh = (int)ceil(g_fsr_output[1] / (double)r);
            if (w < mw) w = (mw + 1) & ~1;
            if (h < mh) h = (mh + 1) & ~1;
            LOG("[config] XeSS-SR: the 3D picture at %dx%d, x%.4f / x%.4f of %ux%u (at most x%.1f)\n", w, h,
                (double)g_fsr_output[0] / w, (double)g_fsr_output[1] / h, g_fsr_output[0], g_fsr_output[1], r);
        }
#endif
        if (g_config.msaa > 1) LOG("[config] FSR is on: MSAA off (FSR does the anti-aliasing)\n");
        if (g_config.fxaa) LOG("[config] FSR is on: FXAA off (FSR does the anti-aliasing)\n");
        g_config.msaa = 1, g_config.fxaa = 0;
        // textures are sampled for the output size (AMD's recommendation: log2(render / output)); MHGU_FSR_LODBIAS
        // overrides (A/B)
        g_fsr_lod_bias = log2f((float)w / (float)g_fsr_output[0]);
        if ((e = getenv("MHGU_FSR_LODBIAS"))) g_fsr_lod_bias = strtof(e, NULL);
        const char *up = g_config.fsr_upscaler == FSR_UP_4      ? "FSR 4 (3.1 if it cannot start)"
                       : g_config.fsr_upscaler == FSR_UP_XESS ? "XeSS-SR (FSR 3.1 if it cannot start)"
                                                              : "FSR 3.1";
        LOG("[config] %s %s (x%.1f): the 3D picture at %dx%d, upscaled to %ux%u, sharpness %.2f, texture LOD bias "
            "%.2f\n", up, names[g_config.fsr_quality], r, w, h, g_fsr_output[0], g_fsr_output[1], g_config.fsr_sharpness,
            g_fsr_lod_bias);
    }
    g_config.render_w = w, g_config.render_h = h;
    g_render_size[0] = (uint32_t)w;
    g_render_size[1] = (uint32_t)h;
    g_render_aspect = aspect;
    g_fov_scale = g_config.fov;

    // The HUD's width: 16:9 (Center), 21:9, 32:9 or the picture's (Edges), at most the picture's; the game's 2D canvas
    // gets that width (gen.py PATCHES), exec.c places the HUD's parts in it.
    float ui = g_config.ui_anchor == UI_EDGES  ? aspect
             : g_config.ui_anchor == UI_32_9 ? 32.0f / 9.0f
             : g_config.ui_anchor == UI_21_9 ? 21.0f / 9.0f
                                             : 16.0f / 9.0f;
    g_ui_anchor_aspect = ui < aspect ? ui : aspect;
    g_ui_size[1] = 720;
    g_ui_size[0] = (uint32_t)(720.0f * g_ui_anchor_aspect + 0.5f) & ~1u;
    if (g_ui_size[0] < 1280) g_ui_size[0] = 1280;

    config_runtime_init(&g_config);

    static const char *const modes[] = {"windowed", "fullscreen", "borderless"};
    LOG("[config] %s: %s %dx%d, 3D %dx%d (shape %.3f, FOV x%.2f, HUD %.3f wide), %d fps, vsync %s, MSAA %dx, FXAA %s, "
        "face buttons by %s, controller %s in the background\n", path, modes[g_config.display_mode], g_config.width,
        g_config.height, g_config.render_w, g_config.render_h, g_render_aspect, g_fov_scale, g_ui_anchor_aspect,
        g_config.fps, g_config.vsync ? "on" : "off",
        g_config.msaa, g_config.fxaa ? "on" : "off", g_config.face_buttons == FACE_LABEL ? "label" : "position",
        g_config.background_input ? "on" : "off");
    const HpScale *hp = &g_config.hp;
    LOG("[config] monster HP in Hub quests: x%.2f / %.2f / %.2f / %.2f for 1-4 hunters, %d quest(s) set apart\n",
        hp->scale[0], hp->scale[1], hp->scale[2], hp->scale[3], hp->quests);
    LOG("[config] Village quests at the Hub counter: %s (their HP x%.2f first)\n", g_config.village_in_hub ? "on" : "off",
        hp->village);
}
