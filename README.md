# MHGU for Android and PC

Play your own copy of Monster Hunter Generations Ultimate natively: on Android, with touch controls made for phones, and on
Windows PCs, with keyboard and mouse or a controller. It is not an emulator: the game's code is translated to run directly on
your device. Both use the same game folder, which you make once from your own copy.

**This project includes no game code, game files, ROMs or keys. You need your own copy of the game.**

[Lee esta guía en español](README.es.md)

The newest version is on [Releases](../../releases/latest): the APK for Android and `MHGU-PC-<version>.zip` for PC.
Talk with other players and ask for help in the community's [Discord](https://discord.gg/sk5xEjEMwF).

**On iOS?** The iOS port is made by Moka Illustra ([mokaillustra](https://github.com/mokaillustra)), the project's official iOS developer, in a fork of this project: [mhgu-recomp-ios](https://github.com/mokaillustra/mhgu-recomp-ios). Everything about iOS is handled there.

**The same save on your PC and your phone?** See [Play on PC and phone with the same save (Google Drive)](#play-on-pc-and-phone-with-the-same-save-google-drive).

## Contents

- [Play on PC and phone with the same save (Google Drive)](#play-on-pc-and-phone-with-the-same-save-google-drive)
- [Android](#android): [What it does](#what-it-does), [How well does it run?](#how-well-does-it-run),
  [What you need](#what-you-need), [Setup](#setup), [Saves](#saves), [Cheats and mods](#cheats-and-mods),
  [Multiplayer](#multiplayer), [Where things are kept](#where-things-are-kept), [Update](#update-to-a-new-version),
  [Switch to the official app](#switch-to-the-official-app), [Uninstall](#uninstall-it),
  [Samsung: Game Booster](#samsung-game-booster), [If something goes wrong](#if-something-goes-wrong)
- [PC (Windows)](#pc-windows): [What it does](#what-it-does-1), [How well does it run?](#how-well-does-it-run-1),
  [What you need](#what-you-need-1), [Setup](#setup-1), [Controls](#controls), [Graphics and frame rate](#graphics-and-frame-rate),
  [Saves](#saves-1), [Cheats and mods](#cheats-and-mods-1), [Multiplayer](#multiplayer-1),
  [Where things are kept](#where-things-are-kept-1), [Update](#update-to-a-new-version-1), [Uninstall](#uninstall-it-1),
  [If something goes wrong](#if-something-goes-wrong-1)
- [Legal](#legal), [Credits](#credits), [Official downloads](#official-downloads), [License](#license),
  [For developers](#for-developers)

## Play on PC and phone with the same save (Google Drive)

One save for your phone, your tablet and your PC, with Google Drive in between. The app has no cloud of its own and
doesn't sync by itself: a free sync app does it on the phone, and on the PC you take the save in and out by hand.

- **Between phones and tablets, by itself:** in the game, **Save folder** puts your save in a folder of the phone, and a
  sync app (**FolderSync** or **Autosync for Google Drive**) keeps that folder the same as one in your Google Drive. Step
  by step: [Keep your save in the cloud](#keep-your-save-in-the-cloud-google-drive-and-the-like).
- **With the PC game, by hand:** the PC game has no **Save folder** yet. Install **Google Drive for desktop** on the PC: your
  Drive shows up in File Explorer, so the phone's synced folder is right there.
  - **Phone to PC:** save on the phone and let the sync app finish. In the PC game, **F1**, **System**, **Your game**,
    **Import save**, and choose the `system` file in your Drive's `MHGU save` folder.
  - **PC to phone:** in the PC game, **F1**, **System**, **Your game**, **Export save**, and choose the Drive folder the phone
    syncs. On the phone, once the sync app has brought it down: gear, **System**, **Your game**, **Import save**, and choose
    the `system` file in the new `MHGU_save_...` folder.
- Play on one device at a time, and save before you switch. Importing replaces the save on the device it goes to; the one
  it replaces is kept in `save_backups`. More: [Move a save between Android and PC](#move-a-save-between-android-and-pc).

## Android

### What it does

#### Touch controls for the hunt

- **Movement:** a fixed pad that doesn't follow your finger. Drag past its edge to run; this turns off while your weapon is out, so you don't run off in the middle of a fight. Slide up onto the small circle with a padlock that shows above the pad, which lights up, and lift your thumb there: the run locks and the hunter keeps running forward, and you steer with the camera, until you touch the pad or the circle again or draw your weapon. A menu you open stops it, and from 1.2 the run goes on as the menu closes (while the menu is open, the stick moves its cursor). To run only while you hold a button instead: under the gear, **Controls**, **Buttons on the screen**, turn off **Run with the stick**, and a **Run** button shows above the attacks
- **Camera:** drag anywhere on the screen to turn it, as in a phone game. The **L** button centers it (a double tap no longer does, so an accidental one can't turn the camera away in a fight)
- **Monster lock-on:** tap the **Lock-on** button (a sight with a padlock, left of **L**) and the camera keeps turning to the monster until you tap it again, as in the newer Monster Hunter games and the MH4U port. It follows the monster the game's Target Cam has chosen, or the nearest one if none is chosen; the target button (**ZL**, or whatever your **Control Type** uses) moves it to the other monster. With the game's **L/R Button Controls** swapped, the target button and **L**'s button swap as the game does: their badges show what each presses. Turning the camera yourself, or pressing **L**, only pauses it for a moment, and it only follows a monster in your zone. The button is the port's own and presses none of the game's buttons, so holding **L** is the game's **L** again (the item bar's **L** + **Y** / **A**). You can move it in the layout editor, hide it under the gear, **Controls**, **Buttons on the screen**, **Lock-on button**, or turn the lock-on off under **Controls**, **Lock-on**
- **A layout of their own for bows and bowguns:** with one in hand, in a hunt, the controls change by themselves: a large fire button under your thumb, reload, the scope with a tap or quick aim if you hold it, crouching fire, and arrows for the ammo (hold one to keep changing). Drag on the fire button while you hold it to aim. It follows the game's Bow Controls option and has its own place in the editor
- **A bow's and a bowgun's aim in any direction:** in a bow's aiming mode and a draw from it, and in a bowgun's quick aim, its scope and the aim after a shot from them, the drag, the gyro, the mouse and a controller's right stick turn the aim themselves, up, down and across at once, slow turns too (the game's own aim turned one axis at a time, past a dead zone of half the stick, so the reticle went in four directions). With **Aim with the gyro**, a bow's whole charge keeps the gyro, walked or stopped, and with the game's Bow Controls on Type 1 its aim with R held too
- **Change ammo with a swipe:** besides the arrows, swipe up or down on the item bar. The game's list now shows whole, with each ammo's name
- **Shots with a monster locked on:** a shot from a normal stance goes toward the middle of its body, even if it is higher or lower than you. To raise the shot, a bowgun goes into quick aim for a moment. Your own aim, crouching fire and the styles' moves are left to you, and without the lock you aim as always
- **Items:** the bar sits at the bottom center. Tap it to use the item and swipe it to change the item; a quick swipe no longer uses it by mistake. Hold your finger on it to see the items before and after the selected one, as the game shows them while L is held: swipe meanwhile to turn it, and lift to close it without using anything. Arrows on each side of it turn it too (to hide them: under the gear, **Controls**, **Buttons on the screen**, **Item bar arrows**). As a Prowler, the arrows and the swipe change the Support Move
- **Item wheel** (1.2; gear, **Controls**, **Buttons on the screen**, **Item wheel**, off by default): the pouch as a ring of 8 slots, each item always in the same direction, with the game's own icons, names and counts. Its button (held and slid to an item, or tapped and an item tapped) or a long press on the item bar opens it; with a controller, a button you choose (**Controls**, **Controller**) and the right stick, and on PC, G and the mouse. **Use the item picked on the wheel** (off by default) uses it at once
- **Item wheel: where it opens and its size** (1.2.1; **Customize controls and HUD**, or **Wheel size** and its horizontal and vertical position in **Controls**, **Buttons on the screen**): drag the ring's preview where it should open and resize it (50–120 %); **Reset** puts it back in the middle at 100 %.
- **Hunter Arts:** tap each one's panel to use it. It presses what the game's **Control Type** option uses for that art (types 1 to 4, and **L/R Button Controls** and **R Stick Controls** too), and it works with a controller connected as well
- **Hunter Arts buttons** (gear, **Controls**, **Buttons on the screen**, off by default): a button of its own for each Hunter Art the panel shows, placed in the editor; a tap does the art as a tap on its row, with your **Control Type**. From 1.2 each button is round, with a ring that fills with the art's gauge: until it is full the button is faded and does nothing, and when the art is ready the ring turns green. **Hide the game's Hunter Arts panel** (off by default) leaves only the buttons
- **Attacks:** three layouts to choose from: a diagonally split pill, separate buttons, or a U-shaped band in the corner of the screen. With **Keep guarding while sliding** on (under **Buttons on the screen**), a thumb that slides from guard onto the attacks keeps guarding, for moves like a lance's counter
- **Other buttons:** dodge, guard and sheathe, each with its own icon

#### Menus and comfort

- **Menus made for your thumb:** nothing of the layout changes when a menu of the game's opens: a small pad shows and moves the cursor, with the page buttons above it. The movement stick keeps walking (where the hunter can't walk, as at a town's item box or a shop, it moves the cursor; where the game shows a model, as at the smithy, the stick and dragging turn it, as on a controller), A and B stay where they are, and dragging on the screen moves the cursor too. The pad is moved and resized in the editor like the other buttons. To hide it: under the gear, **Controls**, **Buttons on the screen**, **Menu pad**
- Your phone's keyboard works for typing your character's name, and in the settings menu's text with **Phone keyboard** (Enter accepts; Back hides the keyboard and keeps what you typed); the menu's own keys stay for a controller
- The settings menu works by touch and matches the game's look
- **Faster drinking and eating:** two optional cheats, off by default, under the gear, **Mods & Cheats**, **Cheats**. They speed up the animation x1.7 or x2.5, but they don't let you walk while drinking
- **Send all to the box:** at the end of a quest, the game's **Send to the Item Box** sends every reward at once, as in the newer games; what doesn't fit in the box stays in the list. Off by default: under the gear, **Gameplay**, **Send all to the box**. Alfonso's idea
- **End the wait:** after a quest, hold **ZL+ZR** together for a second to end the wait before the return (the carving time), as if it had run out. Online it ends once every hunter with the port has held them. Under the gear, **Gameplay**, **End the wait (held)**: ZL+ZR (the default), L+R or Off, and **Hold for** how long
- **Comforts of the newer games,** each off by default, under the gear, **Gameplay**, **Comforts**: **Move to skip the flex** (after a drink or a steak, moving or any other action ends the flex), **B cancels sharpening** (B rolls out of it) and **No time limit on rewards** (the rewards screen doesn't count down). Holding A to gather again and again is the game's own: hold it at a gathering point
- **Supply Box without the wait:** in a quest, each item goes to your pouch at once and you can take the next one right away (it was about half a second each). The game's rules stay: room in the pouch, each item's limit, and online the host still hands out each item. Always on. Alfonso's idea
- **Weapon tree at the Smithy:** while the Smithy shows a weapon (Forge or Upgrade), a round button at the left edge, or the right stick's click, opens that weapon's tree over the game: the ones you own (in the box or worn), the ones before them, and the next step from each as "?". Read-only: you still forge at the Smithy. **Controls**, **Buttons on the screen**, **Weapon tree button** takes the button off the screen
- **Weapon tree: show what's ahead** (**Hunting aids**, off by default): the weapon tree names every upgrade of the line, with its stats and materials, instead of a "?" after the next step
- **A shortcut with your own picture:** under the gear, **System**, **Home screen shortcut** puts the game on your home screen with a picture and a name you choose. The app's own icon stays as it is
- **Your own cheats and mods:** see [Cheats and mods](#cheats-and-mods)
- Import your save from an emulator, another device or the PC game, and export it to take it there; bring the event quests you already have; keep your save in the cloud: see [Saves](#saves)
- The game pauses by itself when you leave the app, and while the settings menu is open if you play alone
- Vibration on button taps, and the game's rumble on your phone, with or without a controller

#### Customization

- Press and hold the gear to open the editor (or **Controls**, **Customize controls and HUD**): move and resize each button, and move, resize or hide each part of the game's HUD: the clock, health and stamina, the sharpness and gauges, the party, the map, the target camera, the item bar and the Hunter Arts. Outside a hunt, frames show where each part goes, each with its name. A part you put over a button turns red, and so does the button; the default layout shows no red. Any part can be hidden, the item bar too (without it, items are picked and used with the game's buttons only, not with your fingers)
- **HUD size** (**Graphics & Audio**, **Screen and HUD**): the whole hunting HUD smaller, 60 to 100 %, every part toward its corner, on top of each part's own size. It applies at once
- **Map button:** in a hunt, a button at the left edge hides the minimap and shows it again (the HUD's Map, as **Hide** in the editor). Move it, resize it or give it a picture in the editor; **Controls**, **Buttons on the screen**, **Map button** takes it off the screen
- The editor's panel moves out of the way of what you are placing: drag it by its title (the grips at its ends). Tap its title and - / + or a pinch make it smaller, down to 60 %. It stays where you leave it, and as big
- **Control profiles:** 10 slots, each with a whole layout: the buttons, the HUD in both arrangements, the FPS counter's place, and the buttons below. In the editor, **Profile** opens them: **Load** one, **Save here** the layout you are editing, start a **New** one of either kind, or **Delete** one; replacing or emptying one asks for a second tap. The editor's **Save** plays with the profile you are editing. They are kept in the `layout profiles` folder of your save folder (or the app's folder if you didn't choose one), so they go with your saves to your other devices and stay if the app is uninstalled. Your layout from before is profile 1, unchanged. Designed by tabarong. **Export** and **Import** (**Controls**, **Control profiles**, a profile) put a profile in a .zip with its pictures and combined buttons and bring one back, to share it or take it to another device; a picture whose name is taken comes in renamed. Leaving a profile without saving never empties it, and the editor asks before **Load** or **New** drop changes you haven't saved. From 1.2, **Import from another game** (a profile's page) brings a profile of the MHXX, MH4U or MH3U port on this device (`Documents/<game>/profiles`, the khorne-ports folder, or a .zip their **Export** made) and lists the controls this game hasn't; each port keeps a copy of its profiles in `Documents/<game>/profiles` for the others
- **Emulator-style layout:** any profile can be one: **A**, **B**, **X** and **Y** in a diamond, the D-pad, the shoulders, **+** and **-**, and the sticks' clicks, each pressing only its own button of the game's, as an emulator's on-screen pad, in the port's own button style. Move, resize and hide each one in the editor (**Hide** / **Show**); dragging the screen still turns the camera
- **Buttons that stay pressed:** tap a button in the editor and turn on **Hold**: in the game, a tap holds it down and the next tap lets it go. A held button is lit, with a small padlock
- **Your own pictures:** tap a control in the editor and choose **Picture** to put a picture of your own on it (**Add pictures** copies PNG, JPG or WebP files from your phone). Every control the editor places takes one: the buttons, the stick (its base and its knob, each with its own), both d-pads, the sprint lock, the item bar's arrows, the attack pill, the corner band and the menu pad. Your picture is the control's whole look: only your PNG is drawn, a little smaller and darker while pressed. What you add is your own responsibility
- **Picture sets, by name and by weapon:** a picture named after a button goes on that button by itself when you add it: `<button>.png`, such as `attack.png`, `dodge.png`, `guard.png`, `sheathe.png`, `stick.png`, `stick_knob.png`, `menupad.png`, `ml.png` or `combo1.png` (the editor's **Picture** window shows each button's name). With a weapon in front, `<weapon>-<button>.png`, it shows only with that weapon in hand: `gs`, `ls`, `sns`, `db`, `hammer`, `hh`, `lance`, `gl`, `sa`, `cb`, `ig`, `lbg`, `hbg`, `bow` (for example `gs-attack.png`, `bow-fire.png`). On Android, **Add pictures** takes a whole folder at once; on PC, several files. The names are the same in the MHGU, MHXX, MH4U and MH3U ports, so a set can be shared (export a profile to share it with its pictures)
- **A picture on every button:** the menu pad's tabs (L, R, ZL, ZR) and Minus take one too, and the editor moves and sizes them one by one. **Letters**, in the **Picture** window, draws a button's letters (A+X) over your picture
- **Profile names:** a profile's page, **Name**: a name of yours (Bow, Lance, Emulator...), shown in the lists
- **Auto-run button** (gear, **Controls**, **Buttons on the screen**, off by default): a tap starts a run that keeps going by itself; another tap, the stick, the weapon or a menu ends it
- **The FPS counter** can be dragged anywhere in the editor; **Reset** puts it back at the top
- **Camera on the right half only** (**Controls**, **Touch controls**, off by default): a drag turns the camera only on the right half of the screen, so a missed touch near the stick doesn't move it
- **Floating stick:** under the gear, **Controls**, **Touch controls**, turn on **Floating stick** and the movement stick comes to where your thumb lands near it, and goes back when you lift it. Off by default
- **Hide the controls:** hold one finger still for a moment on an empty spot (no button there) and every touch control hides, for cutscenes or clean screenshots; do it again anywhere to bring them back. A camera drag, a hold that starts on a button or a second finger never hides them. On by default; turn it off under **Controls**, **Touch controls**, **Long press hides the controls**
- **Slide between buttons:** a thumb that slides from one button onto another keeps both pressed, as two fingers would (R onto X is R + X, R onto B is R + B); slid back onto the first, that one alone. On by default: **Controls**, **Buttons on the screen**, **Slide between buttons: both pressed**
- A part you moved stays where you put it: a chat line, a bow's or a bowgun's aim and the Quest Complete stamp no longer send it back to the game's place, and it doesn't jump when a menu of the game's opens. A part that would sit over that menu's window hides until the menu closes
- The game's HUD is rearranged to stay clear of your thumbs (**Move the HUD for touch**). Turned off, the HUD is the same as with a controller. The editor's **HUD: controller** button arranges the HUD you get with a controller, without connecting one, and a controller's B closes the editor without saving
- Adjustable control opacity and camera speed, and **Camera smoothing** (**Controls**, off by default): a drag's turn of the camera eased in, the whole turn still given. **Camera shake** (**Controls**, off by default) shakes the hunt camera while the game rumbles (a roar, a heavy blow)
- **Buttons on the screen:** under the gear, **Controls**, **Buttons on the screen**, choose which ones show. You can add L, ZL, ZR, -, the d-pad and the stick clicks, which are hidden by default (the d-pad gives way to the menu pad while a menu of the game's is open). In town ZL always shows, because it opens the multiplayer menu. In the game's menus you can add ZL and ZR too (**ZL in menus**, **ZR in menus**), which some menus use to change sections or show more information
- **Combined buttons:** on that same page, make up to 15 buttons of your own that press several at once, such as A+X; each control profile keeps its own. Place them with the editor, and put each one on any controller button: A, B, X and Y (by their place), L, R, ZL, ZR, Plus, Minus, the D-pad, the stick clicks, the paddles or the touchpad. **Press a controller button** takes even one the controller's map doesn't name, as some paddles on Android. That button then presses the combined button instead of its own

#### Display and performance

- Up to 120 fps on powerful phones, with a configurable frame rate limit (from 15)
- Fills the whole screen, from ultra-wide phones to 4:3 handhelds
- Adjustable 3D resolution, any percentage from 10% to 200% (left and right change it one at a time; a tap offers the usual ones and an **Exact size**), to gain performance on modest devices. The HUD and the text are drawn at that size too, so they soften with it, unless **Low-end mode** or FSR is on: drawing them at the screen's full size over a smaller picture costs a weak phone's GPU more than it gains
- **Above 100%** the 3D picture is drawn bigger and scaled down to the screen: sharper, but it takes more GPU and memory, and can lower the frame rate, heat the phone or close the game. At your own risk: the value turns red
- **Upscale filter** (gear, **Graphics & Audio**): how a 3D resolution below 100% is scaled up to the screen. **Smooth** (the default) blends its pixels; **Sharp (nearest)** keeps each one a crisp block, as in the MH4U port, and looks most even at 50%. Not used while FSR runs. **FSR 1** (AMD FidelityFX Super Resolution 1, off by default) rebuilds the smaller picture with sharper edges, with its own **FSR 1 sharpness**; the HUD stays sharp over it, and it works on Vulkan 1.1 too. **SGSR 1** (Snapdragon Game Super Resolution 1) does the same in a single pass, lighter than FSR 1, on any GPU, with its own **SGSR 1 sharpness**
- **Shadows:** turn them off for more speed, under the gear, **Graphics & Audio**, **Shadows**. On a Moto g06 it cut the GPU's work per frame by about 15% in a hunt
- **Low-end mode:** for weak phones. It turns off bloom, depth of field and shadows, uses lighter textures and keeps the HUD sharp over a smaller 3D picture
- **Toaster mode:** the third choice of Low-end mode, for the weakest phones and for the battery: 25% 3D resolution, 30 fps, no reverb or grass, and a lighter HUD and textures still. On a Moto g06 it held 30 fps and used about a third less power than Low-end mode at 60 fps
- **Bloom**, **Depth of field** and **Reverb** (gear, **Graphics & Audio**, **Picture and sound**): switches of their own. Off, the GPU or the processor does less
- **Colour** (gear, **Graphics & Audio**, **Colour**): hue, temperature, tint, brightness, contrast, saturation and gamma for the game's picture (its HUD and menus too, never the touch controls or this menu), all at 0, no change, by default, with **Reset colour**. On a screen with HDR10, **HDR output** (off by default, needs a restart) makes the bright parts of the picture shine brighter; not yet tried on an HDR phone. **Preset 1** to **Preset 3**, on the same page, keep a colour setting each: **Save the current colour here**, and **Use** brings it back
- **Vignette** (gear, **Graphics & Audio**, **Colour**, off by default): the picture's corners darker, 0 to 100, never the touch controls or this menu
- **Heat limit** (Android; gear, **Graphics & Audio**, and on the builder's screen, the same setting): **Normal**, for phones; **High (fan)**, only for devices with a fan such as gaming handhelds: the game keeps its threads off the power-saving cores and asks for more speed sooner, and the phone build goes one heat step further and pauses with the battery at 52 °C instead of 47 °C (on a phone without a fan it can get too hot and drain the battery faster: at your own risk); or **No limit** (1.2), with its warning in red: the app eases off for no heat at all (the game asks for more speed sooner still, and the phone build uses all its compilers and never pauses for the battery's heat), at your own risk: the device can get very hot and use much more battery. Android and the device's maker slow a device that gets too hot down on their own whatever this says; that can't be turned off from the app
- **Grass** (gear, **Graphics & Audio**): off, the tall grass and foliage of the maps are left out, faster where there is a lot of it (the Marshland's area 8)
- **Effects** (gear, **Graphics & Audio**): off, the game's particle effects are left out (hits, sparks, fire, breath, dust, rain), faster where there are many. The effects that warn of a monster's attack go too: that's your call
- **Clear shader cache** (gear, **Graphics & Audio**, **Advanced**): the next start deletes the shaders the game built and kept and builds them again, for a picture that shows something wrong after a GPU driver update or a crash. While the shaders are built, a small plate says how far they are
- Optional FPS and temperature counter
- Uses less memory on devices with Mali GPUs and on phones with little RAM
- The screen follows your FPS limit: at 60 fps it runs at 60 Hz even if it can do 120
- **If your phone runs hot, lower the FPS limit.** Nothing helps more: going from 120 to 60 used a quarter to a third less power on a Galaxy S25 Ultra, and going from 60 to 30 a fifth less on a Moto g06
- On Mali GPUs textures are decoded on several cores, to reduce stutter
- **Your own GPU driver:** on any GPU, at your own risk. Under the gear, **Graphics & Audio**, **Advanced**, **GPU driver**, add a .zip with `meta.json` and the library. By default the system's is used, and if one fails at start or doesn't load, the app goes back to it by itself and says so. The log and the error screen name the driver in use
- **Full-size textures** (**Graphics & Audio**, **Advanced**, off by default; only on devices with under 5 GB of memory): the 3D textures keep their largest size, at your own risk: more memory, and the game may close. It needs a restart
- **Sound in screen recordings** (**Graphics & Audio**, **Picture and sound**, off by default): for phones whose screen recorder records no sound of the game. From the next start
- **Damage numbers** (**Graphics & Audio**, **Screen and HUD**, off by default): every hit gets its own number, on small monsters too. **Damage number colour**, **By hit**, shows weak points in orange, hard parts in grey, fixed damage in blue-green, a red spark on critical hits and the element's damage as a second, smaller number; **Damage number style** is **Classic**, **Outlined**, **Compact** or **Burst** (a run of hits adds up in one number)
- **Adreno fix:** on an Adreno with a Vulkan 1.1 driver, at a low 3D resolution, the app keeps 2x MSAA so the picture doesn't repeat in a grid. If it looks dark or flickers, or for more speed, set **Adreno fix** to **Off** under the gear, **Graphics & Audio**, **Advanced**

#### With a controller

- The touch controls hide as soon as you connect one and come back when you disconnect it, with no restart
- The gear stays on the screen, so you can always open the settings. You can also press **+** and **-** together
- Clicking the right stick locks onto the monster (with the game's **Control Type 3**, whose click changes the target, hold it instead). While the lock is on, a padlock shows by the target icon, and a bowgun's shots aim at the monster's body, as with the touch controls
- **Any controller:** if the game doesn't read yours well, go to the gear, **Controls**, **Controller**, **Map a controller**, and press each button once. It's kept for that model. If a controller can't be read until it is mapped, the app tells you when you connect it
- **Stick dead zone** (gear, **Controls**, 0 to 30 %, 10 % by default): how far a stick has to move before it counts, as in the MHXX, MH4U and MH3U ports. More if your sticks drift; less to feel the smallest movement

### How well does it run?

Measured with the on-screen counter. In the Low-end mode column the 3D picture is at 40% and the FPS limit was raised, except for the 5-minute session, which used the mode's 30 fps limit:

| Device | Chip | GPU | RAM | Normal | Low-end mode |
|---|---|---|---|---|---|
| Galaxy S25 Ultra | Snapdragon 8 Elite | Adreno 830 | 12 GB | 120 fps | 120 fps in the village |
| Anbernic RG406V | Unisoc T820 | Mali-G57 | 8 GB | 48 fps at full resolution, 60 fps at 50% | 60 fps |
| moto g06 power | MediaTek MT6769 | Mali-G52 MC2 | 4 GB | 16 fps at full resolution, up to 28 fps at 50% | 45 fps; a steady 30 fps over a 5-minute session |

On a phone with 4 GB of RAM, close your other apps first: Android can close the game when memory runs out. For more speed,
turn on Low-end mode: go to the gear button, **Graphics & Audio**, **Low-end mode**, save, and restart the game. It sets the 3D
resolution to 40% and the limit to 30 fps, and you can change both. It costs some sharpness: the game looks softer.

### What you need

- **An Android device:** Android 9 or newer (Android 9 is experimental: it couldn't be tested on one), 64-bit, with Vulkan 1.2. Almost any device from the last few years. Vulkan 1.1 works experimentally. On processors from before 2018 the app adapts the game code the first time it starts, which takes a few seconds.
  A phone with a 32-bit Android (many Android Go phones) can't install the app: Android says something about "ABI". An
  update can't change that.
- **About 13 GB free** on the device.
- **Optional: a Windows or Linux PC,** only for setup, with about 10 GB free. Without one, the app makes the game code on
  the phone itself (Step 2): it then needs about 2 GB more free while it works, an internet connection the first time,
  and time.
- **Your own copy of the game,** updated to version 1.4.0.

### Setup

It takes three steps, and you only do them once. In short:

1. Put your game's `exefs` and `romfs` folders in one folder.
2. Make the game code, two files, in that folder: on the phone, from the app, or on a PC with the tool from the same
   version as your APK.
3. Install the APK and choose the folder in the app (on the phone, the folder is chosen first and the app offers to make
   the game code there).

Something went wrong? Most problems are in [If something goes wrong](#if-something-goes-wrong), with what to do.

#### Step 1: Get your game files

You need two folders from your own game: `exefs` and `romfs`. They must include the 1.4.0 update.

If your copy is in the Ryujinx emulator on your PC:

1. Make sure the 1.4.0 update is applied to the game.
2. Right-click the game, open **Extract Data**, and extract **ExeFS** and then **RomFS** into one empty folder.

Keep both in one folder, for example `C:\MHGU`:

```
MHGU
├─ exefs
└─ romfs
```

Check it: `romfs` holds 35,531 files and takes about 12.3 GB. Game files from other places often come incomplete or
damaged: then parts of the game show black, it closes, or the app says files are missing. Use the ones from your own copy.
Once the game opens, gear → **System** → **Your game** → **Verify game files** reads every file (a few minutes) and
tells you what is missing, cut short, changed or from another version, and what to do.

This project does not explain how to dump a game from your console, and does not provide game files, keys or links to them.

#### Step 2: Create the game code

The app has no game code in it, so you create yours from your own copy, once. Nothing is sent anywhere. There are two
ways: on the phone, with no PC, or on a PC (faster).

**On the phone.** Copy the `MHGU` folder with `exefs` and `romfs` to the phone, install the APK (Step 3) and choose the
folder. The app says the game code is missing: tap **Build on this phone**, then **Build**. Later it is also in the gear
button, **System**, **Game code**, **Build the game code**.

- The first time it downloads its tools, about 100 MB: Python from python.org and Zig, a C compiler, from PyPI. Both are
  free software, checked before they are used, and nothing of the game is ever downloaded.
- It needs about 2 GB free while it works; when it ends, only the tools (about 200 MB) stay, and **Delete the tools**
  removes them too.
- Inside the app it took about 17 minutes on an Anbernic RG406V (a mid-range Mali-G57) and about 30 on a Galaxy S25
  Ultra with its pauses for heat; on a low-end phone it should take up to about 2 hours. It goes on with the screen off
  or in another app, with its progress in a notification, and if it is cut (the phone restarts, the app is closed) it
  goes on from where it stopped.
- The phone gets warm: keep it charging, out of its case if you can. Warm, it goes slower; too hot, it waits until the
  phone cools down.

When it says it is ready, `libmhgugame.so` and `libmhgugame.id` are in your folder, and **Play** starts the game.

**On a PC:**

1. Install [Python](https://www.python.org/downloads/). On Windows, tick **Add python.exe to PATH** in the installer.
2. Get the tool from the same version as your APK: on [Releases](../../releases/latest), under **Assets**, click
   **Source code (zip)**.
3. Unzip all of it (on Windows: right-click the ZIP, **Extract All**). Open the unzipped folder, then its `tools` folder.
   Leave `build_game.py` there: it needs the other folders of the download beside it.
4. Windows: click the address bar of that window, type `cmd` and press Enter. Linux: open a terminal in that folder.
5. Type this, with your own folder, and press Enter:

   ```
   python build_game.py --android C:\MHGU
   ```

   This goes in the black window that `cmd` opened (the Command Prompt), not inside Python's own window (IDLE, or one
   titled Python 3.x with `>>>`): there it only answers `SyntaxError`. No command at all: double-click `build_game.py`,
   drag your game folder into the window it opens and press Enter.

The first time, it downloads Google's Android compiler (about 1.8 GB). Then it works on its own: about 6 minutes on a fast PC,
longer on a slower one. When it says **Done**, your folder has two new files:

```
MHGU
├─ exefs
├─ romfs
├─ libmhgugame.so
└─ libmhgugame.id
```

**These files are made from your game: keep them for yourself and don't share them.**

Do you also play on PC? Leave out `--android`: one run makes the game code for both, and also adds `mhgugame.dll` and
`mhgugame.id`. It then downloads llvm-mingw too, the compiler for the PC game (about 150 MB), and takes a few minutes more.
Running it again keeps what is already made and up to date.

**Visible folder** (on the builder's screen): `Documents/MHGU`, or a folder you choose, keeps the builder's downloads
(`tools`: Python and Zig are not downloaded again after a reinstall, or on another phone with a copy of the folder),
copies of the logs (`logs`) and your save's backups (`backups`), in a folder any file manager opens (Android/data can't
be opened on most phones). It needs access to all files (Android 11 and newer) or the storage permission (Android 10
and older); without it everything stays in the app's folder, as before. **Heat limit** is on that screen too.

**Your save's backups:** at the first start after an install or an update, and once a day while your save is in the
app's own folder (an uninstall deletes that one), the app copies it to `backups` in the visible folder (without access
to it, to the app's `save_backups`). The last 5 of each kind are kept.

#### Step 3: Install it

1. Copy the whole `MHGU` folder to your device, for example with a USB cable. It can go anywhere in its storage or on an SD card,
   except inside `Android/data`. Wait until the copy ends: `romfs` must take about 12.3 GB on the device too.
2. On your device, download the APK from [Releases](../../releases/latest) and open it. Android may ask you to allow installing
   apps from your browser. If you had a copy of the app from another website, Android won't install this one over it: see
   [Switch to the official app](#switch-to-the-official-app).
3. Open **MHGU**, tap **Give permission and choose folder**, and turn on file access when Android asks. The game only reads that folder.
4. Find your `MHGU` folder (it shows a ✓) and tap **Use this folder**. The app has its own folder browser; if you'd rather use Android's, tap **Android's picker**.

The app checks the folder, tells you exactly what is missing if something is wrong, and starts the game.

Your saves and settings are kept separately, in `Android/data/com.mhgu.recomp/files`. To choose another folder later: gear
button, **System**, **Your game**, **Game folder**.

### Saves

#### Import your save

You can bring your save from an emulator, another device or the PC game:

1. Find your save's file named `system`. In Ryujinx: right-click the game, **Open User Save Directory**. In yuzu: right-click the game,
   **Open Save Data Location**. From the PC game: export it there (see [Saves on PC](#saves-1)).
2. Copy that file to your device, for example to Downloads.
3. In the game, go to the gear, **System**, **Your game**, **Import save**, and choose the file.

All the characters on the device are replaced and the game restarts. Your previous save is kept in
`Android/data/com.mhgu.recomp/files/MHGURecomp/save_backups`.

#### Export your save

To take your save to an emulator, another device or the PC game:

1. Save in the game. Then go to the gear, **System**, **Your game**, **Export save**, and choose a folder.
2. A folder named `MHGU_save_...` is made there with the files `system` and `system_backup`. Move it to your PC.
3. In Ryujinx: right-click the game, **Open User Save Directory**. In yuzu: right-click the game, **Open Save Data Location**.
4. Keep a copy of what is there, and copy both files in.

#### Move a save between Android and PC

The save is the same on both, so you can take it either way:

- **From the phone to the PC:** on the phone, **Export save** and copy the `MHGU_save_...` folder to the PC. In the PC game,
  **F1**, **System**, **Your game**, **Import save**, and choose the `system` file in that folder.
- **From the PC to the phone:** in the PC game, **F1**, **System**, **Your game**, **Export save**, and copy the `system` file to the
  phone. On the phone, **Import save** and choose it.

Importing replaces all the characters on the device it goes to, and the save it replaces is kept in a copy, as above.

#### Choose where your save is kept

The save is in the app's own folder unless you choose another one, for example a folder that a sync app (Syncthing,
FolderSync and the like) shares with your other devices. Go to the gear, **System**, **Your game**, **Save folder**, and choose the
folder:

- Your save goes in a folder named `MHGU save` inside the one you choose, so one shared folder can hold MHGU's and MH4U for
  Android's (`MH4U save`). A folder that already holds a save, such as one **Export save** made, is used as it is.
- Your save is copied there before anything changes. If the folder already has a save, you choose which one stays; the
  other is kept in a copy, in `save_backups` in the app's own folder.
- The game restarts to use the folder: save first. **Use the game's own folder**, on the same screen, goes back.
- On two devices, hunt on one at a time, and let the sync app finish before you open the game on the other.

**khorne-ports** (1.2): **Use khorne-ports (sync)**, on the same screen, puts the save in `khorne-ports/MHGU` in the phone's
storage, one folder for the saves of every port (MHGU, MHXX, MH4U, MH3U), for a sync app to carry between your PCs and
phones. The save is copied, checked and backed up first (`save_backups`); if the folder already has another save, both are
shown (the hunters' names, date and size) and you choose. When another port already uses khorne-ports, the game's start
offers it. **Sync between devices** explains it step by step, and MHGU for PC has the same button.

When the game starts it checks the folder. If it can't reach it, if it is empty but had a save, if the sync app kept two
versions of the save, or if another device has the game open, it says so and lets you choose what to do. If the folder
can't be reached at a save, that save stays on the device, and the next start asks which one to keep.

#### Import DLC and event quests

The game's **Download** menu can't reach its server from this app, so the downloads (event and challenge quests, item packs,
Palicos) come from a save that already has them: your own, from an emulator or a backup of your console. The app includes
none and downloads none: you bring your own, at your own risk.

1. Find that save's file named `system` (Ryujinx: right-click the game, **Open User Save Directory**; yuzu and its
   successors: right-click the game, **Open Save Data Location**) and copy it to your device, for example to a folder
   `Download/MHGU downloads`.
2. In the game, go to the gear, **Mods & Cheats**, **DLC and event quests**, **Import DLC and event quests**, **Choose a folder**, and choose that folder.
   The app checks the file and tells you how many event and challenge quests it has.
3. Tap **Import and restart**. Your save is copied to `save_backups` first; the game restarts, and your save takes the
   downloads.

- Your hunters and everything else in your save stay as they are: only the downloads go in, and only into a save that has
  none of its own yet. A save that already has some keeps its own, and the app tells you so.
- **Bonus content** (gear, **Gameplay**) must be on, as it is by default.
- The game's own DLC files (`DLC.dlcp`) can't be used this way: the game only takes them through its **Download** menu, which
  needs its online services.

#### Keep your save in the cloud (Google Drive and the like)

The app has no cloud of its own, and it doesn't need one: **Save folder** works with any app that keeps a folder of your
phone the same as a folder in your cloud. Step by step, with Google Drive:

1. Install a sync app that keeps a phone folder and a Google Drive folder the same both ways (two-way sync), for example
   **FolderSync** or **Autosync for Google Drive**. Google Drive's own app doesn't keep phone folders in sync.
2. With your phone's file manager, make a folder for your saves, for example `Saves` in the phone's storage (not inside
   `Android/data`).
3. In the game, save. Then go to the gear, **System**, **Your game**, **Save folder**, and choose that folder. The game restarts, and
   your save is in a folder `MHGU save` inside it.
4. In the sync app, pair that folder with a new folder in your Google Drive. Choose **two-way** sync, syncing when files
   change (or every few minutes), and leave off any option that deletes or moves files after syncing. Let the first sync
   finish: `MHGU save` shows up in your Drive.
5. On your other phone or tablet: install this app and the sync app, pair the same Google Drive folder with a folder there,
   and wait until `MHGU save` has come down. Then in the game, **Save folder**, and choose that folder: the game uses the
   save that is in it.
6. From then on, hunt on one device at a time, and before you open the game on the other one, check that the sync app has
   finished on both.

If the sync app ever keeps two versions of the save, or the other device still has the game open, the game says so at its
start and lets you choose; the save not kept goes to `save_backups`. MH4U for Android keeps its save the same way
(`MH4U save`), so one synced folder can hold both. The PC game has no **Save folder** yet: take the save between the phone
and the PC with **Export save** and **Import save** (see [Move a save between Android and PC](#move-a-save-between-android-and-pc)).

### Cheats and mods

- **Cheats:** `.txt` files in Atmosphere's format, for version 1.4.0 (its build id is `FB08F1D20FD1204F`). Under the gear, **Mods & Cheats**, **Cheats**, **Add cheats**, pick the file, and turn each one on in that same page. They start off.
- **Mods:** a mod's folder with `romfs` or `exefs` in it, or a `.zip` of that folder. Under the gear, **Mods & Cheats**, **Mods**, **Add a mod**. Then order them and turn them on in that page.
- **Forge plugins' settings without a keyboard:** when a mod brings Forge plugins, **Forge menu (plugins)** shows under the gear, **Mods & Cheats**. It opens Forge's menu, bigger and scrolled with a finger; its x or the Back key closes it, and a text field brings up the phone's keyboard. Plugins made for Forge 2.0 work, and those made for 1.x too; once the plugins' first 26 MiB are full, the next ones go to a second region of 64 MiB. Plugins are other people's work: you use them at your own risk.
- You can also copy them yourself into your game folder, into `cheats` and `mods` folders beside `exefs` and `romfs`. The game reads them at start.
- Cheats and mods that change the game's code work, but that part of the game runs slower. Use cheats online only if everyone in the hub agrees. From 1.2 the interpreter takes up to 8192 of the game's functions (512 before), so large code mods together (over a thousand patches) all work, at your own risk; if it ever fills, the log says so once.
- **HD texture packs** are mods too: the ones made for the emulators, which replace the game's own `.tex` files in a `romfs` folder, load as they are. Their textures take the phone's memory as they are drawn: on a phone with little RAM a big pack can close the game. The log says how many textures each mod has and how big they are. No pack comes with this app.

### Multiplayer

You play together in the game's own hubs: on the same Wi-Fi, or over the internet through a hub server. Phones and PCs meet
in the same hubs.

#### Play online, step by step

1. Everyone updates the app to the newest version, from [Releases](../../releases/latest). Generating a key and sharing it
   in the chat need it.
2. Under the gear, **Multiplayer**:
   - **Hub server** comes set to `hunterhubid-gu-hub.duckdns.org`, a community server that players run (not this project).
     Leave it as it is.
   - To play only with your friends, one of you opens **Matchmaking key** and picks **Generate a key**. It makes a random key
     of 32 letters and digits on the device, without asking any server, and copies it. Tap **Save**.
   - Share the key: **Share it in the chat** sends it, with the hub server, to a friend online or to General or Global (see
     [Chat and friends](#chat-and-friends)). Or paste it to your friends wherever you talk.
   - Each friend taps **Use this key** on that chat line: it is saved at once. You can also invite from the chat itself:
     the chat's options (the gear), **Invite to your hubs**.
   - Everyone needs the same hub server and the same key.
3. In the game, go to town, tap **ZL** and choose **Connect**. The host chooses **Create Hub** and confirms with **X**; the
   others choose **Search Hubs** and pick that hub.
4. The first time you play online, a notice names the server the game connects to: like any server on the internet, it sees
   your IP address. With mods or cheats on, the first time the game reaches the hub server in a session another notice
   names them (the other hunters see what they change) and can turn the cheats off right there; it never stops you from
   playing online (**Multiplayer**, **Warn about mods**: Off, and it doesn't show).
5. In the hub, post a quest at the counter, or join one posted there.

The app helps along the way: until you have been in a hub, a hint with these steps shows when you are in the Hub without
one, and the first time you enter a hub a short notice says what to do there.

If you don't see each other's hubs:

- Check that everyone has the same **Hub server** and the same **Matchmaking key**. **Public** means no key: with a key you
  only see the hubs with that same key.
- **Check hub server**, on the same page, says whether the server answers and how many hubs it lists.
- A host on a PC must allow `MHGU.exe` through Windows Firewall: see the PC's [Multiplayer](#multiplayer-1).
- Everyone uses the same version of the app.

#### Local play

Two devices on the same Wi-Fi can play together:

1. Both go to town, tap **ZL** and choose **Connect**.
2. One player (the host) chooses **Create Hub** and confirms with **X**.
3. The other chooses **Search Hubs** and picks that hub.
4. If the hub doesn't show up: under the gear, **Multiplayer**, **Local network**, **Search hosts**, enter the host's IP and search again.

Creating a hub, finding it and joining it were tested on a Motorola and an Anbernic, but not a full quest yet.

#### Over the internet

The app comes with a hub server already set, `hunterhubid-gu-hub.duckdns.org`, which players of the community run (not this
project). Everyone on the same server finds the others' hubs, with no ports to open.

1. Play as in [Local play](#local-play): one creates the hub, the others search for it. Hubs from the internet show up next
   to the ones on your Wi-Fi.
2. To play only with your friends: under the gear, **Multiplayer**, everyone enters the same **Matchmaking key**. Only
   players with that key see your hubs. **Generate a key** makes one, and the chat shares it: see
   [Play online, step by step](#play-online-step-by-step).
3. **Hub server** picks another server: **Custom...** to type one (a name or IP, and `:port` if it isn't 39510; the small
   program in the `server` folder runs one, see `server/README.md`), or **Off** for your local network only. **Check hub
   server** says whether it answers and how many hubs it lists.
4. The servers and keys you type and save stay in their lists, the last one first (up to 24), to pick them again; the **×**
   beside one takes it out.

The first time you play online a notice says which server the game connects to: like any server on the internet, it sees
your IP address.

Without a server: put every device on the same VPN (for example Tailscale or ZeroTier) and enter the host's VPN IP under **Search hosts**.

Phones and PCs with 0.1.6 or later meet in the same hubs, through the server or on the same Wi-Fi. Tested in 0.1.9: two
phones in one hub through the default server with a matchmaking key, and a PC joining a phone's hub through the server and
on the same Wi-Fi; a full quest together not yet.

#### Crossplay with emulators

Players of this app (phones and PCs) can play with players of emulators running the game, in their online play. Under the
gear, **Multiplayer**, **Play online with** (the rows below are then in **Multiplayer**, **Play with emulators**):

- **Emulator rooms (Eden, Citron, Sudachi, yuzu)**: the multiplayer rooms of the yuzu family of emulators.
  1. Choose a room: **Public rooms** lists the public rooms where the game is played (up to 256 from 1.2; from the lobby those emulators use,
     run by players, not by this project), or type one under **Room** (its address, and `:port` if it isn't 24872), with
     its **Room password** if it has one. Choose a **Nickname** (4 to 20 letters, digits, spaces, `.`, `_`, `-`).
  2. Or **Host the room on this device**: the others join it at the address the menu shows. On the same Wi-Fi that's all;
     from the internet, forward UDP port 24872 (or the one you set) on your router to this device.
  3. Save. Then play as in [Local play](#local-play): **Create Hub** and **Search Hubs** now go through the room, and the
     emulator players in it find your hub and you theirs. **Room: state** says whether you are in it.
- **Ryujinx (LDN)**: the LDN servers of Ryujinx (and Ryubing). Type the **Ryujinx server** the Ryujinx players use (none is
  set: you choose). The rules of Ryujinx's official server say it is for Ryujinx players only and that other programs may
  get their IP address banned there; a server of your own (the public ldn-server program) works for both. Which server you
  join is your own decision and your own responsibility. A **Passphrase** (`Ryujinx-` and 8 characters of `0-9`, `a-f`, as
  Ryujinx makes it) keeps your hubs private.

Everyone needs version 1.4.0 of the game. A player on another version can't join your hub, nor you theirs: the app says
which version they have, and the room's chat tells them. While crossplay is on the game plays as the original: small
monster sync, the monster HP settings and Village quests in the Hub stay off. **This app's hubs** (the default) keeps
everything as before.

Tested on a PC: two copies of the game met in a hub through yuzu's own room server, and through a stand-in of Ryujinx's
server. With the emulators themselves and on phones it is not tested yet.

#### Chat and friends

The app has a chat of its own, apart from the game's: under the gear, **Multiplayer**, **Chat** and **Friends**. It has
three chats, and private messages with your friends:

- **Hub:** everyone in your hub. It travels over the hub's own link between the games, so it needs no internet relay and no
  notice. Only players whose version has the chat, with the hub chat on, see it: players on an emulator don't.
- **General:** everyone in the online chat who plays MHGU, on Android and PC.
- **Global:** everyone in the online chat of both ports, MHGU and MH4U.

The **Chat** page opens as a chat window over the game, smaller and see-through, with the chat alone: its header has a
tab for each chat there is now (Hub, General, Global, Friends), each with the lines you haven't read (under **Friends** the
arrows go from friend to friend), the gear opens the chat's options (the switches, **Friends**, the lines
over the game, the chat button...) and X closes it; under it the text to say and **Send**, and the lines, the newest
first, each on a dark strip so it reads over grass or snow. Drag its top to move it and either bottom corner (each a
thumb's room) to make it larger or smaller; it stays where you leave it (the chat's options: **Chat window back in its place**). While your
phone's keyboard is up, the window goes to the top of the screen and is as tall as the keyboard leaves: the text,
**Send** and the last lines stay in sight. The chat button is moved and sized in **Customize controls and HUD**, like
any button, and kept with the control profile.

Played with your fingers, the game goes on under the chat window and the touch controls work round it: only the
window's own controls take your finger, and a tap on its blank part is the stick's or the camera's. While you type,
a tap away from the window closes it and the keyboard. A menu of the game's hides it until it closes, the settings
button goes to the menu, and the chat button closes it. In the chat's options, **Window background**, **Message
background** and **Typing field background** go from 0 to 100 %; the text is always solid.
On PC the chat window floats the same way, worked with the mouse: a click on its controls is the window's, anywhere
else the game's; the keys are the game's except while you type in it, and **F1** goes to the menu.

**Both chats start off.** Until you turn one on, on the **Chat** page (under the lines), nothing of the chat shows over the game:
**Hub chat** turns on the hub's (no relay, nothing leaves the hub) and **Online chat** Global, General and friends.

A round chat button shows over the game while the online chat is on, or the hub chat is on and you are in a hub. A tap opens
the chat, a drag moves it, and the number on it counts the lines you haven't read. Under **Chat**, **Options**, **Chat button** turns it off and
**Chat button size** changes its size. New lines show for 8 seconds beside it, up to four, each chat in its colour and each player's name in its own (not yours; they go when a menu opens): **Lines over the game** picks **Off**,
**Hub and friends** (the default) or **All**.

**The online chat** (Global, General and friends) is off until you turn it on with **Online chat**, on the **Chat**
page. The first time, a question explains it:

- It connects to public Nostr relays: `relay.damus.io`, `nos.lol` and `relay.primal.net`, or others you choose under
  **Relays**. Like any server on the internet, they see your IP address.
- Anyone can read Global and General: never share anything private there. Messages to a friend are encrypted on the device.
- This project runs no server and there is no account: you are a key made on the device, shown as your **friend code**
  (`XXXX-XXXX-XXXX`).
- Nothing is stored anywhere: lines aren't saved, and the chat works only while you are connected.
- Your friends, mutes, blocks and chat settings are kept only on the device, in `chat.txt` beside the settings. Uninstalling
  the app loses them and gives you a new friend code.

**Friends:** on the **Friends** page, **Your friend code** shows yours (a tap copies it). **Add a friend** with their code:
they are found as soon as you are both online, and they get a request. Private messages work once they add you back, by
accepting it under **Requests**. A friend's row says whether they are online, in a hub, or when they were last seen. A tap on
it offers **Talk**, **Send my matchmaking key**, **Mute**, **Block** and **Remove**.

**Mute and block** are each player's own: they only affect you, on your device. **Mute** hides someone's lines in the chats.
**Block** also stops their private messages, requests and online status, and takes them out of your friends. Use **Someone
in this chat**, on the chat page, or the friend's row. **Muted and blocked**, under **Friends**, undoes them.

**Against spam:** you can send a line every 4 seconds in Global and General (at most 5 a minute), and every second in Hub
and with friends; the same line twice in a minute isn't sent. Someone who sends more than 6 lines in 20 seconds is silenced
on your device for 5 minutes. A line is up to 200 characters.

#### Monster HP and Village quests in the Hub

Adjustable monster HP (gear, **Gameplay**, **Monster health**) and Village quests in the Hub (gear, **Multiplayer**, **In the hub**) come from MHGURecomp, the project this
one is based on. They haven't been fully tested on Android yet.

#### Play with MHXX players

Players of this app can play with players of the [MHXX port](https://github.com/khorne-hub/xx-native) (Monster Hunter XX
1.4, the game MHGU comes from, on phones and PCs) in the same hubs:

1. Under the gear, **Multiplayer**: **Play online with** on **This app's hubs** (as the app comes) and **Play with MHXX
   players** on. Save and start the game again. The MHXX players turn on **Play with MHGU players** in their
   **Multiplayer** and start again too.
2. On the same Wi-Fi the hubs meet with no hub server. Over the internet everyone needs the same hub server, and it must
   host crossplay hubs. The app's default hub server only lists MHGU's own hubs, so while **Hub server** is left as it
   comes, crossplay hubs go through `meoli.viewdns.net` instead, another community server, run by Klark231 (not by this
   project), which is the MHXX app's default too: nothing to set. A server you type in **Hub server** (**Custom...**) is
   used for crossplay too, and must be the same on both games; if it doesn't host crossplay hubs, a notice says so. With
   **Hub server** on **Off: only your local network**, the hubs stay on the same Wi-Fi. The **Matchmaking key** isn't
   used for these hubs: MHXX has none.
3. Play as in [Play online, step by step](#play-online-step-by-step): one player creates the hub, the others search for it
   and join it. The host can be on either game. A notice says when an MHXX player joins.
4. Quests: the host posts one at the counter, the others join it at the **Quest Board** and choose **Ready** at the
   Departure Gate, and the host departs last.
5. The chat (1.2): with **Hub chat** on, its **Hub** tab talks to everyone in the crossplay hub, the MHXX players too
   (their **Room** tab). The host passes the lines on: with a host on 1.1 or older they don't get through.

While it is on, these hubs go through the crossplay link: players who have it off (and older versions of the app) don't
see them, and you don't see theirs; turn it off to play with them again. The game plays as the original: **Sync small
monsters**, the monster HP settings and **Village quests in Hub** are off (greyed in the menu). Everyone needs version
1.4.0 of MHGU, and the MHXX players XX 1.4 (XX 1.0 and Generations don't play with MHGU).

Tested on PCs (MHGU and MHXX together, through a hub server and on the same network with no server): hubs, quests from
start to end with carving and rewards, groups of 3 and 4, players who leave or whose game stops; and on phones: MHGU on a
phone in a PC's MHXX hub (through a server and on the same Wi-Fi), and MHXX on a phone in a PC's hub.

### Where things are kept

| What | Where |
|---|---|
| Settings, the touch layout and the HUD's, controller mappings, the log | `Android/data/com.mhgu.recomp/files`: `mhgurecomp.ini`, `touch_layout.txt`, `gamepad_mappings.txt`, `log.txt` (the session before: `log_prev.txt`) |
| Saves | `Android/data/com.mhgu.recomp/files/MHGURecomp/save`, or the folder you chose in **Save folder**. The save an import replaces goes to `save_backups`, in `MHGURecomp` |
| Event quests and downloads you imported | `Android/data/com.mhgu.recomp/files/MHGURecomp/bonus` (the save they come from) |
| Cheats and mods you add | Your game folder's `cheats` and `mods` |

### Update to a new version

From 1.2 the official app updates itself: when a new version is out, it shows it at the start with its size and
**See changes**, and **Update** downloads it from this page's Releases, checks it and installs it (gear, **System**,
**Check now** looks at once). Android asks you to confirm the install, and the first time to let the app install apps
("Allow from this source", or "Trust this source" on some phones). If Play Protect asks about the app, tap **More
details**, then **Install without scanning** (or **Install anyway**, depending on the phone), or **Scan app** if you
prefer; if it stopped the install, **Try again** on the app's screen asks again without downloading anything. Before
installing, your save is copied to the backups folder. By hand:

1. Download the new APK from [Releases](../../releases/latest) and open it: it installs over the app you have. Your saves,
   settings, touch layout and game folder stay.
2. If the new version needs new game code, the app says "This libmhgugame.so is from another version" when it starts. Do
   step 2 again with the new version's tool (**Source code (zip)** on its release) and copy the two new files to your
   folder on the device. From 0.1.6 to 0.1.9.2 the game code stays the same.

### Switch to the official app

Did you get the app from another website (apkvision, for example)? That copy was signed by someone else. Android only
installs an update signed like the app you have, so the official APK won't go over it. Android then says "App not
installed" or "package conflicts with an existing package". Do this once:

1. Keep your save. In the app you have: gear, **System**, **Your game**, **Export save**, and choose a folder, such as Download.
2. Open your phone's **Settings**, **Apps**, **MHGU**, **Storage**, and tap **Clear data** (or **Clear storage**).
3. Tap **Uninstall**. If Android asks whether to keep the app's data, say no.
4. Install the APK from [Releases](../../releases/latest).
5. Open it and choose your game folder. Then gear, **System**, **Your game**, **Import save**, and pick the `system` file in the
   folder from step 1.

Your game folder and the game code you made stay as they are. Still "App not installed"?

- You uninstalled the old copy but kept its data: install that old copy again, then do steps 2 and 3.
- The old copy may also be in a second space of the phone (Second space, Dual apps, Secure Folder or a work profile):
  uninstall it there too.

The official APK is only on this page's [Releases](../../releases/latest): see [Official downloads](#official-downloads).

### Uninstall it

- Export your save first if you want to keep it: see [Export your save](#export-your-save).
- Uninstall the app as any other. Android may offer to keep its data (your saves and settings); if you don't keep it, it is
  deleted with the app.
- Your game folder is yours: keep it for the PC game, or delete it. The cheats and mods you added are in it.
- On the PC you used for setup, the tool keeps the compilers it downloaded in `.mhgu-tool`, in your user folder. Delete it if
  you won't make the game code again. If the lz4 Python package was missing, the tool installed it (`pip uninstall lz4`
  removes it); and Python stays, if you installed it for this.

### Samsung: Game Booster

Samsung's performance panel only appears for apps it recognizes as games, and an APK installed by hand doesn't count. To get
it, install the APK once from a PC with [adb](https://developer.android.com/tools/adb):

```
adb install -r -i com.mhgu.recomp MHGU-0.1.7.apk
```

Use the name of the APK you downloaded. This is optional: the game runs the same without it. To at least see it in Gaming Hub: **My games**, **Library**, the three
dots, **Add games**.

### If something goes wrong

| Problem | What to do |
|---|---|
| Not sure your game files are right | Gear → **System** → **Your game** → **Verify game files**. It reads every file, says what is wrong (missing, cut short, changed, another version, a modified copy, the game code) and what to do; the full list goes to the log. It changes and downloads nothing |
| "App not installed", or "package conflicts with an existing package" | You have a copy of the app from another website, signed by someone else. Keep your save and follow [Switch to the official app](#switch-to-the-official-app) |
| The installer talks about "ABI", or says the app isn't compatible | This phone runs a 32-bit Android (for example Android Go). The app needs a 64-bit one, so it can't be installed on this phone |
| `python` is not recognized | Install Python again, tick **Add python.exe to PATH**, and open a new terminal |
| "Failed to build installable wheels" for lz4 | The tool from 0.1.9 on reads the game code without the lz4 package when your Python can't install it: download it again |
| `FileNotFoundError` with `hle_symbols.txt`, or the tool can't find its own files | The tool was run outside its download. Unzip all of **Source code (zip)** and run `build_game.py` from its `tools` folder, without moving it |
| `SyntaxError: invalid syntax` right after typing `python build_game.py ...` | It was typed inside Python's own window (IDLE, or the one with `>>>`). Close it and type it in the black window `cmd` opens (step 4), or double-click `build_game.py` and drag your folder into it |
| "there is no exefs/main" | The path must be the folder that holds `exefs` and `romfs` |
| "This exefs is not version 1.4.0" | Use the `exefs` with the 1.4.0 update |
| "romfs is incomplete" | Use the base game's `romfs` with the update applied. It has 35,531 files |
| "libmhgugame.so is missing" | Do step 2, then copy the two new files to the folder on your device |
| "This libmhgugame.so is from another version" | The game code was made with another version's tool. Make it again with the tool from the same release as your APK (**Source code (zip)** on [Releases](../../releases/latest)). Then copy both new files, `libmhgugame.so` and `libmhgugame.id`, to the folder on your device |
| Black areas, missing parts, or it closes, with game files you didn't make yourself | Game files from other places are often incomplete or damaged, and the app can't fix them. Make the folder from your own copy, as [step 1](#step-1-get-your-game-files) says, and copy it to the device again |
| The game files screen says "EACCES" or "open failed" | Another app (a file manager, for example through Shizuku) made the app's folder in `Android/data`. From 0.1.9 the app takes it back, or keeps its files in its private folder and says so |
| The game closes by itself | Close other apps and lower the 3D resolution. It's usually a lack of memory |
| Black picture with only the touch controls, or it closes when you press A | The copy of `romfs` to your device didn't finish. Copy it again and check that it takes up 12.3 GB |
| The game says **Game files incomplete** | Some files of `romfs` were cut short while copying, and the game can close or draw black where it reads them. Copy `romfs` again and check that it takes up 12.3 GB |
| It closes after a few minutes of play | Update to 0.1.6 or newer: it uses video memory differently on PowerVR GPUs. If it still happens, share the log: it notes the memory every minute |
| The game takes minutes to start, with its folder on an SD card | The first start lists the game's files slowly there. From 1.0.2 the list is kept and later starts only check it, and a notice says when the folder is on slow storage. Moving the game folder to the phone's own memory starts much faster |
| On a weak phone it runs slowly | Turn on Low-end mode, turn off **Shadows**, and try a 3D resolution of 33% or 25%. Still slow: Low-end mode, **Toaster** |

If it still fails, ask in the [Discord](https://discord.gg/sk5xEjEMwF) or open an [issue](../../issues) with your device model, the app's version and the log. If the game closes because of an error, a screen lets you
share it; if not, it's under the gear, **System**, **Your game**, **Share log**. If the screen stays black and you can't reach the gear, a long
press on the app's icon offers **Share log** too. Don't attach game files.

## PC (Windows)

The same game folder plays on a Windows PC: `MHGU.exe` runs your game natively.

The download has the program only: the game code (`mhgugame.dll` and `mhgugame.id`) is made once from your own copy, by
the program itself: open it, choose your game folder and press **Build the game code on this PC**
([Setup step 3](#step-3-create-the-game-code)). The tool from the source code still makes it
[by hand](#create-the-game-code-by-hand).

### What it does

#### Keyboard and mouse

- **Plays with keyboard and mouse alone:** WASD moves, the mouse turns the camera, left click attacks (X) and F is the action
  button (A): it talks, opens, gathers and picks up. The full list is in [Controls](#controls)
- **The right click is a second attack (A), only with the weapon out:** it never talks to people, opens or gathers by mistake
- **Every key can be changed,** up to two per button, mouse buttons included: **F1**, **Controls**, **Keyboard and mouse**, **Keybinds**. The camera
  and your combined buttons can go on keys too
- **Monster lock-on:** a tap on Alt (R3) keeps the camera on the monster, and a padlock shows by the target icon. A shot
  from a normal stance then aims at the monster's body; your own aim, crouching fire and the styles' moves are left to you.
  It can be turned off: **F1**, **Controls**, **Lock-on**
- **Type with your keyboard:** your character's name, and a chat line in a hub with **/**, in a quest too
- **Item wheel** (1.2, with **Item wheel** on): hold G and move the mouse toward an item, and let go of G to pick it; the
  mouse wheel turns its pages, and a right click or Esc closes it. **F1**, **Controls**, **Keyboard and mouse** changes the key
- **A touch screen:** on a PC with one, the phone's touch controls show when you touch it (**Controls**, **Show the touch controls**),
  and **Customize controls and HUD** places them

#### Menus and comfort

- **The mouse in the game's menus, as in the newer games:** in the item box, the pouch, the pause menu, the equipment box and
  other lists, and while someone talks to you or the game asks something, point and click. Left click is A, right click is
  B, the wheel scrolls lists and turns pages, and the side buttons turn pages. See [Controls](#controls)
- **WASD moves the cursor in the game's menus,** in town too: the item box, a shop, the quest counter and its board
- **The settings menu (F1)** works with the mouse, the keyboard or a controller, in English or Spanish. Esc, B or a click
  outside closes each window
- **Faster drinking and eating:** the same two optional cheats as on the phone, off, under **F1**, **Mods & Cheats**, **Cheats**
- **Send all to the box:** as on the phone, off, under **F1**, **Gameplay**. Alfonso's idea
- **End the wait:** as on the phone, **ZL+ZR** held for a second (a controller's triggers, or Tab and T on the keyboard), under
  **F1**, **Gameplay**
- **Comforts of the newer games:** as on the phone, each off, under **F1**, **Gameplay**, **Comforts**: **Move to skip the
  flex**, **B cancels sharpening** and **No time limit on rewards**
- **Your own cheats and mods:** see [Cheats and mods](#cheats-and-mods-1)
- Import your save from an emulator or the Android app, and export it to take it there: see [Saves](#saves-1)
- The game stops while its window is minimized, and goes on where it was when you bring it back (**F1**, **System**,
  **Pause in the background**)

#### Customization

- **Move the HUD:** **F1**, **Graphics & Audio**, **Screen and HUD**, **Move the HUD**, and drag any part with the mouse: the clock, health and stamina, the
  sharpness and gauges, the party, the map, the target camera, the item bar and the Hunter Arts. The wheel changes a part's
  size, and **Hide** takes it off the screen. The same HUD is used with a keyboard and with a controller. How: see
  [Controls](#controls)
- A part you moved stays where you put it: a chat line, an aim and the Quest Complete stamp no longer send it back, and it
  doesn't jump when a menu of the game's opens. A part that would sit over that menu's window hides until the menu closes
- **On a wide screen,** **HUD anchor** (**F1**, **Graphics & Audio**, **Screen and HUD**) lays the HUD out over the middle 16:9, 21:9, 32:9 or the whole
  width
- **Combined buttons:** up to 15 buttons of your own that press several at once, such as A+X, each control profile with
  its own, on a key (**Keybinds**) or any controller button (**Controls**, **Controller**, **Combined buttons**)

#### Display and performance

- Your screen's resolution, in a borderless full screen by default, or in a window of any size. **F11** or **Alt+Enter**
  switches between them. The picture takes the window's shape at once, from 16:10 to ultra-wide
- Up to 240 fps, or no limit. At any frame rate the game keeps its normal speed
- **3D resolution** down to 25%, with the HUD and the text always sharp
- **Low-end mode** and **Toaster** for integrated graphics and weak PCs
- **FSR 3.1, XeSS-SR or FSR 4** to rebuild a smaller 3D picture; MSAA up to 8x, FXAA and **Smooth gradients**
- **Upscale filter:** **Smooth**, **Sharp (nearest)**, **FSR 1** or **SGSR 1**; **Vignette** under **Colour**
- **Shadows**, **Bloom**, **Depth of field** and **Reverb**: switches of their own
- **Draw distance** for the people in towns and hubs, and **Field of view**
- **GPU:** on a PC with two graphics cards, choose the one the game runs on (by default a dedicated one if there is one)
- **Show FPS and PC stats:** the frame rate, the GPU's temperature, and with **Full** the GPU's and the CPU's use
- The first start prepares all the game's shaders while the logos play, so fewer things show black the first time
- With the game on a hard disk, the game code is read ahead at start, for fewer stutters

More in [Graphics and frame rate](#graphics-and-frame-rate).

#### With a controller

- Connect it and play. **F1**, or **+** and **-** together, opens the settings
- Clicking the right stick locks onto the monster
- **Any controller:** if the game doesn't read yours well, go to **F1**, **Controls**, **Map a controller**, and press each
  button once. It's kept for that model
- The settings menu can show the buttons in the style of your controller (**Controls**, **Controller**, **Button icons**)

#### Discord

If the Discord app is open on the same PC, your profile there shows what you're doing: where you are, the monsters you hunt,
the map and area, how many hunters are with you, your weapon, and your hunter's name and HR. It is on by default. To turn it
off: **F1**, **Multiplayer**, **Discord**, **Discord Rich Presence**. To leave out your name and HR: **Show hunter name and HR**. The game only
talks to the Discord app on your PC.

### How well does it run?

Measured on the developer's PC:

| PC | Where | Settings | Frame rate |
|---|---|---|---|
| Ryzen 5 3600XT, Radeon RX 6800 XT | A hunt | 1600x900, no limit | 282 to 336 fps |
| Same | The village | 1920x1080 window, no limit, VSync off | about 205 fps |
| Same | A quest | 3D picture at 3440x1440, 240 fps limit | 240 fps, the limit |

It hasn't been measured on integrated graphics or a weak PC yet. If you try one, an [issue](../../issues) with your
processor, graphics card and frame rate helps.

### What you need

- **Windows 10 or 11,** 64-bit.
- **A graphics card with Vulkan 1.2,** with its driver up to date: Intel integrated graphics from 6th-generation Core (2015)
  on, NVIDIA GeForce GTX 600 or newer, or AMD Radeon HD 7700, R7, R9 or newer.
- **A 64-bit processor with SSE4.2:** Intel Core i3, i5, i7 (2009 on) or later, AMD FX, A-series from 2012, or Ryzen. Older
  ones lack it, such as an Intel Core 2 or an Atom from before 2013, an AMD Phenom II or Athlon II, or AMD's A- and
  E-series from 2011, and the game says so when it starts.
- **8 GB of RAM** recommended. 4 GB should work with nothing else open, with slower loading, but it hasn't been tested.
- **Free space:** about 13 GB for your game folder, about 3 GB more while the game code is made, and about 1 GB for the
  program, its shaders and the tools that make the game code (they can be deleted afterwards).
- **An internet connection** the first time the game code is made: its tools take about 90 MB.
- **Your own copy of the game,** updated to version 1.4.0.

### Setup

It takes three steps, and you only do them once.

#### Step 1: Get your game files

You need two folders from your own game: `exefs` and `romfs`. They must include the 1.4.0 update.

If your copy is in the Ryujinx emulator on your PC:

1. Make sure the 1.4.0 update is applied to the game.
2. Right-click the game, open **Extract Data**, and extract **ExeFS** and then **RomFS** into one empty folder.

Keep both in one folder, for example `C:\MHGU`:

```
MHGU
├─ exefs
└─ romfs
```

Check it: `romfs` holds 35,531 files and takes about 12.3 GB. Game files from other places often come incomplete or
damaged. Use the ones from your own copy. Once the game opens, **F1** → **System** → **Your game** → **Verify game files**
reads every file (a few minutes) and tells you what is missing, cut short, changed or from another version.

This project does not explain how to dump a game from your console, and does not provide game files, keys or links to them.

#### Step 2: Install it

There is no installer: the program is a folder.

1. Download `MHGU-PC-<version>.zip` from [Releases](../../releases/latest) and unzip all of it into a folder of your own,
   such as `C:\Games` (opened from inside the zip, `MHGU.exe` doesn't start). Not into Program Files: the game keeps its
   settings, caches, log and the tools that make the game code in its own folder, and Windows doesn't let it write there.
   Keep the name `MHGU.exe`: the game code looks for the program by that name.
2. Open `MHGU.exe`. Windows may say it doesn't know the program, because it isn't signed: **More info**, **Run anyway**. With
   Smart App Control on, Windows blocks it instead: see [If something goes wrong](#if-something-goes-wrong-1).
3. The first time, a screen asks for your game folder: **Choose folder**, and pick your `MHGU` folder. The game checks it and
   tells you exactly what is missing if something is wrong. It remembers the folder.

If `MHGU.exe` is inside your `MHGU` folder, beside `exefs` and `romfs`, the game finds it without asking.

#### Step 3: Create the game code

The program has no game code in it, so it makes yours from your own copy, once, on your PC. Nothing is sent anywhere.

When your folder has everything but the game code, the screen says that `mhgugame.dll` is missing: press **Build the game
code on this PC**, then **Build**.

- The first time it downloads its tools, about 90 MB: Python from python.org and Zig, a C compiler, from PyPI, or from
  ziglang.org, Zig's own site, when PyPI can't be reached. Both are free software, checked against their SHA-256 before
  they are used, and nothing of the game is ever downloaded.
- It needs about 3 GB free on the disk where `MHGU.exe` is while it works. When it ends only the tools stay (about 300 MB,
  in the `builder` folder beside `MHGU.exe`), and **Delete the tools** removes them too.
- It takes about 5 to 30 minutes, depending on the PC, plus the download the first time (about 6 minutes on the
  developer's PC, with a 6-core processor). It uses all the processor's cores but one, at low priority, so you can use
  the PC meanwhile.
- **Cancel** stops it, and so does closing the window or restarting the PC: what it did is kept, and **Go on** continues
  from there. **Start over** forgets a build half done and starts from the beginning.

When it says the game code is ready, your folder has two new files, and **Play** starts the game:

```
MHGU
├─ exefs
├─ romfs
├─ mhgugame.dll
└─ mhgugame.id
```

**These files are made from your game: keep them for yourself and don't share them.**

The first start prepares the game's shaders in the background while the logos play; they take about 340 MB in the `cache`
folder. A notice then says that **F1** opens the settings. To choose another folder later: **F1**, **System**, **Your
game**, **Game folder**; the game uses it from its next start. To make the game code again: **F1**, **System**, **Game
code**, **Build the game code** (the game closes and opens the builder).

The zip holds one folder with the program's files and nothing of the game:

- `MHGU.exe`, and the libraries it uses: `SDL3.dll`, `mhguffmpeg.dll` (the game's videos) and `libxess.dll` (XeSS-SR)
- `gamelib_id.txt`: the id of the game code this version needs. Your folder's `mhgugame.id` must say the same
- `builder_tools.zip`: the project's own tools that make the game code (the first build unpacks them into `builder`)
- `pipelines.list`: graphics states the first start prepares
- `extras`: the optional cheats for faster drinking and eating, which the first start copies, off, into the `cheats` folder
  beside `MHGU.exe`
- `licenses`: the legal notice and the licenses, also in **F1**, **Credits & Licenses**, **Licenses**

<a name="step-2-create-the-game-code-1"></a>
#### Create the game code by hand

The other way, for a PC where the program can't build it (no internet, or a network that blocks both PyPI and
ziglang.org): the tool from the source code makes the same game code (the same id) with Python of your own.

1. Install [Python](https://www.python.org/downloads/). Tick **Add python.exe to PATH** in the installer.
2. Get the tool from the same version as your `MHGU-PC` zip: on [Releases](../../releases/latest), under **Assets**,
   click **Source code (zip)**.
3. Unzip all of it (right-click the ZIP, **Extract All**). Open the unzipped folder, then its `tools` folder. Leave
   `build_game.py` there: it needs the other folders of the download beside it.
4. Click the address bar of that window, type `cmd` and press Enter.
5. Type this, with your own folder, and press Enter:

   ```
   python build_game.py --pc C:\MHGU
   ```

   This goes in the black window that `cmd` opened (the Command Prompt), not inside Python's own window (IDLE, or one
   titled Python 3.x with `>>>`): there it only answers `SyntaxError`. No command at all: double-click `build_game.py`,
   drag your game folder into the window it opens and press Enter.

The first time, it downloads llvm-mingw, the compiler for the PC game (about 150 MB). Then it works on its own: about 10
minutes on a fast PC, and up to an hour on one with 2 cores. When it says **Done**, your folder has the same two new files
(`mhgugame.dll` and `mhgugame.id`), and `MHGU.exe` starts the game with them.

Do you also play on Android? Leave out `--pc`: one run makes the game code for both, and also adds `libmhgugame.so` and
`libmhgugame.id`. It then downloads Google's Android compiler too (about 1.8 GB). If you made the phone's before, running it
again keeps those and only adds the PC's.

### Controls

- **Keyboard and mouse:** WASD moves (in the game's menus, such as the item box, a shop or the quest counter, it moves the
  cursor), left Shift runs (R), left Ctrl walks. Left click or R is X, F is A (talk, open, gather, pick up, confirm), right
  click is A too but only with the weapon out (an attack: it never talks, opens or gathers), Space B, E or the middle button
  Y (sheathe, use an item), Q is L, Tab and T are ZL and ZR, Enter is +, Backspace −, the arrows are the d-pad, M the
  minimap (L3), a tap on Alt the lock-on (R3) and I, J, K, L turn the camera. The mouse wheel turns the item bar. Click the
  window to turn the camera with the mouse; Esc lets the mouse go. Every key can be changed: **F1**, **Controls**,
  **Keyboard and mouse**, **Keybinds**.
- **The mouse in the game's menus:** in the item box, the pouch, the pause menu, the equipment box and other lists, and
  while someone talks to you or the game asks something, the pointer shows and works as in the newer games: point at a row
  or a box to select it (its details show), left click is A (it confirms what you point at, or what is selected, and goes
  on with a talk), right click is B (back; in menus and talks it is not A, F still is), the wheel scrolls lists and turns
  the box's pages (in a quantity it adds or takes one, in a yes / no question it picks the answer, which in most of them
  you can also point at and click; in the others confirm with F), and the side buttons turn pages. Out of the menus and
  talks the mouse turns the camera as before. In those menus and talks a left click is A, not X: where a menu asks for X,
  press R. To turn it off: **F1**, **Controls**, **Keyboard and mouse**, **Mouse in the game's menus**.
- **Controller:** connect it and play; + and − together open the settings. If the game doesn't read yours well: **Controls**,
  **Controller**, **Map a controller**.
- **F1** opens the settings, **F11** or **Alt+Enter** switches between full screen and a window, **F12** saves a screenshot in
  `shots`, **F7** tries the MSAA levels without saving them, and **/** opens the chat in a hub (on a Spanish keyboard, the **-**
  key; you can change it in **Keybinds**).
- **The HUD:** open **F1**, **Graphics & Audio**, **Screen and HUD**, **Move the HUD** and drag any part of it with the mouse: the clock, health and
  stamina, the sharpness and gauges, the party, the map, the target camera, the item bar and the Hunter Arts. The wheel over
  one (or **-** / **+**) changes its size, **Hide** takes it off the screen, **Reset** puts the picked one back and
  **Defaults** all of them. Outside a hunt, frames show where each part goes. **Save** keeps it; Esc cancels.

### Graphics and frame rate

On a laptop with integrated graphics, or on a 4K screen, lower **3D resolution** under **F1**, **Graphics & Audio** (the HUD and the
text stay sharp), or turn on **Low-end mode** under **Graphics & Audio**: the 3D picture goes to about 720 lines (66% at 1080p,
50% at 1440p, 33% at 4K), and bloom, depth of field, MSAA and FSR turn off. Its third choice, **Toaster**, goes to about 540
lines, 30 fps and no shadows or FXAA. Both take effect when the game restarts. The 3D resolution takes any percentage from
10% to 200% (left and right change it one at a time, a click offers the usual ones; above 100% it is drawn bigger and
scaled down, at your own risk); **Render resolution**, **Custom**, sets an exact size instead. **Upscale filter** offers
**FSR 1** too, and the **Colour** page its three presets, as on the phone.

**Effects**, under **Graphics & Audio**, leaves out the game's particle effects (hits, sparks, fire, breath, dust, rain): faster
where there are many, but the effects that warn of a monster's attack go too. **Clear shader cache**, under its **Advanced**, makes the next
start build every shader again, for a picture that shows something wrong after a GPU driver update; while the shaders are
built, a small plate says how far they are.

**Frame rate limit**, under **Graphics & Audio**, goes from 15 to 240, or **Unlimited** (60 by default). Unlimited needs
**VSync** off: with VSync on, the monitor's refresh rate is the most. On a PC that can't hold 60, 30 is steadier. Under **Screen and HUD**,
**Show FPS and PC stats**: **Basic** shows the frame rate, the frame time, the longest frame and the GPU's temperature, and
**Full** adds a line on the GPU (use, clock, video memory) and one on the CPU. Windows doesn't let a program read the CPU's
temperature.

With **FSR** on, the **Upscaler** row (**Picture and sound**) also offers XeSS-SR. It needs Intel Iris Xe or Arc graphics, or a card with DP4a
such as an AMD RX 6000 or NVIDIA RTX 3000 or newer (where it costs more than FSR 3.1), and the Microsoft Visual C++
Redistributable (x64). Without them the game uses FSR 3.1, and the row says why. **FSR 4**, in that list too, is for AMD
Radeon RX 9000 cards: it is untested and needs AMD's own `amd_fidelityfx_vk.dll` beside `MHGU.exe`, which isn't included.
Get it only from AMD, never from another site. Without it, FSR 3.1 runs. FSR has a cost of its own: for speed on a weak GPU,
lower the 3D resolution or use Low-end mode instead.

Under **Graphics & Audio**, **Screen and HUD**: **Window mode** (Borderless, Fullscreen or Windowed), **Screen resolution**, **Field of view**, **HUD anchor**
for wide screens, and **Fill the screen**, which lets the game's videos and the menus' backdrops fill a screen wider than 16:9
instead of showing bars at the sides. Under **Graphics & Audio**: **Shadows** and the volume; under its **Picture and sound**: **MSAA**, **FXAA**,
**Draw distance**, **Bloom**, **Depth of field**, **Smooth gradients**, **Reverb** and **Mute in background**; under its
**Advanced**: **GPU**.

### Saves

From **F1**, **System**, **Your game**:

- **Save folder** (1.2): as on Android, your save in a folder you choose, or **Use khorne-ports (sync)**:
  `khorne-ports\MHGU` in the folder this PC's other ports already use, or in Google Drive for desktop's My Drive, OneDrive,
  Dropbox or a folder you pick; the save is copied, checked and backed up first. With Google Drive for desktop, keep
  khorne-ports available offline (in File Explorer, right-click it, **Available offline**). **Sync between devices**
  explains it step by step
- **Import save:** choose a save's `system` file. From Ryujinx: right-click the game, **Open User Save Directory**; from yuzu:
  right-click the game, **Open Save Data Location**; from the phone: export it there (see
  [Move a save between Android and PC](#move-a-save-between-android-and-pc)). The characters here are replaced, the game
  restarts with it, and the save it replaces is kept in `%APPDATA%\MHGURecomp\save_backups`.
- **Export save:** save in the game first, then choose a folder, and a `MHGU_save_...` folder with `system` and
  `system_backup` is made in it. To take it to an emulator, keep a copy of what is in its save folder and copy both files in.
  To take it to the phone, copy `system` to it and use **Import save** there.
- **Event quests and downloads:** put the `system` file of a save that has them (your own, from an emulator or a backup of
  your console) in a folder named `bonus` beside `MHGU.exe`. At its next start the game copies its downloads into your save,
  only if your save has none of its own yet (**Bonus content** on, as it is by default). Export your save first to keep a
  copy. The game includes none: you bring your own, at your own risk.

### Cheats and mods

- **Cheats:** `.txt` files in Atmosphere's format, for version 1.4.0 (its build id is `FB08F1D20FD1204F`). **F1**, **Mods & Cheats**, **Cheats**,
  **Add cheats**, and pick the files. They start off: turn each one on in that page and press **Save**. Turning them on or
  off needs no restart.
- **Mods:** a mod's folder with `romfs` or `exefs` in it, or a `.zip` of that folder. **F1**, **Mods & Cheats**, **Mods**, **Add a mod**. Then
  order them and turn them on in that page: when two change the same file, the one lower in the list wins.
- They go in your game folder's `cheats` and `mods`, where you can also put them yourself, and the game restarts to read
  them. Each cheat file and each mod has its own **Remove**: a cheat file's cheats stop at once, and a mod the game is using
  goes when it restarts.
- The optional cheats for faster drinking and eating are there too, off.
- Cheats and mods that change the game's code work, but that part of the game runs slower. Use cheats online only if
  everyone in the hub agrees.

### Multiplayer

Local play and hubs over the internet work as on the phone, with the same code and the same settings, under **F1**,
**Multiplayer**: see [Play online, step by step](#play-online-step-by-step), [Local play](#local-play),
[Over the internet](#over-the-internet), [Crossplay with emulators](#crossplay-with-emulators) and
[Play with MHXX players](#play-with-mhxx-players). In town, press ZL
(Tab) and choose **Connect**.

- **Create Hub** is confirmed with X: R on a keyboard.
- The first time you create a hub, Windows Firewall asks whether MHGU may use the network. Allow it, or nobody can find or
  join your hub. Only the host needs this. If you said no: Windows Security, **Firewall & network protection**, **Allow an
  app through firewall**.
- The search asks every network the PC is on. Over a VPN, such as Tailscale or ZeroTier, you can also enter the host's IP
  under **Search hosts** and restart the game.
- A PC and a phone play in the same hub (0.1.6 or later on both).
- **Chat and friends:** the same chat as on the phone, under **F1**, **Multiplayer**, **Chat**: see
  [Chat and friends](#chat-and-friends). The PC has no chat button; new lines still show over the game for a few seconds
  (**Lines over the game**).
- Adjustable monster HP (**Gameplay**, **Monster health**, with HP for single quests under **Per-quest overrides**) and Village quests in the Hub
  (**Multiplayer**, **In the hub**) come from MHGURecomp.

Tested on PC: joining a phone's hub through the hub server and on the same Wi-Fi. Not yet: creating a hub on the PC (it
needs the firewall's permission) and a full quest.

### Where things are kept

| What | Where |
|---|---|
| Settings, the folder you chose, controller mappings, the HUD's layout | Beside `MHGU.exe`: `mhgurecomp.ini` (and the settings menu's own `forge_imgui.ini`), `game_folder.txt`, `gamepad_mappings.txt`, `touch_layout.txt` |
| Shader caches, screenshots, the log | Beside `MHGU.exe`: `cache`, `shots`, `log.txt` (the session before: `log_prev.txt`) |
| The tools that make the game code, and their log | Beside `MHGU.exe`: `builder` (Python and Zig; while it builds, its work folder too), `builder_log.txt` |
| The included cheats, and which cheats are off | Beside `MHGU.exe`: `cheats` |
| Saves | `%APPDATA%\MHGURecomp\save`. A save you import waits in `save_import`, beside `MHGU.exe`, until the game restarts, and the save it replaces goes to `save_backups` in `%APPDATA%\MHGURecomp` |
| Cheats and mods you add | Your game folder's `cheats` and `mods` |

To open `%APPDATA%`, type it in File Explorer's address bar and press Enter.

### Update to a new version

From 1.2 the PC version updates itself too: the new version's card at the start, or **F1**, **System**, **Check now**.
**Update** downloads its zip from this page's Releases and checks its SHA-256; then the game closes, `MHGU-updater.exe`
puts the new files in (never your saves, settings, mods or `mhgugame.dll`; if anything fails, everything is put back) and
the game opens again. By hand:

1. Unzip the new version and copy its files over the old ones. Your settings, the folder you chose and the HUD's layout stay,
   and your saves stay in any case.
2. If the new version needs new game code, the game says "This mhgugame.dll is from another version" when it starts: press
   **Build the game code on this PC**, then **Build** (the tools are already there). By hand: the new version's tool, as in
   [Create the game code by hand](#create-the-game-code-by-hand).

### Uninstall it

- Delete the program's folder, the one with `MHGU.exe`. Its settings, caches, screenshots, log, included cheats and the
  game code builder's tools (`builder`) go with it.
- Your saves stay in `%APPDATA%\MHGURecomp`. Delete that folder too only if you want them gone, and keep a copy first.
- Your game folder is yours: keep it for the phone, or delete it. The cheats and mods you added are in it.
- If you made the game code by hand, the tool keeps the compilers it downloaded in `.mhgu-tool`, in your user folder. Delete
  it if you won't make the game code again. If the lz4 Python package was missing, the tool installed it (`pip uninstall lz4` removes it); and Python stays, if
  you installed it for this.
- Nothing else is installed: there was no installer, and the game keeps no settings in the registry. If you allowed MHGU
  through Windows Firewall, that rule stays until you remove it in Windows Security.

### If something goes wrong

| Problem | What to do |
|---|---|
| `python` is not recognized | Install Python again, tick **Add python.exe to PATH**, and open a new terminal |
| `FileNotFoundError` with `hle_symbols.txt`, or the tool can't find its own files | The tool was run outside its download. Unzip all of **Source code (zip)** and run `build_game.py` from its `tools` folder, without moving it |
| `SyntaxError: invalid syntax` right after typing `python build_game.py ...` | It was typed inside Python's own window (IDLE, or the one with `>>>`). Close it and type it in the black window `cmd` opens (step 4), or double-click `build_game.py` and drag your folder into it |
| "there is no exefs/main" | The path must be the folder that holds `exefs` and `romfs` |
| "This exefs is not version 1.4.0" | Use the `exefs` with the 1.4.0 update |
| "romfs is incomplete" | Use the base game's `romfs` with the update applied. It has 35,531 files |
| Black areas, missing parts, or it closes, with game files you didn't make yourself | Game files from other places are often incomplete or damaged, and the game can't fix them. Make the folder from your own copy, as [step 1](#step-1-get-your-game-files-1) says |
| Not sure your game files are right | **F1** → **System** → **Your game** → **Verify game files**. It reads every file, says what is wrong and what to do; the full list goes to `log.txt`. It changes and downloads nothing |
| "SDL3.dll was not found" | Unzip the whole zip into a folder first: `MHGU.exe` doesn't start from inside the zip |
| Smart App Control blocked it | It blocks programs that aren't signed, with no **Run anyway**, and `MHGU.exe` isn't signed: it only runs with Smart App Control off (Windows Security, **App & browser control**, **Smart App Control settings**). Think it over first: on many versions of Windows it can't be turned back on without reinstalling Windows |
| "mhgugame.dll ... is missing from that folder" | The download doesn't include it: press **Build the game code on this PC** on that screen ([Setup step 3](#step-3-create-the-game-code)) |
| "This mhgugame.dll is from another version" | It was made for another version: press **Build the game code on this PC** on that screen, and it is made again for this one |
| The builder can't download its tools | Check the internet connection and press **Go on**: the download continues where it stopped. When PyPI (`files.pythonhosted.org`) can't be reached, as some internet providers or filters block it, the builder gets Zig from ziglang.org, Zig's own site, by itself. If both are blocked, it says so: another network, or a DNS such as 1.1.1.1, gets around it, or make the game code [by hand](#create-the-game-code-by-hand) |
| Your antivirus warns about, blocks or deletes `zig.exe` or `python.exe` in the `builder` folder | They are the official Zig and Python, checked by their SHA-256 before they run; some antivirus programs distrust a compiler that was just downloaded. Allow the `builder` folder beside `MHGU.exe` and press **Go on**, or make the game code [by hand](#create-the-game-code-by-hand) |
| The builder says there isn't enough space | It needs about 3 GB free on the disk where `MHGU.exe` is while it works. Free some, or move the program's folder to another disk, and press **Go on** |
| The builder stopped and **Go on** fails again | **Start over** clears what it did and starts from the beginning. If it still fails, attach `builder_log.txt` (beside `MHGU.exe`) to an [issue](../../issues) |
| "This processor lacks instructions the game code needs" | The PC game needs a processor with SSE4.2: see [What you need](#what-you-need-1) |
| "This program must be called MHGU.exe" | Rename it back to `MHGU.exe` |
| "This PC's graphics has no Vulkan driver" | Install the latest driver from your graphics card's maker. The oldest graphics have none: see [What you need](#what-you-need-1) |
| "Windows ran out of memory" | Close other programs, or let Windows manage the page file |
| It asks for the game folder at every start | Windows doesn't let it write in its folder: move it out of Program Files |
| It closes at the start, or the window stays black | Update your graphics card's driver |
| The mouse doesn't turn the camera | Click the window first. Esc lets the mouse go |
| The **Upscaler** row says FSR 3.1 is in use | The upscaler you chose can't run on this PC, and the row's help says why. For XeSS-SR it is often the missing Microsoft Visual C++ Redistributable (x64) |
| It runs slowly | Lower **3D resolution** or turn on **Low-end mode**; still slow, **Toaster**. On a laptop with two graphics cards, check that **GPU** shows the dedicated one |

The log is in **F1**, **System**, **Your game**, **Log folder** (`log.txt`; if the game closed and you opened it again, that session's
is `log_prev.txt`): attach it to an [issue](../../issues) with your PC's processor and graphics card. Don't attach game files. You can also ask in the [Discord](https://discord.gg/sk5xEjEMwF).

## Legal

This project is not affiliated with, endorsed by or sponsored by the Great C or the Great N. Monster Hunter is a trademark of the Great C.
Switch is a trademark of the Great N.

This repository and its releases contain no game code, game data, ROMs or keys. Use it only with a copy of the game you own.
Requests for game files, keys or ready-made `libmhgugame.so` or `mhgugame.dll` files will be closed.

Rights holders: please open an issue to get in touch.

## Credits

Based on the open-source MHGURecomp project (MIT license) and the libraries listed in
[THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES). Their licenses, with the legal notice, are also in the app: gear button, **Credits & Licenses**, **Licenses**. On PC: **F1**, **Credits & Licenses**, **Licenses**, and the `licenses` folder beside `MHGU.exe`.

Contributed to development:

- tabarong
- Klark231
- Alfonso Matador
- popzol
- BlitzWOLF

Default hub server for playing with MHXX players: meoli.viewdns.net, by Klark231.

The iOS port: Moka Illustra ([mokaillustra](https://github.com/mokaillustra)), [mhgu-recomp-ios](https://github.com/mokaillustra/mhgu-recomp-ios), with KHORNE's authorization.

From the same author, recompiled the same way for Android and PC: [MH4U](https://github.com/khorne-hub/4u-native) (Monster
Hunter 4 Ultimate), [MH3U](https://github.com/khorne-hub/3u-native) (Monster Hunter 3 Ultimate) and
[MHXX + Generations](https://github.com/khorne-hub/xx-native) (Monster Hunter XX and Monster Hunter Generations).

The app's builder, which makes the game code on the phone, downloads Python ([python.org](https://www.python.org), PSF
License) and [Zig](https://ziglang.org) (MIT; with LLVM, Apache 2.0 with LLVM exceptions) the first time it runs; their
licenses are in the app's **Licenses** too.

## Official downloads

MHGU for Android is free, and so is its PC version. The only official downloads are the links khorne-hub gives, starting with
this repository's [Releases](https://github.com/khorne-hub/gu-native/releases). If you got it anywhere else, paid for it, or
your copy came with ads, it is not the official one. In the app, the GitHub button at the top of the settings menu, beside
**Save**, opens this page in your browser, and the Discord button beside it the community's [Discord](https://discord.gg/sk5xEjEMwF).

Every official APK is signed with the same key. Its certificate's SHA-256 fingerprint is:

```
D7:2F:6F:F1:55:E0:31:2C:9C:74:86:C5:30:64:60:38:E4:24:94:C0:AD:7C:D6:5F:4B:19:FF:5D:0F:32:B2:97
```

To check an APK: `apksigner verify --print-certs MHGU-<version>.apk` (Android SDK build-tools). A copy signed with another
key can't be installed over the official app either. From 0.1.9 the app checks it too: a copy signed with another key says
so once when it starts.

The app also tells you when a new version is out. At most once a day it asks GitHub for this repository's latest release
(nothing else is sent, not even the phone's model), and at the next start it tells you. It never downloads or installs
anything without you. Gear, **System**, **Check for updates** turns it off. From 1.2 the official app, and only it (signed
with this key), updates itself: the APK comes only from this repository's Releases, and before installing it checks the
APK's SHA-256 against the release's, its certificate (the fingerprint above), that it is this same app and that it is
newer. A copy signed with another key keeps the notice that opens the release page.

The PC version has no such signature: each release lists the SHA-256 of its zip. To check yours on Windows, open a terminal
in its folder and run `certutil -hashfile <file> SHA256`; the result must match the release's.

## License

From version 0.1.7 on, MHGU for Android and MHGU for PC are under the project's own [license](LICENSE): you can download the APK
and the PC zip from this page, install them on your devices, read the code and build it for yourself, but redistributing the app
or its code anywhere else, under any name, needs my written permission first (open an issue to ask). Versions 0.1.6 and earlier
stay under the MIT license they were published with, and the third-party parts keep their own licenses. FFmpeg, which plays the
game's videos, is under the GNU LGPL 2.1: each release from 0.1.7 on carries its source, and you may modify MHGU for your own use
and reverse engineer it to debug those changes.

## For developers

The runtime is built with `native/build_native.sh` (Android's `libmain.so`) and `native/build_windows.sh` (`MHGU.exe`), the app
with Gradle in `android/`, and each player's game library with `tools/build_game.py`.
