#pragma once

// Hell's materials and fires (XHALLS.md): kHellHlsl goes into the hall's pixel shader
// (room_luxury_gpu.h kLuxuryHlsl, HELL defined), kHellFireHlsl draws flames, embers and glare.

static const char* kHellHlsl = R"HLSL(
static const float3 FIRE = float3(1.0, 0.215, 0.036);

float Noise2(float2 p)
{
    float2 i = floor(p), f = frac(p);
    f = f * f * (3 - 2 * f);
    return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + 1), f.x), f.y);
}
// What lava gives off at a heat of 0..1 and beyond: deep red, orange, yellow.
// What a fire glints: far whiter than what it lights, as the eye sees a highlight.
static const float3 GLINT = float3(1.0, 0.33, 0.11);
float3 Hot(float h) { h = max(h, 0); return float3(1.45 * pow(h, 1.4), 0.36 * pow(h, 3.2), 0.050 * pow(h, 6.0)); }

float Segment(float2 p, float2 a, float2 b) { float2 q = p - a, e = b - a; return length(q - e * saturate(dot(q, e) / dot(e, e))); }

// A trident round (0, 0), its foot at y = -0.40, its middle point at 0.40: the distance to its edge.
float Trident(float2 p)
{
    p.x = abs(p.x);
    float d = Segment(p, float2(0, -0.36), float2(0, 0.30)) - 0.0125;
    float2 c = p - float2(0, 0.135);
    float ring = c.y < 0 ? abs(length(c) - 0.115) : length(float2(c.x - 0.115, max(c.y - 0.11, 0)));
    d = min(d, ring - 0.0125);
    // The points.
    float2 t = p - float2(0, 0.40);
    d = min(d, max(abs(t.x) * 0.93 + t.y * 0.36, -t.y - 0.115));
    t = p - float2(0.115, 0.315);
    d = min(d, max(abs(t.x) * 0.92 + t.y * 0.38, -t.y - 0.090));
    // The barbs under the fork, and the foot.
    c = p - float2(0.050, -0.105);
    d = min(d, max(abs(length(c) - 0.045) - 0.0095, c.y - 0.012));
    d = min(d, (abs(p.x) + abs(p.y + 0.37)) * 0.707 - 0.022);
    return d;
}

// A made-up letter in a cell of -1..1, by its number.
float Letter(float2 p, float id)
{
    float a = frac(id * 7.13), b = frac(id * 13.7), c = frac(id * 23.9);
    float2 q = float2(abs(p.x), p.y);
    float d = 9;
    if (a < 0.72) d = Segment(p, float2(0, -0.82), float2(0, 0.82));
    if (a > 0.28 && a < 0.62) d = min(d, abs(length(p - float2(0, 0.22 * (b > 0.5 ? 1 : -1))) - 0.40));
    if (b < 0.45) d = min(d, Segment(q, float2(0, 0.80), float2(0.56, 0.18)));
    if (b > 0.30 && b < 0.80) d = min(d, Segment(q, float2(0, -0.10), float2(0.56, -0.70)));
    if (c < 0.40) d = min(d, Segment(q, float2(0.56, 0.62), float2(0.02, 0.02)));
    if (c > 0.55) d = min(d, abs((q.x + abs(p.y)) * 0.707 - 0.42));
    if (a >= 0.72) d = min(d, Segment(q, float2(0.42, -0.80), float2(0.42, 0.45)));
    return d;
}
float Ink(float d, float w) { return saturate(0.5 - d / max(w, 1e-5)); }
)HLSL";

// The chain of materials; the names are kLuxuryHlsl's main's.
static const char* kHellMaterialsHlsl = R"HLSL(
    float now = misc.x, heat = 0;
    float power = level * room;                 // how brightly everything that burns shows
    if (mat == 16)
    {
        float2 q = tuv / 2.30;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        float4 c2 = colourMap.Sample(wrap, float3(q * 3.7 + 0.31, 0));
        slope += 0.5 * (normalMap.Sample(wrap, float3(q * 3.7 + 0.31, 0)).xy * 2 - 1);
        c.rgb = lerp(c.rgb, Lum(c.rgb) * float3(1.25, 0.95, 0.80), 0.55);
        albedo = c.rgb * c.rgb * 6.2 * (0.30 + 5.2 * c2.r) * lerp(0.22, 1.15, smoothstep(0.20, 0.88, i.lamp.w));
        gloss = c.a * 0.85; bump = 1.25; f0 = 0.035;
    }
    else if (mat == 17 || mat == 25 || mat == 24 || mat == 28)
    {
        float2 q = (mat == 28 ? tuv * 1.7 : tuv) / 1.25;
        float4 c = colourMap.Sample(wrap, float3(q, 1));
        slope = normalMap.Sample(wrap, float3(q, 1)).xy * 2 - 1;
        albedo = c.rgb * lerp(0.82, 1.18, frac(seed * 9.1)) * lerp(0.50, 1.10, smoothstep(0.25, 0.90, i.lamp.w));
        gloss = c.a; bump = mat == 28 ? 0.7 : 1; f0 = 0.04;
        if (mat == 28) { albedo = lerp(albedo, albedo.ggg * 0.95, 0.65); gloss = 0.52; f0 = 0.055; }
        if (mat == 25)
        {
            // A sigil cut in the panel.
            float w = max(fwidth(i.uv.y), 0.0015);
            float2 p = i.uv / 0.105;
            float d = abs((abs(p.x) + abs(p.y) * 0.62) * 0.85 - 0.72);
            d = min(d, abs(length(p) - 0.36));
            d = min(d, min(Segment(float2(abs(p.x), p.y), float2(0, 1.9), float2(0.62, 1.15)), Segment(float2(p.x, abs(p.y)), float2(0, 1.15), float2(0, 2.6))));
            float cut = Ink(d * 0.105 - 0.0045, w);
            albedo *= 1 - 0.62 * cut; gloss *= 1 - 0.7 * cut;
        }
        if (mat == 24)
        {
            // Runes, alight.
            float2 p = float2(i.uv.x / 0.060, i.uv.y / 0.098);
            float id = floor(p.y);
            float2 g = float2(p.x, (frac(p.y) - 0.5) * 2.5);
            float d = Letter(g, frac(id * 0.137 + seed)) * 0.052, w = max(fwidth(i.uv.y), 0.0012);
            float cut = Ink(d - 0.0042, w), pulse = 0.80 + 0.20 * sin(now * 0.7 + id * 1.9);
            albedo *= 1 - 0.7 * cut;
            heat = pulse * (0.74 * cut + 0.17 * exp(-d * 95));
            emission = Hot(heat) * power * 5.0;
        }
    }
    else if (mat == 3)
    {
        float2 q = i.uv / 2.30;
        float4 c = colourMap.Sample(wrap, float3(q, 2));
        slope = normalMap.Sample(wrap, float3(q, 2)).xy * 2 - 1;
        albedo = c.rgb * 0.62; gloss = c.a + 0.06; bump = 1; f0 = 0.055;
    }
    else if (mat == 4)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1;
        slope = slope * 0.8 + 0.6 * (normalMap.Sample(wrap, float3(q * 0.23 + 0.37, 3)).xy * 2 - 1);
        // Oxblood, rubbed darker in the folds.
        albedo = c.rgb * float3(0.185, 0.50, 0.55) * lerp(0.85, 1.15, seed) * lerp(0.62, 1.08, smoothstep(0.3, 0.9, i.lamp.w)); gloss = c.a + 0.02; bump = 1; f0 = 0.045;
    }
    else if (mat == 18 || mat == 19)
    {
        bool fall = mat == 19;
        coat = 0; albedo = 0.03;
        if (fall)
        {
            // Streaks drawn out by the fall, brightest down the middle.
            float2 q = i.uv * float2(1.35, 0.23);
            float a = colourMap.Sample(wrap, float3(q - float2(0, now * 0.115), 4)).g, b = colourMap.Sample(wrap, float3(q * float2(2.3, 1.7) + float2(0.37, 0.1 - now * 0.245), 4)).g;
            float c = colourMap.Sample(wrap, float3(i.uv * float2(0.5, 0.42) - float2(0, now * 0.16), 4)).b;
            heat = 0.60 + 1.75 * (a - 0.5) + 1.25 * (b - 0.5) + 0.8 * (c - 0.5);
            float edge = abs(i.uv.x > 2 ? i.uv.x - 4 : i.uv.x) / 0.32;
            heat = clamp(heat - 0.55 * smoothstep(0.45, 1.05, edge + 0.55 * (b - 0.5)) * (0.7 + a) + 0.10 * (1 - edge), 0.20, 1.10);
        }
        else
        {
            // Two layers of flow that take turns, so the crust is carried without stretching.
            float2 q = i.uv / 1.70, run = float2(0.012 * sin(i.uv.y * 1.3), 0.050);
            float f1 = frac(now * 0.10), f2 = frac(f1 + 0.5), w = abs(2 * f1 - 1);
            float3 a = colourMap.Sample(wrap, float3(q + run * (f1 - 0.5) * 10, 4)).rgb, b = colourMap.Sample(wrap, float3(q + 0.43 + run * (f2 - 0.5) * 10, 4)).rgb;
            float3 c = lerp(a, b, w);
            float breath = 0.90 + 0.10 * sin(now * 0.55 + i.uv.y * 2.1);
            heat = (0.44 + 0.95 * c.r + 0.75 * (c.b - 0.40)) * breath;
        }
        emission = Hot(heat) * power * 5.4;
    }
    else if (mat == 20)
    {
        float2 q = tuv * 4.0;
        float4 c = colourMap.Sample(wrap, float3(q, 1));
        slope = normalMap.Sample(wrap, float3(q, 1)).xy * 2 - 1;
        albedo = float3(0.50, 0.375, 0.255) * (0.35 + 3.6 * c.r) * lerp(0.16, 1.05, smoothstep(0.15, 0.80, i.lamp.w)); gloss = 0.42; bump = 0.5; f0 = 0.045;
    }
    else if (mat == 21)
    {
        float2 q = float2(i.uv.x, i.uv.y);
        float weave = 0.5 + 0.5 * cos(q.x * 1500) * cos(q.y * 1500), wear = Noise2(q * 9 + seed * 31) * 0.6 + Noise2(q * 37) * 0.4;
        albedo = float3(0.300, 0.0115, 0.0100) * lerp(0.62, 1.15, wear) * lerp(1, 0.8 + 0.4 * weave, saturate(1 - fwidth(q.x) * 420));
        gloss = 0.18; sheen = 0.5;
        float w = max(length(fwidth(q)) * 0.8, 0.0012);
        float mark = Ink(Trident(float2(q.x, 0.62 - q.y) / 0.94) * 0.94, w) * lerp(0.72, 1.0, wear);
        float hem = Ink(0.010 - abs(abs(q.x) - 0.235) , 0.004) * 0;
        albedo = lerp(albedo, float3(0.62, 0.155, 0.045), saturate(mark + hem));
        // The cloth is thin: what burns behind it shows through.
        emission = albedo * float3(1, 0.4, 0.3) * power * 0.10 + mark * Hot(0.62) * power * 0.55;
    }
    else if (mat == 6 || mat == 22 || mat == 15) { albedo = 0.022; metal = mat == 22 ? float3(0.42, 0.375, 0.345) : float3(0.44, 0.31, 0.20); gloss = 0.52 + 0.20 * (Noise2(i.uv * 60) - 0.5); }
    else if (mat == 26 || mat == 29)
    {
        // Old bronze: dark in the hollows, rubbed bright where it is touched.
        float worn = smoothstep(0.45, 0.95, i.lamp.w), grain = Noise2(tuv * 55) * 0.6 + Noise2(tuv * 160) * 0.4;
        albedo = float3(0.120, 0.078, 0.046) * lerp(0.30, 1.35, worn) * lerp(0.75, 1.2, grain);
        metal = float3(0.50, 0.355, 0.215) * lerp(0.30, 1.0, worn); gloss = lerp(0.34, 0.60, worn) + 0.14 * (grain - 0.5); coat = 1;
        if (mat == 29)
        {
            float2 p = float2(abs(i.uv.x), i.uv.y);
            float d = abs(p.x * 0.88 + abs(p.y) * 0.47 - 0.056);
            d = min(d, abs(p.x * 0.88 + abs(p.y) * 0.47 - 0.028));
            d = min(d, min(Segment(p, float2(0, 0.155), float2(0.055, 0.105)), Segment(p, float2(0, -0.155), float2(0.055, -0.105))));
            float cut = Ink(d - 0.0022, max(fwidth(i.uv.y), 0.0008));
            albedo *= 1 - 0.75 * cut; metal *= 1 - 0.75 * cut; gloss *= 1 - 0.5 * cut;
        }
    }
    else if (mat == 23)
    {
        // Embers under ash.
        float a = Noise2(i.uv * 38 + 7), b = Noise2(i.uv * 95 + float2(now * 0.10, 0)), c = Noise2(i.uv * 13 + float2(0, now * 0.22));
        heat = saturate(1.25 * a * (0.55 + 0.6 * b) * (0.65 + 0.7 * c) + 0.20);
        albedo = 0.03; coat = 0; emission = Hot(heat) * power * 5.0;
    }
    else if (mat == 27) { coat = 0; albedo = 0; heat = 0.70 + 0.08 * sin(now * 1.1); emission = Hot(heat) * power * 4.6; }
    else if (mat == 30)
    {
        float3 dye[4] = { float3(0.105, 0.022, 0.016), float3(0.060, 0.034, 0.022), float3(0.080, 0.050, 0.026), float3(0.034, 0.024, 0.024) };
        albedo = dye[(uint)(seed * 255) & 3] * lerp(0.7, 1.5, frac(seed * 17.3));
        // Gilt bands across the spine.
        float y = i.uv.y, band = Ink(abs(abs(frac(y * 6.0 + seed) - 0.5) - 0.40) / 6.0 - 0.0022, max(fwidth(y), 0.0015));
        albedo = lerp(albedo, float3(0.32, 0.17, 0.055), band * 0.8); gloss = 0.40;
    }
    else if (mat == 31)
    {
        // Amber glass behind a gothic lattice, a flame moving in it.
        float2 q = float2(i.uv.x * 8.0, i.uv.y * 2.0);
        float2 g = float2(abs(frac(q.x + 0.5 * floor(q.y)) - 0.5), frac(q.y));
        float d = abs(length(float2(g.x + 0.34, (g.y - 0.38) * 1.15)) - 0.80 + 0.06);
        d = min(d, abs(0.5 - g.x) );
        float w = max(fwidth(i.uv.x) * 8, 0.02);
        float bars = Ink(d - 0.045, w) * (abs(i.uv.x) >= 0 ? 1 : 0);
        float2 f = float2(dot(normalize(float2(-v.z, v.x)), normalize(i.n.xz + 1e-5)), i.uv.y);
        float lick = 0.86 + 0.14 * Noise2(float2(now * 3.1 + seed * 40, 2));
        float core = exp(-f.x * f.x * 5.5 - pow((f.y - 0.36) * 2.6, 2)) * lick;
        emission = lerp(float3(1.35, 0.40, 0.040) * (0.42 + 1.9 * core) + float3(0.7, 0.5, 0.22) * core, 0, bars) * power * 4.2;
        albedo = 0.03; metal = bars > 0.5 ? float3(0.30, 0.21, 0.13) : 0; gloss = 0.55;
    }
    else if (mat == 8)
    {
        float nap = Hash(floor(i.uv * float2(900, 300)));
        albedo = float3(0.235, 0.0070, 0.0085) * lerp(0.92, 1.08, nap); gloss = 0.30; sheen = 0.9; f0 = 0.03;
    }
    else if (mat == 0) { float g = Noise2(i.uv * float2(130, 7)) * 0.6 + Noise2(i.uv * float2(50, 3)) * 0.4; albedo = float3(0.080, 0.040, 0.024) * lerp(0.5, 1.4, g); gloss = 0.34; }
    else if (mat == 9) { albedo = 0.0055; coat = 0; }
    else if (mat == 14) { emission = float3(1.35, 0.105, 0.010) * (0.92 + 0.12 * Noise2(float2(i.uv.x * 5, now * 0.8))) * power * 4.4; albedo = 0; coat = 0; }
)HLSL";

static const char* kHellFireHlsl = R"HLSL(
#ifndef FIRST_FLAME
#define FIRST_FLAME 0
#define GLOW_HUE float3(1.0, 0.17, 0.022)
#define FLAME_HUE 1
#endif
cbuffer V : register(b0)
{
    float4 m0, m1, m2, m3, eye, lampColour, screen, glowRect, house, hall;
    float4 lamps[16];
    float4 misc;                // the time, the flames, the embers, the floor
    float4 head;                // the middle of both eyes: the flames turn to it
    float4 flames[40];
};
struct G { float4 pos : SV_Position; float2 q : Q; nointerpolation float3 k : K; };      // k: the kind, a seed, a level
float Hash(float2 p) { float3 q = frac(float3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); }
#ifdef LUXURY_VS
G main(uint id : SV_VertexID)
{
    static const float2 corner[6] = { float2(-1,-1), float2(1,-1), float2(1,1), float2(-1,-1), float2(1,1), float2(-1,1) };
    float2 c = corner[id % 6];
    uint k = id / 6, lampCount = (uint)hall.y, flameCount = (uint)misc.y;
    float3 p;
    G o;
    o.q = c;
    if (k < lampCount)
    {
        // The fires' glare.
        float3 at = lamps[k].xyz, to = normalize(head.xyz - at), side = normalize(cross(float3(0, 1, 0), to)), up = cross(to, side);
        float size = 0.95 * pow(max(lamps[k].w, 0.02), 0.36);
        p = at + to * 0.20 + (side * c.x + up * c.y) * size;
        o.k = float3(0, k, lamps[k].w < 0.5 ? 0.55 : 1);
    }
    else if (k < lampCount + 2 * flameCount)
    {
        // Two sheets a flame, one a little behind the other.
        uint f = (k - lampCount) / 2, layer = (k - lampCount) & 1;
        float4 a = flames[f + FIRST_FLAME];
        float w = floor(a.w) / 1000.0, h = frac(a.w) * 4.0;
        float3 to = head.xyz - a.xyz;
        to.y = 0; to = normalize(to);
        float3 side = cross(float3(0, 1, 0), to);
        p = a.xyz + side * c.x * w * 0.95 + float3(0, (c.y * 0.5 + 0.5) * h * (layer ? 0.80 : 1.08), 0) - to * (layer ? w * 0.22 : -w * 0.05);
        o.k = float3(1, f * 3.7 + layer * 11.3, layer ? 0.75 : 1);
    }
    else
    {
        // Embers, rising from the lava and wandering as they cool.
        uint e = k - lampCount - 2 * flameCount;
        float r0 = Hash(float2(e, 1.7)), r1 = Hash(float2(e, 5.1)), r2 = Hash(float2(e, 9.3)), r3 = Hash(float2(e, 14.9));
        float life = 5 + 6 * r1, t = frac(misc.x / life + r0), age = t * life;
        float side = r2 < 0.5 ? -1 : 1;
        float3 at = float3(side * (hall.x - 0.15 - 0.9 * r3 * t), misc.w + 0.1 + 2.9 * t * (0.7 + 0.5 * r1), lerp(glowRect.w + 0.4, glowRect.w + 9.0, Hash(float2(e, 21.3))));
        at.x += 0.16 * sin(age * 1.3 + r0 * 20) * t; at.z += 0.22 * sin(age * 0.9 + r1 * 30) * t;
        float3 to = normalize(head.xyz - at), s = normalize(cross(float3(0, 1, 0), to)), up = cross(to, s);
        float size = 0.0035 + 0.0045 * r3;
        p = at + (s * c.x + up * c.y) * size * 1.8;
        o.k = float3(2, r0, smoothstep(0, 0.06, t) * smoothstep(1, 0.55, t) * (0.65 + 0.35 * sin(age * (7 + 5 * r1))));
    }
    float4 q = float4(p, 1);
    o.pos = float4(dot(m0, q), dot(m1, q), dot(m2, q), dot(m3, q));
    return o;
}
#else
float Noise2(float2 p)
{
    float2 i = floor(p), f = frac(p);
    f = f * f * (3 - 2 * f);
    return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + 1), f.x), f.y);
}
float Fbm(float2 p) { return 0.52 * Noise2(p) + 0.27 * Noise2(p * 2.03 + 3.1) + 0.14 * Noise2(p * 4.1 + 7.7) + 0.07 * Noise2(p * 8.3); }
float4 main(G i) : SV_Target
{
    float power = lampColour.w * house.w * eye.w;
    float3 tint = lampColour.rgb / max(max(lampColour.r, lampColour.g), max(lampColour.b, 1e-4));
    if (i.k.x < 0.5)
    {
        float a = saturate(1 - length(i.q));
        float flicker = 0.92 + 0.08 * Noise2(float2(misc.x * 4.0, i.k.y * 9.1));
        return float4(tint * GLOW_HUE * (0.17 * a * a + 0.42 * pow(a, 6)) * i.k.z * flicker * saturate(power * 3.2), 0);
    }
    if (i.k.x > 1.5) return float4(float3(1.4, 0.26, 0.022) * saturate(1.15 - length(i.q) * 1.1) * i.k.z * saturate(power * 5), 0);
    // A flame: a tongue that noise, rising through it, tears apart towards its tip.
    float y = i.q.y * 0.5 + 0.5, s = i.k.y, t = misc.x * 1.25;
    float sway = (Fbm(float2(s * 3.1, y * 1.3 - t * 0.9)) - 0.5) * 1.05 * y;
    float x = i.q.x + sway + 0.16 * sin(y * 6 - t * 4.2 + s) * y;
    float n = Fbm(float2(x * 2.3 + s * 7.7, y * 2.1 - t * 1.75 + s * 2.3)), fine = Fbm(float2(x * 5.5 - s * 4.1, y * 4.0 - t * 2.9));
    float wide = 0.74 * pow(saturate(1.02 - y), 0.62) * lerp(0.72, 1.0, smoothstep(0, 0.16, y));
    float body = 1 - abs(x) / max(wide, 0.02);
    float f = body * 1.25 + (n - 0.5) * 2.3 * (0.28 + y) + (fine - 0.5) * 0.85 * y - 0.95 * y * y + 0.06;
    f *= smoothstep(1.0, 0.80, y) * smoothstep(1.0, 0.86, abs(i.q.x)) * smoothstep(-0.02, 0.10, y);
    float a = smoothstep(0.02, 0.55, f), core = smoothstep(0.42, 1.25, f + 0.25 * (1 - y));
    float3 c = float3(1.20, 0.115, 0.006) * a + float3(0.85, 0.27, 0.016) * core + float3(0.10, 0.28, 0.06) * core * core;
    return float4(c * FLAME_HUE * i.k.z * power * 3.1, 0);
}
#endif
)HLSL";
