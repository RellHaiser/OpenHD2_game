// 1.12-improved: the options of the fixes that change how the game plays.
//
// The fixes of crashes, hangs and the network's trust need no option: what original clients and servers send is
// checked, not changed. The fixes of simulation bugs whose results other machines in a multiplayer game also compute
// (vehicles, dogs, aircraft, AI targeting) make a fixed machine disagree with an original one, so they have an option:
// on, unless the player or the server's admin turns them off, in HD2_Improved.ini next to the executable (the 64-bit and
// other portable builds: in settings.ini, the port's one settings file, ls3d::platform::SettingsPath; the dedicated
// server keeps to its HD2_Improved.ini):
//
//   [Fixes]
//   Simulation=0      ; without the simulation fixes, the original's behaviour (default 1: with them)
//
// Every machine of a multiplayer game must have the same: the host's counts, and goes to the clients with this build
// (game/host_options.h).
//
// The graphics improvements change only what this machine shows, so any machine can turn them on:
//
//   [Graphics]
//   VehicleLighting=1 ; vehicles darken in shade as soldiers do (default 0: always fully lit)
//   SoldierLighting=1 ; a soldier's shade measured more often and at three heights, so it fades in
//                     ; and out (default 0: the original's one point every 0.25 - 1.4 s)
//   SeatedShadows=1   ; soldiers in a vehicle's seats keep their shadow (default 0: only gunners at a
//                     ; posed seat weapon do; those in hidden seats, inside a tank, never have one), while
//                     ; the engine draws the sun's shadows from its map (LS3DF.ini SunShadows): the projected
//                     ; shadows darken twice where a soldier's lies on the vehicle's
//   MovingBelts=0     ; the belts and strips of mounted machine guns, and those in the drums of carried ones, look as the
//                     ; original's: fixed, whatever is left in the gun (default 1: they move and run out, when the
//                     ; gun's model is made for it: docs/Ammunition_Belts_Plan.md)
//   HorPlus=0         ; on a screen wider than 4:3 the view keeps the width as the original's does, so a wide screen
//                     ; loses the top and bottom (default 1: it keeps 4:3's height and widens at the sides)
//   MenuBars=1        ; on a screen wider than 4:3 the menus keep their 4:3 shape, in the middle with black bars at
//                     ; the sides (default 0: stretched to the screen's width)
//   HudShape=0        ; on a screen wider than 4:3 the in-game HUD is stretched to the screen's width as the original's
//                     ; is (default 1: it keeps its 4:3 shape: round scopes and compass, the panels at the screen's
//                     ; edges, the rest in the middle). From the next mission on
//   HudSize=85        ; with HudShape, or on a 4:3 or narrower screen, the size of the HUD's panels and their texts in
//                     ; per cent, 70 - 125 (default 100). The crosshair, the scopes, the maps and the information
//                     ; pages keep theirs
//   CutsceneFill=1    ; on a screen wider than 16:9 the cutscenes fill its width, less of their top and bottom shown
//                     ; (up to 2.4:1; wider, bars at the sides for the rest) (default 0: 16:9, bars at the sides)
//   FieldOfView=100   ; the player's view wider or narrower: the angle, 60 - 120 degrees across a 4:3 screen, that
//                     ; the normal 80 degree view becomes; every angle of the view is scaled alike (the sights,
//                     ; scopes and binoculars too, so their zoom against the view stays), and HorPlus widens the
//                     ; result for a wider screen (default 80: the original's)
//   WeaponFieldOfView=90 ; the same for the hands and the weapon in front of the view (default 80)
//   OriginalSightsFov=1  ; with FieldOfView, the sights, scopes and binoculars keep the original's angles, so they
//                        ; zoom more or less against the wider or narrower view (default 0)
//   SightsTilt=1         ; through iron sights the weapon is tilted a little (3 degrees), the muzzle up, about the tip
//                        ; of its front sight: the rear sight and the receiver drop out of the way, the tip stays
//                        ; where the shots go (default 0: the original's aligned sights)
//   FrameLimit=144       ; the most frames a second, 40 - 240 (default 100: the original's)
//
// The sound options change only what this machine plays, not what the AI hears:
//
//   [Sound]
//   WallMuffling=1       ; sounds behind walls and closed doors are quieter and duller (default 0: the original, which
//                        ; only lowers gunshots and some scripted sounds between the outside and a room). Needs LS3DF's
//                        ; OpenAL sound (LS3DF.ini [Sound] OpenAL; the portable builds always play through it)
//   RoomReverb=1         ; rooms the mission sets no reverb for get one by their size and materials (default 0); 2: all
//                        ; rooms, in place of the mission's. Needs OpenAL sound too
//
// The mouse options change only how this machine's view turns:
//
//   [Mouse]
//   FullTurns=1          ; a fast turn is applied whole (default 0: the original cuts the view's turn at 54 degrees a
//                        ; frame, which a hitch or a low frame rate reaches)
//   SensitivityPercent=N ; the view turns N % as far per count as the menu's slider sets (default 100; 1 - 1000):
//                        ; below the slider's slowest, and finer than its steps
//   ZoomMatched=1        ; through the iron sights, a scope and the binoculars the view moves across the screen as fast
//                        ; as without (default 0: the original's fixed thirds and sixths, whatever the zoom)
//
// The game options change how single player and co-op play, and but for the compass and climbing onto vehicles
// nothing in the other multiplayer games. The host's CoopKnifeTakedown, CarryBodies and CoopDisguise (in co-op) and
// Compass and ClimbVehicles (in every multiplayer game)
// count for every player with this build (set on the create server screen; the dedicated server: its HD2_Improved.ini, or
// the console's commands before it):
//
//   [Game]
//   KnifeTakedown=1      ; the default: the knife's stab in the back goes by where the two stand, behind an enemy on its
//                        ; feet, near and turned to it, nothing between them. On the fire key, else an ordinary stab,
//                        ; and alone on the second fire key; the knife need not be raised first. 0: the original's ray
//                        ; along the aim, which looking down misses with
//   TakedownCue=0        ; with it, no "Silent Kill" under the crosshair while it would work (default 1: shown)
//   CoopKnifeTakedown=1  ; the same in the co-op games this machine hosts (default: as KnifeTakedown)
//   CarryBodies=1        ; co-op: dead enemies' bodies can be picked up and put down as in single player (default 0: as in
//                        ; the original, only there)
//   CoopDisguise=1       ; co-op: uniforms can be swapped with a tied enemy and disguise their wearer as in single player
//                        ; (default 0: as in the original, only there)
//   Compass=1            ; multiplayer: a soldier who carries the compass sees it, in co-op with its radar and its marks of
//                        ; sounds, in the other games the needle alone (default 0: as in the original, single player only)
//   ClimbVehicles=0      ; in single player and every multiplayer game a player's soldier cannot climb onto vehicles, as
//                        ; in 1.12 (default 1: he can, as before a patch of the original took it out)
//   Headlights=0         ; this machine's: the key for a vehicle's headlights does nothing (default 1: the driver switches
//                        ; them, as everybody in the game sees; the original has them and never lights them). In the
//                        ; 1.12-compatible build in single player only
//   FireModes=0          ; this machine's: the key for the weapon's fire mode does nothing, and weapons fire as in the original
//                        ; (default 1: it goes through the modes that items.toml gives a weapon, as automatic and single)
//   CheckTables=0        ; the multiplayer games this machine hosts let players in whose tables (items, materials, tyres,
//                        ; rules) are not the server's: a mod's, or without the server's mod (default 1: they are
//                        ; refused, and told which differ). Not in the 1.12-compatible build, where nobody is refused
//   ModDownloads=1       ; the games this machine hosts give their mods to players who do not have them (default 0: they
//                        ; are only told which they lack). server_mods.h; not in the 1.12-compatible build
//   DownloadPort=31600   ; the TCP port for both (default: the game's port + 4; 0: none, and nobody is told)
//   DownloadSpeed=500    ; the most KB a second that all downloads together take (default 0: no limit)
//   SkipIntro=1          ; this machine's: the game starts in the main menu, without the three logos and the intro film
//                        ; (default 0: played; the menu's FILMS has the intro either way)
//   UpdateCheck=0        ; this machine's, not in the 32-bit build: the game does not ask the Internet for a newer version
//                        ; when it starts (default 1: it does, game/update_check.h)
#pragma once

namespace improved {

// This machine's simulation fixes (read once, on first use). Whether the game that runs has them:
// host_options::SimulationFixes.
bool SimulationFixes();
// (Port) The options below are read again on their next use (the in-game Options menu calls it after writing them);
// SimulationFixes keeps the value it was first read with.
void Reload();

// The [Graphics] options (read on first use, and again after Reload).
bool VehicleLighting();
bool SoldierLighting();
bool SeatedShadows();   // (and only while the engine draws the sun's shadows: asked each time)
bool HorPlus();
// The angle to give the view's camera of `aspect` (width / height) for `fov`: scaled by FieldOfView, then with
// HorPlus widened for the view a 4:3 one has. Without them, or at 4:3 and narrower without FieldOfView, `fov`.
float ViewFov(float fov, float aspect);
// The same for the hands and the weapon (WeaponFieldOfView).
float WeaponViewFov(float fov, float aspect);
// The angle to ask the view for an item's sights, scope or binoculars: `fov`, or with OriginalSightsFov the angle
// that FieldOfView's scaling makes `fov` again.
float SightsFov(float fov);
// Weapons are tilted out of the way through their iron sights (SightsTilt).
bool SightsTilt();
// Machine guns' belts and strips move with the shots and run out (MovingBelts; game/weapon_belt.h, weapon_strip.h, drum_belt.h).
bool MovingBelts();
// This machine's KnifeTakedown for single player, and for the co-op games it hosts (whether takedowns are on in the game
// that runs: knife_takedown::IsOn), and the word under the crosshair.
bool KnifeTakedown();
bool CoopKnifeTakedown();
bool TakedownCue();
// This machine's CarryBodies (whether bodies can be carried in the game that runs: carry_bodies::IsOn).
bool CarryBodies();
// This machine's CoopDisguise (whether uniforms disguise in the co-op game that runs: coop_disguise::IsOn).
bool CoopDisguise();
// This machine's Compass (whether network games show it: net_compass::IsOn).
bool Compass();
// This machine's ClimbVehicles (whether the game that runs has it: host_options::CLIMB_VEHICLES).
bool ClimbVehicles();
// Whether this machine's player can switch a vehicle's headlights (C_Car::SwitchHeadlights).
bool Headlights();
// Whether this machine's player can choose how a weapon fires (game/fire_modes.h).
bool FireModes();
// This machine's CheckTables (for the games it hosts: host_options::CHECK_TABLES).
bool CheckTables();
// This machine's ModDownloads (host_options::GIVE_MODS), DownloadPort (-1: by the game's port) and DownloadSpeed, for the
// games it hosts (server_mods.h). The last two asked when one begins: not cached.
bool ModDownloads();
int DownloadPort();
constexpr int DOWNLOAD_SPEED_MOST = 1000000;
int DownloadSpeed();
// The game starts in the main menu, without the logos and the intro (SkipIntro). Asked once, at the start: not cached.
bool SkipIntro();
// The game looks for a newer version when it starts (UpdateCheck). Asked once, at the start: not cached.
bool UpdateCheck();
bool MenuBars();
// The most frames a second (FrameLimit).
int FrameLimit();
// (Asked once for each interface, hud_shape::Begin: its frames, texts and cursor must agree on it.)
bool HudShape();
// The HUD's panels' size in per cent (HudSize), asked with it: used with HudShape, and at 4:3 or narrower.
int HudSize();
bool CutsceneFill();
// The menus' part of the screen, in pixels. The menu state sets it while it runs (with the screen's size; false: the
// whole screen again): with MenuBars on a screen wider than 4:3, a 4:3 band in the middle as tall as the screen.
// MenuLeft is its left edge (0 for the whole screen), MenuWidth its width (`screenWidth` for the whole screen). The
// texts do not read it: they take their part from their scene (BandLeft).
void SetMenuScreen(bool on, int screenWidth = 0, int screenHeight = 0);
// The width of the menus' band on a screen of that size (with MenuBars on a screen wider than 4:3; else `screenWidth`).
int MenuBandWidth(int screenWidth, int screenHeight);
// The left edge of a part `width` wide in the middle of a screen `screenWidth` wide: 0 for the whole screen. A text box
// in a menu's or the loading screen's scene keeps that scene's width (C_TextBox::AttachTo) and is placed by it.
inline int BandLeft(int width, int screenWidth)
{
    return width > 0 && width < screenWidth ? (screenWidth - width) / 2 : 0;
}
namespace menu_screen {
inline int g_left = 0;
inline int g_width = 0;     // (0: the whole screen)
} // namespace menu_screen
inline int MenuLeft()
{
    return menu_screen::g_left;
}
inline int MenuWidth(int screenWidth)
{
    return menu_screen::g_width ? menu_screen::g_width : screenWidth;
}

// The [Mouse] options (read on first use, and again after Reload).
bool MouseFullTurns();
float MouseSensitivity();   // SensitivityPercent / 100, within 0.01 - 10
bool MouseZoomMatched();
// (Port) Whether sounds behind walls are muffled (WallMuffling; game/sound_blocking.h: if the engine can).
bool WallMuffling();
// (Port) Which rooms get a measured reverb (RoomReverb: 0 - 2, room_reverb::E_Mode).
int RoomReverb();

}  // namespace improved
