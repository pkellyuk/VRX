#pragma once

// The luxury theatre on the GPU (room_luxury.h builds it; XLUXURY.md). Three passes a frame:
//   PATCHES  the picture's emitters (room.h) averaged into 8 x 4 patches, for what the varnish
//            and the leather mirror, and into the two halves the baked light is scaled by;
//   HALL     the mesh, 4 x MSAA, an eye at a time. The screen is drawn as a hole (alpha 0), so
//            anything in front of it hides the picture with a clean edge;
//   RESOLVE  each eye's samples averaged, and its distance kept for what the eye pass adds.
// The eye pass (xrapp5.cpp, ROOM_LUXURY) then puts the picture behind the hole.
//
// Building a hall takes seconds of CPU: LuxuryLoader does it on its own thread and hands over a
// finished scene; until then the engine shows its plain room, and the lights then come up.

#include "room_luxury.h"
#include "room_hell_shader.h"
#include "room_sky_shader.h"
#include "room_next_shader.h"
#include "room_heaven_shader.h"
#include "room_barn_shader.h"
#include "room_moon_shader.h"
#include "room_dungeon_shader.h"
#include "room_neon_shader.h"
#include "room_xeno_shader.h"
#include "room_waifu_shader.h"
#include "room_salon_shader.h"
#include "room_studio_shader.h"
#include <d3d12.h>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <wrl/client.h>

static const char* kLuxuryPatchHlsl = R"HLSL(
cbuffer C : register(b0) { uint gridX; uint gridY; uint emitters; uint pad; };
StructuredBuffer<float4> emit : register(t0);       // room.h RoomEmitter: 6 float4s, the area in [0].w, the radiance in [5]
RWTexture2D<float4> patches : register(u0);
[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (id.y < 4)
    {
        // The picture's own patches under this texel, by overlap.
        float3 sum = 0; float weight = 0;
        for (uint j = 0; j < gridY; j++)
            for (uint i = 0; i < gridX; i++)
            {
                float2 lo = float2(i, j) / float2(gridX, gridY), hi = float2(i + 1, j + 1) / float2(gridX, gridY);
                float2 a = max(lo, float2(id.xy) / float2(8, 4)), b = min(hi, float2(id.xy + 1) / float2(8, 4));
                float w = max(b.x - a.x, 0) * max(b.y - a.y, 0);
                if (w > 0) { sum += w * emit[(j * gridX + i) * 6 + 5].rgb; weight += w; }
            }
        patches[id.xy] = float4(weight > 0 ? sum / weight : 0, 1);
        return;
    }
    // The halves: all the light that leaves them, the glow's included, over the picture's area.
    if (id.x > 1) { patches[id.xy] = 0; return; }
    float3 flux = 0; float area = 0;
    for (uint k = 0; k < emitters; k++)
    {
        float4 c0 = emit[k * 6], c2 = emit[k * 6 + 2], n = emit[k * 6 + 4];
        float x = 0.5 * (c0.x + c2.x);
        if (n.w == 0 || (x < 0) != (id.x == 0)) continue;
        bool picture = k < gridX * gridY;
        flux += emit[k * 6 + 5].rgb * c0.w * (picture ? 1.0 : 0.6);
        if (picture) area += c0.w;
    }
    patches[id.xy] = float4(area > 0 ? flux / area : 0, 1);
}
)HLSL";

static const char* kLuxuryHlsl = R"HLSL(
cbuffer V : register(b0)
{
    float4 m0, m1, m2, m3;
    float4 eye;             // w: the frame's fade in, 0..1
    float4 lampColour;      // the globes' radiance; w: their level, 0..1
    float4 screen;          // width, height, radius (0: flat), half its wrap
    float4 glowRect;        // half width, half height, on, the proscenium's z
    float4 house;           // the house light, linear; w: the room's level (the Room slider), 0..1
    float4 hall;            // half width, lamps, the vault's foot, its crown
    float4 lamps[16];       // w: the light's power
    float4 misc;            // the time; Hell: the flames, the embers, the floor
    float4 head;            // the middle of both eyes
    float4 extra[4];        // the Future Room: its ring lamp; the frame's cyan ring; its sill; its ribs (NextConstants)
};
Texture2DArray<float4> colourMap : register(t0);
Texture2DArray<float4> normalMap : register(t1);
Texture2D<float4> patches : register(t2);
Texture2D<float4> glow : register(t3);
Texture2D<float4> vista : register(t4);     // the cloudscape outside (room_vista.h); nothing in the other halls
SamplerState wrap : register(s0);
SamplerState edge : register(s1);
static const float PI = 3.14159265;
static const float LAMP_R = 0.155, LAMP_AREA = 0.0754768;

// The lamps: their level (Room light) in their colour (Light colour; 1 at the default). What
// comes from outside - the sky, the sun, the moon - keeps the level the lamps have at 60%.
#define LAMPS (lampColour.rgb / 175.0)
#define DAY 0.36

struct VIn { float3 p : POSITION; float4 n : NORMAL; float2 uv : TEXCOORD; uint4 mat : MATERIAL; float4 lamp : LAMP; float4 bounce : BOUNCE; };
struct VOut
{
    float4 pos : SV_Position;
    centroid float3 p : P;
    centroid float3 n : N;
    centroid float2 uv : UV;
    centroid float4 lamp : LAMP;        // rgb: the lamps' light here, w: how open it is
    centroid float3 pic : PIC;          // the picture's light here
    nointerpolation uint2 mat : MATERIAL;
};
)HLSL" R"HLSL(
#ifdef LUXURY_VS
VOut main(VIn i)
{
    VOut o;
    float4 p = float4(i.p, 1);
    o.pos = float4(dot(m0, p), dot(m1, p), dot(m2, p), dot(m3, p));
    o.p = p.xyz; o.n = i.n.xyz; o.uv = i.uv; o.mat = i.mat.xy;
    float3 left = patches.Load(int3(0, 4, 0)).rgb, right = patches.Load(int3(1, 4, 0)).rgb;
    o.lamp = float4(i.lamp.rgb * lerp(lampColour.rgb, DAY * 175.0, i.mat.z / 255.0), i.n.w);
    o.pic = i.lamp.w * left + i.bounce.w * right + i.bounce.rgb * 0.5 * (left + right);
    return o;
}
#else

float Hash(float2 p) { float3 q = frac(float3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); }
float Lum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }

// A normal map's slopes turned to the surface, by the texture's own directions there.
float3 Bump(float3 n, float3 p, float2 uv, float2 slope)
{
    float3 dx = ddx(p), dy = ddy(p);
    float2 ux = ddx(uv), uy = ddy(uv);
    float3 a = cross(dy, n), b = cross(n, dx);
    float3 t = a * ux.x + b * uy.x, s = a * ux.y + b * uy.y;
    float k = rsqrt(max(max(dot(t, t), dot(s, s)), 1e-20));
    return normalize(n + (t * slope.x + s * slope.y) * k);
}

#ifdef SKYLIT
float3 ThemeMirror(float3 p, float3 r, float rough);
#endif
#ifdef HELL
#define GLINT_OF(c) ((c) * GLINT)
#else
#define GLINT_OF(c) (c)
#endif
// What a smooth surface mirrors along r: the picture where the ray meets it (softened by the
// roughness), else the hall itself, roughly: a dark floor, walnut, the lit vault.
float3 Mirrored(float3 p, float3 r, float rough, float3 lampHere, out float3 hallway)
{
    float up = r.y;
    float3 walls = float3(0.050, 0.021, 0.010), vault = float3(0.040, 0.058, 0.110), ground = float3(0.012, 0.007, 0.005);
#ifdef HELL
    walls = float3(0.052, 0.0125, 0.0050); vault = float3(0.034, 0.0070, 0.0030); ground = float3(0.020, 0.0050, 0.0022);
    // The streams burn low on both sides.
    walls += float3(0.16, 0.034, 0.005) * smoothstep(0.75, 0.98, abs(r.x)) * smoothstep(0.35, -0.1, abs(r.y + 0.12));
#endif
    float3 mean = lampColour.rgb * 0.055 + house.rgb;
    hallway = (up > 0 ? lerp(walls, vault, smoothstep(0.15, 0.75, up)) : lerp(walls, ground, smoothstep(0.0, 0.6, -up))) * mean;
#ifdef SKYLIT
    hallway = ThemeMirror(p, r, rough);
#endif
    if (r.z > -0.02) return hallway;
    float t = -p.z / r.z;
    if (t <= 0) return hallway;
    float2 q = p.xy + t * r.xy, half2 = 0.5 * screen.xy;
    if (screen.z > 0) q.x = screen.z * atan2(q.x, screen.z);
    float soft = max(0.04, rough * t * 0.9);
    float2 in2 = saturate((half2 - abs(q)) / soft + 0.5);
    float2 uv = float2(q.x / screen.x + 0.5, 0.5 - q.y / screen.y);
    // (The table's last row is the halves': the picture's four stop short of it.)
    float3 pic = patches.SampleLevel(edge, float2(clamp(uv.x, 0.0625, 0.9375), clamp(uv.y, 0.125, 0.875) * 0.8), 0).rgb;
    return lerp(hallway, pic, in2.x * in2.y);
}

float3 Stars(float2 q)
{
    float foot = max(max(length(ddx(q)), length(ddy(q))), 1e-5);
    float3 sum = 0;
    [unroll] for (int layer = 0; layer < 2; layer++)
    {
        float cell = layer == 0 ? 0.095 : 0.31;
        float2 g = q / cell + layer * 17.3, i = floor(g);
        float h = Hash(i + 3.1), k = Hash(i + 71.7);
        if (h > (layer == 0 ? 0.42 : 0.60)) continue;
        float2 c = 0.25 + 0.5 * float2(Hash(i + 11.9), Hash(i + 37.3));
        float d = length(g - i - c) * cell;
        float size = layer == 0 ? 0.0022 + 0.0016 * k : 0.0042 + 0.0032 * k;
        float w = max(size, 0.62 * foot);
        float shine = (layer == 0 ? 0.55 + 0.9 * k : 1.5 + 1.6 * k) * (size * size) / (w * w);
        float halo = layer == 0 ? 0 : 0.045 * exp(-d * d / (0.020 * 0.020));
        sum += (shine * exp(-d * d / (w * w)) + halo) * lerp(float3(1.0, 0.90, 0.76), float3(0.78, 0.88, 1.0), Hash(i + 5.5));
    }
    return sum;
}
)HLSL";

static const char* kLuxuryMainHlsl = R"HLSL(
float4 main(VOut i, float4 at : SV_Position) : SV_Target
{
    uint mat = i.mat.x;
    if (mat == 12) return 0;                                    // the screen: the picture shows here
    float seed = (float)i.mat.y / 255.0;
    float level = lampColour.w, room = house.w;
    float3 v = eye.xyz - i.p;
    float dist = length(v);
    v /= dist;
    float3 n = normalize(i.n);
    float2 tuv = i.uv + seed * float2(7.31, 3.77);
    float3 albedo = 0.5, emission = 0;
    float gloss = 0.3, f0 = 0.04, sheen = 0, bump = 0, coat = 1;
    float2 slope = 0;
    float3 metal = 0;

//MATERIALS
    if (mat == 0 || mat == 1)
    {
        float2 q = tuv / 1.25;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        // Every board its own tone; the carving's hollows hold old polish.
        albedo = c.rgb * lerp(0.80, 1.22, frac(seed * 13.7)) * float3(0.94, lerp(0.79, 0.87, frac(seed * 5.3)), 0.62);
        gloss = c.a; bump = 0.8; f0 = 0.045;
        if (mat == 1) { albedo *= lerp(0.55, 1.30, smoothstep(0.35, 0.95, i.lamp.w)); gloss *= 0.88; }
    }
    else if (mat == 2)
    {
        float2 q = i.uv / 0.40;
        float4 c = colourMap.Sample(wrap, float3(q, 1));
        slope = normalMap.Sample(wrap, float3(q, 1)).xy * 2 - 1;
        albedo = c.rgb * 0.68; gloss = c.a; bump = 1; sheen = 0.35; f0 = 0.035;
    }
    else if (mat == 3)
    {
        float2 q = i.uv / 0.52;
        float4 c = colourMap.Sample(wrap, float3(q, 2));
        slope = normalMap.Sample(wrap, float3(q, 2)).xy * 2 - 1;
        albedo = c.rgb * 1.25; gloss = 0.05; bump = 0.8; sheen = 0.45; coat = 0;
    }
    else if (mat == 4)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1;
        float2 big = normalMap.Sample(wrap, float3(q * 0.23 + 0.37, 3)).xy * 2 - 1;
        slope = slope * 0.8 + big * 0.5;
        albedo = c.rgb * lerp(1.12, 1.30, seed); gloss = c.a; bump = 1; f0 = 0.05;
    }
    else if (mat == 5)
    {
        float2 q = i.uv / 7.0;
        float3 a = colourMap.Sample(wrap, float3(q, 4)).rgb;
        float3 b = colourMap.Sample(wrap, float3(q.yx * 2.63 + 0.31, 4)).rgb;
        albedo = a * lerp(1.0, b / float3(0.24, 0.32, 0.56), 0.42);
        emission = Stars(i.uv) * level * room * 3.6;
        coat = 0;
    }
    else if (mat == 6 || mat == 11) { albedo = mat == 6 ? 0.02 : float3(0.36, 0.215, 0.060); metal = mat == 6 ? float3(0.80, 0.55, 0.24) : float3(0.62, 0.41, 0.15); gloss = mat == 6 ? 0.80 : 0.55;
        if (mat == 11) { float th = 0.5 + 0.5 * cos(i.uv.x * 420.0); albedo *= lerp(1, 0.55 + 0.9 * th, saturate(1 - fwidth(i.uv.x) * 90)); } }
    else if (mat == 7)
    {
        // Opal glass: fullest where you look through the most of it, warmer at its rim.
        float c = saturate(dot(n, v));
        float3 tint = lampColour.rgb / max(max(lampColour.r, lampColour.g), max(lampColour.b, 1e-4));
        float3 lit = lerp(tint, 1, 0.45) * lerp(0.62, 1.12, pow(c, 0.7));
        float on = saturate(level * room * 3.4);
        emission = lit * on;
        albedo = 0.45 * (1 - on); gloss = 0.9; f0 = 0.05;
    }
    else if (mat == 8)
    {
        // Silk velvet.
        float nap = Hash(floor(i.uv * float2(900, 300)));
        albedo = float3(0.340, 0.0105, 0.0165) * lerp(0.94, 1.06, nap); gloss = 0.32; sheen = 0.9; f0 = 0.03;
    }
    else if (mat == 9) { albedo = 0.006; coat = 0; }
    else if (mat == 10)
    {
        float weave = 0.5 + 0.5 * cos(i.uv.x * 900.0) * cos(i.uv.y * 900.0);
        albedo = float3(0.036, 0.050, 0.069) * lerp(1, 0.75 + 0.5 * weave, saturate(1 - max(fwidth(i.uv.x), fwidth(i.uv.y)) * 280)); gloss = 0.25; sheen = 0.15;
    }
    else if (mat == 13) { emission = float3(0.12, 0.36, 1.0) * level * room * 4.0; albedo = 0.1; }
    else if (mat == 14) { emission = float3(1.0, 0.50, 0.14) * level * room * 0.55; albedo = 0.1; }
    else if (mat == 15) { albedo = 0.02; metal = float3(0.62, 0.62, 0.64); gloss = 0.85; }

//MATERIALS END
    float3 bn = bump > 0 ? Bump(n, i.p, i.uv, slope * bump) : n;
    if (dot(n, v) < 0) { n = -n; bn = -bn; }
    // Gloss that the bumps under one pixel have spread is roughness (Toksvig, by the maps' mips).
    float rough = lerp(0.85, 0.14, gloss);
    float3 nx = ddx(bn), ny = ddy(bn);
    rough = sqrt(saturate(rough * rough + min(0.5 * (dot(nx, nx) + dot(ny, ny)), 0.18)));
    float alpha = rough * rough;

    // The globes, one by one: how the fine normals turn their light, and their highlights.
    float3 r = reflect(-v, bn);
    float flat0 = 1e-5, turned = 1e-5, clear = 1e-5;
#ifdef SKYLIT
    float3 spec = 0;
#else
    float spec = 0;
#endif
    float nv = max(dot(bn, v), 0.02);
    // (The sky, the carpet and the black have no polish and hardly any relief: a quarter to a half of a view.)
    uint count = coat > 0 ? (uint)hall.y : 0;
    [loop] for (uint l = 0; l < count; l++)
    {
        float3 to = lamps[l].xyz - i.p;
        float d2 = dot(to, to), d = sqrt(d2);
        float w = abs(lamps[l].w) * LAMP_AREA / max(d2, LAMP_R * LAMP_R);
        float3 L = to / d;
        float a = saturate(dot(n, L)), b = saturate(dot(bn, L));
        flat0 += w * a; turned += w * b; clear += w * a;
        // The sphere's point nearest the mirrored ray.
        float3 cr = dot(to, r) * r - to;
        float3 S = normalize(to + cr * saturate(LAMP_R / max(length(cr), 1e-4)));
        float3 hv = normalize(S + v);
        float nh = saturate(dot(bn, hv)), nl = saturate(dot(bn, S));
        float a2 = alpha * alpha, wide = saturate(alpha + LAMP_R / (3.0 * d));
        float q = nh * nh * (a2 - 1) + 1;
        float D = a2 / (PI * q * q) * (a2 / max(wide * wide, 1e-6)) ;
        float k = alpha * 0.5, G = 1.0 / ((nl * (1 - k) + k) * (nv * (1 - k) + k) * 4.0);
#ifdef SKYLIT
        spec += D * G * nl * w * saturate(a * 8.0) * LAMP_HUE(l);
#else
        spec += D * G * nl * w * saturate(a * 8.0);
#endif
    }
    // The bake knows what hides the globes from here.
    float3 lampTint = lampColour.rgb;
#ifdef HELL
    lampTint *= FIRE;
#endif
    float lampLum = Lum(i.lamp.rgb), full = clear / PI * max(Lum(lampTint), 1e-6);
    float unhidden = saturate(1.35 * lampLum / max(full, 1e-6));
    float relief = coat > 0 ? clamp(turned / flat0, 0.35, 1.7) : saturate(0.55 + 0.45 * dot(bn, n));
    float open = saturate(i.lamp.w);

    float3 E = i.lamp.rgb * lerp(1, relief, 0.75) + i.pic * lerp(1, saturate(0.5 + 0.5 * dot(bn, n)), 0.5) + house.rgb * open;
    float3 L = albedo * E;
    float rim = 1 - saturate(dot(n, v));
    L += albedo * E * sheen * 2.2 * rim * rim;

    if (coat > 0)
    {
        float3 F0 = any(metal > 0) ? metal : f0.xxx;
        float3 F = F0 + (max(1 - rough, F0) - F0) * pow(1 - nv, 5);
        float3 hallway;
        float3 mirror = Mirrored(i.p, r, rough, i.lamp.rgb, hallway);
        float occ = saturate(open * 1.25 - 0.10);
        L += F * (mirror * occ * lerp(1.0, 0.45, rough) + spec * GLINT_OF(lampColour.rgb) * unhidden);
    }
    // The ambilight falls on the proscenium round the picture.
    if (glowRect.z > 0 && i.p.z < glowRect.w + 0.5 && n.z > 0.05)
    {
        float2 g = float2(i.p.x / (2 * glowRect.x) + 0.5, 0.5 - i.p.y / (2 * glowRect.y));
        if (all(g > 0) && all(g < 1))
        {
            float3 c = glow.SampleLevel(edge, g, 0).rgb;
            c = c <= 0.04045 ? c / 12.92 : pow(max((c + 0.055) / 1.055, 0), 2.4);
            L += c * n.z * (0.18 + 0.9 * albedo) * (mat == 9 ? 0.6 : 1.0);
        }
    }
#ifdef HELL
    // (A toe: the dark stays dark between the fires.)
    if (mat == 16)
    {
        // The lava's own light, thrown up on the undersides of the rock overhead.
        float under = saturate(0.45 - bn.y), tip = smoothstep(1.35, 0.2, i.p.y) + smoothstep(0.55, 0.95, open);
        L += albedo * float3(1.0, 0.085, 0.009) * under * under * smoothstep(-0.8, 1.6, i.p.y) * smoothstep(0.30, 0.85, open) * (0.55 + 0.8 * tip) * level * (3.2 + 5.0 * smoothstep(1.2, hall.x, abs(i.p.x)));
    }
    // The eye adapts to firelight: stone, bone and bronze keep some of their own colour.
    if (mat != 16 && mat != 4 && mat != 21 && mat != 8 && mat != 3) L = lerp(L, Lum(L) * float3(1.55, 0.90, 0.62), 0.50);
    else if (mat == 16 || mat == 3) L = lerp(L, Lum(L) * float3(1.75, 0.80, 0.50), 0.32);
    L *= room * 2.3;
    L = L * (L / (L + 0.075)) * 1.10;
    L = L * (0.975 + 0.025 * sin(now * 2.3) * sin(now * 3.7 + 1.0)) + emission;
    // Smoke, lit by the lava: thicker low down and far off.
    float smoke = 1 - exp(-dist * 0.013 * (1 + 0.9 * smoothstep(1.2, -1.6, i.p.y)));
    L = lerp(L, float3(0.30, 0.026, 0.0030) * power, smoke * saturate(1.2 - emission.r));
    L *= eye.w;
#elif defined(SKYLIT)
    L = max(L, 0);
#if defined(DUNGEON)
    L = L * (L / (L + 0.052)) * 1.18;
#elif defined(XENO)
    L = L * (L / (L + 0.020)) * 1.15;
#elif defined(SALON)
    L = L * (L / (L + TOE)) * GAIN;
#elif defined(NEON) || defined(WAIFU)
    L = L * (L / (L + 0.016)) * 1.10;
#elif defined(MOON)
    L = L * (L / (L + 0.034)) * 1.12;
#elif defined(BARN)
    // (A toe, as in Hell: lamplight is deep.)
    L = L * (L / (L + 0.030)) * 1.05;
#endif
    L = L * room + emission;
    // The air holds a little of the light outside.
    if (!OUTSIDE(mat)) L = lerp(L, AIR * day, 1 - exp(-dist * AIR_THICK));
    L *= eye.w;
#else
    L = (L * room + emission) * eye.w;
#endif
    // A shoulder for the brightest parts; below it the hall is as bright as the picture's own light says.
    L = L < 0.55 ? L : 0.55 + 0.45 * (1 - exp(-(L - 0.55) / 0.45));
    // Dithered in the target's own (sRGB) steps, so that dark walls do not band.
    float3 s = L <= 0.0031308 ? 12.92 * L : 1.055 * pow(max(L, 1e-6), 1 / 2.4) - 0.055;
    s += (Hash(at.xy + 0.5) - 0.5) / 255.0;
    s = max(s, 0);
    return float4(s <= 0.04045 ? s / 12.92 : pow((s + 0.055) / 1.055, 2.4), 1);
}
#endif
)HLSL";

// The globes' glare: a soft additive disc round each, before the eye's own optics add theirs.
static const char* kLuxuryGlareHlsl = R"HLSL(
cbuffer V : register(b0)
{
    float4 m0, m1, m2, m3, eye, lampColour, screen, glowRect, house, hall;
    float4 lamps[16];
};
struct G { float4 pos : SV_Position; float2 q : Q; };
#ifdef LUXURY_VS
G main(uint id : SV_VertexID)
{
    static const float2 corner[6] = { float2(-1,-1), float2(1,-1), float2(1,1), float2(-1,-1), float2(1,1), float2(-1,1) };
    float3 c = lamps[id / 6].xyz, to = normalize(eye.xyz - c);
    float3 side = normalize(cross(float3(0, 1, 0), to)), up = cross(to, side);
    G o;
    o.q = corner[id % 6];
    float4 p = float4(c + to * 0.17 + (side * o.q.x + up * o.q.y) * 0.62, 1);
    o.pos = float4(dot(m0, p), dot(m1, p), dot(m2, p), dot(m3, p));
    return o;
}
#else
float4 main(G i) : SV_Target
{
    float r = length(i.q);
    float a = saturate(1 - r);
    float g = 0.050 * a * a + 0.16 * pow(a, 7);
    float3 tint = lampColour.rgb / max(max(lampColour.r, lampColour.g), max(lampColour.b, 1e-4));
    return float4(tint * g * saturate(lampColour.w * house.w * 2.2) * eye.w, 0);
}
#endif
)HLSL";

static const char* kLuxuryResolveHlsl = R"HLSL(
#ifdef LUXURY_VS
float4 main(uint id : SV_VertexID) : SV_Position { return float4(id == 1 ? 3 : -1, id == 2 ? 3 : -1, 0, 1); }
#else
Texture2DMS<float4> colour : register(t0);
Texture2DMS<float> depth : register(t1);
struct O { float4 c : SV_Target0; float d : SV_Target1; };
O main(float4 at : SV_Position)
{
    int2 q = int2(at.xy);
    O o;
    o.c = 0;
    [unroll] for (int s = 0; s < 4; s++) o.c += 0.25 * colour.Load(q, s);
    o.d = 0.03 / max(depth.Load(q, 0), 1e-6);
    return o;
}
#endif
)HLSL";

static const float kLuxuryNear = 0.03f;                 // metres; kLuxuryResolveHlsl's 0.03
static const DXGI_FORMAT kLuxuryColour = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, kLuxuryDistance = DXGI_FORMAT_R16_FLOAT;

struct LuxuryConstants                                  // must match cbuffer V
{
    float m[16];
    float eye[4], lampColour[4], screen[4], glowRect[4], house[4], hall[4];
    float lamps[16][4];
    float misc[4], head[4], flames[40][4];              // Hell's (kHellFireHlsl)
};

// A finished hall in the GPU's memory.
struct LuxuryScene
{
    lux::Hall hall;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertices, indices, colour, normal, vista;      // (vista: null but in a hall that has one)
    UINT vertexCount = 0, indexCount = 0, lightCount = 0;       // the triangles that only add light follow the others
    double seconds = 0;
};

// What a frame needs besides the scene.
struct LuxuryFrame
{
    float m[2][16] = {};                                // room-to-clip rows (LuxuryProjection)
    float eye[2][3] = {};
    int w = 0, h = 0;                                   // the corner of the targets drawn
    float lamp[3] = {}, level = 0;                      // the light's colour (its largest channel 1) and level 0..1
    float house[3] = {}, room = 0;                      // the house light, and the Room slider 0..1
    float fade = 1;
    float time = 0;                                     // seconds: Hell's fires move by it
    bool glow = false;
    float glowHalfW = 0, glowHalfH = 0;
    UINT gridX = 0, gridY = 0, emitters = 0;
    ID3D12Resource* emitterBuffer = nullptr;            // UNORDERED_ACCESS at rest
    ID3D12Resource* glowTexture = nullptr;              // UNORDERED_ACCESS at rest; may be null
    UINT slot = 0;                                      // which of the constants' slots is free
};

typedef std::function<bool(const char* name, const std::string& text, Microsoft::WRL::ComPtr<ID3DBlob>& out, const char* target)> LuxuryCompile;
typedef std::function<void(const std::string& line)> LuxuryLog;

// The shaders by the name and target they compile under (the shader cache's pre-warm).
struct LuxuryShader { std::string name; std::string text; const char* target; };
// A hall's sky and lamps as the bake has them (room_luxury.h Air).
inline std::string AirHlsl(int theme)
{
    const lux::Air& a = lux::AirOf(theme);
    char s[900];
    snprintf(s, sizeof(s), "static const float3 ZENITH = float3(%f, %f, %f), HORIZON = float3(%f, %f, %f), GLOW = float3(%f, %f, %f), BELOW = float3(%f, %f, %f), WARM = float3(%f, %f, %f), CYAN = float3(%f, %f, %f);\n"
             "static const float FALL = %f, TIGHT = %f, SUN_AZ = %f, SUN_EL = %f;\n#define OUTSIDE(m) (((m) >= 43 && (m) <= 47) || ((m) >= 73 && (m) <= 76) || (m) == 81)\n",
             a.zenith.x, a.zenith.y, a.zenith.z, a.horizon.x, a.horizon.y, a.horizon.z, a.glow.x * a.strong, a.glow.y * a.strong, a.glow.z * a.strong, a.below.x, a.below.y, a.below.z,
             a.warm.x, a.warm.y, a.warm.z, a.second.x, a.second.y, a.second.z, a.fall, a.tight, a.az, a.el);
    return s;
}
// The hall's pixel shader with a theme's materials in place of the theatre's.
inline std::string ThemedShader(const char* define, const char* functions, const char* materials)
{
    const std::string whole = kLuxuryMainHlsl;
    const size_t from = whole.find("//MATERIALS\n"), to = whole.find("//MATERIALS END\n");
    // (Its functions come before the last #endif's branch closes: they sit between the two parts.)
    return std::string("#define ") + define + " 1\n" + kLuxuryHlsl + functions + whole.substr(0, from) + materials + whole.substr(to);
}
static const int kSalonShaders = 28;      // where the salons' pairs begin below
inline std::vector<LuxuryShader> LuxuryShaders()
{
    const std::string vs = "#define LUXURY_VS 1\n";
    const std::string nextSky = AirHlsl(lux::ThemeNext) + kNextAirHlsl + kSkyHlsl + kNextHlsl, heavenSky = AirHlsl(lux::ThemeHeaven) + kHeavenAirHlsl + kSkyHlsl + kHeavenHlsl,
                      barnSky = AirHlsl(lux::ThemeBarn) + kBarnAirHlsl + kSkyHlsl + kBarnHlsl, moonSky = AirHlsl(lux::ThemeMoon) + kMoonAirHlsl + kSkyHlsl + kMoonHlsl,
                      dungeonSky = AirHlsl(lux::ThemeDungeon) + kDungeonAirHlsl + kSkyHlsl + kDungeonHlsl, neonSky = AirHlsl(lux::ThemeNeon) + kNeonAirHlsl + kSkyHlsl + kNeonHlsl, xenoSky = AirHlsl(lux::ThemeXeno) + kXenoAirHlsl + kSkyHlsl + kXenoHlsl,
                      waifuSky = AirHlsl(lux::ThemeWaifu) + kWaifuAirHlsl + kSkyHlsl + kWaifuHlsl;
    // The dungeon's fires: golden, and behind the four constants a hall with a sky keeps (LuxuryRenderer).
    const std::string fires = "#define FIRST_FLAME 4\n#define GLOW_HUE float3(0.60, 0.25, 0.062)\n#define FLAME_HUE float3(0.92, 1.18, 1.25)\n";
    std::vector<LuxuryShader> all = { { "luxury-patches.hlsl", kLuxuryPatchHlsl, "cs_5_0" }, { "luxury-vs.hlsl", vs + kLuxuryHlsl + kLuxuryMainHlsl, "vs_5_0" }, { "luxury-ps.hlsl", std::string(kLuxuryHlsl) + kLuxuryMainHlsl, "ps_5_0" },
             { "luxury-glare-vs.hlsl", vs + kLuxuryGlareHlsl, "vs_5_0" }, { "luxury-glare-ps.hlsl", kLuxuryGlareHlsl, "ps_5_0" },
             { "hell-ps.hlsl", ThemedShader("HELL", kHellHlsl, kHellMaterialsHlsl), "ps_5_0" }, { "hell-fire-vs.hlsl", vs + kHellFireHlsl, "vs_5_0" }, { "hell-fire-ps.hlsl", kHellFireHlsl, "ps_5_0" },
             { "luxury-resolve-vs.hlsl", vs + kLuxuryResolveHlsl, "vs_5_0" }, { "luxury-resolve-ps.hlsl", kLuxuryResolveHlsl, "ps_5_0" },
             { "next-ps.hlsl", ThemedShader("NEXT 1\n#define SKYLIT", nextSky.c_str(), kNextMaterialsHlsl), "ps_5_0" }, { "next-light-ps.hlsl", std::string("#define NEXT 1\n") + "#define SKYLIT 1\n" + kLuxuryHlsl + nextSky + kNextLightMain, "ps_5_0" },
             { "next-glare-vs.hlsl", vs + kNextGlareHlsl, "vs_5_0" }, { "next-glare-ps.hlsl", kNextGlareHlsl, "ps_5_0" },
             { "heaven-ps.hlsl", ThemedShader("HEAVEN 1\n#define SKYLIT", heavenSky.c_str(), kHeavenMaterialsHlsl), "ps_5_0" },
             { "barn-ps.hlsl", ThemedShader("BARN 1\n#define SKYLIT", barnSky.c_str(), kBarnMaterialsHlsl), "ps_5_0" }, { "barn-light-ps.hlsl", std::string("#define BARN 1\n#define SKYLIT 1\n") + kLuxuryHlsl + barnSky + kBarnLightMain, "ps_5_0" },
             { "moon-ps.hlsl", ThemedShader("MOON 1\n#define SKYLIT", moonSky.c_str(), kMoonMaterialsHlsl), "ps_5_0" },
             { "dungeon-ps.hlsl", ThemedShader("DUNGEON 1\n#define SKYLIT", dungeonSky.c_str(), kDungeonMaterialsHlsl), "ps_5_0" }, { "dungeon-light-ps.hlsl", std::string("#define DUNGEON 1\n#define SKYLIT 1\n") + kLuxuryHlsl + dungeonSky + kDungeonLightMain, "ps_5_0" },
             { "dungeon-fire-vs.hlsl", vs + fires + kHellFireHlsl, "vs_5_0" }, { "dungeon-fire-ps.hlsl", fires + kHellFireHlsl, "ps_5_0" },
             { "neon-ps.hlsl", ThemedShader("NEON 1\n#define SKYLIT", neonSky.c_str(), kNeonMaterialsHlsl), "ps_5_0" }, { "neon-light-ps.hlsl", std::string("#define NEON 1\n#define SKYLIT 1\n") + kLuxuryHlsl + neonSky + kNeonLightMain, "ps_5_0" },
             { "xeno-ps.hlsl", ThemedShader("XENO 1\n#define SKYLIT", xenoSky.c_str(), kXenoMaterialsHlsl), "ps_5_0" }, { "xeno-light-ps.hlsl", std::string("#define XENO 1\n#define SKYLIT 1\n") + kLuxuryHlsl + xenoSky + kXenoLightMain, "ps_5_0" },
             { "waifu-ps.hlsl", ThemedShader("WAIFU 1\n#define SKYLIT", waifuSky.c_str(), kWaifuMaterialsHlsl), "ps_5_0" }, { "waifu-light-ps.hlsl", std::string("#define WAIFU 1\n#define SKYLIT 1\n") + kLuxuryHlsl + waifuSky + kWaifuLightMain, "ps_5_0" } };
    // The salons: one text, a Look each.
    for (int theme = lux::ThemeDeco; theme < lux::Themes; theme++)
    {
        const std::string sky = AirHlsl(theme) + kSalonAirHlsl + SalonLook(theme) + kSkyHlsl + (theme == lux::ThemeStudio ? kStudioHlsl : kSalonHlsl), name = "salon-" + std::to_string(theme);
        all.push_back({ name + "-ps.hlsl", ThemedShader("SALON 1\n#define SKYLIT", sky.c_str(), theme == lux::ThemeStudio ? kStudioMaterialsHlsl : kSalonMaterialsHlsl), "ps_5_0" });
        all.push_back({ name + "-light-ps.hlsl", std::string("#define SALON 1\n#define SKYLIT 1\n") + kLuxuryHlsl + sky + kSalonLightMain, "ps_5_0" });
    }
    return all;
}

// Eye e's room-to-clip rows as the eye pass casts its rays (StandsProjection), depth reversed.
inline void LuxuryProjection(const CurveConstants& c, int e, float m[16])
{
    const CurveEye& v = c.eye[e];
    const float X[3] = { v.row0[0], v.row1[0], v.row2[0] }, Y[3] = { v.row0[1], v.row1[1], v.row2[1] }, Z[3] = { v.row0[2], v.row1[2], v.row2[2] };
    const float a = 2.0f / (v.tanR - v.tanL), b = -2.0f * v.tanL / (v.tanR - v.tanL) - 1.0f;
    const float cy = -2.0f / (v.tanD - v.tanU), dy = 1.0f + 2.0f * v.tanU / (v.tanD - v.tanU);
    float rows[4][3];
    for (int k = 0; k < 3; k++)
    {
        rows[0][k] = a * X[k] - b * Z[k];
        rows[1][k] = cy * Y[k] - dy * Z[k];
        rows[2][k] = 0;
        rows[3][k] = -Z[k];
    }
    for (int r = 0; r < 4; r++)
    {
        const float g = -(rows[r][0] * v.origin[0] + rows[r][1] * v.origin[1] + rows[r][2] * v.origin[2]);
        for (int k = 0; k < 3; k++) m[r * 4 + k] = rows[r][k];
        m[r * 4 + 3] = r == 2 ? kLuxuryNear : g;
    }
}

namespace lux
{
using Microsoft::WRL::ComPtr;

inline bool Committed(ID3D12Device* d, D3D12_HEAP_TYPE heap, const D3D12_RESOURCE_DESC& desc, D3D12_RESOURCE_STATES state, const D3D12_CLEAR_VALUE* clear, ComPtr<ID3D12Resource>& out)
{
    D3D12_HEAP_PROPERTIES hp{};
    hp.Type = heap;
    return SUCCEEDED(d->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &desc, state, clear, IID_PPV_ARGS(out.ReleaseAndGetAddressOf())));
}
inline D3D12_RESOURCE_DESC BufferDesc(UINT64 bytes)
{
    D3D12_RESOURCE_DESC d{};
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; d.Width = bytes; d.Height = 1; d.DepthOrArraySize = 1; d.MipLevels = 1; d.SampleDesc.Count = 1; d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    return d;
}
inline D3D12_RESOURCE_DESC TextureDesc(UINT w, UINT h, DXGI_FORMAT f, UINT16 layers, UINT16 mips, UINT samples, D3D12_RESOURCE_FLAGS flags)
{
    D3D12_RESOURCE_DESC d{};
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = w; d.Height = h; d.DepthOrArraySize = layers; d.MipLevels = mips; d.Format = f; d.SampleDesc.Count = samples; d.Flags = flags;
    return d;
}

// Copies made on a queue of the caller's own thread, waited for before it returns: the frame
// loop's command lists never carry a hall's upload.
class Uploader
{
public:
    bool Init(ID3D12Device* d)
    {
        device_ = d;
        D3D12_COMMAND_QUEUE_DESC q{};
        q.Type = D3D12_COMMAND_LIST_TYPE_COPY;
        return SUCCEEDED(d->CreateCommandQueue(&q, IID_PPV_ARGS(&queue_))) && SUCCEEDED(d->CreateCommandAllocator(q.Type, IID_PPV_ARGS(&alloc_))) &&
               SUCCEEDED(d->CreateCommandList(0, q.Type, alloc_.Get(), nullptr, IID_PPV_ARGS(&list_))) && SUCCEEDED(d->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)));
    }
    bool Buffer(const void* data, UINT64 bytes, ComPtr<ID3D12Resource>& out)
    {
        ComPtr<ID3D12Resource> up;
        void* at = nullptr;
        if (!Committed(device_, D3D12_HEAP_TYPE_DEFAULT, BufferDesc(bytes), D3D12_RESOURCE_STATE_COMMON, nullptr, out) ||
            !Committed(device_, D3D12_HEAP_TYPE_UPLOAD, BufferDesc(bytes), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, up) || FAILED(up->Map(0, nullptr, &at))) return false;
        memcpy(at, data, (size_t)bytes);
        up->Unmap(0, nullptr);
        list_->CopyBufferRegion(out.Get(), 0, up.Get(), 0, bytes);
        keep_.push_back(up);
        return true;
    }
    bool Texture(const std::vector<std::vector<uint8_t>>* layers, DXGI_FORMAT f, ComPtr<ID3D12Resource>& out) { const UINT n = (UINT)std::lround(std::sqrt((double)layers[0][0].size() / 4)); return Texture(layers, TexLayers, n, n, f, out); }
    bool Picture(const std::vector<std::vector<uint8_t>>& levels, UINT w, UINT h, DXGI_FORMAT f, ComPtr<ID3D12Resource>& out) { return Texture(&levels, 1, w, h, f, out); }
    bool Texture(const std::vector<std::vector<uint8_t>>* layers, UINT slices, UINT wide, UINT tall, DXGI_FORMAT f, ComPtr<ID3D12Resource>& out)
    {
        const UINT mips = (UINT)layers[0].size(), count = mips * slices;
        const D3D12_RESOURCE_DESC desc = TextureDesc(wide, tall, f, (UINT16)slices, (UINT16)mips, 1, D3D12_RESOURCE_FLAG_NONE);
        std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> foot(count);
        UINT64 total = 0;
        device_->GetCopyableFootprints(&desc, 0, count, 0, foot.data(), nullptr, nullptr, &total);
        ComPtr<ID3D12Resource> up;
        uint8_t* at = nullptr;
        if (!Committed(device_, D3D12_HEAP_TYPE_DEFAULT, desc, D3D12_RESOURCE_STATE_COMMON, nullptr, out) ||
            !Committed(device_, D3D12_HEAP_TYPE_UPLOAD, BufferDesc(total), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, up) || FAILED(up->Map(0, nullptr, (void**)&at))) return false;
        for (UINT s = 0; s < count; s++)
        {
            const std::vector<uint8_t>& src = layers[s / mips][s % mips];
            const UINT n = foot[s].Footprint.Width, rows = foot[s].Footprint.Height;
            for (UINT y = 0; y < rows; y++) memcpy(at + foot[s].Offset + (size_t)y * foot[s].Footprint.RowPitch, src.data() + (size_t)y * n * 4, (size_t)n * 4);
            D3D12_TEXTURE_COPY_LOCATION to{}, from{};
            to.pResource = out.Get(); to.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; to.SubresourceIndex = s;
            from.pResource = up.Get(); from.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; from.PlacedFootprint = foot[s];
            list_->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
        }
        up->Unmap(0, nullptr);
        keep_.push_back(up);
        return true;
    }
    bool Finish()
    {
        if (FAILED(list_->Close())) return false;
        ID3D12CommandList* lists[] = { list_.Get() };
        queue_->ExecuteCommandLists(1, lists);
        const HANDLE done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!done) return false;
        const bool ok = SUCCEEDED(queue_->Signal(fence_.Get(), 1)) && SUCCEEDED(fence_->SetEventOnCompletion(1, done)) && WaitForSingleObject(done, 20000) == WAIT_OBJECT_0;
        CloseHandle(done);
        return ok && fence_->GetCompletedValue() == 1;
    }
private:
    ID3D12Device* device_ = nullptr;
    ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<ID3D12CommandAllocator> alloc_;
    ComPtr<ID3D12GraphicsCommandList> list_;
    ComPtr<ID3D12Fence> fence_;
    std::vector<ComPtr<ID3D12Resource>> keep_;
};
} // namespace lux

#include "room_luxury_cache.h"

// Models and lights a hall, on the calling thread. `meshOut` and `bvhOut` (may be null) are the tests'.
inline bool BakeLuxuryHall(const lux::Hall& hall, int rays, const std::atomic<bool>* cancel, const LuxuryLog& log, LuxuryRaw& raw, lux::Mesh* meshOut = nullptr, lux::Bvh* bvhOut = nullptr)
{
    const auto t0 = std::chrono::steady_clock::now();
    auto since = [&t0]() { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    auto stopped = [cancel]() { return cancel && cancel->load(); };
    raw.hall = hall;
    lux::Tell(0.02f);
    lux::Mesh mesh;
    if (!lux::BuildMesh(hall, mesh)) { log("BakeLuxuryHall: FAIL the mesh"); return false; }
    const double meshed = since();
    lux::Tell(0.05f);
    lux::Bvh bvh;
    if (!stopped()) bvh.Build(mesh);
    const double treed = since();
    if (stopped() || !lux::BakeLight(hall, mesh, bvh, rays, cancel)) { log("BakeLuxuryHall: stopped - another hall is wanted"); return false; }
    lux::Tell(0.74f);
    lux::Pack(mesh, raw.vertices);
    raw.indices = mesh.i;
    raw.indices.insert(raw.indices.end(), mesh.light.begin(), mesh.light.end());
    raw.indexCount = (uint32_t)mesh.i.size(); raw.lightCount = (uint32_t)mesh.light.size();
    char line[256];
    snprintf(line, sizeof(line), "BakeLuxuryHall: %zu triangles, %zu vertices, %zu globes in %.2f s (mesh %.2f, tree %.2f, light %.2f at %d rays)",
             mesh.i.size() / 3, raw.vertices.size(), hall.lamps.size(), since(), meshed, treed - meshed, since() - treed, rays);
    log(line);
    if (meshOut) *meshOut = std::move(mesh);
    if (bvhOut) *bvhOut = std::move(bvh);
    return true;
}

// Puts a hall in the GPU's memory. `shared` (may be null) is an earlier scene whose pictures are
// used again; else they come from `cache` (may be null), or are drawn, and kept there.
inline std::shared_ptr<LuxuryScene> UploadLuxuryHall(ID3D12Device* device, const LuxuryRaw& raw, const LuxuryScene* shared, LuxuryCache* cache, const std::atomic<bool>* cancel, const LuxuryLog& log)
{
    auto scene = std::make_shared<LuxuryScene>();
    scene->hall = raw.hall;
    const int theme = raw.hall.theme;
    lux::Uploader up;
    if (!up.Init(device) || !up.Buffer(raw.vertices.data(), raw.vertices.size() * sizeof(lux::GpuVertex), scene->vertices) || !up.Buffer(raw.indices.data(), raw.indices.size() * 4, scene->indices))
    { log("UploadLuxuryHall: FAIL the mesh's buffers"); return nullptr; }
    if (shared && shared->colour && shared->normal && shared->hall.theme == theme) { scene->colour = shared->colour; scene->normal = shared->normal; scene->vista = shared->vista; }
    else
    {
        lux::Textures tex;
        if (theme == lux::ThemeStudio) cache = nullptr;     // (nothing worth keeping)
        if (!cache || !cache->LoadTextures(theme, tex))
        {
            if (!lux::DrawTextures(tex, theme, cancel)) { log("UploadLuxuryHall: stopped"); return nullptr; }
            if (cache && cache->On() && !cache->SaveTextures(theme, tex)) log("UploadLuxuryHall: the pictures could not be kept on disk");
        }
        if (!up.Texture(tex.colour, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, scene->colour) || !up.Texture(tex.normal, DXGI_FORMAT_R8G8B8A8_UNORM, scene->normal) ||
            (!tex.vista.empty() && !up.Picture(tex.vista, lux::kVistaW, lux::kVistaH, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, scene->vista)))
        { log("UploadLuxuryHall: FAIL the pictures"); return nullptr; }
    }
    lux::Tell(0.97f);
    if (!up.Finish()) { log("UploadLuxuryHall: FAIL the upload"); return nullptr; }
    scene->vertexCount = (UINT)raw.vertices.size(); scene->indexCount = raw.indexCount; scene->lightCount = raw.lightCount;
    return scene;
}

// Both, start to finish.
inline std::shared_ptr<LuxuryScene> BuildLuxuryScene(ID3D12Device* device, const lux::Hall& hall, int rays, const LuxuryScene* shared, const std::atomic<bool>* cancel,
                                                     const LuxuryLog& log, lux::Mesh* meshOut = nullptr, lux::Bvh* bvhOut = nullptr)
{
    const auto t0 = std::chrono::steady_clock::now();
    LuxuryRaw raw;
    if (!BakeLuxuryHall(hall, rays, cancel, log, raw, meshOut, bvhOut)) return nullptr;
    auto scene = UploadLuxuryHall(device, raw, shared, nullptr, cancel, log);
    if (!scene) return nullptr;
    scene->seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    char line[96];
    snprintf(line, sizeof(line), "BuildLuxuryScene: ready in %.2f s", scene->seconds);
    log(line);
    return scene;
}

// Halls built on a thread of their own, the last one asked for winning.
class LuxuryLoader
{
public:
    ~LuxuryLoader() { Stop(); }
    void Stop()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            quit_ = true; cancel_ = true;
        }
        wake_.notify_all();
        if (thread_.joinable()) thread_.join();
        thread_ = std::thread();
        quit_ = false;
        wanted_ = nullptr;
        ready_ = nullptr;
    }
    // Where finished halls are kept, before the first Request (`version`: this engine's name).
    void Keep(const std::filesystem::path& folder, const std::string& version) { folder_ = folder; version_ = version; }
    // `prepare` runs once, on the loader's thread, before its first hall (the shaders' compile).
    // `others` (the room's other seats) are built quietly onto the disk once `hall` is up.
    void Request(ID3D12Device* device, const lux::Hall& hall, const LuxuryLog& log, const std::function<bool()>& prepare, const std::vector<lux::Hall>& others = {})
    {
        std::lock_guard<std::mutex> lock(mutex_);
        device_ = device; log_ = log; prepare_ = prepare; forget_ = false;
        wanted_ = std::make_shared<lux::Hall>(hall); others_ = others;
        ready_ = nullptr; cancel_ = true; failed_ = false; lux::Progress() = 0.0f;
        if (!thread_.joinable()) thread_ = std::thread([this]() { Run(); });
        wake_.notify_all();
    }
    // Another environment is shown: drops what is being built, and the textures kept for the next.
    void Forget()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!thread_.joinable()) return;
        wanted_ = nullptr; ready_ = nullptr; cancel_ = true; forget_ = true; others_.clear();
        wake_.notify_all();
    }
    // The finished hall, once.
    std::shared_ptr<LuxuryScene> Take()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::shared_ptr<LuxuryScene> s = ready_;
        ready_ = nullptr;
        return s;
    }
    bool Failed() { std::lock_guard<std::mutex> lock(mutex_); return failed_; }
private:
    void Run()
    {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        lux::ThreadStart() = []() { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); };
        std::shared_ptr<LuxuryScene> last;
        LuxuryCache cache;
        cache.Open(folder_, version_);
        bool prepared = false;
        for (;;)
        {
            std::shared_ptr<lux::Hall> hall;
            ID3D12Device* device = nullptr;
            LuxuryLog log;
            std::function<bool()> prepare;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                auto called = [this]() { return quit_ || wanted_ || forget_; };
                if (others_.empty() || !cache.On()) wake_.wait(lock, called);
                else if (!wake_.wait_for(lock, std::chrono::seconds(5), called))
                {
                    // Nothing to do for a while: another seat, for when it is asked for.
                    const lux::Hall next = others_.back();
                    others_.pop_back();
                    cancel_ = false; log = log_;
                    lock.unlock();
                    Ahead(cache, next, log);
                    continue;
                }
                if (quit_) return;
                if (forget_) { forget_ = false; last = nullptr; continue; }
                prepare = prepare_;
                hall = wanted_; wanted_ = nullptr; cancel_ = false; device = device_; log = log_;
            }
            // A slider being dragged asks for many halls: wait until it rests (a kept one is quick).
            const auto t0 = std::chrono::steady_clock::now();
            if (cache.Find(*hall).empty())
            {
                std::unique_lock<std::mutex> lock(mutex_);
                if (wake_.wait_for(lock, std::chrono::milliseconds(250), [this]() { return quit_ || wanted_ || forget_; })) continue;
            }
            std::shared_ptr<LuxuryScene> scene;
            if (!prepared && prepare && !prepare())
            {
                std::lock_guard<std::mutex> lock(mutex_);
                failed_ = true;
                continue;
            }
            prepared = true;
            LuxuryRaw raw;
            bool kept = false;
            try
            {
                kept = cache.Load(*hall, raw);
                if (kept || BakeLuxuryHall(*hall, hall->theme == lux::ThemeStudio ? 32 : 64, &cancel_, log, raw)) scene = UploadLuxuryHall(device, raw, last.get(), &cache, &cancel_, log);
                if (scene)
                {
                    scene->seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                    char line[96];
                    snprintf(line, sizeof(line), "LuxuryLoader: the hall is ready in %.2f s (%s)", scene->seconds, kept ? "kept on disk" : "built");
                    log(line);
                }
            }
            catch (const std::exception& e) { log(std::string("LuxuryLoader: FAIL ") + e.what()); }
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (scene) last = scene;
                if (scene && !wanted_ && !quit_ && !forget_) ready_ = scene;
                else if (!scene && !cancel_) failed_ = true;
            }
            // (Once it shows: the viewer does not wait for the disk.)
            if (scene && !kept && cache.On()) Store(cache, raw, log);
        }
    }
    static void Store(LuxuryCache& cache, const LuxuryRaw& raw, const LuxuryLog& log)
    {
        bool ok = false;
        try { ok = cache.Save(raw); } catch (const std::exception&) {}
        if (!ok) log("LuxuryLoader: the hall could not be kept on disk");
    }
    // A hall built for later: two threads at the lowest priority, silently, stopped by any Request.
    void Ahead(LuxuryCache& cache, const lux::Hall& hall, const LuxuryLog& log)
    {
        if (!cache.Find(hall).empty()) return;
        log("LuxuryLoader: building another seat ahead");
        const auto usual = lux::ThreadStart();
        lux::ThreadStart() = []() { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); };
        lux::Workers() = 2; lux::Quiet() = true;
        LuxuryRaw raw;
        bool ok = false;
        try { ok = BakeLuxuryHall(hall, 64, &cancel_, log, raw); }
        catch (const std::exception& e) { log(std::string("LuxuryLoader: FAIL ") + e.what()); }
        lux::ThreadStart() = usual; lux::Workers() = 0; lux::Quiet() = false;
        if (ok) Store(cache, raw, log);
    }
    std::filesystem::path folder_;
    std::string version_;
    std::vector<lux::Hall> others_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::thread thread_;
    std::shared_ptr<lux::Hall> wanted_;
    std::shared_ptr<LuxuryScene> ready_;
    ID3D12Device* device_ = nullptr;
    LuxuryLog log_;
    std::atomic<bool> cancel_{ false };
    std::function<bool()> prepare_;
    bool quit_ = false, failed_ = false, forget_ = false;
};

// The same hall, to a millimetre: nothing to build again.
inline bool SameHall(const lux::Hall& a, const lux::Hall& b)
{
    const float d[] = { a.W - b.W, a.H - b.H, a.sag - b.sag, a.cyl.radius - b.cyl.radius, a.hw - b.hw, a.zF - b.zF, a.zB - b.zB, a.floor - b.floor,
                        a.t0 - b.t0, a.riser - b.riser, a.pitch - b.pitch, a.z0 - b.z0, a.cx - b.cx, a.theme != b.theme ? 1.0f : 0.0f, a.cornice - b.cornice, a.apex - b.apex };
    for (float v : d) if (std::fabs(v) > 1e-3f) return false;
    return a.valid == b.valid && a.cyl.curved == b.cyl.curved;
}

// The frame's light from the sliders: Room and Room light in percent, the light's colour RRGGBB,
// the world colour's house light (linear).
inline void LuxuryLight(LuxuryFrame& f, int roomPercent, int lightPercent, uint32_t rgb, const float house[3])
{
    auto part = [](int v) { return (float)std::min(std::max(v, 0), 100) / 100.0f; };
    f.room = part(roomPercent);
    float peak = 0;
    for (int k = 0; k < 3; k++) { f.lamp[k] = SrgbToLinear((float)((rgb >> (16 - 8 * k)) & 255) / 255.0f); peak = std::max(peak, f.lamp[k]); f.house[k] = 0.5f * house[k]; }
    // (Squared, but no less than a gentler curve that meets it at 60%, so that a low setting
    // dims the lamps for the film rather than putting them out.)
    const float p = part(lightPercent);
    f.level = peak > 0 ? std::max(p * p, 0.6646f * std::pow(p, 1.2f)) : 0.0f;
    for (float& c : f.lamp) c = peak > 0 ? c / peak : 0.0f;
}

// The renderer: its pipelines, and one set of targets for eye buffers of up to w x h.
class LuxuryRenderer
{
public:
    static const UINT SLOTS_MAX = 8;
    Microsoft::WRL::ComPtr<ID3D12Resource> colour, distance;    // the results, a slice an eye: shader resources for a compute pass at rest
    int width = 0, height = 0;

    bool Init(ID3D12Device* device, const LuxuryCompile& compile, const LuxuryLog& log)
    {
        using namespace lux;
        if (ready_) return true;
        device_ = device;
        std::vector<ComPtr<ID3DBlob>> code;
        for (const LuxuryShader& s : LuxuryShaders())
        {
            ComPtr<ID3DBlob> blob;
            if (!compile(s.name.c_str(), s.text, blob, s.target)) { log(std::string("LuxuryRenderer: FAIL ") + s.name); return false; }
            code.push_back(blob);
        }
        auto bytes = [&code](int k) { return D3D12_SHADER_BYTECODE{ code[k]->GetBufferPointer(), code[k]->GetBufferSize() }; };
        // PATCHES: constants, the emitters, the patches.
        D3D12_DESCRIPTOR_RANGE uav{};
        uav.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV; uav.NumDescriptors = 1;
        D3D12_ROOT_PARAMETER pc[3]{};
        pc[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; pc[0].Constants.Num32BitValues = 4;
        pc[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
        pc[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; pc[2].DescriptorTable = { 1, &uav };
        if (!RootSig(pc, 3, nullptr, 0, D3D12_ROOT_SIGNATURE_FLAG_NONE, patchSig_)) { log("LuxuryRenderer: FAIL the patches' root signature"); return false; }
        D3D12_COMPUTE_PIPELINE_STATE_DESC cp{};
        cp.pRootSignature = patchSig_.Get(); cp.CS = bytes(0);
        if (FAILED(device->CreateComputePipelineState(&cp, IID_PPV_ARGS(&patchPso_)))) { log("LuxuryRenderer: FAIL the patches' pipeline"); return false; }
        // HALL: constants, four textures.
        D3D12_DESCRIPTOR_RANGE srv{};
        srv.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; srv.NumDescriptors = 5;
        D3D12_ROOT_PARAMETER hp[2]{};
        hp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        hp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; hp[1].DescriptorTable = { 1, &srv };
        D3D12_STATIC_SAMPLER_DESC ss[2]{};
        ss[0].Filter = D3D12_FILTER_ANISOTROPIC; ss[0].MaxAnisotropy = 8;
        ss[0].AddressU = ss[0].AddressV = ss[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP; ss[0].MaxLOD = D3D12_FLOAT32_MAX;
        ss[1] = ss[0];
        ss[1].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR; ss[1].AddressU = ss[1].AddressV = ss[1].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP; ss[1].ShaderRegister = 1;
        if (!RootSig(hp, 2, ss, 2, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT, hallSig_)) { log("LuxuryRenderer: FAIL the hall's root signature"); return false; }
        const D3D12_INPUT_ELEMENT_DESC layout[6] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "NORMAL", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 20, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "MATERIAL", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, 28, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "LAMP", 0, DXGI_FORMAT_R16G16B16A16_FLOAT, 0, 32, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "BOUNCE", 0, DXGI_FORMAT_R16G16B16A16_FLOAT, 0, 40, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };
        D3D12_GRAPHICS_PIPELINE_STATE_DESC g{};
        g.pRootSignature = hallSig_.Get(); g.VS = bytes(1); g.PS = bytes(2);
        g.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        g.SampleMask = UINT_MAX;
        g.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; g.RasterizerState.CullMode = D3D12_CULL_MODE_NONE; g.RasterizerState.DepthClipEnable = TRUE; g.RasterizerState.MultisampleEnable = TRUE;
        g.DepthStencilState.DepthEnable = TRUE; g.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL; g.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_GREATER;
        g.InputLayout = { layout, 6 };
        g.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        g.NumRenderTargets = 1; g.RTVFormats[0] = kLuxuryColour; g.DSVFormat = DXGI_FORMAT_D32_FLOAT; g.SampleDesc.Count = 4;
        if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&hallPso_)))) { log("LuxuryRenderer: FAIL the hall's pipeline"); return false; }
        // Depth alone first, so that each sample is shaded once.
        D3D12_GRAPHICS_PIPELINE_STATE_DESC z = g;
        z.PS = {}; z.NumRenderTargets = 0; z.RTVFormats[0] = DXGI_FORMAT_UNKNOWN;
        if (FAILED(device->CreateGraphicsPipelineState(&z, IID_PPV_ARGS(&depthPso_)))) { log("LuxuryRenderer: FAIL the depth pipeline"); return false; }
        g.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_EQUAL; g.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
        if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(hallPso_.ReleaseAndGetAddressOf())))) { log("LuxuryRenderer: FAIL the hall's pipeline"); return false; }
        g.PS = bytes(5);
        if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&hellPso_)))) { log("LuxuryRenderer: FAIL Hell's pipeline"); return false; }
        // The halls with a sky: {its blob, the theme}.
        for (const std::array<int, 2>& q : { std::array<int, 2>{ 10, lux::ThemeNext }, std::array<int, 2>{ 14, lux::ThemeHeaven }, std::array<int, 2>{ 15, lux::ThemeBarn }, std::array<int, 2>{ 17, lux::ThemeMoon }, std::array<int, 2>{ 18, lux::ThemeDungeon }, std::array<int, 2>{ 22, lux::ThemeNeon }, std::array<int, 2>{ 24, lux::ThemeXeno }, std::array<int, 2>{ 26, lux::ThemeWaifu } })
        {
            g.PS = bytes(q[0]);
            if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&skyPso_[q[1]])))) { log("LuxuryRenderer: FAIL a sky hall's pipeline"); return false; }
        }
        for (int theme = lux::ThemeDeco; theme < lux::Themes; theme++)
        {
            g.PS = bytes(kSalonShaders + 2 * (theme - lux::ThemeDeco));
            if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&skyPso_[theme])))) { log("LuxuryRenderer: FAIL a salon's pipeline"); return false; }
        }
        g.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_GREATER;
        D3D12_RENDER_TARGET_BLEND_DESC& add = g.BlendState.RenderTarget[0];
        add.BlendEnable = TRUE; add.SrcBlend = add.DestBlend = D3D12_BLEND_ONE; add.BlendOp = D3D12_BLEND_OP_ADD;
        add.SrcBlendAlpha = D3D12_BLEND_ZERO; add.DestBlendAlpha = D3D12_BLEND_ONE; add.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        for (const std::array<int, 2>& q : { std::array<int, 2>{ 11, lux::ThemeNext }, std::array<int, 2>{ 16, lux::ThemeBarn }, std::array<int, 2>{ 16, lux::ThemeMoon }, std::array<int, 2>{ 19, lux::ThemeDungeon }, std::array<int, 2>{ 23, lux::ThemeNeon }, std::array<int, 2>{ 25, lux::ThemeXeno }, std::array<int, 2>{ 27, lux::ThemeWaifu } })
        {
            g.PS = bytes(q[0]);
            if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&lightPso_[q[1]])))) { log("LuxuryRenderer: FAIL the holograms' pipeline"); return false; }
        }
        for (int theme = lux::ThemeDeco; theme < lux::Themes; theme++)
        {
            g.PS = bytes(kSalonShaders + 2 * (theme - lux::ThemeDeco) + 1);
            if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&lightPso_[theme])))) { log("LuxuryRenderer: FAIL a salon's pipeline"); return false; }
        }
        g.VS = bytes(3); g.PS = bytes(4); g.InputLayout = {};
        if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&glarePso_)))) { log("LuxuryRenderer: FAIL the glare's pipeline"); return false; }
        g.VS = bytes(6); g.PS = bytes(7);
        if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&firePso_)))) { log("LuxuryRenderer: FAIL the fires' pipeline"); return false; }
        g.VS = bytes(20); g.PS = bytes(21);
        if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&dungeonFirePso_)))) { log("LuxuryRenderer: FAIL the dungeon's fires"); return false; }
        g.VS = bytes(12); g.PS = bytes(13);
        if (FAILED(device->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&nextGlarePso_)))) { log("LuxuryRenderer: FAIL the Future Room's glare"); return false; }
        // RESOLVE: two multisampled textures.
        srv.NumDescriptors = 2;
        D3D12_ROOT_PARAMETER rp{};
        rp.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp.DescriptorTable = { 1, &srv };
        if (!RootSig(&rp, 1, nullptr, 0, D3D12_ROOT_SIGNATURE_FLAG_NONE, resolveSig_)) { log("LuxuryRenderer: FAIL the resolve's root signature"); return false; }
        D3D12_GRAPHICS_PIPELINE_STATE_DESC s{};
        s.pRootSignature = resolveSig_.Get(); s.VS = bytes(8); s.PS = bytes(9);
        s.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        s.SampleMask = UINT_MAX; s.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; s.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        s.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; s.NumRenderTargets = 2; s.RTVFormats[0] = kLuxuryColour; s.RTVFormats[1] = kLuxuryDistance; s.SampleDesc.Count = 1;
        if (FAILED(device->CreateGraphicsPipelineState(&s, IID_PPV_ARGS(&resolvePso_)))) { log("LuxuryRenderer: FAIL the resolve's pipeline"); return false; }

        D3D12_DESCRIPTOR_HEAP_DESC h{};
        h.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; h.NumDescriptors = HeapSize; h.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        if (FAILED(device->CreateDescriptorHeap(&h, IID_PPV_ARGS(&heap_)))) { log("LuxuryRenderer: FAIL the descriptors"); return false; }
        step_ = device->GetDescriptorHandleIncrementSize(h.Type);
        if (!Committed(device, D3D12_HEAP_TYPE_DEFAULT, TextureDesc(8, 5, DXGI_FORMAT_R16G16B16A16_FLOAT, 1, 1, 1, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS), kRead, nullptr, patches_) ||
            !Committed(device, D3D12_HEAP_TYPE_UPLOAD, BufferDesc(kSlot * SLOTS_MAX * 2), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, constants_) ||
            FAILED(constants_->Map(0, nullptr, (void**)&mapped_))) { log("LuxuryRenderer: FAIL its buffers"); return false; }
        D3D12_QUERY_HEAP_DESC qh{ D3D12_QUERY_HEAP_TYPE_TIMESTAMP, 2 * SLOTS_MAX, 0 };
        if (FAILED(device->CreateQueryHeap(&qh, IID_PPV_ARGS(&queries_))) ||
            !Committed(device, D3D12_HEAP_TYPE_READBACK, BufferDesc(16 * SLOTS_MAX), D3D12_RESOURCE_STATE_COPY_DEST, nullptr, times_)) { log("LuxuryRenderer: FAIL its timer"); return false; }
        D3D12_UNORDERED_ACCESS_VIEW_DESC u{};
        u.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; u.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
        device->CreateUnorderedAccessView(patches_.Get(), nullptr, &u, Cpu(PatchUav));
        ready_ = true;
        return true;
    }

    bool Ready() const { return ready_; }

    // The size to draw the hall at for eye buffers of w x h. It is the full size while both
    // eyes take less than kBudgetMs of the GPU; past that the hall alone is drawn smaller (the
    // picture never is), and grows back when there is room to spare.
    static constexpr double kBudgetMs = 5.0;
    void DrawSize(int w, int h, int& dw, int& dh) const
    {
        dw = std::max(8, std::min(w, (int)std::lround(w * scale_ / 8) * 8));
        dh = std::max(8, std::min(h, (int)std::lround(h * scale_ / 8) * 8));
        if (scale_ >= 1.0) { dw = w; dh = h; }
    }
    double Milliseconds() const { return ms_; }
    double Scale() const { return scale_; }
    void Timed(double ms)
    {
        if (!(ms > 0) || ms > 1000) return;
        ms_ = ms_ > 0 ? ms_ + 0.1 * (ms - ms_) : ms;
        if (++since_ < 45) return;
        const double was = scale_;
        if (ms_ > 1.10 * kBudgetMs) scale_ = std::max(0.60, scale_ * std::max(0.80, std::sqrt(kBudgetMs / ms_)));
        else if (ms_ < 0.70 * kBudgetMs && scale_ < 1.0 && since_ >= 270) scale_ = std::min(1.0, scale_ * 1.08);
        if (scale_ != was) { since_ = 0; ms_ = 0; }
    }

    // Targets for eye buffers of w x h: made when first needed, and again when the size changes
    // (the caller has waited for the frames that used the old ones, or keeps them).
    bool EnsureTargets(int w, int h, const LuxuryLog& log)
    {
        using namespace lux;
        if (colour && width == w && height == h) return true;
        ReleaseTargets();
        D3D12_CLEAR_VALUE cc{}, cz{};
        cc.Format = kLuxuryColour;
        cz.Format = DXGI_FORMAT_D32_FLOAT;
        if (!Committed(device_, D3D12_HEAP_TYPE_DEFAULT, TextureDesc(w, h, kLuxuryColour, 1, 1, 4, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET), D3D12_RESOURCE_STATE_RENDER_TARGET, &cc, msColour_) ||
            !Committed(device_, D3D12_HEAP_TYPE_DEFAULT, TextureDesc(w, h, DXGI_FORMAT_R32_TYPELESS, 1, 1, 4, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL), D3D12_RESOURCE_STATE_DEPTH_WRITE, &cz, msDepth_) ||
            !Committed(device_, D3D12_HEAP_TYPE_DEFAULT, TextureDesc(w, h, kLuxuryColour, 2, 1, 1, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET), kCompute, nullptr, colour) ||
            !Committed(device_, D3D12_HEAP_TYPE_DEFAULT, TextureDesc(w, h, kLuxuryDistance, 2, 1, 1, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET), kCompute, nullptr, distance))
        { ReleaseTargets(); log("LuxuryRenderer: FAIL the eye targets (out of video memory?)"); return false; }
        D3D12_DESCRIPTOR_HEAP_DESC rh{};
        rh.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; rh.NumDescriptors = 5;
        D3D12_DESCRIPTOR_HEAP_DESC dh{};
        dh.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV; dh.NumDescriptors = 1;
        if (FAILED(device_->CreateDescriptorHeap(&rh, IID_PPV_ARGS(rtv_.ReleaseAndGetAddressOf()))) || FAILED(device_->CreateDescriptorHeap(&dh, IID_PPV_ARGS(dsv_.ReleaseAndGetAddressOf()))))
        { ReleaseTargets(); log("LuxuryRenderer: FAIL the targets' descriptors"); return false; }
        device_->CreateRenderTargetView(msColour_.Get(), nullptr, Rtv(0));
        for (UINT e = 0; e < 2; e++)
        {
            D3D12_RENDER_TARGET_VIEW_DESC v{};
            v.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY; v.Texture2DArray.FirstArraySlice = e; v.Texture2DArray.ArraySize = 1;
            v.Format = kLuxuryColour; device_->CreateRenderTargetView(colour.Get(), &v, Rtv(1 + 2 * e));
            v.Format = kLuxuryDistance; device_->CreateRenderTargetView(distance.Get(), &v, Rtv(2 + 2 * e));
        }
        D3D12_DEPTH_STENCIL_VIEW_DESC dv{};
        dv.Format = DXGI_FORMAT_D32_FLOAT; dv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMS;
        device_->CreateDepthStencilView(msDepth_.Get(), &dv, dsv_->GetCPUDescriptorHandleForHeapStart());
        D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
        sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
        sv.Format = kLuxuryColour; device_->CreateShaderResourceView(msColour_.Get(), &sv, Cpu(ResolveTable));
        sv.Format = DXGI_FORMAT_R32_FLOAT; device_->CreateShaderResourceView(msDepth_.Get(), &sv, Cpu(ResolveTable + 1));
        width = w; height = h;
        char line[160];
        snprintf(line, sizeof(line), "LuxuryRenderer: targets for %d x %d eyes, 4 x MSAA (%.0f MB)", w, h, (double)w * h * (4 * 4 + 4 * 4 + 2 * 4 + 2 * 2) / 1048576.0);
        log(line);
        return true;
    }

    void ReleaseTargets()
    {
        msColour_ = nullptr; msDepth_ = nullptr; colour = nullptr; distance = nullptr; width = height = 0;
    }

    // Records both eyes. Leaves its own descriptor heap set: what follows sets its own.
    // `frequency`: the queue's timestamps a second, to time it (0: untimed); a slot's last time
    // is read when the slot comes round, its frame finished by then.
    bool Record(ID3D12GraphicsCommandList* cl, const LuxuryScene& s, const LuxuryFrame& f, UINT64 frequency = 0)
    {
        if (!ready_ || !colour || !s.vertices || !f.emitterBuffer || f.w <= 0 || f.h <= 0 || f.w > width || f.h > height || f.slot >= SLOTS_MAX) return false;
        if (frequency && timed_[f.slot])
        {
            const UINT64* t = nullptr;
            const D3D12_RANGE range{ 16 * f.slot, 16 * f.slot + 16 }, nothing{ 0, 0 };
            if (SUCCEEDED(times_->Map(0, &range, (void**)&t)))
            {
                if (t[2 * f.slot + 1] > t[2 * f.slot]) Timed((double)(t[2 * f.slot + 1] - t[2 * f.slot]) * 1000.0 / (double)frequency);
                times_->Unmap(0, &nothing);
            }
        }
        timed_[f.slot] = frequency != 0;
        if (frequency) cl->EndQuery(queries_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 2 * f.slot);
        ID3D12DescriptorHeap* heaps[] = { heap_.Get() };
        cl->SetDescriptorHeaps(1, heaps);
        // PATCHES
        Barrier(cl, f.emitterBuffer, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        Barrier(cl, patches_.Get(), kRead, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        cl->SetComputeRootSignature(patchSig_.Get());
        cl->SetPipelineState(patchPso_.Get());
        const UINT grid[4] = { f.gridX, f.gridY, f.emitters, 0 };
        cl->SetComputeRoot32BitConstants(0, 4, grid, 0);
        cl->SetComputeRootShaderResourceView(1, f.emitterBuffer->GetGPUVirtualAddress());
        cl->SetComputeRootDescriptorTable(2, Gpu(PatchUav));
        cl->Dispatch(8, 5, 1);
        Barrier(cl, patches_.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, kRead);
        Barrier(cl, f.emitterBuffer, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        if (f.glowTexture) Barrier(cl, f.glowTexture, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        // The slot's own views: the scene and the glow may have changed since its last frame.
        const UINT table = HallTables + 5 * f.slot;
        D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
        sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY; sv.Texture2DArray.MipLevels = UINT_MAX; sv.Texture2DArray.ArraySize = lux::TexLayers;
        sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB; device_->CreateShaderResourceView(s.colour.Get(), &sv, Cpu(table));
        sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM; device_->CreateShaderResourceView(s.normal.Get(), &sv, Cpu(table + 1));
        D3D12_SHADER_RESOURCE_VIEW_DESC flat{};
        flat.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; flat.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; flat.Texture2D.MipLevels = 1;
        flat.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; device_->CreateShaderResourceView(patches_.Get(), &flat, Cpu(table + 2));
        flat.Format = DXGI_FORMAT_R8G8B8A8_UNORM; device_->CreateShaderResourceView(f.glowTexture, &flat, Cpu(table + 3));
        flat.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB; flat.Texture2D.MipLevels = s.vista ? UINT_MAX : 1; device_->CreateShaderResourceView(s.vista.Get(), &flat, Cpu(table + 4));

        const D3D12_VIEWPORT viewport{ 0, 0, (float)f.w, (float)f.h, 0, 1 };
        const D3D12_RECT scissor{ 0, 0, f.w, f.h };
        D3D12_VERTEX_BUFFER_VIEW vb{ s.vertices->GetGPUVirtualAddress(), s.vertexCount * (UINT)sizeof(lux::GpuVertex), (UINT)sizeof(lux::GpuVertex) };
        D3D12_INDEX_BUFFER_VIEW ib{ s.indices->GetGPUVirtualAddress(), (s.indexCount + s.lightCount) * 4, DXGI_FORMAT_R32_UINT };
        const float none[4] = { 0, 0, 0, 0 };
        const D3D12_CPU_DESCRIPTOR_HANDLE target = Rtv(0), depth = dsv_->GetCPUDescriptorHandleForHeapStart();
        Barrier(cl, colour.Get(), kCompute, D3D12_RESOURCE_STATE_RENDER_TARGET);
        Barrier(cl, distance.Get(), kCompute, D3D12_RESOURCE_STATE_RENDER_TARGET);
        cl->RSSetViewports(1, &viewport);
        cl->RSSetScissorRects(1, &scissor);
        for (int e = 0; e < 2; e++)
        {
            LuxuryConstants c{};
            memcpy(c.m, f.m[e], sizeof(c.m));
            for (int k = 0; k < 3; k++)
            {
                c.eye[k] = f.eye[e][k];
                // The light's colour, softened as a lamp's glass and the eye's own white soften it.
                c.lampColour[k] = std::pow(std::fmax(f.lamp[k], 0.0f), 0.40f) * f.level * kGlobeRadiance;
                c.house[k] = f.house[k];
                // (These halls' lights have colours of their own: the default lamp colour leaves them so.)
                if (lux::Skylit(s.hall.theme)) c.lampColour[k] *= std::min(std::pow(kDefaultLamp[k], -0.40f), 2.4f);
            }
            c.eye[3] = f.fade; c.lampColour[3] = f.level; c.house[3] = f.room;
            c.screen[0] = s.hall.W; c.screen[1] = s.hall.H; c.screen[2] = s.hall.cyl.curved ? s.hall.cyl.radius : 0; c.screen[3] = s.hall.cyl.halfWrap;
            c.glowRect[0] = f.glowHalfW; c.glowRect[1] = f.glowHalfH; c.glowRect[2] = f.glow && f.glowTexture && f.glowHalfW > 0 && f.glowHalfH > 0 ? 1.0f : 0.0f; c.glowRect[3] = s.hall.zF;
            const UINT lampCount = (UINT)std::min<size_t>(s.hall.lamps.size(), 16);
            c.hall[0] = s.hall.hw; c.hall[1] = (float)lampCount; c.hall[2] = s.hall.cornice; c.hall[3] = s.hall.apex;
            for (UINT k = 0; k < lampCount; k++) { c.lamps[k][0] = s.hall.lamps[k].p.x; c.lamps[k][1] = s.hall.lamps[k].p.y; c.lamps[k][2] = s.hall.lamps[k].p.z; c.lamps[k][3] = s.hall.lamps[k].power; }
            const UINT first = lux::Skylit(s.hall.theme) ? 4u : 0u;     // (extra takes the first four)
            const UINT flameCount = (UINT)std::min<size_t>(s.hall.flames.size(), 40 - first), emberCount = s.hall.hell ? 170 : 0;
            c.misc[0] = f.time; c.misc[1] = (float)flameCount; c.misc[2] = (float)emberCount; c.misc[3] = s.hall.floor;
            for (int k = 0; k < 3; k++) c.head[k] = 0.5f * (f.eye[0][k] + f.eye[1][k]);
            for (UINT k = 0; k < flameCount; k++)
            {
                const lux::Flame& q = s.hall.flames[k];
                c.flames[first + k][0] = q.p.x; c.flames[first + k][1] = q.p.y; c.flames[first + k][2] = q.p.z;
                c.flames[first + k][3] = std::floor(q.w * 1000.0f) + std::min(q.h * 0.25f, 0.99f);      // its width in millimetres and a quarter of its height
            }
            if (lux::Skylit(s.hall.theme))
            {
                const lux::Hall& q = s.hall;
                const bool heaven = q.theme == lux::ThemeHeaven;
                const lux::V3 ring = heaven ? lux::V3(0, lux::RingLevel(q), lux::RingMiddle(q).z) : lux::RingMiddle(q);
                const lux::Bezel z = q.next ? lux::Bezel(q) : lux::Bezel(q, heaven ? 0.46f : 0.15f);
                const float n = lux::kNeonIn, own[4][4] = { { ring.x, ring.y, ring.z, 0 }, { z.hx + n * z.mx, z.top + n * z.mt, z.bottom - n * z.mb, z.Round(n) },
                                                            { q.floor, q.t0 + (float)(lux::kRows - 1) * q.riser, q.z0 - 2.7f, q.z0 + 2.0f * q.pitch - 0.5f }, { q.bay, q.zB, q.arch, q.spring } };
                memcpy(c.flames, own, sizeof(own));
                if (q.theme == lux::ThemeMoon)
                {
                    const lux::Oct o = lux::MoonScreen(q), w = lux::MoonWindow(q);
                    const float mid = 0.5f * lux::MoonBand(q), moon[4][4] = { { ring.x, ring.y, ring.z, 0 }, { o.s1 + mid, o.y1 + mid, o.y0 - mid, q.floor + 0.10f }, { -w.s1, -w.s0, w.y0, w.y1 }, { q.bay, q.zB, 0, 0 } };
                    memcpy(c.flames, moon, sizeof(moon));
                }
                if (q.theme == lux::ThemeXeno)
                {
                    const lux::Eye a = lux::XenoEye(q);
                    const float xeno[4][4] = { { a.a, a.b, a.c.y, a.c.z }, { q.bay, q.zB, q.t0 + (float)(lux::kRows - 1) * q.riser, 0 }, {}, {} };
                    memcpy(c.flames, xeno, sizeof(xeno));
                }
                if (lux::Salon(q.theme))
                {
                    const lux::Mirrors a = lux::MirrorsOf(q);
                    memcpy(c.flames, a.v, sizeof(a.v));
                    if (q.theme == lux::ThemeStudio)
                    {
                        // The light's colour is the neon's: light blue by default. Its LEDs stay white.
                        const bool own2 = std::fabs(f.lamp[0] - kDefaultLamp[0]) + std::fabs(f.lamp[1] - kDefaultLamp[1]) + std::fabs(f.lamp[2] - kDefaultLamp[2]) < 0.02f;
                        const float blue[3] = { 0.10f, 0.56f, 1.0f };
                        for (int k = 0; k < 3; k++) { c.flames[3][k] = own2 ? blue[k] : f.lamp[k]; c.lampColour[k] = f.level > 0 ? f.level * kGlobeRadiance : 0.0f; }
                    }
                }
                if (q.theme == lux::ThemeWaifu)
                {
                    const lux::Plot t = lux::WaifuTray(q), c2 = lux::FigureCase(q), n = lux::Niche(q); const std::vector<lux::Screened> s2 = lux::PaperScreens(q);
                    const lux::Screened a = s2.empty() ? lux::Screened{ true, 0, 0, 0, 0 } : s2[0];
                    const float waifu[4][4] = { { t.y1, q.cornice, t.z0, t.z1 }, { a.s0, a.s1, a.y0, a.y1 }, { n.z1 + 0.12f, q.zB - 0.12f, c2.z0, c2.z1 }, { c2.y0, q.zB, c2.y1, q.t0 + 2 * q.riser + 0.16f } };
                    memcpy(c.flames, waifu, sizeof(waifu));
                }
                if (q.theme == lux::ThemeNeon)
                {
                    const lux::Oct a = lux::NeonTray(q, 0), w = lux::NeonWindow(q); const lux::SignAt g = lux::NeonSign(q);
                    const float neon[4][4] = { { a.s1, q.cornice, a.y0, a.y1 }, { w.s0, w.s1, w.y0, w.y1 }, { w.c, 0, g.z0, g.z1 }, { g.y, q.zB, 0, 0 } };
                    memcpy(c.flames, neon, sizeof(neon));
                }
                if (q.theme == lux::ThemeDungeon)
                {
                    const lux::Hoop o = lux::Hoops(q)[0]; const lux::Lancet w = lux::WindowOf(q); const lux::V3 d = lux::Moonbeam();
                    const float own2[4][4] = { { o.c.x, o.c.y, o.c.z, o.r }, { w.r, w.y0, w.spring, w.R }, { d.x, d.y, d.z, 0 }, { q.bay, q.zB, 0, 0 } };
                    memcpy(c.flames, own2, sizeof(own2));
                }
            }
            const UINT64 at = kSlot * (2 * f.slot + e);
            memcpy(mapped_ + at, &c, sizeof(c));

            cl->OMSetRenderTargets(1, &target, FALSE, &depth);
            cl->ClearRenderTargetView(target, none, 1, &scissor);
            cl->ClearDepthStencilView(depth, D3D12_CLEAR_FLAG_DEPTH, 0.0f, 0, 1, &scissor);
            cl->SetGraphicsRootSignature(hallSig_.Get());
            cl->SetGraphicsRootConstantBufferView(0, constants_->GetGPUVirtualAddress() + at);
            cl->SetGraphicsRootDescriptorTable(1, Gpu(table));
            cl->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            cl->IASetVertexBuffers(0, 1, &vb);
            cl->IASetIndexBuffer(&ib);
            cl->OMSetRenderTargets(0, nullptr, FALSE, &depth);
            cl->SetPipelineState(depthPso_.Get());
            cl->DrawIndexedInstanced(s.indexCount, 1, 0, 0, 0);
            cl->OMSetRenderTargets(1, &target, FALSE, &depth);
            cl->SetPipelineState(s.hall.hell ? hellPso_.Get() : (lux::Skylit(s.hall.theme) ? skyPso_[s.hall.theme].Get() : hallPso_.Get()));
            cl->DrawIndexedInstanced(s.indexCount, 1, 0, 0, 0);
            if (f.level > 0 || lux::Skylit(s.hall.theme))
            {
                if (s.lightCount && lightPso_[s.hall.theme]) { cl->SetPipelineState(lightPso_[s.hall.theme].Get()); cl->DrawIndexedInstanced(s.lightCount, 1, s.indexCount, 0, 0); }
                cl->SetPipelineState(s.hall.hell ? firePso_.Get() : (s.hall.theme == lux::ThemeDungeon || s.hall.theme == lux::ThemeLounge) ? dungeonFirePso_.Get() : (lux::Skylit(s.hall.theme) ? nextGlarePso_.Get() : glarePso_.Get()));
                cl->DrawInstanced(6 * (lampCount + 2 * flameCount + emberCount), 1, 0, 0);
            }

            Barrier(cl, msColour_.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
            Barrier(cl, msDepth_.Get(), D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
            const D3D12_CPU_DESCRIPTOR_HANDLE out[2] = { Rtv(1 + 2 * e), Rtv(2 + 2 * e) };
            cl->OMSetRenderTargets(2, out, FALSE, nullptr);
            cl->SetGraphicsRootSignature(resolveSig_.Get());
            cl->SetPipelineState(resolvePso_.Get());
            cl->SetGraphicsRootDescriptorTable(0, Gpu(ResolveTable));
            cl->DrawInstanced(3, 1, 0, 0);
            Barrier(cl, msColour_.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
            Barrier(cl, msDepth_.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
        }
        Barrier(cl, colour.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, kCompute);
        Barrier(cl, distance.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, kCompute);
        if (f.glowTexture) Barrier(cl, f.glowTexture, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        if (frequency)
        {
            cl->EndQuery(queries_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 2 * f.slot + 1);
            cl->ResolveQueryData(queries_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 2 * f.slot, 2, times_.Get(), 16 * f.slot);
        }
        return true;
    }

private:
    static constexpr float kDefaultLamp[3] = { 1.0f, 0.456f, 0.147f };        // kRoomLightDefault, linear
    static constexpr float kGlobeRadiance = 175.0f;      // against the bake's 1, at level 1
    static constexpr UINT64 kSlot = 1280;
    static_assert(sizeof(LuxuryConstants) <= kSlot, "a slot holds one eye's constants");
    static const D3D12_RESOURCE_STATES kCompute = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    static const D3D12_RESOURCE_STATES kRead = (D3D12_RESOURCE_STATES)(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    enum : UINT { PatchUav = 0, ResolveTable = 1, HallTables = 3, HeapSize = 3 + 5 * SLOTS_MAX };

    bool RootSig(const D3D12_ROOT_PARAMETER* p, UINT n, const D3D12_STATIC_SAMPLER_DESC* s, UINT ns, D3D12_ROOT_SIGNATURE_FLAGS flags, Microsoft::WRL::ComPtr<ID3D12RootSignature>& out)
    {
        D3D12_ROOT_SIGNATURE_DESC d{ n, p, ns, s, flags };
        Microsoft::WRL::ComPtr<ID3DBlob> blob, err;
        return SUCCEEDED(D3D12SerializeRootSignature(&d, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err)) &&
               SUCCEEDED(device_->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&out)));
    }
    static void Barrier(ID3D12GraphicsCommandList* cl, ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b)
    {
        D3D12_RESOURCE_BARRIER x{};
        x.Transition.pResource = r; x.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES; x.Transition.StateBefore = a; x.Transition.StateAfter = b;
        cl->ResourceBarrier(1, &x);
    }
    D3D12_CPU_DESCRIPTOR_HANDLE Cpu(UINT k) const { D3D12_CPU_DESCRIPTOR_HANDLE h = heap_->GetCPUDescriptorHandleForHeapStart(); h.ptr += (SIZE_T)k * step_; return h; }
    D3D12_GPU_DESCRIPTOR_HANDLE Gpu(UINT k) const { D3D12_GPU_DESCRIPTOR_HANDLE h = heap_->GetGPUDescriptorHandleForHeapStart(); h.ptr += (UINT64)k * step_; return h; }
    D3D12_CPU_DESCRIPTOR_HANDLE Rtv(UINT k) const { D3D12_CPU_DESCRIPTOR_HANDLE h = rtv_->GetCPUDescriptorHandleForHeapStart(); h.ptr += (SIZE_T)k * device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV); return h; }

    bool ready_ = false;
    double ms_ = 0, scale_ = 1.0;
    int since_ = 0;
    bool timed_[SLOTS_MAX] = {};
    Microsoft::WRL::ComPtr<ID3D12QueryHeap> queries_;
    Microsoft::WRL::ComPtr<ID3D12Resource> times_;
    ID3D12Device* device_ = nullptr;
    UINT step_ = 0;
    uint8_t* mapped_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> patchSig_, hallSig_, resolveSig_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> patchPso_, depthPso_, hallPso_, glarePso_, hellPso_, firePso_, dungeonFirePso_, skyPso_[lux::Themes], lightPso_[lux::Themes], nextGlarePso_, resolvePso_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> heap_, rtv_, dsv_;
    Microsoft::WRL::ComPtr<ID3D12Resource> patches_, constants_, msColour_, msDepth_;
};
