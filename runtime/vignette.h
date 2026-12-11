// The vignette (v11, B6: the suggestion "Vignette and blurred edges in Colour", the vignette only): the picture's corners
// and edges a little darker, as a camera's lens, [Colour] Vignette = 0..100 in mhgurecomp.ini (the menu's Graphics &
// Audio > Colour, 0 as it comes: off, the present pass as before). Done in the colour filter's pass that puts the game's
// picture into the window (nvn/vulkan/exec.c vk_present_draw, shaders.c present.color / present.hdr): the darkening is 0
// in an oval round the middle and rises smoothly to VIGNETTE_MOST x the strength at the corners, the picture's shape
// kept. The game draws its HUD into that picture, so the HUD's corners darken with it; this port's own overlay (the touch
// controls, the menu) is drawn after it and doesn't. The MH4U, MH3U and MHXX apps have the same rule (app_native
// vignette.h, drawn over their top screen).
#pragma once

#define VIGNETTE_MAX 100.0f  // [Colour] Vignette's most
#define VIGNETTE_MOST 0.8f   // the darkening at the corners at the most
