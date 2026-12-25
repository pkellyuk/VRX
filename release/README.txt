VRX 1.8.6.1 - Windows x64

Install with VRX-Setup-1.8.6.1.exe, or extract the complete portable ZIP and run
VRX.Desktop.exe. Keep the engine and model folders with the desktop application.
The .NET desktop runtime, native dependencies and depth model are included.
No Python, development checkout or separate .NET installation is required.

Requirements: Windows 10 2004 or later / Windows 11, a DirectX 12 GPU, a supported
VR headset and an installed active OpenXR runtime. Start SteamVR and your game
before attaching. SteamVR is the runtime tested for this release; set SteamVR as
the active OpenXR runtime in its settings. Hardware tested: RTX 3090 (+ RTX 3060
for depth) and PSVR2.

Steam games: if you start a normal Steam game while SteamVR is running, SteamVR
also shows it on its own flat screen ("Desktop Game Theatre") in front of VRX's.
In Steam, right-click the game > Properties > General and untick "Use Desktop Game
Theatre while SteamVR is active".

Languages: VRX shows English, French, German, Spanish, Italian, Portuguese,
Simplified Chinese, Japanese or Korean, following the Windows display language. To
choose another, open Expert > Language & themes > Language and restart VRX. Number
and date formats follow your Windows region. Vrex's chat bubbles are English for now.

VRX opens in Easy mode (the switch at the top): start your game and bring it to
the front, and VRX attaches after a short countdown, using the game's saved
settings or your base settings for a new game. Expert mode shows every setting in
sections you can open and close (Game & window, Screen, Around the screen, Room,
3D & depth, SteamVR & shortcuts, Profile, Session details). VRX remembers the
mode; if you used an earlier version it opens in Expert.

In Expert, choose the game and window, then Attach / Play. All setup stays on the desktop.
Settings save per executable under %LOCALAPPDATA%\VRX\profiles. Logs are under
%LOCALAPPDATA%\VRX\sessions. Stop VR or close the desktop app to end playback.
Uninstalling preserves those settings and logs; it removes only the compiled
shader cache under %LOCALAPPDATA%\VRX\shader-cache.

The screen stays in place by default. Equals (=) recenters it; F8 requests closing
the SteamVR menu. Keys are configurable and also reach the game. Screen size,
position, stereo strength and head-follow mode can be changed during playback.

Extra foreground depth passes are experimental and default on. Their benefit
varies and no clear improvement was seen in the initial Helldivers 2 test.
Neither option guarantees 60 fps. Disable extra foreground passes for comparisons.

"Smooth depth steps (sub-pixel warp)" (per game, default on, applies live) keeps
the fractional part of each eye's shift. Without it the whole scene has only
about 25 distinct depths, so smoothly receding surfaces such as grass, roads and
walls show ridges like a ploughed field. Turning it off restores the earlier warp,
which is very slightly sharper.

"Screen curve" (per game, default 0%, applies live) wraps the screen around you like
a curved television. A curved screen is drawn as a real cylinder for each eye, so its
outline, perspective and head-movement parallax are right; the top view in the
desktop app draws the shape. 100% is a wider wrap than any real screen.

"Ambilight - glow around the screen" (per game, default off, applies live) spreads the
colours at the edge of the picture softly into the darkness around the screen, rising
from a thin dark bezel and fading out, like the bias lighting behind a television. It
wraps round a curved screen. "Ambilight strength" sets its brightness.

"World colour" (per game, default black, applies live) colours the space around the
screen: presets or any #RRGGBB.

"Room - walls lit by the screen" (per game, applies live; a new install starts
with Room 20%, Glass walls 14%, Reflections 15% and Room light 15%) puts you in a
dark room whose walls, floor and ceiling are lit by the picture and the ambilight.
The slider sets how pale the walls are; 30-60% looks like a cinema. The world colour
becomes the room's house lights and the screen is kept level while the room is on.
It needs the fixed screen. Under it:
- "Glass walls" (0 solid .. 100 clear) turns the side walls, back wall and ceiling
  into glass in slim frames, looking out over a ground and horizon in the world
  colour. The wall with the screen and the floor stay solid.
- "Reflections" mirrors the screen, its glow and the room light in the glass and a
  polished floor, more strongly at a glancing angle.
- "Room light" is a soft panel in the ceiling above and behind you, with a "Light
  colour" from warm (2700 K) to daylight (6500 K), so the room stays visible when
  the picture is dark.
With Glass or Reflections above 0 the floor shows subtle 1 m tiles, so you can
count the screen's size in metres.

"Environment" (per game, applies live, needs the room and the fixed screen) dresses
the room. "Room" (default) is the plain room above. "Open air at night" stands the
screen in a field under the stars, with low hills on the horizon. "Lounge" is a home
theatre: an oak floor with a rug, panelled walls with lamps and downlights. "Cinema
with seats" puts you in a movie theatre - velvet curtains, black masking round the
screen, a patterned carpet with step lights and sconces - in one of its tiered rows of
seats. Its "Seat" (front row, middle, back row) sets how far away the screen is (4.6,
7.5 or 11.4 m) while the Distance slider rests; Width makes the screen bigger or
smaller in the same hall. Each is lit by the picture like the room; glass and
reflections are the room's own. Four themed rooms join them: "Dungeon" (stone,
chains and torches), "Hell" (basalt and lava), and two cinemas with the same seats -
"Cyberpunk neon cinema" and "Starship cinema" (with ports onto space). Room light
dims their flames, lava, neon and displays; at zero they switch off.

"Controllers" (off by default) lets you use your VR controllers. Press the
controller's Menu button to show or hide a VRX settings panel where you are looking;
point and pull the trigger to select, hold the title bar to move it, and use the
thumbstick to scroll. "Control screen" turns the controller into a mouse on the main
screen (trigger: left-click and drag, grip: right-click, right stick: scroll). The
panel can also open floating windows: a web browser (for guides while you play),
a keyboard you can tap or swipe across, and snapshots of the screen, saved in the
VRX images folder. "Arrange windows" lines them up. VR controller input needs the
headset's VR controller mode and VRX to have input focus.

"Room life & music" (Expert: Room section, and the controller panel's Room pages;
everything off by default, per game, applies live; needs the room and the fixed
screen) brings the room to life. "Listen to playback audio" hears Windows' default
playback output, including other apps playing on it, so the room can react to music; it
never opens a microphone, records or sends anything. Choose any of 12 wall and
ceiling music animations (layered with checkboxes, with a music-reactivity slider),
up to 24 animated creatures in eight kinds (sharks, fish, robots, jellyfish, mantas,
fireflies, turtles and drones), colourful 3D dust, moving disco spotlights and
traced shadows. Creatures react to your controller beams. "Vrex" adds a jetpack
robot companion that hovers beside chat in Quiet mode. Open chat from the VRX badge.

The floating keyboard has voice input, using Windows speech recognition on this PC
(it needs a Windows speech recognition language installed, ideally your display
language) and the microphone you choose. The floating panels have nine themes and a
background transparency setting.

"Help with this content" (films, shows, games or anything else on the screen; floating
browser, optional) sends one picture of the current
VRX screen and a question to the service you choose - Google AI Mode (default), Google
Lens, Microsoft Copilot or Google Gemini - and shows the answer in the browser.
Nothing is shared until you allow it for that service, and you can stop sharing at
any time. That service's own sign-in, consent, limits and privacy terms apply.

Options still being tried out are in the Experimental section (Expert mode): extra
foreground depth passes, keeping thin parts upright, sharpening depth edges with the
picture, filling behind objects from a background layer, showing the depth map
instead of the game, and fusing with Depth Anything V2.

"Apply to all" copies the settings shown to every game already set up, after an
OK/Cancel warning. Each game keeps its own path and window.

"Auto-attach to the game in front" (Expert: Game & window section; always on in
Easy; off by default in Expert, for all games) counts down - 5 seconds unless you change it (3 to 30) - and then attaches
to the game in front, just as if you had picked it and pressed Attach / Play. A
window counts when it fills its screen (full screen or borderless), or when it is
a game you have set up before (web browsers only count full screen). Steam,
SteamVR, Windows itself and VRX never count. A small banner at the top of the
game's screen shows the countdown without taking the focus; switch to another
window to cancel. After you stop VR, or if attaching fails, VRX leaves that window
alone until you switch away from it and back.

"Choose..." (on the game card, in Easy and Expert) shows every window VRX can play as a
tile with a live picture, most recent first, plus a tile for each display. Click one to
play it straight away. A display ("Whole screen") plays everything shown on it, such as
your desktop or a video player, until you press Stop VR; all displays share one set of
settings.

"Show the desktop when you leave the game" (per game, SteamVR & shortcuts section, on by
default, applies at Attach / Play): while the game is not the window in front - after
Ctrl+Esc, the Windows key or Alt+Tab - VR shows the display it is on, and the game card
says "Desktop". Back in the game, VR shows the game again. If the game closes, VR carries
on with the desktop until you press Stop VR; with the setting off, closing the game ends
the session as before.

"Make base settings" saves the settings shown as the starting point for games you
have not set up yet; games already set up keep their own. "Reset this profile"
returns a game to those base settings, or to VRX's defaults if none are saved.

"Game frame timing" (per game, applies live) chooses which game frame is shown
with the depth. "Latest frame" (default) is smooth and immediate, but the depth
lags slightly behind moving things. "Delayed to depth" holds the game image back
by the measured depth delay so the two line up, while motion stays at the capture
rate; the delay is roughly the depth delay. "Matched to depth" (previously "match
game frames to depth") shows each depth estimate with the exact frame it came
from: the best alignment, but the game updates only at the depth rate. Games set
up with the earlier frame matching open as "Matched to depth".

Depth is estimated by ZipDepth by default: about 6x less GPU time than Depth
Anything V2 Small, so depth keeps closer to the game. Untick "Fast depth model
- ZipDepth" (per game, applies live) to use Depth Anything V2 instead.
"Depth GPU" (per game, applies at Attach / Play) can run the depth model on
another graphics card so it no longer competes with the game. Cards are chosen by
name; if the chosen card is missing, the game's GPU is used. Foreground crop
passes still run on the game's GPU.

A still picture keeps its depth: on Windows 11 24H2 and later, while less than 0.5% of
the picture has changed since the last depth estimate (a blinking text cursor, the mouse,
a clock), VRX keeps that depth instead of estimating again, so a still desktop does not
twitch. Scrolling, video and games get new depth for every frame as before.

"Steady depth - motion vectors" (per game, default on, applies live) reduces
depth shimmer: each new depth estimate is blended with the previous one, moved to
where things are now by the graphics card's hardware motion estimator (its video
engine), only where that motion is verified. "Fuse with Depth Anything V2" (per
game, default off, applies live, needs the fast depth model) runs Depth Anything
V2 alongside ZipDepth for more detailed layering, moved to the current frame the
same way; it is best with another GPU chosen as the depth GPU and is limited to
10 passes per second on one GPU. Both add CPU work to each depth pass; the session
log reports it. GPUs without a hardware motion estimator play without them.
No game injection. The controllers' settings panel and floating windows are optional.
SteamVR dashboard dismissal is best-effort. Other games/headsets need validation.

The installer is not code-signed and Windows may display an unknown-publisher
warning. Download only from the project's GitHub release and compare SHA256SUMS.txt
if verifying the download. Do not disable Windows security features.

If VRX reports that onnxruntime.dll or DirectML.dll is missing from the engine
folder, or is too old, the file has been removed or replaced (often by an antivirus
quarantine). On Steam use Properties - Installed Files - Verify integrity of game
files; otherwise reinstall. VRX always uses its own copies from the engine folder,
never the older ones Windows keeps in System32.

VRX itself is free software under the GNU General Public License v3.0: see
LICENSE. Source: https://github.com/pkellyuk/VRX
The exact source revision for this build is recorded in BUILD.txt.
Third-party components keep their own licenses; notices and license texts are in
THIRD-PARTY-NOTICES.txt and the licenses folder.
The first Ubuntu start downloads and verifies the Windows QEMU runtime, then
downloads the Ubuntu image. You can follow both steps in the Ubuntu setup
panel. The matching QEMU source is available from the VRX release listed in
THIRD-PARTY-NOTICES.txt.
Project: https://github.com/pkellyuk/VRX
