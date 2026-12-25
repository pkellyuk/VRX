#pragma once

// THE LUXURY THEATRE (XLUXURY.md): a private cinema modelled as real geometry - arched walnut
// bays with red damask, a groined vault painted as a night sky, a carved proscenium with
// swags, opal globes on chains, and curved rows of leather recliners on carpeted terraces.
//
// The other environments dress a convex box with surface detail; this one is a mesh, so
// everything in it has true depth in the headset. This header is the CPU's part and knows
// nothing of D3D: the layout, the mesh, its baked light and its textures. room_luxury_gpu.h
// draws it.
//
// LIGHT. Per vertex, traced once when the hall is built (BakeLight) and scaled live:
//   lamp    what the globes and the cove lights give (with two bounces), for lamps at 1;
//   left,   what each half of a white screen gives directly (with soft shadows);
//   right
//   bounce  what a white screen gives after two bounces, coloured by what it bounced off;
//   open    how much of the hemisphere is open (the house light, and dimmed reflections).
//
// Coordinates are the room's: the screen's centre is the origin, x right, y up, z towards
// the viewer. room.h comes first.

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <thread>
#include <unordered_map>
#include <vector>
#include <xmmintrin.h>

namespace lux
{
static const float kPi = 3.14159265358979f;

// (std::fmin and fmax are calls to the CRT; the ray tracer makes billions.)
inline float Min(float a, float b) { return a < b ? a : b; }
inline float Max(float a, float b) { return a > b ? a : b; }
// v held to 0..top. By value: MSVC 14.52 mixes up the references of std::min(std::max(v, 0), top)
// in a lambda inlined several times in one expression, and reads through the wrong one (1.8.6's
// crash in the Xeno cinema).
inline int Within(int v, int top) { return v < 0 ? 0 : v > top ? top : v; }

struct V3
{
    float x = 0, y = 0, z = 0;
    V3() = default;
    V3(float a, float b, float c) : x(a), y(b), z(c) {}
    V3 operator+(const V3& o) const { return { x + o.x, y + o.y, z + o.z }; }
    V3 operator-(const V3& o) const { return { x - o.x, y - o.y, z - o.z }; }
    V3 operator*(float s) const { return { x * s, y * s, z * s }; }
    V3 operator*(const V3& o) const { return { x * o.x, y * o.y, z * o.z }; }
    V3& operator+=(const V3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};
inline float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(const V3& a, const V3& b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline float Len(const V3& a) { return std::sqrt(Dot(a, a)); }
inline V3 Norm(const V3& a) { const float l = Len(a); return l > 1e-12f ? a * (1.0f / l) : V3(0, 1, 0); }
inline float Sat(float v) { return Min(Max(v, 0.0f), 1.0f); }
inline float Mix(float a, float b, float t) { return a + (b - a) * t; }
inline V3 Mix(const V3& a, const V3& b, float t) { return a + (b - a) * t; }
inline float Smooth(float a, float b, float v) { const float t = Sat((v - a) / (b - a)); return t * t * (3.0f - 2.0f * t); }
inline float Frac(float v) { return v - std::floor(v); }
inline uint32_t Hash(uint32_t a, uint32_t b = 0, uint32_t c = 0)
{
    uint32_t h = a * 0x8da6b343u ^ b * 0xd8163841u ^ c * 0xcb1ab31fu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return h;
}
inline float Hash01(uint32_t a, uint32_t b = 0, uint32_t c = 0) { return (float)(Hash(a, b, c) >> 8) * (1.0f / 16777216.0f); }

// What each of ParallelFor's threads does first (the engine lowers their priority).
inline void (*&ThreadStart())() { static void (*start)() = nullptr; return start; }

// How much of the hall being built is done, 0 to 1, for the panel that asks to wait. A guess
// from how long each part usually takes.
// How many threads ParallelFor takes (0: most of them). Set by the thread that builds; a hall
// built ahead of need takes a couple, and keeps off the panel (Tell).
inline int& Workers() { static thread_local int n = 0; return n; }

inline std::atomic<float>& Progress() { static std::atomic<float> done{ 0.0f }; return done; }
inline std::atomic<bool>& Quiet() { static std::atomic<bool> quiet{ false }; return quiet; }
inline void Tell(float done) { if (!Quiet()) Progress() = done; }
inline void Report(float from, float to, int i, int n) { if ((i & 1023) == 0) Tell(from + (to - from) * (float)i / (float)n); }

template <typename Body>
inline void ParallelFor(int count, int chunk, Body body, const std::atomic<bool>* cancel = nullptr)
{
    std::atomic<int> next{ 0 };
    // Some cores are left for the game and the frame loop, which run while a hall is built.
    const int threads = Workers() > 0 ? Workers() : std::max(1, (int)std::thread::hardware_concurrency() * 3 / 4);
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; t++)
        pool.emplace_back([&]()
        {
            if (ThreadStart()) ThreadStart()();
            for (int at = next.fetch_add(chunk); at < count; at = next.fetch_add(chunk))
            {
                if (cancel && cancel->load()) return;
                for (int i = at; i < std::min(count, at + chunk); i++) body(i);
            }
        });
    for (std::thread& t : pool) t.join();
}

// ------------------------------------------------------------------- materials
enum Material : uint8_t
{
    Wood = 0, Carved = 1, Damask = 2, Carpet = 3, Leather = 4, Sky = 5, Brass = 6, Globe = 7,
    Curtain = 8, Black = 9, Slate = 10, Gold = 11, Screen = 12, Cove = 13, StepLight = 14, Steel = 15,
    // Hell's own (room_hell.h).
    Rock = 16, Stone = 17, Lava = 18, LavaFall = 19, Bone = 20, Banner = 21, Iron = 22, Coal = 23, Rune = 24, Sigil = 25, Trophy = 26, Ember = 27,
    Gargoyles = 28, Plate = 29, Book = 30, Lantern = 31,
    // The Future Room's (room_next.h).
    Hull = 32, Chrome = 33, Gunmetal = 34, Pearl = 35, Web = 36, Neon = 37, Amber = 38, Circuit = 39,
    Pane = 40, Holo = 41, HoloCity = 42, HoloRing = 56,         // only light: InLight
    Heaven = 43, City = 44, Isle = 45, Falls = 46, Craft = 47,  // outside: Outdoors
    Blossom = 48, Leaf = 49, Bark = 50, Popcorn = 51, Shade = 52, Warmth = 53, Pad = 54,
    // Heaven's (room_heaven.h), the barn's (room_barn.h).
    Marble = 57, Gilt = 58, Relief = 59, Statue = 60,
    Timber = 61, Hay = 62, Straw = 63, Cloth = 64, Plaid = 65, Knit = 66, Cushioned = 67, Rug = 68, Bulb = 69, Candle = 70, Clay = 71, Lavender = 72,
    Meadow = 73, Grove = 74, Rolls = 75, Grass = 76,            // outside, too
    // The moonbase's (room_moon.h), the dungeon's (room_dungeon.h).
    Suit = 77, Visor = 78, Decal = 79, Grate = 80, Moonscape = 81, Monitor = 82, Copper = 83, Case = 84, Piping = 85,
    Fur = 86, Lattice = 87, Shaft = 88,                         // Shaft: only light
    // The neon cinema's (room_neon.h).
    NeonRed = 89, NeonGreen = 90, Slat = 91, Bamboo = 92, BambooLeaf = 93, Paper = 94, Halo = 95,        // Halo: only light
    // The xeno cinema's (room_xeno.h).
    XenoWall = 96, XenoBone = 97, XenoHose = 98, XenoEmber = 99, XenoFlesh = 100, XenoVoid = 101, XenoGlass = 102, XenoWeb = 103,      // XenoGlass: only light
    // The waifu cinema's (room_waifu.h).
    SakuraPink = 104, SakuraViolet = 105, SakuraCove = 106, SakuraPetal = 107, SakuraPaper = 108, Shoji = 109, FigSkin = 110, FigHair = 111, FigCloth = 112, FigSash = 113,
    NightPanel = 114, ScrollArt = 115, Lacquer = 116, PinkHide = 117, Emblem = 118, SakuraShelf = 119, ShowGlass = 120,      // ShowGlass: only light
    // The salons' (room_salon.h): a paint of the room's own (its number is the seed), a picture (its layer is), and glass - only light.
    Painted = 121, Art = 122, SalonGlass = 123,
    MaterialCount = 124
};
// Mean albedos, for the bounce (the shader's textures average to about these).
static const float kAlbedo[MaterialCount][3] = {
    { .38f, .157f, .043f }, { .38f, .157f, .043f }, { .30f, .022f, .026f }, { .160f, .108f, .058f }, { .61f, .030f, .028f },
    { .15f, .22f, .46f }, { .55f, .38f, .16f }, { .80f, .78f, .72f }, { .34f, .012f, .018f }, { .006f, .006f, .006f },
    { .045f, .060f, .080f }, { .58f, .38f, .13f }, { 0, 0, 0 }, { .2f, .3f, .6f }, { .5f, .3f, .1f }, { .45f, .45f, .47f },
    { .20f, .085f, .055f }, { .165f, .110f, .085f }, { .10f, .04f, .02f }, { .10f, .04f, .02f }, { .50f, .38f, .26f }, { .30f, .015f, .012f }, { .10f, .08f, .07f }, { .06f, .03f, .02f },
    { .13f, .08f, .06f }, { .13f, .09f, .07f }, { .30f, .20f, .12f }, { .5f, .2f, .05f }, { .10f, .085f, .080f }, { .22f, .14f, .08f }, { .14f, .06f, .04f }, { .5f, .3f, .1f },
    { .26f, .25f, .29f }, { .55f, .54f, .57f }, { .15f, .15f, .17f }, { .56f, .54f, .59f }, { .10f, .10f, .11f }, { .1f, .3f, .4f }, { .4f, .2f, .1f }, { .02f, .02f, .03f },
    { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 },
    { .85f, .34f, .50f }, { .07f, .15f, .04f }, { .08f, .05f, .04f }, { .70f, .58f, .35f }, { .6f, .4f, .2f }, { .5f, .4f, .3f }, { .02f, .03f, .04f }, { 0, 0, 0 }, { 0, 0, 0 },
    { .74f, .69f, .64f }, { .62f, .42f, .17f }, { .74f, .69f, .64f }, { .80f, .77f, .74f },
    { .26f, .145f, .072f }, { .50f, .34f, .13f }, { .66f, .47f, .19f }, { .66f, .56f, .45f }, { .17f, .13f, .14f }, { .50f, .36f, .24f }, { .55f, .43f, .31f }, { .23f, .09f, .065f }, { .6f, .4f, .2f }, { .6f, .45f, .28f }, { .30f, .125f, .065f }, { .20f, .09f, .36f },
    { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 },
    { .66f, .64f, .60f }, { .30f, .17f, .06f }, { .08f, .08f, .08f }, { .08f, .08f, .08f }, { 1, 1, 1 }, { .02f, .02f, .03f }, { .40f, .19f, .10f }, { .055f, .058f, .066f }, { .55f, .15f, .02f },
    { .36f, .27f, .19f }, { .03f, .05f, .08f }, { 0, 0, 0 },
    { .10f, .02f, .02f }, { .02f, .10f, .04f }, { .040f, .030f, .028f }, { .18f, .26f, .06f }, { .11f, .16f, .03f }, { .40f, .32f, .22f }, { 0, 0, 0 },
    { .060f, .048f, .038f }, { .19f, .145f, .10f }, { .060f, .048f, .038f }, { .30f, .20f, .10f }, { .42f, .24f, .16f }, { .05f, .05f, .05f }, { 0, 0, 0 }, { .055f, .046f, .040f },
    { .10f, .02f, .05f }, { .05f, .02f, .10f }, { .10f, .04f, .03f }, { .80f, .36f, .48f }, { .45f, .38f, .30f }, { .40f, .30f, .38f }, { .72f, .50f, .42f }, { .30f, .26f, .30f }, { .30f, .12f, .20f }, { .22f, .09f, .10f },
    { .016f, .012f, .030f }, { .40f, .22f, .24f }, { .05f, .02f, .03f }, { .50f, .10f, .24f }, { .62f, .16f, .30f }, { .10f, .07f, .09f }, { 0, 0, 0 },
    { .10f, .08f, .07f }, { .30f, .24f, .18f }, { 0, 0, 0 } };
// The same for Hell, whose hall gives some of the theatre's materials another look.
enum Theme { ThemeLuxury = 0, ThemeHell = 1, ThemeNext = 2, ThemeHeaven = 3, ThemeBarn = 4, ThemeMoon = 5, ThemeDungeon = 6, ThemeNeon = 7, ThemeXeno = 8, ThemeWaifu = 9, ThemeDeco = 10, ThemeGothic = 11, ThemeTemplar = 12, ThemePatriot = 13, ThemeLunar = 14, ThemeSamurai = 15, ThemeCrystal = 16, ThemeStudio = 17, ThemeLounge = 18, ThemeStarship = 19, Themes = 20 };
inline int ThemeOf(int env) { return env == kRoomEnvStarship ? ThemeStarship : env == kRoomEnvLounge ? ThemeLounge : env == kRoomEnvHell ? ThemeHell : env == kRoomEnvFuture ? ThemeNext : env == kRoomEnvHeaven ? ThemeHeaven : env == kRoomEnvOpenAir ? ThemeBarn : env == kRoomEnvMoon ? ThemeMoon : env == kRoomEnvDungeon ? ThemeDungeon : env == kRoomEnvCyberpunk ? ThemeNeon : env == kRoomEnvXeno ? ThemeXeno : env >= kRoomEnvWaifu && env <= kRoomEnvStudio ? ThemeWaifu + (env - kRoomEnvWaifu) : ThemeLuxury; }
inline bool Skylit(int theme) { return theme >= ThemeNext; }        // a sky outside, and lights of its own colours
// What a hall has outside: the sky's colours by direction (its shader is given the same, AirHlsl), and its sun.
struct Air
{
    V3 zenith, horizon; float fall;                 // overhead, low down, and how fast one turns into the other
    V3 glow; float strong, tight;                   // round the sun
    V3 below;
    float az, el; V3 light; float sun, soft;        // the sun: where, its colour, its power in the bake and its edge
    float sky;                                      // the sky's power in the bake
    V3 warm, second, inlay; float hot;              // the lamps' colour, that of those with a negative power, the lines in the treads, the steps' edges
};
inline const Air& AirOf(int theme)
{
    static const Air air[Themes - ThemeNext] = {
        { { 0.036f, 0.042f, 0.190f }, { 0.300f, 0.165f, 0.430f }, 3.3f, { 1.0f, 0.36f, 0.11f }, 1.10f, 5.0f, { 0.23f, 0.17f, 0.36f }, 0.80f, 0.085f, { 1.0f, 0.42f, 0.17f }, 0.040f, 0.05f, 0.036f,
          { 1.0f, 0.60f, 0.28f }, { 0.08f, 0.52f, 1.0f }, { 0.044f, 0.286f, 0.55f }, 0.7f },
        { { 0.045f, 0.165f, 0.640f }, { 0.500f, 0.570f, 0.920f }, 2.3f, { 1.0f, 0.70f, 0.42f }, 0.75f, 4.5f, { 0.74f, 0.66f, 0.82f }, 1.12f, 0.205f, { 1.0f, 0.80f, 0.55f }, 0.120f, 0.03f, 0.042f,
          { 1.0f, 0.74f, 0.42f }, { 1.0f, 0.74f, 0.42f }, { 0, 0, 0 }, 1.6f },
        { { 0.090f, 0.070f, 0.270f }, { 0.640f, 0.185f, 0.200f }, 3.0f, { 1.0f, 0.36f, 0.05f }, 1.60f, 7.0f, { 0.060f, 0.040f, 0.022f }, 1.02f, 0.062f, { 1.0f, 0.38f, 0.10f }, 0.110f, 0.04f, 0.034f,
          { 1.0f, 0.55f, 0.21f }, { 1.0f, 0.55f, 0.21f }, { 0, 0, 0 }, 0.25f },
        // The moonbase: a black sky over a bright plain. The dungeon: a winter's night.
        { { 0.0004f, 0.0005f, 0.0008f }, { 0.0006f, 0.0007f, 0.0010f }, 3.0f, { 1.0f, 0.60f, 0.25f }, 0.01f, 9.0f, { 0.24f, 0.235f, 0.225f }, 1.24f, 0.27f, { 1.0f, 0.93f, 0.84f }, 0.30f, 0.012f, 0.050f,
          { 1.0f, 0.68f, 0.40f }, { 0.36f, 0.76f, 1.0f }, { 0, 0, 0 }, 2.4f },
        { { 0.030f, 0.062f, 0.140f }, { 0.070f, 0.125f, 0.240f }, 2.0f, { 0.45f, 0.70f, 1.0f }, 0.8f, 6.0f, { 0.020f, 0.035f, 0.070f }, 1.15f, 0.62f, { 0.42f, 0.66f, 1.0f }, 0.075f, 0.03f, 0.10f,
          { 1.0f, 0.50f, 0.17f }, { 1.0f, 0.50f, 0.17f }, { 0, 0, 0 }, 0.0f },
        // The neon cinema: starlight on clouds, to the right.
        { { 0.0012f, 0.0026f, 0.0090f }, { 0.0045f, 0.0110f, 0.0330f }, 2.6f, { 0.30f, 0.55f, 1.0f }, 0.10f, 26.0f, { 0.018f, 0.032f, 0.070f }, -1.02f, 0.36f, { 0.45f, 0.68f, 1.0f }, 0.030f, 0.03f, 0.055f,
          { 1.0f, 0.56f, 0.22f }, { 0.035f, 1.0f, 0.20f }, { 0, 0, 0 }, 1.5f },
        // The xeno cinema: no sky at all. Embers, and pale light from the roof.
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f,
          { 1.0f, 0.60f, 0.26f }, { 0.90f, 0.94f, 1.0f }, { 0, 0, 0 }, 0.55f },
        // The waifu cinema: no sky; lanterns, and pink light.
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f,
          { 1.0f, 0.60f, 0.28f }, { 1.0f, 0.085f, 0.40f }, { 0, 0, 0 }, 2.2f },
        // The salons: lamps, and lines under the steps of the colours their Looks give (room_salon.h).
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1.0f, 0.62f, 0.29f }, { 1.0f, 0.62f, 0.29f }, { 0, 0, 0 }, 1.6f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1.0f, 0.60f, 0.30f }, { 1.0f, 0.045f, 0.030f }, { 0, 0, 0 }, 1.4f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1.0f, 0.52f, 0.19f }, { 1.0f, 0.52f, 0.19f }, { 0, 0, 0 }, 0.5f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1.0f, 0.60f, 0.30f }, { 0.10f, 0.22f, 1.0f }, { 0, 0, 0 }, 1.6f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1.0f, 0.62f, 0.28f }, { 1.0f, 0.11f, 0.045f }, { 0, 0, 0 }, 1.6f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1.0f, 0.56f, 0.22f }, { 1.0f, 0.56f, 0.22f }, { 0, 0, 0 }, 1.6f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 0.72f, 0.60f, 1.0f }, { 1.0f, 0.66f, 0.36f }, { 0, 0, 0 }, 1.6f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1, 1, 1 }, { 1, 1, 1 }, { 0, 0, 0 }, 0.0f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1.0f, 0.56f, 0.23f }, { 1.0f, 0.56f, 0.23f }, { 0, 0, 0 }, 0.0f },
        { { 0, 0, 0 }, { 0, 0, 0 }, 2.0f, { 0, 0, 0 }, 0.0f, 6.0f, { 0, 0, 0 }, 1.0f, 0.5f, { 0, 0, 0 }, 0.0f, 0.03f, 0.0f, { 1.0f, 0.46f, 0.08f }, { 1.0f, 0.46f, 0.08f }, { 0, 0, 0 }, 1.0f } };
    return air[Skylit(theme) ? theme - ThemeNext : 0];
}
inline V3 SunOf(const Air& a) { return V3(-std::sin(a.az) * std::cos(a.el), std::sin(a.el), -std::cos(a.az) * std::cos(a.el)); }
inline V3 SkyOf(const Air& a, const V3& d)
{
    const float g = std::exp(-Max(d.y, 0.0f) * a.fall), s = Max(Dot(d, SunOf(a)), 0.0f);
    V3 c = Mix(a.zenith, a.horizon, g);
    c += a.glow * (a.strong * g * std::pow(s, a.tight));
    return d.y < 0 ? Mix(c, a.below, Smooth(0.0f, 0.25f, -d.y)) : c;
}
inline bool Salon(int theme);
inline V3 SalonAlbedo(int mat, int theme);
inline V3 PaintAlbedo(int paint, int theme);
inline V3 Albedo(int mat, int theme)
{
    if (Salon(theme)) return SalonAlbedo(mat, theme);
    const bool hell = theme == ThemeHell;
    if (theme == ThemeNext && mat == Carpet) return V3(.040f, .040f, .054f);
    if (theme == ThemeNext && mat == Leather) return V3(.055f, .052f, .080f);
    if (theme == ThemeHeaven && mat == Carpet) return V3(.66f, .61f, .56f);
    if (theme == ThemeHeaven && mat == Leather) return V3(.62f, .55f, .47f);
    if (theme == ThemeHeaven && (mat == Brass || mat == Wood)) return V3(.60f, .42f, .20f);
    if (theme == ThemeHeaven && mat == Blossom) return V3(.85f, .82f, .75f);
    if (theme == ThemeBarn && (mat == Carpet || mat == Brass || mat == Wood)) return V3(.22f, .12f, .06f);
    if (theme == ThemeMoon && (mat == Carpet || mat == Hull || mat == Wood)) return V3(.095f, .095f, .100f);
    if (theme == ThemeMoon && mat == Leather) return V3(.030f, .028f, .028f);
    if (theme == ThemeMoon && mat == Knit) return V3(.55f, .16f, .02f);
    if (theme == ThemeDungeon && mat == Carpet) return V3(.130f, .115f, .100f);
    if (theme == ThemeDungeon && mat == Stone) return V3(.215f, .185f, .155f);
    if (theme == ThemeDungeon && mat == Leather) return V3(.085f, .040f, .024f);
    if (theme == ThemeXeno && (mat == Carpet || mat == Wood || mat == Brass)) return V3(.045f, .036f, .029f);
    if (theme == ThemeXeno && mat == Leather) return V3(.050f, .034f, .026f);
    if (theme == ThemeXeno && mat == Case) return V3(.040f, .033f, .028f);
    if (theme == ThemeWaifu && mat == Carpet) return V3(.075f, .054f, .082f);
    if (theme == ThemeWaifu && mat == Leather) return V3(.028f, .025f, .030f);
    if (theme == ThemeWaifu && mat == Case) return V3(.015f, .013f, .017f);
    if (theme == ThemeWaifu && (mat == Wood || mat == Brass)) return V3(.030f, .022f, .030f);
    if (theme == ThemeNeon && (mat == Carpet || mat == Wood)) return V3(.034f, .025f, .022f);
    if (theme == ThemeNeon && mat == Leather) return V3(.034f, .030f, .033f);
    if (theme == ThemeNeon && mat == Case) return V3(.019f, .017f, .018f);
    if (theme == ThemeBarn && mat == Leather) return V3(.130f, .055f, .030f);
    if (hell && mat == Carpet) return V3(.085f, .055f, .043f);
    if (hell && mat == Leather) return V3(.22f, .020f, .018f);
    if (hell && mat == Wood) return V3(.09f, .045f, .028f);
    return V3(kAlbedo[mat][0], kAlbedo[mat][1], kAlbedo[mat][2]);
}

struct Vertex
{
    V3 p, n;
    float u = 0, v = 0;
    uint8_t mat = 0, seed = 0;
    // The bake.
    V3 lamp, bounce;
    V3 sky;                             // the part of `lamp` that comes from outside
    float left = 0, right = 0, open = 1;
};

struct Mesh
{
    std::vector<Vertex> v;
    std::vector<uint32_t> i;
    std::vector<uint32_t> light;        // triangles that only add light (InLight): drawn last, and nothing to a ray
    std::vector<std::array<uint32_t, 2>> like;  // a vertex, and the one whose light it takes (a hair's, a millimetre apart)
};

// ------------------------------------------------------------------- the layout
static const int kRows = kRoomLuxuryRows, kSeatsPerRow = 5;
static const float kSeatPitch = 0.94f, kRowRadius = 10.5f;
static const float kLampRadius = 0.155f;

struct Lamp { V3 p; float power = 1; };
// Hell: what stands along its walls, its fires, and its lava as patches of light (room_hell.h).
enum SpotKind { SpotNothing = 0, SpotFall, SpotBooks, SpotBanner, SpotBrazier, SpotGargoyle };
struct Spot { int kind; int side; V3 p; float height; };
struct Flame { V3 p; float w, h; };
struct Glow { V3 p, n; float area, spread; V3 light; bool sky = false; };      // sky: light from outside
struct CoveLight { V3 p; };

struct Hall
{
    bool valid = false, hell = false, next = false;
    int theme = 0;                      // Theme; hell and next say the same
    int rows = kRows;                   // of recliners, on their terraces (the studio: none)
    float W = 0, H = 0, sag = 0;        // the screen, and how far its edges come forward
    Cylinder cyl;
    float hw = 0;                       // the side walls at x = -hw and +hw
    float zF = 0, zB = 0;               // the proscenium's plane and the back wall
    float floor = 0;                    // in front of the first terrace
    float t0 = 0, riser = 0, pitch = 0, z0 = 0, cx = 0;     // terraces: row k's tread t0 + k riser, its line z0 + k pitch, the middle seat's x
    float open = 0, top = 0, bottom = 0;                    // the proscenium's opening: half width, top, bottom
    float rail = 0, spring = 0, cornice = 0, apex = 0;      // heights: the chair rail, the arches' spring, the vault's foot and crown
    int bays = 0;
    float bay = 0, arch = 0, vaultR = 0;                    // the side bays' pitch, their arches' radius and the lunettes'
    std::vector<Lamp> lamps;
    std::vector<CoveLight> coves;
    std::vector<Spot> spots;
    std::vector<Flame> flames;

    float Edge(int k, float x) const    // the front edge of terrace k at x: rows curve towards the screen at their ends
    {
        const float R = kRowRadius, q = Min(std::fabs(x - cx), R * 0.9f);
        return z0 + ((float)k - 0.5f) * pitch - (R - std::sqrt(R * R - q * q));
    }
    float FloorAt(float x, float z) const
    {
        float y = floor;
        for (int k = 0; k < rows; k++) if (z >= Edge(k, x)) y = t0 + (float)k * riser;
        return y;
    }
    // The vault: a flattened barrel along the hall, cut by a lunette over every side bay.
    float Ceiling(float x, float z) const
    {
        const float a = Min(std::fabs(x) / hw, 1.0f);
        const float barrel = cornice + (apex - cornice) * std::pow(Max(1.0f - std::pow(a, 2.3f), 0.0f), 0.62f);
        const float q = (z - zF) / bay, zc = zF + (std::floor(q) + 0.5f) * bay;
        const float dz = std::fabs(z - zc);
        float lunette = cornice - 1.0f;
        if (dz < vaultR) lunette = spring + std::sqrt(vaultR * vaultR - dz * dz) + 0.10f * (1.0f - a);
        const float k = 0.045f, h = Sat(0.5f + 0.5f * (barrel - lunette) / k);  // a soft groin, as plaster has
        return Mix(lunette, barrel, h) + k * h * (1.0f - h);
    }
};

inline void HellLayout(Hall& h);
inline void NextLayout(Hall& h);
inline std::vector<Glow> NextGlows(const Hall& h);
inline void HeavenLayout(Hall& h);
inline void BarnLayout(Hall& h);
inline void MoonLayout(Hall& h);
inline void DungeonLayout(Hall& h);
inline void NeonLayout(Hall& h);
inline std::vector<Glow> NeonGlows(const Hall& h);
inline void XenoLayout(Hall& h);
inline std::vector<Glow> XenoGlows(const Hall& h);
inline void WaifuLayout(Hall& h);
inline std::vector<Glow> WaifuGlows(const Hall& h);
inline void SalonRoomLayout(Hall& h);
inline std::vector<Glow> SalonGlows(const Hall& h);
inline V3 SalonEdge(int theme);
inline std::vector<Glow> MoonGlows(const Hall& h);
inline std::vector<Glow> DungeonGlows(const Hall& h);
inline std::vector<Glow> HeavenGlows(const Hall& h);
inline std::vector<Glow> BarnGlows(const Hall& h);
inline bool Outdoors(int mat);
inline bool InLight(int mat);
inline std::vector<Glow> HellGlows(const Hall& h);
inline float Hearth(const Hall& h) { return h.open + 0.16f; }       // Hell's hearths under the screen: their middles at x = -this and +this
struct Row { int row, side; };

inline bool MakeHall(const Room& r, float W, float H, const Cylinder& cyl, Hall& out)
{
    if (!r.valid || !RoomIsHall(r.env) || !(W > 0) || !(H > 0)) return false;
    Hall h;
    h.theme = ThemeOf(r.env);
    h.hell = h.theme == ThemeHell; h.next = h.theme == ThemeNext;
    h.W = W; h.H = H; h.cyl = cyl;
    h.sag = cyl.curved ? cyl.radius * (1.0f - std::cos(cyl.halfWrap)) : 0.0f;
    h.hw = r.X;
    h.zB = r.zB;
    h.floor = r.yF;
    h.t0 = r.standsT0; h.riser = r.standsRiser; h.pitch = r.standsPitch; h.z0 = r.standsZ0; h.cx = r.seatX0;
    h.zF = Max(0.38f, h.sag + 0.22f);
    h.open = 0.5f * W + 0.09f;
    h.top = 0.5f * H + 0.08f;
    h.bottom = -0.5f * H - 0.10f;
    const float rear = h.t0 + (float)(kRows - 1) * h.riser;
    h.rail = Max(rear + 0.52f, -0.35f);
    h.cornice = Max(h.rail + 1.95f, h.top + 0.12f);
    h.spring = h.cornice - 0.42f;
    h.bays = std::max(3, (int)std::lround((h.zB - h.zF) / 2.4f));
    h.bay = (h.zB - h.zF) / (float)h.bays;
    h.arch = 0.5f * h.bay - 0.40f;
    h.vaultR = 0.5f * h.bay - 0.17f;
    h.apex = r.yC;
    // The globes: a pair at every pilaster but the back wall's, in the vault's shoulders.
    for (int side = -1; side <= 1; side += 2)
        for (int k = 0; k < h.bays; k++)
        {
            const float z = h.zF + ((float)k + (k == 0 ? 0.42f : 0.0f)) * h.bay;
            h.lamps.push_back({ V3((float)side * (h.hw - 1.02f), h.cornice - 0.44f, z) });
        }
    for (int side = -1; side <= 1; side += 2)
        for (int k = 1; k < h.bays; k++)
            h.coves.push_back({ V3((float)side * (h.hw - 0.17f), h.cornice + 0.09f, h.zF + (float)k * h.bay) });
    if (h.theme == ThemeStudio)
    {
        // (Its screen hangs on the wall; a curved one stands out from it at its ends.)
        h.rows = 0; h.zF = -0.07f; h.cornice = h.apex = r.yC; h.pitch = 1.0f; h.riser = 0;
        h.bay = (h.zB - h.zF) / (float)h.bays; h.arch = 0.5f * h.bay - 0.40f;
    }
    if (h.theme == ThemeLounge) { h.rows = 0; h.zF = -0.09f; h.pitch = 1.0f; h.riser = 0; h.bays = std::max(3, (int)std::lround((h.zB - h.zF) / 1.75f)); h.bay = (h.zB - h.zF) / (float)h.bays; h.arch = 0.5f; }
    h.valid = h.zB - h.zF > 4.0f && h.arch > 0.3f;
    if (!h.valid) return false;
    if (h.hell) HellLayout(h);
    if (h.next) NextLayout(h);
    if (h.theme == ThemeHeaven) HeavenLayout(h);
    if (h.theme == ThemeBarn) BarnLayout(h);
    if (h.theme == ThemeMoon) MoonLayout(h);
    if (h.theme == ThemeDungeon) DungeonLayout(h);
    if (h.theme == ThemeNeon) NeonLayout(h);
    if (h.theme == ThemeXeno) XenoLayout(h);
    if (h.theme == ThemeWaifu) WaifuLayout(h);
    if (Salon(h.theme)) SalonRoomLayout(h);
    out = h;
    return true;
}

// ------------------------------------------------------------------- the builder
// A wall's own axes: s along it, y up, d out of it into the hall.
struct Frame
{
    V3 o, s, n;
    V3 At(float a, float y, float d) const { return o + s * a + V3(0, y, 0) + n * d; }
    V3 Dir(float a, float y, float d) const { return s * a + V3(0, y, 0) + n * d; }
};

struct P2 { float a = 0, b = 0; };

class Builder
{
public:
    Mesh mesh;
    uint8_t mat = Wood, seed = 0;
    float detail = 1.0f;

    void NewPiece() { seed = (uint8_t)(Hash(++pieces_, 77) & 255); }

    uint32_t Add(const V3& p, const V3& n, float u, float v)
    {
        Vertex x;
        x.p = p; x.n = n; x.u = u; x.v = v; x.mat = mat; x.seed = seed;
        mesh.v.push_back(x);
        return (uint32_t)mesh.v.size() - 1;
    }
    void Quad(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
    {
        for (uint32_t k : { a, b, c, a, c, d }) mesh.i.push_back(k);
    }

    // A parametric surface over [0, 1]^2: `pos` gives its points, `tex` its texture metres.
    // The normals come from the surface itself, on the side of `towards` (a direction).
    template <typename Pos, typename Tex>
    void Surface(int nu, int nv, Pos pos, Tex tex, const std::function<V3(const V3&)>& towards)
    {
        const uint32_t base = (uint32_t)mesh.v.size();
        const float e = 0.0015f;
        for (int j = 0; j <= nv; j++)
            for (int i = 0; i <= nu; i++)
            {
                const float u = (float)i / nu, v = (float)j / nv;
                const V3 p = pos(u, v);
                const V3 du = pos(Min(u + e, 1.0f), v) - pos(Max(u - e, 0.0f), v);
                const V3 dv = pos(u, Min(v + e, 1.0f)) - pos(u, Max(v - e, 0.0f));
                V3 n = Cross(du, dv);
                const V3 want = towards(p);
                n = Len(n) > 1e-12f ? Norm(n) : Norm(want);
                if (Dot(n, want) < 0) n = n * -1.0f;
                const P2 t = tex(u, v);
                Add(p, n, t.a, t.b);
            }
        for (int j = 0; j < nv; j++)
            for (int i = 0; i < nu; i++)
            {
                const uint32_t a = base + j * (nu + 1) + i;
                Quad(a, a + 1, a + nu + 2, a + nu + 1);
            }
    }

    // A flat rectangle on a frame, cut finely enough to carry the bake. The grain runs up it,
    // or along it with `along`.
    void Panel(const Frame& f, float s0, float s1, float y0, float y1, float d, bool along = false, float cell = 0.13f)
    {
        if (!(s1 > s0) || !(y1 > y0)) return;
        const int nu = std::max(1, (int)std::ceil((s1 - s0) / cell)), nv = std::max(1, (int)std::ceil((y1 - y0) / cell));
        const uint32_t base = (uint32_t)mesh.v.size();
        for (int j = 0; j <= nv; j++)
            for (int i = 0; i <= nu; i++)
            {
                const float s = Mix(s0, s1, (float)i / nu), y = Mix(y0, y1, (float)j / nv);
                Add(f.At(s, y, d), f.n, along ? y : s, along ? s : y);
            }
        for (int j = 0; j < nv; j++)
            for (int i = 0; i < nu; i++) { const uint32_t a = base + j * (nu + 1) + i; Quad(a, a + 1, a + nu + 2, a + nu + 1); }
    }

    // A box on a frame: s0..s1, y0..y1, out to d1 from d0 (its back is never seen).
    void Box(const Frame& f, float s0, float s1, float y0, float y1, float d0, float d1, float cell = 0.13f)
    {
        Panel(f, s0, s1, y0, y1, d1, s1 - s0 > y1 - y0, cell);
        const Frame l{ f.At(s0, 0, 0), f.n, f.s * -1.0f }, r{ f.At(s1, 0, 0), f.n, f.s };
        Panel(l, d0, d1, y0, y1, 0, false, cell);
        Panel(r, d0, d1, y0, y1, 0, false, cell);
        Slab(f, s0, s1, d0, d1, y1, 1, cell);
        Slab(f, s0, s1, d0, d1, y0, -1, cell);
    }

    // A level rectangle on a frame at height y, facing up or down.
    void Slab(const Frame& f, float s0, float s1, float d0, float d1, float y, int up, float cell = 0.13f)
    {
        const int nu = std::max(1, (int)std::ceil((s1 - s0) / cell)), nv = std::max(1, (int)std::ceil((d1 - d0) / cell));
        const uint32_t base = (uint32_t)mesh.v.size();
        for (int j = 0; j <= nv; j++)
            for (int i = 0; i <= nu; i++)
            {
                const float s = Mix(s0, s1, (float)i / nu), d = Mix(d0, d1, (float)j / nv);
                Add(f.At(s, y, d), V3(0, (float)up, 0), d, s);
            }
        for (int j = 0; j < nv; j++)
            for (int i = 0; i < nu; i++) { const uint32_t a = base + j * (nu + 1) + i; Quad(a, a + 1, a + nu + 2, a + nu + 1); }
    }

    // A moulding: `profile` (a: to the path's left in the wall's plane, b: out of it) swept
    // along a path in the wall's plane, mitred at its corners; smooth where it bends gently.
    void Sweep(const Frame& f, const std::vector<P2>& pathIn, bool closed, const std::vector<P2>& profile, float cell = 0.14f)
    {
        // Long straights are cut for the bake.
        std::vector<P2> path;
        const size_t count = pathIn.size();
        for (size_t k = 0; k < count; k++)
        {
            path.push_back(pathIn[k]);
            if (!closed && k + 1 == count) break;
            const P2 a = pathIn[k], b = pathIn[(k + 1) % count];
            const float l = std::hypot(b.a - a.a, b.b - a.b);
            const int cuts = (int)std::floor(l / cell);
            for (int c = 1; c < cuts; c++) path.push_back({ Mix(a.a, b.a, (float)c / cuts), Mix(a.b, b.b, (float)c / cuts) });
        }
        const int n = (int)path.size(), segments = closed ? n : n - 1;
        if (n < 2 || profile.size() < 2) return;
        std::vector<P2> dir(segments);
        for (int k = 0; k < segments; k++)
        {
            const P2 a = path[k], b = path[(k + 1) % n];
            const float l = Max(std::hypot(b.a - a.a, b.b - a.b), 1e-9f);
            dir[k] = { (b.a - a.a) / l, (b.b - a.b) / l };
        }
        const int m = (int)profile.size();
        std::vector<P2> slope(m - 1);
        std::vector<float> along(m, 0.0f);
        for (int q = 0; q + 1 < m; q++)
        {
            const float da = profile[q + 1].a - profile[q].a, db = profile[q + 1].b - profile[q].b, l = Max(std::hypot(da, db), 1e-9f);
            slope[q] = { -db / l, da / l };                 // the profile's normal, for a profile that runs left
            along[q + 1] = along[q] + l;
        }
        float travelled = 0;
        for (int k = 0; k < segments; k++)
        {
            const int prev = closed ? (k + segments - 1) % segments : std::max(k - 1, 0);
            const int next = closed ? (k + 1) % segments : std::min(k + 1, segments - 1);
            const P2 a = path[k], b = path[(k + 1) % n];
            const float l = std::hypot(b.a - a.a, b.b - a.b);
            auto mitre = [&](const P2& d0, const P2& d1, P2& offset, P2& normal, const P2& own)
            {
                P2 nn{ -(d0.b + d1.b), d0.a + d1.a };
                const float ln = Max(std::hypot(nn.a, nn.b), 1e-6f);
                nn = { nn.a / ln, nn.b / ln };
                const float cosHalf = Max(nn.a * -d0.b + nn.b * d0.a, 0.3f);
                offset = { nn.a / cosHalf, nn.b / cosHalf };
                const bool gentle = d0.a * d1.a + d0.b * d1.b > 0.87f;
                normal = gentle ? nn : P2{ -own.b, own.a };
            };
            P2 off0, off1, left0, left1;
            mitre(dir[prev], dir[k], off0, left0, dir[k]);
            mitre(dir[k], dir[next], off1, left1, dir[k]);
            for (int q = 0; q + 1 < m; q++)
            {
                auto soft = [&](int other) -> P2
                {
                    if (other < 0 || other >= m - 1) return slope[q];
                    const float c = slope[q].a * slope[other].a + slope[q].b * slope[other].b;
                    if (c < 0.70f) return slope[q];
                    const P2 s{ slope[q].a + slope[other].a, slope[q].b + slope[other].b };
                    const float ls = std::hypot(s.a, s.b);
                    return { s.a / ls, s.b / ls };
                };
                const P2 n0 = soft(q - 1), n1 = soft(q + 1);
                uint32_t id[4];
                for (int c = 0; c < 4; c++)
                {
                    const bool ahead = c == 1 || c == 2, high = c >= 2;
                    const P2 at = ahead ? b : a, off = ahead ? off1 : off0, left = ahead ? left1 : left0, pr = profile[high ? q + 1 : q], nr = high ? n1 : n0;
                    const V3 p = f.At(at.a + off.a * pr.a, at.b + off.b * pr.a, pr.b);
                    const V3 nrm = Norm(f.Dir(left.a * nr.a, left.b * nr.a, nr.b));
                    id[c] = Add(p, nrm, along[high ? q + 1 : q], travelled + (ahead ? l : 0.0f));
                }
                Quad(id[0], id[1], id[2], id[3]);
            }
            travelled += l;
        }
    }

    // A raised-and-fielded panel: a moulded frame round a rectangle, its field standing proud.
    void Fielded(const Frame& f, float s0, float s1, float y0, float y1, float d)
    {
        if (s1 - s0 < 0.16f || y1 - y0 < 0.16f) { Panel(f, s0, s1, y0, y1, d); return; }
        NewPiece();
        // Counter-clockwise from the bottom left, so the path's left is inwards.
        const std::vector<P2> rect{ { s0, y0 }, { s1, y0 }, { s1, y1 }, { s0, y1 } };
        std::vector<P2> pr{ { 0, d } };
        for (int k = 0; k <= 5; k++) { const float t = kPi * (float)k / 5; pr.push_back({ 0.012f - 0.012f * std::cos(t), d + 0.016f * std::sin(t) }); }
        pr.push_back({ 0.030f, d - 0.016f });
        pr.push_back({ 0.040f, d - 0.016f });
        pr.push_back({ 0.078f, d + 0.004f });
        pr.push_back({ 0.080f, d + 0.010f });
        Sweep(f, rect, true, pr);
        NewPiece();
        Panel(f, s0 + 0.080f, s1 - 0.080f, y0 + 0.080f, y1 - 0.080f, d + 0.010f);
    }

    // A box with soft round edges and swelling faces, through `shape` (its own point to the
    // hall's), for upholstery. `dent` moves its surface along its normal (metres).
    void Cushion(const V3& half, float round, float swell, int cuts, const std::function<V3(const V3&)>& shape,
                 const std::function<float(const V3&)>& dent = nullptr, int skipFace = -1)
    {
        round = Min(round, 0.98f * Min(half.x, Min(half.y, half.z)));
        const V3 inner = half - V3(round, round, round);
        // The face's own coordinates: arcs at both ends, the flat between.
        auto list = [&](float in, int flat)
        {
            std::vector<float> t;
            const int arc = 3;
            for (int k = 0; k < arc; k++) t.push_back(-in - round * std::tan(0.25f * kPi * (1.0f - (float)k / arc)));
            for (int k = 0; k <= flat; k++) t.push_back(Mix(-in, in, (float)k / flat));
            for (int k = 1; k <= arc; k++) t.push_back(in + round * std::tan(0.25f * kPi * (float)k / arc));
            return t;
        };
        auto comp = [](const V3& v, int k) { return k == 0 ? v.x : (k == 1 ? v.y : v.z); };
        const V3 middle = shape(V3(0, 0, 0));
        for (int face = 0; face < 6; face++)
        {
            if (face == skipFace) continue;
            const int A = face / 2, B = (A + 1) % 3, C = (A + 2) % 3;
            const float sign = face % 2 == 0 ? 1.0f : -1.0f;
            auto cutsOf = [&](float len) { return std::max(2, (int)std::lround((float)cuts * len / 0.35f)); };
            const std::vector<float> ta = list(comp(inner, B), cutsOf(comp(half, B))), tb = list(comp(inner, C), cutsOf(comp(half, C)));
            auto point = [&](float a, float b)
            {
                float q[3], i[3];
                q[A] = sign * comp(half, A); q[B] = a; q[C] = b;
                for (int k = 0; k < 3; k++) i[k] = Min(Max(q[k], -comp(inner, k)), comp(inner, k));
                const V3 dir = Norm(V3(q[0] - i[0], q[1] - i[1], q[2] - i[2]));
                V3 p = V3(i[0], i[1], i[2]) + dir * round;
                const float fa = Sat(1.0f - (comp(p, B) / comp(half, B)) * (comp(p, B) / comp(half, B)));
                const float fb = Sat(1.0f - (comp(p, C) / comp(half, C)) * (comp(p, C) / comp(half, C)));
                float out = swell * std::sqrt(fa * fb);
                if (dent) out += dent(p);
                return shape(p + dir * out);
            };
            const uint32_t base = (uint32_t)mesh.v.size();
            const float e = 0.002f;
            for (size_t j = 0; j < tb.size(); j++)
                for (size_t i = 0; i < ta.size(); i++)
                {
                    const V3 p = point(ta[i], tb[j]);
                    V3 n = Norm(Cross(point(ta[i] + e, tb[j]) - point(ta[i] - e, tb[j]), point(ta[i], tb[j] + e) - point(ta[i], tb[j] - e)));
                    if (Dot(n, p - middle) < 0) n = n * -1.0f;
                    Add(p, n, ta[i] + 0.37f * (float)face, tb[j]);
                }
            const uint32_t w = (uint32_t)ta.size();
            for (uint32_t j = 0; j + 1 < tb.size(); j++)
                for (uint32_t i = 0; i + 1 < w; i++) { const uint32_t a = base + j * w + i; Quad(a, a + 1, a + w + 1, a + w); }
        }
    }

    // A round tube through `path` (closed or not).
    void Tube(const std::vector<V3>& path, bool closed, float radius, int sides)
    {
        const int n = (int)path.size();
        if (n < 2) return;
        const uint32_t base = (uint32_t)mesh.v.size();
        const int rings = closed ? n + 1 : n;
        V3 side(0, 0, 0);
        float travelled = 0;
        for (int k = 0; k < rings; k++)
        {
            const V3 p = path[k % n];
            const V3 a = path[closed ? (k + n - 1) % n : std::max(k - 1, 0)], b = path[closed ? (k + 1) % n : std::min(k + 1, n - 1)];
            const V3 t = Norm(b - a);
            if (k == 0) side = Norm(Cross(t, std::fabs(t.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0)));
            side = Norm(side - t * Dot(side, t));
            const V3 up = Cross(side, t);
            if (k > 0) travelled += Len(p - path[(k - 1) % n]);
            for (int s = 0; s <= sides; s++)
            {
                const float an = 2.0f * kPi * (float)s / sides;
                const V3 nn = side * std::cos(an) + up * std::sin(an);
                Add(p + nn * radius, nn, radius * an, travelled);
            }
        }
        for (int k = 0; k + 1 < rings; k++)
            for (int s = 0; s < sides; s++) { const uint32_t a = base + k * (sides + 1) + s; Quad(a, a + 1, a + sides + 2, a + sides + 1); }
    }

    // A turned shape round the vertical through `c`: `profile` is (radius, height).
    void Lathe(const V3& c, const std::vector<P2>& profile, int sides)
    {
        for (size_t q = 0; q + 1 < profile.size(); q++)
        {
            const P2 a = profile[q], b = profile[q + 1];
            auto normal = [&](size_t i0, size_t i1) { const float dr = profile[i1].a - profile[i0].a, dy = profile[i1].b - profile[i0].b, l = Max(std::hypot(dr, dy), 1e-9f); return P2{ -dy / l, dr / l }; };
            const P2 own = normal(q, q + 1);
            auto soft = [&](bool ok, size_t i0) { if (!ok) return own; const P2 o = normal(i0, i0 + 1); if (o.a * own.a + o.b * own.b < 0.7f) return own; const float l = std::hypot(o.a + own.a, o.b + own.b); return P2{ (o.a + own.a) / l, (o.b + own.b) / l }; };
            const P2 na = soft(q > 0, q > 0 ? q - 1 : 0), nb = soft(q + 2 < profile.size(), q + 1);
            const uint32_t base = (uint32_t)mesh.v.size();
            for (int s = 0; s <= sides; s++)
            {
                const float an = 2.0f * kPi * (float)s / sides, cs = std::cos(an), sn = std::sin(an);
                Add(c + V3(a.a * cs, a.b, a.a * sn), Norm(V3(na.a * cs, na.b, na.a * sn)), an * 0.1f, a.b);
                Add(c + V3(b.a * cs, b.b, b.a * sn), Norm(V3(nb.a * cs, nb.b, nb.a * sn)), an * 0.1f, b.b);
            }
            for (int s = 0; s < sides; s++) { const uint32_t k = base + 2 * s; Quad(k, k + 2, k + 3, k + 1); }
        }
    }

private:
    uint32_t pieces_ = 0;
};

// ------------------------------------------------------------------- the hall's parts
// A classical cornice: b (out) against a (up, the path's left when it runs along +s).
inline std::vector<P2> CorniceProfile(float height, float depth)
{
    std::vector<P2> p{ { 0, 0 } };
    const float h = height, d = depth;
    p.push_back({ 0, 0.16f * d });
    p.push_back({ 0.10f * h, 0.16f * d });
    for (int k = 0; k <= 6; k++) { const float t = 0.5f * kPi * (float)k / 6; p.push_back({ 0.10f * h + 0.34f * h * std::sin(t), 0.16f * d + 0.38f * d * (1.0f - std::cos(t)) }); }
    p.push_back({ 0.46f * h, 0.60f * d });
    p.push_back({ 0.56f * h, 0.60f * d });
    for (int k = 0; k <= 6; k++) { const float t = (float)k / 6; p.push_back({ (0.58f + 0.30f * t) * h, (0.64f + 0.30f * (t - 0.12f * std::sin(2.0f * kPi * t))) * d }); }
    p.push_back({ 0.90f * h, d });
    p.push_back({ h, d });
    p.push_back({ h, 0 });
    return p;
}

// An architrave's profile, `width` wide and `depth` proud.
inline std::vector<P2> ArchitraveProfile(float width, float depth)
{
    std::vector<P2> p{ { 0, 0 }, { 0, 0.42f * depth } };
    for (int k = 0; k <= 5; k++) { const float t = kPi * (float)k / 5; p.push_back({ width * (0.09f - 0.07f * std::cos(t)), depth * (0.42f + 0.22f * std::sin(t)) }); }
    p.push_back({ 0.20f * width, 0.50f * depth });
    p.push_back({ 0.44f * width, 0.50f * depth });
    p.push_back({ 0.44f * width, 0.70f * depth });
    p.push_back({ 0.68f * width, 0.70f * depth });
    for (int k = 0; k <= 7; k++) { const float t = kPi * (float)k / 7; p.push_back({ width * (0.84f - 0.14f * std::cos(t)), depth * (0.70f + 0.30f * std::sin(t)) }); }
    p.push_back({ width, 0.42f * depth });
    p.push_back({ width, 0 });
    return p;
}

// One carved scroll's height (0..1) at q from its eye: a spiral ridge, R across.
inline float CarvedScroll(float x, float y, float R, float turn)
{
    const float r = std::hypot(x, y);
    if (r > R) return 0;
    const float th = std::atan2(y, x) / (2.0f * kPi) * turn;
    const float s = 2.3f * std::pow(r / R, 0.8f) - th;
    const float ridge = std::pow(0.5f + 0.5f * std::cos(2.0f * kPi * s), 0.75f);
    const float eye = Smooth(0.17f * R, 0.11f * R, r);
    return Max(ridge * Smooth(R, 0.86f * R, r) * (0.55f + 0.45f * r / R), eye);
}

// A leaf's height at (x, y), its root at the origin, pointing along +x, L long.
inline float CarvedLeaf(float x, float y, float L, float fat)
{
    const float t = x / L;
    if (t <= 0 || t >= 1) return 0;
    const float lobes = 1.0f + 0.22f * std::cos(t * 4.0f * 2.0f * kPi);
    const float w = fat * L * std::sin(kPi * std::pow(t, 0.7f)) * lobes;
    const float q = std::fabs(y) / Max(w, 1e-4f);
    if (q >= 1) return 0;
    const float vein = 1.0f - 0.55f * std::exp(-q * q * 70.0f) - 0.22f * (0.5f + 0.5f * std::cos((t * 7.0f - q * 1.4f) * 2.0f * kPi)) * Smooth(0.1f, 0.4f, q);
    return std::sqrt(1.0f - q * q) * vein * Smooth(0.0f, 0.12f, t);
}

// The entablature's carving at x from its middle, y above its foot, `h` high: a shell in a
// cartouche, and acanthus scrolls running out to both sides.
inline float Carving(float x, float y, float h, float halfWidth)
{
    const float ax = std::fabs(x);
    float c = 0;
    // The shell: flutes fanning from its foot, inside a rolled rim.
    {
        const float cy = 0.30f * h, dx = ax, dy = y - cy, r = std::hypot(dx, dy), R = 0.44f * h;
        const float an = std::atan2(dx, dy);
        if (r < R && an < 2.0f) c = Max(c, (0.45f + 0.55f * std::fabs(std::cos(an * 5.5f))) * Smooth(0.0f, 0.3f * R, r) * Smooth(R, 0.93f * R, r));
        c = Max(c, std::exp(-std::pow((r - 1.07f * R) / (0.055f * h), 2.0f)) * 0.95f);
        c = Max(c, 0.9f * Smooth(0.10f * h, 0.06f * h, std::hypot(dx, dy + 0.02f * h)));
        c = Max(c, CarvedScroll(ax - 0.30f * h, y - 0.22f * h, 0.20f * h, -1.0f));
    }
    // The running scrolls: a vine that swings from one to the next, leaves springing off it.
    const float span = 0.98f * h, start = 0.66f * h;
    const float q = (ax - start) / span;
    if (q > -0.3f && ax < halfWidth - 0.12f)
    {
        const float fade = Smooth(halfWidth - 0.12f, halfWidth - 0.40f, ax);
        const float mid = 0.44f * h;
        for (int k = (int)std::floor(q) - 1; k <= (int)std::floor(q) + 1; k++)
        {
            if (k < 0) continue;
            const float up = (k & 1) ? 1.0f : -1.0f, cx = start + ((float)k + 0.5f) * span, cy = mid + 0.055f * h * up;
            const float dx = ax - cx, dy = y - cy;
            c = Max(c, fade * CarvedScroll(dx, dy, 0.30f * h, up));
            for (int l = 0; l < 5; l++)
            {
                const float an = up * (0.5f + 0.80f * (float)l), rx = std::cos(an), ry = std::sin(an);
                const float ox = dx - 0.27f * h * rx, oy = dy - 0.27f * h * ry;
                const float ta = an + 0.75f * up, tx = std::cos(ta), ty = std::sin(ta);
                c = Max(c, fade * 0.9f * CarvedLeaf(ox * tx + oy * ty, -ox * ty + oy * tx, 0.34f * h, 0.24f));
            }
        }
    }
    return c;
}

inline std::vector<P2> ArchPath(float r, float y0, float spring, int cuts)
{
    // From the right foot, over the top, to the left: the path's left is inwards, so
    // profiles that grow outwards take negative a.
    std::vector<P2> p{ { r, y0 } };
    for (int k = 0; k <= cuts; k++) { const float t = kPi * (float)k / cuts; p.push_back({ r * std::cos(t), spring + r * std::sin(t) }); }
    p.push_back({ -r, y0 });
    return p;
}

inline std::vector<P2> Outwards(std::vector<P2> p)
{
    for (P2& q : p) q.a = -q.a;
    std::reverse(p.begin(), p.end());
    return p;
}

// One wall bay, `P` wide round s = 0: wainscot, chair rail, and an arched frame of walnut
// round red damask. `top(s)` is where the wall ends (the vault), `ground(s)` the floor's level.
inline void BuildBay(Builder& b, const Hall& h, const Frame& f, float P, float r, const std::function<float(float)>& top, const std::function<float(float)>& ground)
{
    const float hp = 0.5f * P, y0 = h.rail + 0.07f, ring = 0.17f;
    // The damask, stretched inside the arch.
    b.mat = Damask; b.NewPiece();
    const float rd = r + 0.05f;     // its edge runs under the frame
    b.Surface(28, 26, [&](float u, float v) { const float s = (2.0f * u - 1.0f) * rd; return f.At(s, Mix(y0, h.spring + std::sqrt(Max(rd * rd - s * s, 0.0f)), v), 0.012f); },
              [&](float u, float v) { const float s = (2.0f * u - 1.0f) * rd; return P2{ s, Mix(y0, h.spring + std::sqrt(Max(rd * rd - s * s, 0.0f)), v) - y0 }; }, [&](const V3&) { return f.n; });
    // Its frame, with a slim gilt bead inside.
    b.mat = Wood; b.NewPiece();
    b.Sweep(f, ArchPath(r, y0, h.spring, 26), false, Outwards(ArchitraveProfile(ring, 0.115f)));
    b.mat = Gold;
    {
        std::vector<V3> bead;
        for (const P2& p : ArchPath(r - 0.012f, y0, h.spring, 30)) bead.push_back(f.At(p.a, p.b, 0.02f));
        std::vector<V3> cut;
        for (size_t k = 0; k + 1 < bead.size(); k++) { const int c = std::max(1, (int)(Len(bead[k + 1] - bead[k]) / 0.15f)); for (int q = 0; q < c; q++) cut.push_back(Mix(bead[k], bead[k + 1], (float)q / c)); }
        cut.push_back(bead.back());
        b.Tube(cut, false, 0.009f, 6);
    }
    // The keystone.
    b.mat = Carved; b.NewPiece();
    {
        const float y1 = h.spring + r - 0.02f;
        b.Surface(10, 16, [&](float u, float v)
        {
            const float s = (2.0f * u - 1.0f) * Mix(0.055f, 0.085f, v), flute = 0.012f * std::cos((2.0f * u - 1.0f) * 2.5f * kPi);
            const float edge = Min(1.0f, 6.0f * Min(u, 1.0f - u)) * Min(1.0f, 8.0f * Min(v, 1.0f - v));
            return f.At(s, y1 + v * 0.22f, 0.05f + edge * (0.085f + 0.05f * std::sin(kPi * std::pow(v, 1.4f)) + flute));
        }, [&](float u, float v) { return P2{ u * 0.15f, v * 0.22f }; }, [&](const V3&) { return f.n; });
    }
    // The wall round the arch, up to the vault.
    b.mat = Wood; b.NewPiece();
    {
        const float ro = r + ring - 0.02f;
        b.Surface(40, 10, [&](float u, float v)
        {
            const float s = (2.0f * u - 1.0f) * hp;
            const float lo = std::fabs(s) < ro ? h.spring + std::sqrt(ro * ro - s * s) : y0;
            return f.At(s, Mix(lo, Max(top(s) + 0.03f, lo + 0.001f), v), 0.0f);
        }, [&](float u, float v)
        {
            const float s = (2.0f * u - 1.0f) * hp;
            const float lo = std::fabs(s) < ro ? h.spring + std::sqrt(ro * ro - s * s) : y0;
            return P2{ s, Mix(lo, top(s), v) };
        }, [&](const V3&) { return f.n; });
    }
    // The wainscot: fielded panels between stiles, over the skirting.
    b.NewPiece();
    b.Panel(f, -hp, hp, h.floor - 0.02f, y0, 0.0f);
    const float inset = 0.34f, wide = P - 2.0f * inset;
    const float py1 = h.rail - 0.10f;
    const int across = wide > 1.2f ? 2 : 1;
    for (int k = 0; k < across; k++)
    {
        const float w = (wide - 0.10f * (float)(across - 1)) / (float)across, s0 = -0.5f * wide + (float)k * (w + 0.10f);
        // Each panel starts over the highest floor under it.
        const float py0 = Max(Max(ground(s0 - 0.02f), ground(s0 + 0.5f * w)), ground(s0 + w + 0.02f)) + 0.24f;
        if (py1 - py0 > 0.16f) b.Fielded(f, s0, s0 + w, py0, py1, 0.018f);
    }
    // The chair rail.
    b.mat = Wood; b.NewPiece();
    b.Sweep(f, { { -hp, h.rail - 0.055f }, { hp, h.rail - 0.055f } }, false, CorniceProfile(0.125f, 0.085f));
    // The skirting follows the floor.
    {
        // One moulding for each stretch at a height, its ends closed where the floor steps.
        const std::vector<P2> board{ { 0, 0.045f }, { 0.13f, 0.045f }, { 0.145f, 0.040f }, { 0.165f, 0.022f }, { 0.175f, 0.0f } };
        const int fine = std::max(8, (int)(P / 0.01f));
        for (int k = 0; k < fine;)
        {
            auto at = [&](int q) { return Mix(-hp, hp, (float)q / (float)fine); };
            const float g = ground(at(k) + 0.005f);
            int e = k + 1;
            while (e < fine && std::fabs(ground(at(e) + 0.005f) - g) < 1e-3f) e++;
            const float s0 = at(k), s1 = at(e);
            const int cuts = std::max(1, (int)((s1 - s0) / 0.15f));
            std::vector<P2> path;
            for (int q = 0; q <= cuts; q++) path.push_back({ Mix(s0, s1, (float)q / (float)cuts), g });
            b.NewPiece();
            b.Sweep(f, path, false, board);
            if (k > 0) b.Panel(Frame{ f.At(s0, 0, 0), f.n, f.s * -1.0f }, 0, 0.044f, g, g + 0.145f, 0);
            if (e < fine) b.Panel(Frame{ f.At(s1, 0, 0), f.n, f.s }, 0, 0.044f, g, g + 0.145f, 0);
            k = e;
        }
    }
}

// A pilaster at s = 0 on a wall: plinth, fielded shaft, a carved bracket and its cap at the
// vault's foot, with a hidden cove light on top.
inline void BuildPilaster(Builder& b, const Hall& h, const Frame& f, float ground, bool cove)
{
    const float w = 0.215f, d = 0.13f, capY = h.cornice - 0.02f;
    b.mat = Wood;
    b.NewPiece();
    b.Box(f, -w, w, h.floor - 0.02f, capY, 0.0f, d);
    b.NewPiece();
    b.Box(f, -w - 0.03f, w + 0.03f, h.floor - 0.02f, ground + 0.24f, 0.0f, d + 0.03f);
    b.Sweep(f, { { -w - 0.03f, ground + 0.24f }, { w + 0.03f, ground + 0.24f } }, false, { { 0, d + 0.03f }, { 0.015f, d + 0.026f }, { 0.03f, d + 0.012f }, { 0.045f, d } });
    b.Fielded(f, -w + 0.055f, w - 0.055f, ground + 0.36f, h.rail - 0.13f, d);
    b.Fielded(f, -w + 0.055f, w - 0.055f, h.rail + 0.15f, capY - 0.74f, d);
    // The rail's return across the shaft, and the necking.
    auto collar = [&](float y, float hh, float dd)
    {
        b.NewPiece();
        b.Sweep(f, { { -w - dd, y }, { w + dd, y } }, false, [&] { std::vector<P2> p = CorniceProfile(hh, dd); for (P2& q : p) q.b += d; return p; }());
        for (int side = -1; side <= 1; side += 2)
        {
            const Frame e{ f.At((float)side * w, 0, 0), side > 0 ? f.n * -1.0f : f.n, f.s * (float)side };
            const float a0 = side > 0 ? -(d + dd) : 0.0f, a1 = side > 0 ? 0.0f : d + dd;
            b.Sweep(e, { { a0, y }, { a1, y } }, false, CorniceProfile(hh, dd));
        }
    };
    collar(h.rail - 0.055f, 0.125f, 0.07f);
    collar(capY - 0.66f, 0.07f, 0.04f);
    // The bracket: an S scroll in profile, fluted across, with volutes on its cheeks.
    b.mat = Carved; b.NewPiece();
    const float by0 = capY - 0.58f, bh = 0.46f, bw = 0.13f;
    auto out = [&](float t) { return d + 0.035f + 0.20f * std::pow(t, 2.1f) + 0.045f * std::sin(2.0f * kPi * (1.0f - t)) * (1.0f - 0.35f * t) + 0.05f * Smooth(0.72f, 0.95f, t) * Smooth(1.02f, 0.95f, t); };
    b.Surface(20, 30, [&](float u, float v)
    {
        const float s = (2.0f * u - 1.0f) * bw * Mix(0.72f, 1.0f, v);
        const float flute = 0.016f * std::fabs(std::sin(u * 3.0f * kPi)) + 0.010f * std::pow(std::fabs(std::sin(v * 9.0f * kPi)), 3.0f) * std::sin(u * kPi);
        return f.At(s, by0 + v * bh, out(v) + flute);
    }, [&](float u, float v) { return P2{ u * 0.26f, v * bh }; }, [&](const V3&) { return f.n; });
    for (int side = -1; side <= 1; side += 2)
        b.Surface(8, 24, [&](float u, float v)
        {
            const float dd = Mix(d, out(v), u), s = (float)side * bw * Mix(0.72f, 1.0f, v);
            const float vol = CarvedScroll(dd - (d + 0.13f), (v * bh) - 0.36f, 0.10f, (float)side) + CarvedScroll(dd - (d + 0.05f), (v * bh) - 0.09f, 0.055f, (float)-side);
            return f.At(s + (float)side * 0.014f * vol, by0 + v * bh, dd);
        }, [&](float u, float v) { return P2{ u * 0.2f, v * bh }; }, [&](const V3&) { return f.s * (float)side; });
    // The cap, a proper cornice returned on both sides.
    b.mat = Wood;
    b.NewPiece();
    b.Box(f, -w - 0.02f, w + 0.02f, capY - 0.13f, capY + 0.01f, 0.0f, d + 0.24f);
    {
        const float y = capY - 0.06f, dd = 0.09f, dc = d + 0.24f, wc = w + 0.02f;
        b.Sweep(f, { { -wc - dd, y }, { wc + dd, y } }, false, [&] { std::vector<P2> p = CorniceProfile(0.13f, dd); for (P2& q : p) q.b += dc; return p; }());
        for (int side = -1; side <= 1; side += 2)
        {
            const Frame e{ f.At((float)side * wc, 0, 0), side > 0 ? f.n * -1.0f : f.n, f.s * (float)side };
            const float a0 = side > 0 ? -(dc + dd) : 0.0f, a1 = side > 0 ? 0.0f : dc + dd;
            b.Sweep(e, { { a0, y }, { a1, y } }, false, CorniceProfile(0.13f, dd));
        }
        b.Slab(f, -wc - dd, wc + dd, 0.0f, dc + dd, capY + 0.07f, 1);
    }
    if (cove) { b.mat = Cove; b.Slab(f, -w + 0.03f, w - 0.03f, 0.05f, 0.16f, capY + 0.078f, 1); }
}

inline void BuildVault(Builder& b, const Hall& h)
{
    b.mat = Sky; b.NewPiece();
    const int nx = 150, nz = (int)((h.zB - h.zF) / 0.062f);
    auto y = [&](float x, float z) { return h.Ceiling(x, z); };
    const uint32_t base = (uint32_t)b.mesh.v.size();
    for (int j = 0; j <= nz; j++)
        for (int i = 0; i <= nx; i++)
        {
            // Finer towards the walls, where the vault turns down.
            const float t = 2.0f * (float)i / nx - 1.0f, x = h.hw * std::sin(0.5f * kPi * t), z = Mix(h.zF, h.zB, (float)j / nz), e = 0.012f;
            const float xa = Max(x - e, -h.hw), xb = Min(x + e, h.hw), za = Max(z - e, h.zF + 1e-4f), zb = Min(z + e, h.zB - 1e-4f);
            const V3 n = Norm(V3((y(xb, z) - y(xa, z)) / (xb - xa), -1.0f, (y(x, zb) - y(x, za)) / (zb - za)));
            b.Add(V3(x, y(x, Min(Max(z, h.zF + 1e-4f), h.zB - 1e-4f)), z), n, x, z);
        }
    for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) { const uint32_t a = base + j * (nx + 1) + i; b.Quad(a, a + 1, a + nx + 2, a + nx + 1); }
}

inline void BuildSides(Builder& b, const Hall& h)
{
    for (int side = -1; side <= 1; side += 2)
    {
        const float x = (float)side * h.hw;
        const V3 n((float)-side, 0, 0), s(0, 0, (float)side);
        for (int k = 0; k < h.bays; k++)
        {
            const float zc = h.zF + ((float)k + 0.5f) * h.bay;
            const Frame f{ V3(x, 0, zc), s, n };
            BuildBay(b, h, f, h.bay, h.arch, [&](float a) { return h.Ceiling(x, Min(Max(zc + (float)side * a, h.zF + 1e-3f), h.zB - 1e-3f)); },
                     [&](float a) { return h.FloorAt(x, zc + (float)side * a); });
        }
        for (int k = 0; k <= h.bays; k++)
        {
            const float z = h.zF + (float)k * h.bay;
            BuildPilaster(b, h, Frame{ V3(x, 0, z), s, n }, h.FloorAt(x, Min(z, h.zB - 0.01f)), k > 0 && k < h.bays);
        }
    }
    // The back wall: the same bays, facing the screen, and the gable above them.
    const int bays = std::max(3, (int)std::lround(2.0f * h.hw / 2.4f));
    const float P = 2.0f * h.hw / (float)bays, y = h.FloorAt(0, h.zB);
    for (int k = 0; k < bays; k++)
    {
        const float xc = -h.hw + ((float)k + 0.5f) * P;
        const Frame f{ V3(xc, 0, h.zB), V3(-1, 0, 0), V3(0, 0, -1) };
        BuildBay(b, h, f, P, Min(0.5f * P - 0.40f, h.cornice - h.spring + 0.55f), [&](float a) { return h.Ceiling(Min(Max(xc - a, -h.hw), h.hw), h.zB - 1e-3f); }, [&](float) { return y; });
    }
    for (int k = 1; k < bays; k++)
        BuildPilaster(b, h, Frame{ V3(-h.hw + (float)k * P, 0, h.zB), V3(-1, 0, 0), V3(0, 0, -1) }, y, true);
}

// The proscenium: the screen's dark reveal, drapes, slate columns in walnut, the carved
// entablature with its rising crest, the swags under it and the panelled stage front.
inline void BuildProscenium(Builder& b, const Hall& h)
{
    const Frame f{ V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) };
    const float o = h.open, drape = 0.24f, colIn = o + 0.20f, colW = Min(0.62f, 0.55f * (h.hw - colIn)), colOut = colIn + colW;
    const float entY = h.top + 0.40f, entH = 0.44f, crest = Min(0.50f, h.apex - entY - entH - 0.30f);
    // The dark behind and beside the screen.
    b.mat = Black; b.NewPiece();
    const Frame back{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) };
    b.Panel(back, -o - 0.3f, o + 0.3f, h.bottom - 0.25f, entY + 0.1f, 0, false, 0.35f);
    for (int side = -1; side <= 1; side += 2)
        b.Panel(Frame{ V3((float)side * (o + 0.28f), 0, 0), V3(0, 0, 1), V3((float)-side, 0, 0) }, -0.07f, h.zF, h.bottom - 0.25f, entY + 0.1f, 0, false, 0.3f);
    // The drapes.
    b.mat = Curtain; b.NewPiece();
    for (int side = -1; side <= 1; side += 2)
        b.Surface(56, 40, [&](float u, float v)
        {
            const float y = Mix(h.bottom, entY + 0.06f, v), gather = 1.0f - 0.10f * std::sin(kPi * v);
            const float s = (float)side * (o + 0.01f + (drape * u) * gather);
            const float fold = 0.034f * std::sin(2.0f * kPi * (u * 4.6f + 0.10f * std::sin(3.0f * v))) + 0.010f * std::sin(2.0f * kPi * (u * 9.7f + 0.4f * v));
            return V3(s, y, h.zF - 0.075f + fold);
        }, [&](float u, float v) { return P2{ u * 0.45f, v * 3.0f }; }, [&](const V3&) { return V3(0, 0, 1); });
    // The screen itself: the shader leaves the picture showing through it.
    b.mat = Screen;
    b.Surface(h.cyl.curved ? 96 : 1, 1, [&](float u, float v)
    {
        const float y = (0.5f - v) * h.H;
        if (!h.cyl.curved) return V3((u - 0.5f) * h.W, y, 0);
        const float phi = (2.0f * u - 1.0f) * h.cyl.halfWrap;
        return V3(h.cyl.radius * std::sin(phi), y, h.cyl.radius * (1.0f - std::cos(phi)));
    }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 0, 1); });

    for (int side = -1; side <= 1; side += 2)
    {
        const float mid = (float)side * 0.5f * (colIn + colOut), half = 0.5f * colW;
        const Frame c{ V3(mid, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) };
        // The column: a walnut pier round a tall slate field.
        const float d = 0.17f, y0 = h.floor, y1 = entY;
        b.mat = Wood; b.NewPiece();
        b.Box(c, -half, half, y0, y1, -0.2f, d - 0.03f);
        b.mat = Slate; b.NewPiece();
        b.Panel(c, -half + 0.10f, half - 0.10f, h.bottom + 0.22f, y1 - 0.34f, d - 0.028f);
        b.mat = Wood; b.NewPiece();
        {
            const float s0 = -half + 0.10f, s1 = half - 0.10f, ya = h.bottom + 0.22f, yb = y1 - 0.34f;
            std::vector<P2> pr = ArchitraveProfile(0.10f, 0.06f);
            for (P2& q : pr) q.b += d - 0.03f;
            b.Sweep(c, { { s0, ya }, { s1, ya }, { s1, yb }, { s0, yb } }, true, Outwards(pr));
        }
        // Its plinth and capital.
        b.NewPiece();
        b.Box(c, -half - 0.04f, half + 0.04f, y0, h.bottom + 0.02f, -0.2f, d + 0.05f);
        b.Fielded(c, -half + 0.05f, half - 0.05f, y0 + 0.12f, h.bottom - 0.05f, d + 0.05f);
        auto cap = [&](float y, float hh, float dd, float from)
        {
            b.mat = Wood; b.NewPiece();
            std::vector<P2> p = CorniceProfile(hh, dd);
            for (P2& q : p) q.b += from;
            b.Sweep(c, { { -half - dd, y }, { half + dd, y } }, false, p);
            for (int e = -1; e <= 1; e += 2)
            {
                const Frame r{ c.At((float)e * half, 0, 0), e > 0 ? V3(0, 0, -1) : V3(0, 0, 1), V3((float)e, 0, 0) };
                const float a0 = e > 0 ? -(from + dd) : -0.2f, a1 = e > 0 ? 0.2f : from + dd;
                b.Sweep(r, { { a0, y }, { a1, y } }, false, CorniceProfile(hh, dd));
            }
        };
        cap(h.bottom + 0.0f, 0.09f, 0.07f, d);
        cap(y1 - 0.13f, 0.15f, 0.13f, d - 0.03f);
        // The capital's carved leaves.
        b.mat = Carved; b.NewPiece();
        b.Surface(64, 16, [&](float u, float v)
        {
            const float s = (2.0f * u - 1.0f) * half, q = Frac(u * 5.0f) - 0.5f;
            const float leaf = CarvedLeaf(v * 0.13f, q * 2.0f * half / 5.0f, 0.135f, 0.36f);
            return c.At(s, y1 - 0.29f + v * 0.155f, d - 0.025f + 0.045f * leaf + 0.03f * v);
        }, [&](float u, float v) { return P2{ u * 2.0f * half, v * 0.155f }; }, [&](const V3&) { return V3(0, 0, 1); });
        // The wall outside it, in fielded panels.
        const float wo = h.hw, wi = colOut;
        const float a = side > 0 ? wi : -wo, z = side > 0 ? wo : -wi;
        b.mat = Wood; b.NewPiece();
        b.Surface(12, 30, [&](float u, float v) { return V3(Mix(a, z, u), Mix(h.floor, h.cornice, v), h.zF); },
                  [&](float u, float v) { return P2{ Mix(a, z, u), Mix(h.floor, h.cornice, v) }; }, [&](const V3&) { return V3(0, 0, 1); });
        b.mat = Wood; b.NewPiece();
        b.Sweep(f, { { a, h.cornice - 0.10f }, { z, h.cornice - 0.10f } }, false, CorniceProfile(0.16f, 0.13f));
        const float pi = a + (side > 0 ? 0.08f : 0.24f), po = z - (side > 0 ? 0.24f : 0.08f);
        if (po - pi > 0.18f)
        {
            b.Fielded(f, pi, po, h.floor + 0.22f, h.rail - 0.12f, 0.012f);
            b.Fielded(f, pi, po, h.rail + 0.12f, h.cornice - 0.20f, 0.012f);
            b.NewPiece();
            b.Sweep(f, { { a, h.rail - 0.055f }, { z, h.rail - 0.055f } }, false, CorniceProfile(0.125f, 0.07f));
        }
    }
    // Over the cornice the painted sky comes down to the proscenium, in one piece (under the
    // cornice it lies behind the panels).
    b.mat = Sky; b.NewPiece();
    const float skyY = Min(h.cornice, entY);
    b.Surface(120, 24, [&](float u, float v) { const float x = Mix(-h.hw, h.hw, u); const float y = Mix(skyY, Max(h.Ceiling(x, h.zF + 1e-3f) + 0.04f, skyY), v);
              return V3(x, y, h.zF - 0.03f * Smooth(0.0f, 0.03f, h.cornice - y)); },
              [&](float u, float v) { const float x = Mix(-h.hw, h.hw, u); const float top = h.Ceiling(x, h.zF + 1e-3f); return P2{ x, h.zF - (1.0f - v) * (top - skyY) }; }, [&](const V3&) { return V3(0, 0, 1); });
    // The entablature: its top line runs level over the columns, then rises to the crest.
    const float half = colOut + 0.10f, depth = 0.20f;
    auto line = [&](float x)
    {
        const float q = std::fabs(x) / half;
        return entH + crest * Smooth(0.80f, 0.20f, q) + 0.05f * crest * std::cos(kPi * Min(q / 0.2f, 1.0f));
    };
    b.mat = Carved; b.NewPiece();
    b.Surface((int)(2.0f * half / 0.0135f), 54, [&](float u, float v)
    {
        const float x = Mix(-half, half, u), top = line(x), y = v * top;
        const float rel = Carving(x, y - 0.03f, Min(0.40f + 0.62f * (top - entH), top - 0.05f) + 0.03f, half);
        return V3(x, entY + y, h.zF + depth + 0.052f * rel * Smooth(0.0f, 0.06f, y) * Smooth(0.0f, 0.06f, top - y));
    }, [&](float u, float v) { return P2{ v * 0.7f, u * 2.0f * half }; }, [&](const V3&) { return V3(0, 0, 1); });
    for (int side = -1; side <= 1; side += 2)
    {
        b.mat = Wood;
        const Frame e{ V3((float)side * half, 0, h.zF), V3(0, 0, 1), V3((float)side, 0, 0) };
        b.Panel(e, 0, depth, entY, entY + line(half), 0);
    }
    b.Slab(f, -half, half, -0.35f, depth, entY, -1);
    // Its mouldings: along the foot, and riding the crest.
    b.mat = Wood; b.NewPiece();
    {
        std::vector<P2> p = CorniceProfile(0.10f, 0.065f);
        for (P2& q : p) q.b += depth;
        b.Sweep(f, { { -half - 0.03f, entY - 0.05f }, { half + 0.03f, entY - 0.05f } }, false, p);
        std::vector<P2> crown = CorniceProfile(0.15f, 0.16f);
        for (P2& q : crown) q.b += depth - 0.01f;
        std::vector<P2> path;
        const int cuts = 96;
        for (int k = 0; k <= cuts; k++) { const float x = Mix(-half - 0.05f, half + 0.05f, (float)k / cuts); path.push_back({ x, entY + line(x) - 0.03f }); }
        b.Sweep(f, path, false, crown);
        // Closing its top, back to the wall.
        b.Surface(cuts, 2, [&](float u, float v) { const float x = Mix(-half - 0.05f, half + 0.05f, u); return V3(x, entY + line(x) + 0.118f, h.zF + Mix(0.0f, depth + 0.14f, v)); },
                  [&](float u, float v) { return P2{ v * 0.3f, u * 2.0f * half }; }, [&](const V3&) { return V3(0, 1, 0); });
        // A gilt rope along the foot.
        b.mat = Gold;
        std::vector<V3> rope;
        for (int k = 0; k <= 80; k++) rope.push_back(V3(Mix(-half, half, (float)k / 80), entY + 0.075f, h.zF + depth + 0.022f));
        b.Tube(rope, false, 0.012f, 7);
    }
    // The swags: catenary folds between gathered jabots, with a bullion fringe.
    const int swags = 5;
    const float sw = 2.0f * (o + 0.12f) / (float)swags, drop = entY - h.top - 0.02f;
    for (int k = 0; k < swags; k++)
    {
        const float x0 = -(o + 0.12f) + (float)k * sw;
        auto swag = [&](float u, float v)
        {
            const float belly = std::pow(Max(4.0f * u * (1.0f - u), 0.0f), 0.72f);
            const float y = entY - 0.02f - v * drop * (0.36f + 0.58f * belly) - 0.03f * belly * std::sin(kPi * v);
            const float folds = std::pow(std::fabs(std::sin(kPi * (v * 4.5f + 0.12f * std::sin(7.0f * u + (float)k)))), 0.75f);
            const float z = h.zF + 0.045f + 0.085f * belly * std::sin(kPi * Min(v * 0.62f + 0.12f, 1.0f)) + 0.030f * folds * (0.35f + 0.65f * belly);
            return V3(Mix(x0 - 0.03f, x0 + sw + 0.03f, u), y, z);
        };
        b.mat = Curtain; b.NewPiece();
        b.Surface(44, 44, swag, [&](float u, float v) { return P2{ u * sw, v * 0.6f }; }, [&](const V3&) { return V3(0, 0, 1); });
        b.mat = Gold;
        b.Surface(120, 2, [&](float u, float v)
        {
            const V3 e = swag(u, 1.0f);
            return V3(e.x, e.y + 0.012f - 0.052f * v, e.z + 0.004f + 0.006f * std::sin(u * 60.0f * 2.0f * kPi) * v);
        }, [&](float u, float v) { return P2{ u * sw, v * 0.05f }; }, [&](const V3&) { return V3(0, 0, 1); });
    }
    for (int k = 0; k <= swags; k++)
    {
        const float x = -(o + 0.12f) + (float)k * sw, len = (k == 0 || k == swags) ? drop + 0.42f : drop * 0.98f, w = (k == 0 || k == swags) ? 0.105f : 0.075f;
        const float shift = k == 0 ? -0.05f : (k == swags ? 0.05f : 0.0f);
        b.mat = Curtain; b.NewPiece();
        auto jabot = [&](float u, float v)
        {
            const float q = 2.0f * u - 1.0f, flare = Mix(0.62f, 1.05f, v), end = len * (1.0f - 0.32f * std::fabs(q));
            return V3(x + shift + q * w * flare, entY - 0.01f - v * end, h.zF + 0.125f + 0.022f * std::cos(q * 3.0f * kPi) * Mix(0.5f, 1.0f, v) + 0.03f * (1.0f - q * q));
        };
        b.Surface(26, 14, jabot, [&](float u, float v) { return P2{ u * 0.3f, v * len }; }, [&](const V3&) { return V3(0, 0, 1); });
        b.mat = Gold;
        b.Surface(26, 1, [&](float u, float v) { const V3 e = jabot(u, 1.0f); return V3(e.x, e.y + 0.012f - 0.05f * v, e.z + 0.004f); },
                  [&](float u, float v) { return P2{ u * 2.0f * w, v * 0.05f }; }, [&](const V3&) { return V3(0, 0, 1); });
        b.Cushion(V3(0.030f, 0.030f, 0.020f), 0.019f, 0, 2, [&](const V3& p) { return p + V3(x + shift, entY - 0.035f, h.zF + 0.185f); });
    }
    // The stage: a shelf under the screen and a panelled front.
    const float shelf = h.bottom, stage = 0.10f;
    b.mat = Wood; b.NewPiece();
    b.Panel(f, -colIn - 0.02f, colIn + 0.02f, h.floor, shelf, stage);
    b.Slab(f, -colIn, colIn, -h.zF - 0.07f, stage + 0.05f, shelf + 0.052f, 1, 0.2f);
    {
        std::vector<P2> p = CorniceProfile(0.10f, 0.055f);
        for (P2& q : p) q.b += stage;
        b.Sweep(f, { { -colIn, shelf - 0.048f }, { colIn, shelf - 0.048f } }, false, p);
        b.Sweep(f, { { -colIn, h.floor }, { colIn, h.floor } }, false, { { 0, stage + 0.03f }, { 0.09f, stage + 0.03f }, { 0.105f, stage + 0.022f }, { 0.12f, stage } });
    }
    const int panels = std::max(5, (int)std::lround(2.0f * colIn / 0.95f));
    const float pw = 2.0f * colIn / (float)panels;
    for (int k = 0; k < panels; k++)
        b.Fielded(f, -colIn + (float)k * pw + 0.05f, -colIn + (float)(k + 1) * pw - 0.05f, h.floor + 0.16f, shelf - 0.07f, stage);
}

// The floor, the terraces with their curved, brass-nosed edges, and the aisles' steps.
inline float AisleAt(const Hall& h) { return 0.5f * kSeatPitch * (float)kSeatsPerRow + 0.24f + std::fabs(h.cx); }

inline void BuildFloor(Builder& b, const Hall& h)
{
    const int nx = 84;
    const float hw = h.hell ? h.hw - 0.68f : h.hw;          // (Hell's floor stops at its lava)
    for (int k = -1; k < kRows; k++)
    {
        const float y = k < 0 ? h.floor : h.t0 + (float)k * h.riser;
        b.mat = Carpet; b.NewPiece();
        auto front = [&](float x) { return k < 0 ? h.zF - 0.25f : h.Edge(k, x); };
        auto rear = [&](float x) { return k + 1 < kRows ? h.Edge(k + 1, x) + 0.02f : h.zB; };
        const int nz = std::max(4, (int)((rear(0) - front(0)) / 0.075f));
        b.Surface(nx, nz, [&](float u, float v) { const float x = Mix(-hw, hw, u); return V3(x, y, Mix(front(x), rear(x), v)); },
                  [&](float u, float v) { const float x = Mix(-hw, hw, u); return P2{ x, Mix(front(x), rear(x), v) }; }, [&](const V3&) { return V3(0, 1, 0); });
        if (k < 0) continue;
        const float below = k == 0 ? h.floor : y - h.riser;
        b.Surface(nx, 4, [&](float u, float v) { const float x = Mix(-hw, hw, u); return V3(x, Mix(below, y - 0.012f, v), h.Edge(k, x)); },
                  [&](float u, float v) { return P2{ Mix(-hw, hw, u), v * (y - below) }; }, [&](const V3&) { return V3(0, 0, -1); });
        // The nosing, and the light tucked under it.
        std::vector<V3> nose, glow;
        for (int i = 0; i <= nx; i++) { const float x = Mix(-hw, hw, (float)i / nx); nose.push_back(V3(x, y - 0.006f, h.Edge(k, x) - 0.004f)); }
        b.mat = Brass; b.Tube(nose, false, 0.013f, 7);
        b.mat = StepLight;
        b.Surface(nx, 1, [&](float u, float v) { const float x = Mix(-hw, hw, u); return V3(x, y - 0.034f - 0.010f * v, h.Edge(k, x) - 0.003f); },
                  [&](float u, float v) { return P2{ Mix(-hw, hw, u), v * 0.01f }; }, [&](const V3&) { return V3(0, 0, -1); });
        // The aisles' steps up to it.
        const int steps = std::max(1, (int)std::ceil((y - below) / 0.205f - 1e-3f));
        for (int side = -1; side <= 1; side += 2)
            for (int s = 1; s < steps; s++)
            {
                const float yy = below + (y - below) * (float)s / (float)steps, run = 0.30f * (float)(steps - s);
                const float xa = AisleAt(h) + 0.08f, xb = hw - 0.02f;
                auto at = [&](float u) { return (float)side * Mix(xa, xb, u); };
                b.mat = Carpet; b.NewPiece();
                b.Surface(16, 5, [&](float u, float v) { const float x = at(u); return V3(x, yy, h.Edge(k, x) - run * (1.0f - v)); },
                          [&](float u, float v) { const float x = at(u); return P2{ x, h.Edge(k, x) - run * (1.0f - v) }; }, [&](const V3&) { return V3(0, 1, 0); });
                b.Surface(16, 3, [&](float u, float v) { const float x = at(u); return V3(x, Mix(below, yy - 0.01f, v), h.Edge(k, x) - run); },
                          [&](float u, float v) { return P2{ at(u), v * (yy - below) }; }, [&](const V3&) { return V3(0, 0, -1); });
                // Its open end is closed in walnut.
                b.mat = Wood;
                b.Surface(6, 3, [&](float u, float v) { const float x = at(0); return V3(x, Mix(below, yy, v), h.Edge(k, x) - run * (1.0f - u)); },
                          [&](float u, float v) { return P2{ u * run, v * (yy - below) }; }, [&](const V3&) { return V3((float)-side, 0, 0); });
                std::vector<V3> edge;
                for (int i = 0; i <= 12; i++) { const float x = at((float)i / 12); edge.push_back(V3(x, yy - 0.006f, h.Edge(k, x) - run - 0.003f)); }
                b.mat = Brass; b.Tube(edge, false, 0.012f, 7);
            }
    }
}

// A leather recliner, its sitter's eyes over (0, kRoomSeatedEye, 0) of its own axes (z back):
// a padded back in three rolls under a head pillow, a deep cushion, a foot panel and broad
// arms with steel cup holders. Neighbours share an arm.
struct Blob;
inline void BuildHellSeat(Builder& b, const Hall& h, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);
// Where a lantern stands on the arm at the end of a row (Hell).
inline V3 LanternAt(const Hall& h, int row, int side)
{
    const float R = kRowRadius, an = (float)side * (float)(kSeatsPerRow / 2) * kSeatPitch / R, x = (float)side * 0.5f * kSeatPitch, z = 0.10f;
    return V3(h.cx + R * std::sin(an) + x * std::cos(an) + z * std::sin(an), h.t0 + (float)row * h.riser + 0.632f,
              h.z0 + (float)row * h.pitch - R * (1.0f - std::cos(an)) - x * std::sin(an) + z * std::cos(an));
}

inline void BuildNextSeat(Builder& b, const Hall& h, int row, int col);
inline void BuildHeavenSeat(Builder& b, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);
inline void BuildBarnSeat(Builder& b, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);
inline void BuildMoonSeat(Builder& b, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);
inline void BuildDungeonSeat(Builder& b, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);
inline void BuildNeonSeat(Builder& b, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);
inline void BuildXenoSeat(Builder& b, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);
inline void BuildWaifuSeat(Builder& b, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);
inline void BuildSalonSeat(Builder& b, int theme, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back);

inline void BuildSeat(Builder& b, const Hall& h, int row, int col)
{
    if (h.next) { BuildNextSeat(b, h, row, col); return; }
    const float R = kRowRadius, i = (float)(col - kSeatsPerRow / 2), an = i * kSeatPitch / R;
    const float tread = h.t0 + (float)row * h.riser, zr = h.z0 + (float)row * h.pitch;
    const V3 c(h.cx + R * std::sin(an), tread, zr - R * (1.0f - std::cos(an)));
    const float ca = std::cos(an), sa = std::sin(an);
    auto place = [&](const V3& p) { return V3(c.x + p.x * ca + p.z * sa, c.y + p.y, c.z - p.x * sa + p.z * ca); };
    const float tilt = 13.0f * kPi / 180.0f, ct = std::cos(tilt), st = std::sin(tilt);
    // The back's own axes: y up it from its foot, z behind.
    auto back = [&](const V3& p) { return place(V3(p.x, 0.40f + p.y * ct - p.z * st, 0.245f + p.y * st + p.z * ct)); };
    const float w = 0.5f * (kSeatPitch - 0.23f);
    b.mat = Leather;
    // The plinth, the seat's cushion with a welt line, and the foot panel.
    b.NewPiece();
    b.mat = Black;
    b.Cushion(V3(w + 0.05f, 0.045f, 0.36f), 0.01f, 0, 2, [&](const V3& p) { return place(p + V3(0, 0.045f, 0.02f)); });
    b.mat = Leather;
    const uint8_t hide = b.seed;
    b.Cushion(V3(w, 0.115f, 0.335f), 0.055f, 0.030f, 6, [&](const V3& p) { return place(p + V3(0, 0.355f, -0.125f)); },
              [&](const V3& p) { return p.y > 0 ? -0.010f * std::exp(-std::pow((p.z + 0.17f) / 0.012f, 2.0f)) + 0.004f * std::sin(p.x * 17.0f + 3.0f * p.z) * Smooth(0.0f, 0.2f, p.z) : 0.0f; });
    b.Cushion(V3(w - 0.004f, 0.125f, 0.05f), 0.035f, 0.018f, 5, [&](const V3& p) { return place(p + V3(0, 0.185f, -0.415f)); });
    // Behind, a skirt from the back's foot nearly to the carpet.
    b.Cushion(V3(w + 0.028f, 0.185f, 0.050f), 0.035f, 0.010f, 5, [&](const V3& p) { return place(p + V3(0, 0.225f, 0.300f)); });
    // The back: a shell, three rolls and the head pillow.
    b.Cushion(V3(w + 0.03f, 0.36f, 0.060f), 0.050f, 0.022f, 7, [&](const V3& p) { return back(p + V3(0, 0.33f, 0.115f)); },
              [&](const V3& p) { return p.z > 0 ? -0.007f * (std::exp(-std::pow((std::fabs(p.x) - 0.235f) / 0.007f, 2.0f)) + std::exp(-std::pow((p.y - 0.185f) / 0.007f, 2.0f))) : 0.0f; });
    b.Cushion(V3(w - 0.012f, 0.235f, 0.075f), 0.050f, 0.020f, 9, [&](const V3& p) { return back(p + V3(0, 0.235f, 0.0f)); },
              [&](const V3& p) { return p.z < 0 ? 0.020f * std::pow(std::fabs(std::sin(kPi * (p.y + 0.235f) / 0.1567f)), 0.55f) - 0.012f : 0.0f; });
    b.Cushion(V3(w - 0.022f, 0.105f, 0.082f), 0.066f, 0.024f, 6, [&](const V3& p) { return back(p + V3(0, 0.565f, 0.004f)); },
              [&](const V3& p) { return p.z < 0 ? -0.016f * std::exp(-p.x * p.x / 0.018f) : 0.0f; });
    // Piping round the shell.
    {
        std::vector<V3> pipe;
        const float px = w + 0.028f, y0 = 0.02f, y1 = 0.688f, r = 0.05f;
        auto corner = [&](float cx, float cy, float from) { for (int k = 0; k <= 5; k++) { const float t = from + 0.5f * kPi * (float)k / 5; pipe.push_back(back(V3(cx + r * std::cos(t), cy + r * std::sin(t), 0.132f))); } };
        corner(px - r, y0 + r, -0.5f * kPi); corner(px - r, y1 - r, 0.0f); corner(-px + r, y1 - r, 0.5f * kPi); corner(-px + r, y0 + r, kPi);
        b.Tube(pipe, true, 0.0065f, 6);
    }
    // The arms: its left one, and the row's last on the right.
    for (int side = -1; side <= 1; side += 2)
    {
        if (side > 0 && col != kSeatsPerRow - 1) continue;
        b.NewPiece(); b.seed = hide;
        const float ax = (float)side * 0.5f * kSeatPitch;
        b.mat = Leather;
        b.Cushion(V3(0.108f, 0.245f, 0.415f), 0.045f, 0.010f, 6, [&](const V3& p) { return place(p + V3(ax, 0.305f, -0.035f)); });
        b.Cushion(V3(0.117f, 0.048f, 0.425f), 0.044f, 0.012f, 6, [&](const V3& p) { return place(p + V3(ax, 0.575f, -0.040f)); });
        const V3 cup(ax, 0.632f, -0.325f);
        b.mat = Steel;
        std::vector<V3> ring;
        for (int k = 0; k < 24; k++) { const float t = 2.0f * kPi * (float)k / 24; ring.push_back(place(cup + V3(0.047f * std::cos(t), 0.004f, 0.047f * std::sin(t)))); }
        b.Tube(ring, true, 0.0075f, 7);
        b.mat = Black;
        const uint32_t centre = b.Add(place(cup + V3(0, 0.002f, 0)), V3(0, 1, 0), 0, 0);
        for (int k = 0; k < 24; k++) { const float t = 2.0f * kPi * (float)k / 24; b.Add(place(cup + V3(0.046f * std::cos(t), 0.003f, 0.046f * std::sin(t))), V3(0, 1, 0), 0, 0); }
        for (uint32_t k = 0; k < 24; k++) for (uint32_t q : { centre, centre + 1 + k, centre + 1 + (k + 1) % 24 }) b.mesh.i.push_back(q);
    }
    if (h.hell) BuildHellSeat(b, h, row, col, place, back);
    if (h.theme == ThemeHeaven) BuildHeavenSeat(b, col, place, back);
    if (h.theme == ThemeBarn) BuildBarnSeat(b, row, col, place, back);
    if (h.theme == ThemeMoon) BuildMoonSeat(b, row, col, place, back);
    if (h.theme == ThemeDungeon) BuildDungeonSeat(b, row, col, place, back);
    if (h.theme == ThemeNeon) BuildNeonSeat(b, col, place, back);
    if (h.theme == ThemeXeno) BuildXenoSeat(b, col, place, back);
    if (h.theme == ThemeWaifu) BuildWaifuSeat(b, col, place, back);
    if (Salon(h.theme)) BuildSalonSeat(b, h.theme, row, col, place, back);
}

inline void BuildHell(Builder& b, const Hall& h);
inline void BuildNext(Builder& b, const Hall& h);
inline void BuildHeaven(Builder& b, const Hall& h);
inline void BuildBarn(Builder& b, const Hall& h);
inline void BuildMoon(Builder& b, const Hall& h);
inline void BuildDungeon(Builder& b, const Hall& h);
inline void BuildNeon(Builder& b, const Hall& h);
inline void BuildXeno(Builder& b, const Hall& h);
inline void BuildWaifu(Builder& b, const Hall& h);
inline void BuildSalon(Builder& b, const Hall& h);

inline void BuildLamps(Builder& b, const Hall& h)
{
    for (const Lamp& l : h.lamps)
    {
        const float r = kLampRadius, top = h.Ceiling(l.p.x, l.p.z);
        b.mat = Globe; b.NewPiece();
        std::vector<P2> ball;
        for (int k = 0; k <= 22; k++) { const float t = kPi * (float)k / 22; ball.push_back({ r * std::sin(t), -r * std::cos(t) }); }
        // (From the bottom up the turned normal faces the axis: reversed, it faces out.)
        std::reverse(ball.begin(), ball.end());
        b.Lathe(l.p, ball, 36);
        b.mat = Brass;
        // The equator's band, the gallery that holds the glass, and the finial.
        b.Lathe(l.p, { { r + 0.001f, 0.017f }, { r + 0.011f, 0.015f }, { r + 0.013f, 0.0f }, { r + 0.011f, -0.015f }, { r + 0.001f, -0.017f } }, 36);
        b.Lathe(l.p, { { 0.012f, r + 0.13f }, { 0.018f, r + 0.10f }, { 0.030f, r + 0.085f }, { 0.024f, r + 0.07f }, { 0.050f, r + 0.045f }, { 0.074f, r + 0.018f }, { 0.080f, r - 0.012f }, { 0.076f, r - 0.024f } }, 24);
        b.Lathe(l.p, { { 0.034f, -r + 0.004f }, { 0.030f, -r - 0.008f }, { 0.012f, -r - 0.016f }, { 0.016f, -r - 0.028f }, { 0.010f, -r - 0.042f }, { 0.001f, -r - 0.050f } }, 16);
        for (int k = 0; k < 4; k++)
        {
            const float t = 0.5f * kPi * (float)k + 0.4f;
            std::vector<V3> strap;
            for (int q = 0; q <= 14; q++) { const float a = Mix(0.45f, kPi - 0.2f, (float)q / 14); strap.push_back(l.p + V3((r + 0.004f) * std::sin(a) * std::cos(t), (r + 0.004f) * std::cos(a), (r + 0.004f) * std::sin(a) * std::sin(t))); }
            b.Tube(strap, false, 0.0042f, 5);
        }
        // The chain, link by link, and the rose on the vault.
        const float from = l.p.y + r + 0.125f, link = 0.052f;
        const int links = std::max(1, (int)((top - from) / (link * 0.76f)));
        const float step = (top - from) / (float)links;
        for (int k = 0; k < links; k++)
        {
            std::vector<V3> loop;
            const bool turn = (k & 1) != 0;
            for (int q = 0; q < 12; q++)
            {
                const float a = 2.0f * kPi * (float)q / 12, across = 0.013f * std::cos(a), up = 0.5f * link * std::sin(a);
                loop.push_back(V3(l.p.x + (turn ? across : 0), from + ((float)k + 0.5f) * step + up, l.p.z + (turn ? 0 : across)));
            }
            b.Tube(loop, true, 0.0034f, 5);
        }
        b.Lathe(V3(l.p.x, top, l.p.z), { { 0.085f, 0.04f }, { 0.082f, -0.02f }, { 0.060f, -0.034f }, { 0.030f, -0.044f }, { 0.012f, -0.060f } }, 24);
    }
}

// Equal vertices become one, so that the smoothing sees one surface and the GPU's cache works.
inline void Weld(Mesh& m)
{
    struct Key { int32_t k[8]; bool operator==(const Key& o) const { return memcmp(k, o.k, sizeof(k)) == 0; } };
    struct KeyHash { size_t operator()(const Key& k) const { uint32_t h = 2166136261u; for (int32_t v : k.k) h = (h ^ (uint32_t)v) * 16777619u; return h; } };
    std::unordered_map<Key, uint32_t, KeyHash> seen;
    seen.reserve(m.v.size());
    std::vector<uint32_t> to(m.v.size());
    std::vector<Vertex> kept;
    kept.reserve(m.v.size());
    for (size_t i = 0; i < m.v.size(); i++)
    {
        const Vertex& x = m.v[i];
        const Key k{ { (int32_t)std::lround(x.p.x * 2e4f), (int32_t)std::lround(x.p.y * 2e4f), (int32_t)std::lround(x.p.z * 2e4f),
                       ((int32_t)std::lround(x.n.x * 500) + 512) * 1024 + (int32_t)std::lround(x.n.y * 500) + 512, (int32_t)std::lround(x.n.z * 500),
                       (int32_t)std::lround(x.u * 4e3f), (int32_t)std::lround(x.v * 4e3f), x.mat * 256 + x.seed } };
        const auto it = seen.emplace(k, (uint32_t)kept.size());
        if (it.second) kept.push_back(x);
        to[i] = it.first->second;
    }
    std::vector<uint32_t> idx;
    idx.reserve(m.i.size());
    for (size_t t = 0; t + 2 < m.i.size(); t += 3)
    {
        const uint32_t a = to[m.i[t]], b = to[m.i[t + 1]], c = to[m.i[t + 2]];
        if (a == b || b == c || a == c) continue;
        if (Len(Cross(kept[b].p - kept[a].p, kept[c].p - kept[a].p)) < 1e-10f) continue;
        idx.push_back(a); idx.push_back(b); idx.push_back(c);
    }
    // Who takes whose light, by the new numbers; who gives light bakes their own.
    std::vector<uint8_t> gives(kept.size(), 0);
    for (auto& q : m.like) { q = { to[q[0]], to[q[1]] }; gives[q[1]] = 1; }
    m.like.erase(std::remove_if(m.like.begin(), m.like.end(), [&](const std::array<uint32_t, 2>& q) { return gives[q[0]] != 0; }), m.like.end());
    m.v.swap(kept);
    m.i.swap(idx);
}

inline bool BuildMesh(const Hall& h, Mesh& out)
{
    if (!h.valid) return false;
    Builder b;
    if (h.hell) BuildHell(b, h);
    else if (h.next) BuildNext(b, h);
    else if (h.theme == ThemeHeaven) BuildHeaven(b, h);
    else if (h.theme == ThemeBarn) BuildBarn(b, h);
    else if (h.theme == ThemeMoon) BuildMoon(b, h);
    else if (h.theme == ThemeDungeon) BuildDungeon(b, h);
    else if (h.theme == ThemeNeon) BuildNeon(b, h);
    else if (h.theme == ThemeXeno) BuildXeno(b, h);
    else if (h.theme == ThemeWaifu) BuildWaifu(b, h);
    else if (Salon(h.theme)) BuildSalon(b, h);
    else { BuildVault(b, h); BuildSides(b, h); BuildProscenium(b, h); BuildFloor(b, h); }
    for (int r = 0; r < h.rows; r++) for (int c = 0; c < kSeatsPerRow; c++) BuildSeat(b, h, r, c);
    if (h.theme == ThemeLuxury) BuildLamps(b, h);
    Weld(b.mesh);
    // The painted sky turns down to the front wall as one plaster cove: its normals meet halfway.
    for (Vertex& v : b.mesh.v)
    {
        if (v.mat != Sky) continue;
        const bool wall = v.n.z > 0.9f;
        const float away = wall ? h.Ceiling(v.p.x, h.zF + 1e-3f) - v.p.y : v.p.z - h.zF;
        const float w = 0.5f * (1.0f - Smooth(0.0f, 1.2f, away));
        if (w > 0) v.n = Norm(v.n * (1.0f - w) + (wall ? V3(0, -1, 0) : V3(0, 0, 1)) * w);
    }
    for (const Vertex& v : b.mesh.v)
        if (!std::isfinite(v.p.x + v.p.y + v.p.z + v.n.x + v.n.y + v.n.z + v.u + v.v)) return false;
    out = std::move(b.mesh);
    // What is only light goes last, and into no ray's way.
    std::vector<uint32_t> solid;
    solid.reserve(out.i.size());
    for (size_t t = 0; t + 2 < out.i.size(); t += 3) for (int k = 0; k < 3; k++) (InLight(out.v[out.i[t]].mat) ? out.light : solid).push_back(out.i[t + k]);
    out.i.swap(solid);
    return !out.i.empty();
}

// ------------------------------------------------------------------- the ray tracer
class Bvh
{
public:
    struct Hit { float t = 0, u = 0, v = 0; uint32_t tri = 0; };

    void Build(const Mesh& m)
    {
        const uint32_t n = (uint32_t)(m.i.size() / 3);
        order_.resize(n);
        std::vector<Box> box(n);
        std::vector<V3> mid(n);
        for (uint32_t t = 0; t < n; t++)
        {
            order_[t] = t;
            for (int k = 0; k < 3; k++) box[t].Grow(m.v[m.i[3 * t + k]].p);
            mid[t] = (box[t].lo + box[t].hi) * 0.5f;
        }
        nodes_.clear();
        nodes_.reserve(n);
        nodes_.push_back(Node());
        struct Job { uint32_t node, first, count; };
        std::vector<Job> jobs{ { 0, 0, n } };
        while (!jobs.empty())
        {
            const Job j = jobs.back();
            jobs.pop_back();
            Box all, mids;
            for (uint32_t k = j.first; k < j.first + j.count; k++) { all.Grow(box[order_[k]]); mids.Grow(mid[order_[k]]); }
            Node& node = nodes_[j.node];
            node.lo = all.lo; node.hi = all.hi;
            node.first = j.first; node.count = j.count;
            if (j.count <= 4) continue;
            int bestAxis = -1, bestBin = 0;
            float best = 1e30f;
            const int bins = 12;
            for (int axis = 0; axis < 3; axis++)
            {
                const float lo = Axis(mids.lo, axis), size = Axis(mids.hi, axis) - lo;
                if (!(size > 1e-6f)) continue;
                Box bb[bins];
                uint32_t cc[bins] = {};
                for (uint32_t k = j.first; k < j.first + j.count; k++)
                {
                    const int q = std::min(bins - 1, (int)((Axis(mid[order_[k]], axis) - lo) / size * bins));
                    bb[q].Grow(box[order_[k]]); cc[q]++;
                }
                float right[bins] = {};
                Box acc;
                uint32_t count = 0;
                for (int q = bins - 1; q > 0; q--) { acc.Grow(bb[q]); count += cc[q]; right[q] = acc.Area() * (float)count; }
                acc = Box(); count = 0;
                for (int q = 0; q + 1 < bins; q++)
                {
                    acc.Grow(bb[q]); count += cc[q];
                    const float cost = acc.Area() * (float)count + right[q + 1];
                    if (count > 0 && count < j.count && cost < best) { best = cost; bestAxis = axis; bestBin = q; }
                }
            }
            if (bestAxis < 0) continue;
            const float lo = Axis(mids.lo, bestAxis), size = Axis(mids.hi, bestAxis) - lo;
            const auto split = std::partition(order_.begin() + j.first, order_.begin() + j.first + j.count,
                [&](uint32_t t) { return std::min(bins - 1, (int)((Axis(mid[t], bestAxis) - lo) / size * bins)) <= bestBin; });
            const uint32_t leftCount = (uint32_t)(split - order_.begin()) - j.first;
            if (leftCount == 0 || leftCount == j.count) continue;
            const uint32_t child = (uint32_t)nodes_.size();
            nodes_[j.node].first = child; nodes_[j.node].count = 0;
            nodes_.push_back(Node()); nodes_.push_back(Node());
            jobs.push_back({ child, j.first, leftCount });
            jobs.push_back({ child + 1, j.first + leftCount, j.count - leftCount });
        }
        tris_.resize(n);
        for (uint32_t k = 0; k < n; k++)
        {
            const uint32_t t = order_[k];
            tris_[k].a = m.v[m.i[3 * t]].p;
            tris_[k].e1 = m.v[m.i[3 * t + 1]].p - tris_[k].a;
            tris_[k].e2 = m.v[m.i[3 * t + 2]].p - tris_[k].a;
            tris_[k].mat = m.v[m.i[3 * t]].mat;
        }
    }

    // The nearest hit before tMax; with `any`, some hit (for shadows; the globes' glass and
    // the screen cast none).
    bool Trace(const V3& o, const V3& d, float tMax, Hit& hit, bool any) const
    {
        auto one = [](float v) { return 1.0f / (std::fabs(v) > 1e-12f ? v : 1e-12f); };
        const __m128 from = _mm_setr_ps(o.x, o.y, o.z, 0), inv = _mm_setr_ps(one(d.x), one(d.y), one(d.z), 0);
        uint32_t stack[64];
        int top = 0;
        stack[top++] = 0;
        bool found = false;
        float best = tMax;
        while (top > 0)
        {
            const Node& n = nodes_[stack[--top]];
            if (Enter(n, from, inv, best) >= best) continue;
            if (n.count > 0)
            {
                for (uint32_t k = n.first; k < n.first + n.count; k++)
                {
                    const Tri& t = tris_[k];
                    if (any && (t.mat == Globe || t.mat == Screen || t.mat == Cove)) continue;
                    const V3 p = Cross(d, t.e2);
                    const float det = Dot(t.e1, p);
                    if (std::fabs(det) < 1e-14f) continue;
                    const float id = 1.0f / det;
                    const V3 s = o - t.a;
                    const float u = Dot(s, p) * id;
                    if (u < 0 || u > 1) continue;
                    const V3 q = Cross(s, t.e1);
                    const float v = Dot(d, q) * id;
                    if (v < 0 || u + v > 1) continue;
                    const float at = Dot(t.e2, q) * id;
                    if (at > 0 && at < best)
                    {
                        best = at; found = true;
                        if (any) return true;
                        hit.t = at; hit.u = u; hit.v = v; hit.tri = order_[k];
                    }
                }
                continue;
            }
            const float a = Enter(nodes_[n.first], from, inv, best), b = Enter(nodes_[n.first + 1], from, inv, best);
            const uint32_t nearer = a <= b ? n.first : n.first + 1, farther = a <= b ? n.first + 1 : n.first;
            if (Max(a, b) < best && top < 63) stack[top++] = farther;
            if (Min(a, b) < best && top < 63) stack[top++] = nearer;
        }
        return found;
    }

private:
    struct Box
    {
        V3 lo{ 1e30f, 1e30f, 1e30f }, hi{ -1e30f, -1e30f, -1e30f };
        void Grow(const V3& p) { lo = { Min(lo.x, p.x), Min(lo.y, p.y), Min(lo.z, p.z) }; hi = { Max(hi.x, p.x), Max(hi.y, p.y), Max(hi.z, p.z) }; }
        void Grow(const Box& b) { if (b.lo.x <= b.hi.x) { Grow(b.lo); Grow(b.hi); } }
        float Area() const { if (lo.x > hi.x) return 0; const V3 s = hi - lo; return s.x * s.y + s.y * s.z + s.z * s.x; }
    };
    struct Node { V3 lo; uint32_t first = 0; V3 hi; uint32_t count = 0; };
    static_assert(sizeof(Node) == 32, "Enter loads four floats from lo and from hi");
    struct Tri { V3 a, e1, e2; uint8_t mat = 0; };
    static float Axis(const V3& v, int k) { return k == 0 ? v.x : (k == 1 ? v.y : v.z); }
    // Where the ray enters the node, or 1e30 if it misses it before `best`.
    static float Enter(const Node& n, __m128 o, __m128 inv, float best)
    {
        // (A node is eight floats: the count and first beside lo and hi leave w to be masked.)
        const __m128 a = _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(&n.lo.x), o), inv), b = _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(&n.hi.x), o), inv);
        const __m128 lo = _mm_min_ps(a, b), hi = _mm_max_ps(a, b);
        const __m128 in = _mm_max_ss(_mm_max_ss(lo, _mm_shuffle_ps(lo, lo, 1)), _mm_max_ss(_mm_shuffle_ps(lo, lo, 2), _mm_setzero_ps()));
        const __m128 out = _mm_min_ss(_mm_min_ss(hi, _mm_shuffle_ps(hi, hi, 1)), _mm_min_ss(_mm_shuffle_ps(hi, hi, 2), _mm_set_ss(best)));
        return _mm_comile_ss(in, out) ? _mm_cvtss_f32(in) : 1e30f;
    }
    std::vector<Node> nodes_;
    std::vector<uint32_t> order_;
    std::vector<Tri> tris_;
};

static const float kLampRadiance = 1.0f;                    // the bake's lamps: the shader scales them
static const V3 kCoveColour(0.10f, 0.32f, 1.0f);            // the cove lights' blue, relative to the lamps'
static const float kCovePower = 0.052f;
static const V3 kFire(1.0f, 0.215f, 0.036f);                 // Hell's fires (its shader has the same)
static const float kInlay = 0.075f;                         // from a step's edge to the glowing line let into it
static const float kHotEdge = 0.0080f;                      // the glowing edge under Hell's steps

// Every vertex's light, traced over the CPU's threads. `rays` gather rays a vertex and bounce.
// Everything is kept as irradiance / pi: times an albedo it is a radiance. False if cancelled.
inline bool BakeLight(const Hall& h, Mesh& m, const Bvh& bvh, int rays, const std::atomic<bool>* cancel = nullptr)
{
    const int n = (int)m.v.size();
    const float lift = 0.004f;
    const float lampArea = kPi * kLampRadius * kLampRadius;
    struct Light { V3 lamp, bounce, sky; };
    const std::vector<Glow> glows = h.hell ? HellGlows(h) : (h.next ? NextGlows(h) : h.theme == ThemeHeaven ? HeavenGlows(h) : h.theme == ThemeBarn ? BarnGlows(h) : h.theme == ThemeMoon ? MoonGlows(h) : h.theme == ThemeDungeon ? DungeonGlows(h) : h.theme == ThemeNeon ? NeonGlows(h) : h.theme == ThemeXeno ? XenoGlows(h) : h.theme == ThemeWaifu ? WaifuGlows(h) : Salon(h.theme) ? SalonGlows(h) : std::vector<Glow>());
    const Air& air = AirOf(h.theme);
    const bool lit = Skylit(h.theme);
    const V3 sun = SunOf(air), hot = h.hell ? V3(1.0f, 0.11f, 0.012f) : (h.theme == ThemeNeon || h.theme == ThemeWaifu ? air.second : Salon(h.theme) ? SalonEdge(h.theme) : V3(1.0f, 0.55f, 0.22f)) * air.hot, inlaid = h.hell ? hot : air.inlay;
    const float beside = h.hell ? 0.7f : 0.35f;
    const V3 lampTint = h.hell ? kFire : V3(1, 1, 1);
    // Vertices that take another's light.
    std::vector<uint8_t> borrows(n, 0);
    for (const auto& q : m.like) borrows[q[0]] = 1;
    // Direct light: the globes as spheres, the coves as small upward panels, the screen's halves
    // as grids of patches.
    ParallelFor(n, 256, [&](int i)
    {
        Report(0.10f, 0.30f, i, n);
        Vertex& x = m.v[i];
        x.lamp = x.bounce = x.sky = V3(); x.left = x.right = 0;
        if (Outdoors(x.mat) || InLight(x.mat) || borrows[i]) return;
        const V3 o = x.p + x.n * lift;
        Bvh::Hit hit;
        for (size_t l = 0; l < h.lamps.size(); l++)
        {
            float seen = 0;
            const int taps = 4;
            for (int s = 0; s < taps; s++)
            {
                // Points on the disc the globe shows, turned from vertex to vertex.
                const float a = 2.0f * kPi * (Hash01((uint32_t)i, (uint32_t)l, 5) + (float)s / taps), rr = kLampRadius * (s & 1 ? 0.85f : 0.45f);
                V3 to = h.lamps[l].p - o;
                const V3 w = Norm(to), t = Norm(Cross(w, std::fabs(w.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), bb = Cross(w, t);
                to = to + t * (rr * std::cos(a)) + bb * (rr * std::sin(a));
                const float d = Len(to);
                const V3 dir = to * (1.0f / d);
                const float c = Dot(dir, x.n);
                if (c <= 0) continue;
                if (x.mat != Globe && bvh.Trace(o, dir, d - kLampRadius * 1.15f, hit, true)) continue;
                seen += c * lampArea / Max(d * d, kLampRadius * kLampRadius);
            }
            x.lamp += (lit ? (h.lamps[l].power < 0 ? air.second : air.warm) : lampTint) * (std::fabs(h.lamps[l].power) * kLampRadiance * seen / (float)taps / kPi);
        }
        for (size_t g = 0; g < glows.size(); g++)
        {
            const Glow& w = glows[g];
            const V3 at = w.p + V3(0, 0, (Hash01((uint32_t)i, (uint32_t)g, 21) - 0.5f) * w.spread), to = at - o;
            const float d2 = Max(Dot(to, to), 1e-4f), d = std::sqrt(d2);
            const V3 dir = to * (1.0f / d);
            const float cs = Dot(dir, x.n), cq = Dot(w.n, w.n) > 0 ? -Dot(dir, w.n) : 1.0f;
            if (cs <= 0 || cq <= 0) continue;
            const float e = cs * cq * w.area / (d2 + w.area / kPi) / kPi;
            if (e * Max(w.light.x, w.light.z) < 1.5e-5f || (d > 0.10f && bvh.Trace(o, dir, d - 0.06f, hit, true))) continue;
            x.lamp += w.light * e;
            if (w.sky) x.sky += w.light * e;
        }
        // The low sun through the glass, its edge softened by three rays.
        if (lit && Dot(x.n, sun) > 0)
            for (int s = 0; s < 3; s++)
            {
                const V3 dir = Norm(sun + V3(Hash01((uint32_t)i, s, 31) - 0.5f, Hash01((uint32_t)i, s, 32) - 0.5f, Hash01((uint32_t)i, s, 33) - 0.5f) * air.soft);
                if (!bvh.Trace(o, dir, 40.0f, hit, true)) { const V3 c = air.light * (air.sun * Dot(x.n, sun) / 3.0f); x.lamp += c; x.sky += c; }
            }
        // The hot edge under every step: a long thin light just over what it shines on.
        for (int k = 0; h.theme && k < h.rows; k++)
        {
            const float sx = Min(Max(x.p.x, -h.hw + beside), h.hw - beside), y = h.t0 + (float)k * h.riser - 0.045f;
            const V3 to = V3(sx, y, h.Edge(k, sx) - 0.012f) - o;
            const float d = Max(Len(to), 0.05f), cs = Dot(to, x.n) / d;
            if (d > 1.6f || cs <= 0 || to.z < -0.02f || to.y < -0.01f || (d > 0.06f && bvh.Trace(o, to * (1.0f / d), d - 0.03f, hit, true))) continue;
            x.lamp += hot * (kHotEdge * cs / d);
        }
        // And the glowing line let into every tread.
        for (int k = 0; h.theme && k < h.rows; k++)
        {
            const float sx = Min(Max(x.p.x, -h.hw + beside), h.hw - beside), y = h.t0 + (float)k * h.riser;
            const V3 to = V3(sx, y + 0.012f, h.Edge(k, sx) + kInlay) - o;
            const float d = Max(Len(to), 0.07f), cs = Dot(to, x.n) / d, up = -to.y / d;
            if (d > 1.6f || cs <= 0 || up <= 0 || (d > 0.06f && bvh.Trace(o, to * (1.0f / d), d - 0.03f, hit, true))) continue;
            x.lamp += inlaid * (1.1f * kHotEdge * cs * up / d);
        }
        for (const CoveLight& c : h.coves)
        {
            const V3 to = c.p - o;
            const float d = Max(Len(to), 0.05f);
            const V3 dir = to * (1.0f / d);
            const float cs = Dot(dir, x.n), up = -dir.y;
            if (cs <= 0 || up <= 0 || bvh.Trace(o, dir, d - 0.02f, hit, true)) continue;
            x.lamp += kCoveColour * (kCovePower * cs * up / (d * d + 0.02f));
        }
        const int gx = 4, gy = 3;
        const float cell = h.W * h.H / (float)(2 * gx * gy);
        for (int s = 0; s < 2 * gx * gy; s++)
        {
            const float ju = Hash01((uint32_t)i, (uint32_t)s, 11), jv = Hash01((uint32_t)i, (uint32_t)s, 12);
            const float u = ((float)(s % (2 * gx)) + ju) / (float)(2 * gx) - 0.5f, v = ((float)(s / (2 * gx)) + jv) / (float)gy - 0.5f;
            V3 q(u * h.W, v * h.H, 0), nq(0, 0, 1);
            if (h.cyl.curved)
            {
                const float phi = 2.0f * u * h.cyl.halfWrap;
                q.x = h.cyl.radius * std::sin(phi); q.z = h.cyl.radius * (1.0f - std::cos(phi));
                nq = V3(-std::sin(phi), 0, std::cos(phi));
            }
            const V3 to = q - o;
            const float d2 = Max(Dot(to, to), 1e-4f), d = std::sqrt(d2);
            const V3 dir = to * (1.0f / d);
            const float cs = Dot(dir, x.n), cq = -Dot(dir, nq);
            if (cs <= 0 || cq <= 0 || bvh.Trace(o, dir, d - 0.01f, hit, true)) continue;
            (u < 0 ? x.left : x.right) += cs * cq * cell / (d2 + cell / kPi) / kPi;
        }
    }, cancel);
    if (cancel && cancel->load()) return false;

    // What the sky and all under it send in, for whoever sees them.
    auto heaven = [&](int i) { const Vertex& x = m.v[i]; return SkyOf(air, Norm(x.p)) * (air.sky * (x.mat == Heaven ? 1.0f : 0.5f)); };
    // The bounces: every vertex gathers what the surfaces it sees send back, twice.
    std::vector<Light> total(n), gathered(n);
    for (int i = 0; i < n; i++) { const float s = m.v[i].left + m.v[i].right; const V3 up = Outdoors(m.v[i].mat) ? heaven(i) : V3(); total[i] = { m.v[i].lamp + up, V3(s, s, s), m.v[i].sky + up }; }
    std::vector<Light> bounced(n);
    std::array<V3, MaterialCount> rho;
    for (int k = 0; k < MaterialCount; k++) rho[k] = Albedo(k, h.theme);
    std::array<V3, 256> painted;
    for (int k = 0; k < 256; k++) painted[(size_t)k] = Salon(h.theme) ? PaintAlbedo(k, h.theme) : V3();
    // The rays' first hits are kept, so the second bounce traces nothing.
    struct Seen { uint32_t tri; uint16_t u, v; };
    std::vector<Seen> seen((size_t)n * rays);
    std::vector<uint8_t> buried(n, 0);
    ParallelFor(n, 128, [&](int i)
    {
        Report(0.30f, 0.65f, i, n);
        Vertex& x = m.v[i];
        if (Outdoors(x.mat) || InLight(x.mat) || borrows[i]) { x.open = 1; for (int s = 0; s < rays; s++) seen[(size_t)i * rays + s] = { 0xFFFFFFFFu, 0, 0 }; return; }
        const V3 o = x.p + x.n * lift;
        const V3 t = Norm(Cross(x.n, std::fabs(x.n.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), bb = Cross(x.n, t);
        const float turn = Hash01((uint32_t)i, 3), slip = Hash01((uint32_t)i, 4);
        float open = 0;
        int behind = 0;
        for (int s = 0; s < rays; s++)
        {
            const float r2 = ((float)s + slip) / (float)rays, a = 2.0f * kPi * (turn + (float)s * 0.61803399f), r = std::sqrt(r2);
            const V3 dir = t * (r * std::cos(a)) + bb * (r * std::sin(a)) + x.n * std::sqrt(Max(1.0f - r2, 0.0f));
            Bvh::Hit hit;
            Seen& out = seen[(size_t)i * rays + s];
            out = { 0xFFFFFFFFu, 0, 0 };
            if (bvh.Trace(o, dir, 1e5f, hit, false)) { out = { hit.tri, (uint16_t)(hit.u * 65535.0f), (uint16_t)(hit.v * 65535.0f) }; open += Sat(hit.t / 1.2f);
                const V3 facing = m.v[m.i[3 * hit.tri]].n + m.v[m.i[3 * hit.tri + 1]].n + m.v[m.i[3 * hit.tri + 2]].n;
                if (hit.t < 0.6f && Dot(facing, dir) > 0.05f) behind++;
            }
            else open += 1.0f;
        }
        x.open = open / (float)rays;
        buried[i] = behind * 5 > rays * 2;
    }, cancel);
    if (cancel && cancel->load()) return false;
    for (const auto& q : m.like)
    {
        Vertex& to = m.v[q[0]]; const Vertex& from = m.v[q[1]];
        to.lamp = from.lamp; to.sky = from.sky; to.left = from.left; to.right = from.right; to.open = from.open; buried[q[0]] = buried[q[1]];
    }
    // A vertex inside another piece (the wall behind a raised panel, a tread under a riser) sees
    // only backs: its darkness would spread over the triangle's visible part. It takes the mean
    // light of its neighbours in the open instead, here and after every bounce.
    std::vector<std::array<uint32_t, 2>> shore;     // buried, neighbour; in rings outwards from the open
    {
        std::vector<uint8_t> dark(buried);
        for (int ring = 0; ring < 6; ring++)
        {
            const size_t from = shore.size();
            for (size_t t = 0; t + 2 < m.i.size(); t += 3)
                for (int k = 0; k < 3; k++)
                {
                    const uint32_t a = m.i[t + k], b = m.i[t + (k + 1) % 3];
                    if (dark[a] && !dark[b]) shore.push_back({ a, b });
                    if (dark[b] && !dark[a]) shore.push_back({ b, a });
                }
            if (shore.size() == from) break;
            for (size_t q = from; q < shore.size(); q++) dark[shore[q][0]] = 0;
            std::sort(shore.begin() + from, shore.end());
        }
    }
    auto surface = [&](auto& values, auto add, auto store)
    {
        for (size_t q = 0; q < shore.size();)
        {
            const uint32_t a = shore[q][0];
            auto sum = values[shore[q][1]];
            size_t e = q + 1;
            for (; e < shore.size() && shore[e][0] == a; e++) add(sum, values[shore[e][1]]);
            store(values[a], sum, 1.0f / (float)(e - q));
            q = e;
        }
    };
    auto lightAdd = [](Light& a, const Light& b) { a.lamp += b.lamp; a.bounce += b.bounce; a.sky += b.sky; };
    auto lightStore = [](Light& to, const Light& a, float w) { to = { a.lamp * w, a.bounce * w, a.sky * w }; };
    surface(m.v, [](Vertex& a, const Vertex& b) { a.lamp += b.lamp; a.sky += b.sky; a.left += b.left; a.right += b.right; a.open += b.open; },
            [](Vertex& to, const Vertex& a, float w) { to.lamp = a.lamp * w; to.sky = a.sky * w; to.left = a.left * w; to.right = a.right * w; to.open = a.open * w; });
    for (int i = 0; i < n; i++) { const float s = m.v[i].left + m.v[i].right; const V3 up = Outdoors(m.v[i].mat) ? heaven(i) : V3(); total[i] = { m.v[i].lamp + up, V3(s, s, s), m.v[i].sky + up }; }
    for (int bounce = 0; bounce < 3; bounce++)
    {
        ParallelFor(n, 512, [&](int i)
        {
            Light g;
            if (borrows[i]) return;
            for (int s = 0; s < rays; s++)
            {
                const Seen& q = seen[(size_t)i * rays + s];
                if (q.tri == 0xFFFFFFFFu) continue;
                const uint32_t a = m.i[3 * q.tri], b = m.i[3 * q.tri + 1], c = m.i[3 * q.tri + 2];
                const float qu = q.u * (1.0f / 65535.0f), qv = q.v * (1.0f / 65535.0f), w = 1.0f - qu - qv;
                const V3& albedo = m.v[a].mat == Painted ? painted[m.v[a].seed] : rho[m.v[a].mat];
                g.lamp += (total[a].lamp * w + total[b].lamp * qu + total[c].lamp * qv) * albedo;
                g.sky += (total[a].sky * w + total[b].sky * qu + total[c].sky * qv) * albedo;
                g.bounce += (total[a].bounce * w + total[b].bounce * qu + total[c].bounce * qv) * albedo;
            }
            gathered[i] = { g.lamp * (1.0f / (float)rays), g.bounce * (1.0f / (float)rays), g.sky * (1.0f / (float)rays) };
        }, cancel);
        if (cancel && cancel->load()) return false;
        for (const auto& q : m.like) gathered[q[0]] = gathered[q[1]];
        surface(gathered, lightAdd, lightStore);
        for (int i = 0; i < n; i++)
        {
            const float s = m.v[i].left + m.v[i].right;
            bounced[i] = gathered[i];
            const V3 up = Outdoors(m.v[i].mat) ? heaven(i) : V3();
            total[i] = { m.v[i].lamp + gathered[i].lamp + up, V3(s, s, s) + gathered[i].bounce, m.v[i].sky + gathered[i].sky + up };
        }
    }
    // The gathered light is smooth but its samples are not: average it with the neighbours
    // on the same surface a few times. The direct light's penumbras get one gentle pass.
    std::vector<float> weight(n);
    std::vector<Light> sum(n);
    std::vector<V3> direct(n), directSum(n), beam(n), beamSum(n);
    std::vector<std::array<float, 3>> scr(n), scrSum(n);
    for (int i = 0; i < n; i++) { direct[i] = m.v[i].lamp; beam[i] = m.v[i].sky; scr[i] = { m.v[i].left, m.v[i].right, m.v[i].open }; }
    for (int pass = 0; pass < 6; pass++)
    {
        std::fill(weight.begin(), weight.end(), 1.0f);
        sum = bounced; directSum = direct; beamSum = beam; scrSum = scr;
        for (size_t t = 0; t + 2 < m.i.size(); t += 3)
            for (int k = 0; k < 3; k++)
            {
                const uint32_t a = m.i[t + k], b = m.i[t + (k + 1) % 3];
                const float w = std::pow(Max(Dot(m.v[a].n, m.v[b].n), 0.0f), 6.0f);
                for (int e = 0; e < 2; e++)
                {
                    const uint32_t p = e ? b : a, q = e ? a : b;
                    sum[p].lamp += bounced[q].lamp * w; sum[p].bounce += bounced[q].bounce * w; sum[p].sky += bounced[q].sky * w;
                    directSum[p] += direct[q] * w; beamSum[p] += beam[q] * w;
                    for (int c = 0; c < 3; c++) scrSum[p][c] += scr[q][c] * w;
                    weight[p] += w;
                }
            }
        for (int i = 0; i < n; i++)
        {
            const float w = 1.0f / weight[i];
            bounced[i] = { sum[i].lamp * w, sum[i].bounce * w, sum[i].sky * w };
            if (pass < 2) { direct[i] = directSum[i] * w; beam[i] = beamSum[i] * w; scr[i] = { scrSum[i][0] * w, scrSum[i][1] * w, scrSum[i][2] * w }; }
        }
        if (cancel && cancel->load()) return false;
    }
    for (int i = 0; i < n; i++)
    {
        Vertex& x = m.v[i];
        x.lamp = direct[i] + bounced[i].lamp;
        x.sky = beam[i] + bounced[i].sky;
        x.bounce = bounced[i].bounce;
        x.left = scr[i][0]; x.right = scr[i][1]; x.open = scr[i][2];
    }
    return true;
}

// ------------------------------------------------------------------- the textures
// Tiling textures, drawn once: colour (sRGB) with gloss in alpha, and height, which becomes a
// normal map. All repeat every kTile metres.
enum TextureLayer { TexWood = 0, TexDamask = 1, TexCarpet = 2, TexLeather = 3, TexSky = 4, TexLayers = 5 };
static const float kTile[TexLayers] = { 1.25f, 0.62f, 0.52f, 0.36f, 7.0f };
static const float kRelief[TexLayers] = { 0.0009f, 0.0010f, 0.0030f, 0.00034f, 0.0f };   // metres of height at 1
// Hell's five: rock, stone, flagstones, the same leather, lava.
static const float kHellTile[TexLayers] = { 2.30f, 1.25f, 2.30f, 0.36f, 1.70f };
static const float kHellRelief[TexLayers] = { 0.034f, 0.0085f, 0.011f, 0.00034f, 0.0f };
// The Future Room's: plates, the deck, the web, leather, cloud.
static const float kNextTile[TexLayers] = { 1.90f, 1.80f, 0.42f, 0.36f, 1.0f };
static const float kNextRelief[TexLayers] = { 0.0030f, 0.0012f, 0.0042f, 0.00034f, 0.15f };
static const float kHeavenTile[TexLayers] = { 2.60f, 1.90f, 0.55f, 0.36f, 1.0f }, kHeavenRelief[TexLayers] = { 0.0f, 0.0007f, 0.0020f, 0.00034f, 0.15f };
static const float kBarnTile[TexLayers] = { 1.35f, 0.62f, 3.60f, 0.36f, 1.0f }, kBarnRelief[TexLayers] = { 0.0060f, 0.0150f, 0.0016f, 0.00034f, 0.15f };
static const float kMoonTile[TexLayers] = { 1.60f, 1.80f, 0.40f, 0.36f, 1.0f }, kMoonRelief[TexLayers] = { 0.0040f, 0.0085f, 0.0060f, 0.00034f, 0.0f };
static const float kDungeonTile[TexLayers] = { 3.30f, 1.25f, 1.0f, 0.36f, 2.30f }, kDungeonRelief[TexLayers] = { 0.0480f, 0.0085f, 0.0010f, 0.00034f, 0.0120f };
static const float kNeonTile[TexLayers] = { 1.60f, 1.80f, 0.40f, 0.36f, 1.0f }, kNeonRelief[TexLayers] = { 0.0050f, 0.0010f, 0.0060f, 0.00034f, 0.0f };
static const float kXenoTile[TexLayers] = { 1.30f, 0.62f, 0.40f, 0.36f, 1.0f }, kXenoRelief[TexLayers] = { 0.0200f, 0.0030f, 0.0090f, 0.00040f, 0.0f };
static const float kWaifuTile[TexLayers] = { 1.60f, 0.90f, 0.40f, 0.36f, 1.0f }, kWaifuRelief[TexLayers] = { 0.0050f, 0.0040f, 0.0060f, 0.00034f, 0.0f };
static const int kTexSize = 1024;

inline float TileNoise(float x, float y, int px, int py, uint32_t seed)
{
    const float fx = std::floor(x), fy = std::floor(y);
    float a = x - fx, b = y - fy;
    a = a * a * a * (a * (a * 6 - 15) + 10); b = b * b * b * (b * (b * 6 - 15) + 10);
    auto at = [&](int i, int j) { return Hash01((uint32_t)(((i % px) + px) % px), (uint32_t)(((j % py) + py) % py), seed); };
    const int i = (int)fx, j = (int)fy;
    return Mix(Mix(at(i, j), at(i + 1, j), a), Mix(at(i, j + 1), at(i + 1, j + 1), a), b);
}
inline float TileFbm(float u, float v, int px, int py, int octaves, uint32_t seed)
{
    float s = 0, w = 0.5f, total = 0;
    for (int o = 0; o < octaves; o++) { s += w * TileNoise(u * px, v * py, px, py, seed + (uint32_t)o); total += w; w *= 0.5f; px *= 2; py *= 2; }
    return s / total;
}

struct Texel { V3 colour; float gloss = 0, height = 0; };

inline Texel WoodTexel(float u, float v)
{
    // Quarter figure: long wavering growth lines up the board, pores, and a slow ribbon sheen.
    const float bend = TileFbm(u, v, 3, 1, 4, 100) - 0.5f, slow = TileFbm(u, v, 2, 1, 2, 140);
    const float g = u * 34.0f + 7.0f * bend;
    const float line = 0.5f + 0.5f * std::cos(2.0f * kPi * g);
    const float late = std::pow(line, 3.0f);
    const float fibre = TileFbm(u + 0.004f * bend, v, 210, 5, 3, 170), fine = TileNoise(u * 512, v * 11, 512, 11, 180);
    const float pore = Smooth(0.79f, 0.93f, TileNoise(u * 340, v * 14, 340, 14, 190)) * (0.45f + 0.55f * late);
    const float ribbon = TileFbm(u, v, 5, 3, 3, 200);
    float t = 0.42f + 0.34f * (fibre - 0.5f) + 0.12f * (fine - 0.5f) - 0.13f * late * (0.4f + slow) + 0.42f * (ribbon - 0.5f);
    t = Sat(t + 0.06f);
    const V3 dark(0.130f, 0.042f, 0.011f), midc(0.440f, 0.180f, 0.043f), light(0.700f, 0.345f, 0.100f);
    V3 c = t < 0.5f ? Mix(dark, midc, t * 2.0f) : Mix(midc, light, t * 2.0f - 1.0f);
    c = c * (1.0f - 0.55f * pore);
    return { c, 0.72f + 0.2f * (fibre - 0.5f) - 0.3f * pore, 0.5f + 0.25f * (fibre - 0.5f) - 0.5f * pore };
}

inline float Petal(float x, float y, float cx, float cy, float an, float L, float w)
{
    const float c = std::cos(an), s = std::sin(an), dx = x - cx, dy = y - cy, a = (dx * c + dy * s) / L, b = (-dx * s + dy * c);
    if (a <= 0 || a >= 1) return -1.0f;
    return w * std::pow(std::sin(kPi * std::pow(a, 0.75f)), 0.8f) - std::fabs(b);
}

inline float DamaskMotif(float x, float y)
{
    // Pomegranates in an ogee lattice, each row half a step along; x mirrored, x and y in [-0.5, 0.5].
    x = std::fabs(x);
    float d = -1.0f;
    auto add = [&](float v) { d = Max(d, v); };
    auto veined = [](float v, float gap) { return Min(v, Max(gap - v, v - gap - 0.0045f)); };     // a leaf with a line drawn inside its edge
    // The fruit, in the widest part of the lattice: a fan of petals, its heart and its calyx.
    const float cy = 0.150f;
    for (int k = 3; k >= 0; k--)
    {
        const float an = 0.5f * kPi - 0.46f * (float)k, L = 0.235f - 0.028f * (float)k, w = 0.040f - 0.003f * (float)k;
        const float leaf = Petal(x, y, 0.0f, cy, an, L, w);
        if (leaf > -0.006f) d = leaf > 0 ? veined(leaf, 0.011f) : leaf;     // each petal lies over the last, a line apart
    }
    const float heart = 0.046f - std::hypot(x, y - cy - 0.012f);
    if (heart > -0.007f) d = veined(heart, 0.014f);
    // Leaves curling down either side of its stem.
    for (int k = 0; k < 2; k++) add(veined(Petal(x + 0.35f * (y - cy) * (y - cy), y, 0.012f, cy - 0.045f - 0.055f * (float)k, -0.10f - 0.42f * (float)k, 0.215f - 0.075f * (float)k, 0.027f - 0.004f * (float)k), 0.010f));
    add(Min(0.0065f - x, Min(cy - 0.03f - y, y + 0.17f)));
    // A rosette where the lattice pinches.
    const float ry = y + 0.25f, rr = std::hypot(x, ry), ra = std::atan2(ry, x);
    const float rose = 0.047f + 0.012f * std::cos(8.0f * ra) - rr;
    if (rose > -0.007f) d = veined(rose, 0.014f);
    // The lattice: a scalloped ribbon between two cords.
    const float slope = 0.205f * 2.0f * kPi * std::cos(2.0f * kPi * y), ogee = 0.25f + 0.205f * std::sin(2.0f * kPi * y);
    const float band = std::fabs(x - ogee) / std::sqrt(1.0f + slope * slope);
    if (rose < -0.007f)
    {
        add(0.0085f + 0.0045f * std::cos(2.0f * kPi * y * 26.0f) - band);
        add(0.0035f - std::fabs(band - 0.0225f));
    }
    return d;
}

inline Texel DamaskTexel(float u, float v)
{
    const float d0 = DamaskMotif(Frac(u + 0.5f) - 0.5f, Frac(v + 0.5f) - 0.5f), d1 = DamaskMotif(Frac(u) - 0.5f, Frac(v) - 0.5f);
    const float m = Smooth(-0.0022f, 0.0022f, Max(d0, d1));
    const float weft = 0.5f + 0.5f * std::cos(2.0f * kPi * v * 170.0f), warp = 0.5f + 0.5f * std::cos(2.0f * kPi * u * 170.0f);
    const float slub = TileNoise(u * 60, v * 380, 60, 380, 300) - 0.5f;
    // Satin figure on a matt ground.
    V3 c = Mix(V3(0.165f, 0.0070f, 0.0110f), V3(0.520f, 0.026f, 0.030f), m);
    c = c * (1.0f + 0.16f * slub + 0.07f * (m > 0.5f ? weft : warp) - 0.03f);
    return { c, Mix(0.16f, 0.46f, m), 0.35f + 0.45f * m + 0.12f * weft };
}

inline Texel CarpetTexel(float u, float v)
{
    // Four by four small medallions, alternating a quatrefoil and a star, in a dotted trellis.
    const float gu = u * 4.0f, gv = v * 4.0f;
    const int cu = (int)std::floor(gu), cv = (int)std::floor(gv);
    const float x = gu - (float)cu - 0.5f, y = gv - (float)cv - 0.5f, r = std::hypot(x, y), an = std::atan2(y, x);
    const bool odd = ((cu + cv) & 1) != 0;
    const float shape = odd ? 0.215f + 0.075f * std::cos(4.0f * an) : 0.225f + 0.055f * std::cos(8.0f * an);
    const float tuft = TileNoise(u * 230, v * 230, 230, 230, 400), wool = TileFbm(u, v, 40, 40, 3, 410);
    const float wob = 0.018f * (tuft - 0.5f);
    const float body = Smooth(0.012f, -0.012f, r - shape + wob), ring = Smooth(0.013f, -0.004f, std::fabs(r - shape - 0.045f) - 0.012f + wob);
    const float heart = Smooth(0.012f, -0.012f, r - (odd ? 0.075f : 0.10f + 0.03f * std::cos(4.0f * an)) + wob);
    const float ax = 0.5f - std::fabs(x), ay = 0.5f - std::fabs(y);
    const float trellis = Smooth(0.030f, 0.012f, std::fabs(ax - ay) * 0.707f + (Min(ax, ay) > 0.24f ? 1.0f : 0.0f) + wob);
    V3 c(0.052f, 0.031f, 0.0175f);
    const V3 gold(0.560f, 0.400f, 0.200f), tan(0.300f, 0.185f, 0.088f), wine(0.120f, 0.018f, 0.014f);
    c = Mix(c, tan, 0.85f * trellis);
    c = Mix(c, gold, 0.9f * ring);
    c = Mix(c, odd ? tan : gold, body);
    c = Mix(c, odd ? gold : wine, heart);
    return { c * (0.72f + 0.56f * tuft) * (0.85f + 0.3f * wool), 0.05f, 0.25f + 0.6f * tuft + 0.15f * wool };
}

inline Texel LeatherTexel(float u, float v)
{
    // Pebbled grain: the borders between jittered cells, and soft creases.
    const int n = 150;
    const float x = u * n, y = v * n;
    const int i = (int)std::floor(x), j = (int)std::floor(y);
    float f1 = 9, f2 = 9;
    for (int dj = -1; dj <= 1; dj++)
        for (int di = -1; di <= 1; di++)
        {
            const int a = i + di, b = j + dj;
            const uint32_t wa = (uint32_t)((a + n) % n), wb = (uint32_t)((b + n) % n);
            const float px = (float)a + 0.15f + 0.7f * Hash01(wa, wb, 500), py = (float)b + 0.15f + 0.7f * Hash01(wa, wb, 501), d = std::hypot(px - x, py - y);
            if (d < f1) { f2 = f1; f1 = d; } else f2 = Min(f2, d);
        }
    const float cell = Smooth(0.02f, 0.30f, f2 - f1);
    const float warpU = u + 0.05f * (TileFbm(u, v, 4, 4, 3, 510) - 0.5f);
    const float crease = std::pow(1.0f - std::fabs(2.0f * TileFbm(warpU, v, 5, 4, 4, 520) - 1.0f), 14.0f);
    const float tone = TileFbm(u, v, 6, 6, 4, 530);
    const V3 c = V3(0.640f, 0.0310f, 0.0290f) * (0.72f + 0.14f * cell + 0.34f * tone) * (1.0f - 0.10f * crease);
    return { c, 0.66f + 0.12f * cell - 0.15f * crease, 0.42f + 0.36f * cell - 0.30f * crease + 0.9f * (tone - 0.5f) };
}

inline Texel SkyTexel(float u, float v)
{
    // The painted vault: layers of glazed cloud over deep blue. (Its stars are the shader's.)
    const float wx = TileFbm(u, v, 3, 3, 4, 600) - 0.5f, wy = TileFbm(u, v, 3, 3, 4, 620) - 0.5f;
    const float cloud = TileFbm(u + 0.16f * wx, v + 0.16f * wy, 4, 4, 7, 640), veil = TileFbm(u + 0.10f * wy, v - 0.12f * wx, 7, 7, 6, 660);
    const float c = Smooth(0.42f, 0.74f, cloud), w = Smooth(0.40f, 0.78f, veil);
    V3 col = Mix(V3(0.060f, 0.098f, 0.260f), V3(0.200f, 0.260f, 0.460f), Smooth(0.25f, 0.6f, cloud));
    col = Mix(col, V3(0.590f, 0.715f, 0.980f), 0.82f * c);
    col = Mix(col, V3(0.740f, 0.870f, 1.000f), 0.60f * w * (0.3f + 0.7f * c));
    return { col, 0.0f, cloud };
}

struct Textures
{
    // Each layer's mips, largest first, tightly packed: colour (sRGB, gloss) and normal (x, y, height).
    std::vector<std::vector<uint8_t>> colour[TexLayers], normal[TexLayers];
    std::vector<std::vector<uint8_t>> vista;        // the cloudscape of a hall that has one (room_vista.h), its mips
};

inline uint8_t ToByte(float v) { return (uint8_t)std::lround(Sat(v) * 255.0f); }
inline float EncodeSrgb(float v) { v = Sat(v); return v <= 0.0031308f ? 12.92f * v : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f; }

inline Texel RockTexel(float u, float v);
inline Texel StoneTexel(float u, float v);
inline Texel FlagTexel(float u, float v);
inline Texel LavaTexel(float u, float v);

inline Texel HullTexel(float u, float v);
inline Texel DeckTexel(float u, float v);
inline Texel WebTexel(float u, float v);
inline Texel CloudTexel(float u, float v);
inline Texel MarbleTexel(float u, float v);
inline Texel PavingTexel(float u, float v);
inline Texel GiltTexel(float u, float v);
inline Texel PlankTexel(float u, float v);
inline Texel HayTexel(float u, float v);
inline Texel RugTexel(float u, float v);
inline Texel BulkheadTexel(float u, float v);
inline Texel DeckPlateTexel(float u, float v);
inline Texel MeshTexel(float u, float v);
inline Texel AshlarTexel(float u, float v);
inline Texel RunnerTexel(float u, float v);
inline Texel SlatTexel(float u, float v);
inline Texel EbonyTexel(float u, float v);
inline Texel SinewTexel(float u, float v);
inline Texel OldBoneTexel(float u, float v);
inline Texel GratingTexel(float u, float v);
inline Texel PlushTexel(float u, float v);
inline Texel ScrollTexel(float u, float v);

inline bool HasVista(int theme);
inline bool DrawVista(std::vector<std::vector<uint8_t>>& out, int theme, const std::atomic<bool>* cancel);

inline void SalonTextures(int theme, Texel (*&carpet)(float, float), Texel (*&art)(float, float), const float*& tile, const float*& relief);
inline int TextureSize(int theme) { return theme == ThemeStudio ? 1 : kTexSize; }     // (the studio has no pictures)
inline bool DrawTextures(Textures& out, int theme, const std::atomic<bool>* cancel = nullptr)
{
    typedef Texel (*Draw)(float, float);
    struct Set { Draw draw[TexLayers]; const float* tile; const float* relief; };
    static const Set sets[Themes] = {
        { { WoodTexel, DamaskTexel, CarpetTexel, LeatherTexel, SkyTexel }, kTile, kRelief },
        { { RockTexel, StoneTexel, FlagTexel, LeatherTexel, LavaTexel }, kHellTile, kHellRelief },
        { { HullTexel, DeckTexel, WebTexel, LeatherTexel, CloudTexel }, kNextTile, kNextRelief },
        { { MarbleTexel, PavingTexel, GiltTexel, LeatherTexel, CloudTexel }, kHeavenTile, kHeavenRelief },
        { { PlankTexel, HayTexel, RugTexel, LeatherTexel, CloudTexel }, kBarnTile, kBarnRelief },
        { { BulkheadTexel, DeckPlateTexel, MeshTexel, LeatherTexel, MeshTexel }, kMoonTile, kMoonRelief },
        { { AshlarTexel, StoneTexel, RunnerTexel, LeatherTexel, FlagTexel }, kDungeonTile, kDungeonRelief },
        { { SlatTexel, EbonyTexel, MeshTexel, LeatherTexel, MeshTexel }, kNeonTile, kNeonRelief },
        { { SinewTexel, OldBoneTexel, GratingTexel, LeatherTexel, GratingTexel }, kXenoTile, kXenoRelief },
        { { SlatTexel, PlushTexel, MeshTexel, LeatherTexel, ScrollTexel }, kWaifuTile, kWaifuRelief } };
    Set set = sets[Salon(theme) ? 0 : theme];
    if (Salon(theme)) { set.draw[1] = AshlarTexel; SalonTextures(theme, set.draw[0], set.draw[4], set.tile, set.relief); set.draw[2] = MeshTexel; }
    if (HasVista(theme) && !DrawVista(out.vista, theme, cancel)) return false;
    for (int layer = 0; layer < TexLayers; layer++)
    {
        int n = TextureSize(theme);
        std::vector<Texel> level((size_t)n * n);
        Progress() = 0.74f + 0.22f * (float)layer / (float)TexLayers;
        ParallelFor(n, 8, [&](int y)
        {
            for (int x = 0; x < n; x++)
            {
                Texel t;
                // Two by two, so that fine lines start smooth.
                for (int s = 0; s < 4; s++)
                {
                    const Texel q = set.draw[layer](((float)x + 0.25f + 0.5f * (float)(s & 1)) / n, ((float)y + 0.25f + 0.5f * (float)(s >> 1)) / n);
                    t.colour += q.colour * 0.25f; t.gloss += 0.25f * q.gloss; t.height += 0.25f * q.height;
                }
                level[(size_t)y * n + x] = t;
            }
        }, cancel);
        if (cancel && cancel->load()) return false;
        std::vector<V3> slope((size_t)n * n);
        const float texel = set.tile[layer] / (float)n, k = set.relief[layer] / (2.0f * texel);
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++)
            {
                auto at = [&](int i, int j) { return level[(size_t)((j + n) % n) * n + (i + n) % n].height; };
                slope[(size_t)y * n + x] = V3(-k * (at(x + 1, y) - at(x - 1, y)), -k * (at(x, y + 1) - at(x, y - 1)), at(x, y));
            }
        out.colour[layer].clear(); out.normal[layer].clear();
        for (;;)
        {
            std::vector<uint8_t> c((size_t)n * n * 4), s((size_t)n * n * 4);
            for (size_t i = 0; i < (size_t)n * n; i++)
            {
                c[4 * i] = ToByte(EncodeSrgb(level[i].colour.x)); c[4 * i + 1] = ToByte(EncodeSrgb(level[i].colour.y)); c[4 * i + 2] = ToByte(EncodeSrgb(level[i].colour.z)); c[4 * i + 3] = ToByte(level[i].gloss);
                s[4 * i] = ToByte(0.5f + 0.5f * slope[i].x); s[4 * i + 1] = ToByte(0.5f + 0.5f * slope[i].y); s[4 * i + 2] = ToByte(slope[i].z); s[4 * i + 3] = 255;
            }
            out.colour[layer].push_back(std::move(c)); out.normal[layer].push_back(std::move(s));
            if (n == 1) break;
            const int half = n / 2;
            std::vector<Texel> next((size_t)half * half);
            std::vector<V3> nextSlope((size_t)half * half);
            for (int y = 0; y < half; y++)
                for (int x = 0; x < half; x++)
                {
                    Texel t; V3 sl;
                    for (int q = 0; q < 4; q++) { const size_t a = (size_t)(2 * y + (q >> 1)) * n + 2 * x + (q & 1); t.colour += level[a].colour * 0.25f; t.gloss += 0.25f * level[a].gloss; t.height += 0.25f * level[a].height; sl += slope[a] * 0.25f; }
                    next[(size_t)y * half + x] = t; nextSlope[(size_t)y * half + x] = sl;
                }
            level.swap(next); slope.swap(nextSlope); n = half;
        }
    }
    return true;
}

// ------------------------------------------------------------------- for the GPU
struct GpuVertex
{
    float p[3];
    int16_t n[4];           // the normal, and how open it is
    float uv[2];
    uint8_t mat[4];         // material, piece, how much of its light is the sky's
    uint16_t lamp[4];       // half floats: the lamps' light, the screen's left half
    uint16_t bounce[4];     // the screen's bounce, its right half
};
static_assert(sizeof(GpuVertex) == 48, "GpuVertex matches the input layout");

inline uint16_t ToHalf(float f)
{
    if (!(f > 0)) return 0;
    f = Min(f, 65504.0f);
    uint32_t x;
    memcpy(&x, &f, 4);
    const int e = (int)(x >> 23) - 112;
    if (e <= 0) return (uint16_t)std::lround(f * 16777216.0f);
    return (uint16_t)std::min(((uint32_t)e << 10) + ((x & 0x7FFFFFu) >> 13) + ((x >> 12) & 1u), 0x7BFFu);
}

inline void Pack(const Mesh& m, std::vector<GpuVertex>& out)
{
    out.resize(m.v.size());
    for (size_t i = 0; i < m.v.size(); i++)
    {
        const Vertex& v = m.v[i];
        GpuVertex& g = out[i];
        g.p[0] = v.p.x; g.p[1] = v.p.y; g.p[2] = v.p.z;
        auto s16 = [](float a) { return (int16_t)std::lround(Min(Max(a, -1.0f), 1.0f) * 32767.0f); };
        g.n[0] = s16(v.n.x); g.n[1] = s16(v.n.y); g.n[2] = s16(v.n.z); g.n[3] = s16(v.open);
        g.uv[0] = v.u; g.uv[1] = v.v;
        g.mat[0] = v.mat; g.mat[1] = v.seed; g.mat[3] = 0;
        const float all = v.lamp.x + v.lamp.y + v.lamp.z;
        g.mat[2] = all > 1e-9f ? (uint8_t)std::lround(255.0f * Sat((v.sky.x + v.sky.y + v.sky.z) / all)) : 0;
        g.lamp[0] = ToHalf(v.lamp.x); g.lamp[1] = ToHalf(v.lamp.y); g.lamp[2] = ToHalf(v.lamp.z); g.lamp[3] = ToHalf(v.left);
        g.bounce[0] = ToHalf(v.bounce.x); g.bounce[1] = ToHalf(v.bounce.y); g.bounce[2] = ToHalf(v.bounce.z); g.bounce[3] = ToHalf(v.right);
    }
}
} // namespace lux

#include "room_hell.h"
#include "room_next.h"
#include "room_heaven.h"
#include "room_barn.h"
#include "room_moon.h"
#include "room_dungeon.h"
#include "room_neon.h"
#include "room_xeno.h"
#include "room_waifu.h"
#include "room_salon.h"
#include "room_deco.h"
#include "room_vaulted.h"
#include "room_patriot.h"
#include "room_orient.h"
#include "room_crystal.h"
#include "room_studio.h"
#include "room_lounge.h"
#include "room_starship.h"
#include "room_salons.h"
#include "room_vista.h"
