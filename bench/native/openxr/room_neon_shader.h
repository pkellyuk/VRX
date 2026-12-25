#pragma once

// The neon cinema's materials and its night (XHALLS.md), for the halls' pixel shader
// (room_luxury_gpu.h, NEON defined). kNeonLightMain draws what is only light: the glow of every
// line on what it lies on, and what the window's glass reflects.

static const char* kNeonAirHlsl = R"HLSL(
#define LAMP_HUE(l) WARM
static const float3 SUNLIT = 0, AMBIENT_LOW = 0, AMBIENT_HIGH = 0, MIST = 0, MIST_SUN = 0;
static const float HAZE = 1e9, MISTY = 0, AIR_THICK = 0.004;
static const float3 AIR = float3(0.030, 0.036, 0.060);
)HLSL";

static const char* kNeonHlsl = R"HLSL(
static const float3 REDS = float3(1.90, 0.030, 0.105), GREENS = float3(0.030, 1.35, 0.235);
float Fbm2(float2 p) { return 0.50 * Noise2(p) + 0.26 * Noise2(p * 2.07 + 3.1) + 0.14 * Noise2(p * 4.3 + 7.7) + 0.10 * Noise2(p * 8.9 + 1.3); }
// A rectangle with its corners cut: `lo`, `hi`, the cut.
float OctD(float2 p, float2 lo, float2 hi, float cut)
{
    float2 h = 0.5 * (hi - lo), q = abs(p - 0.5 * (lo + hi));
    return max(max(q.x - h.x, q.y - h.y), (q.x + q.y - h.x - h.y + cut) * 0.7071);
}

float3 SkyAt(float3 d, float now)
{
    float3 S = SunDir(), col = SkyBase(d);
    // Stars: cells on the sphere's six faces, one star in some of them.
    float3 a = abs(d);
    float2 f = a.x > a.y && a.x > a.z ? d.yz / a.x : (a.y > a.z ? d.xz / a.y : d.xy / a.z);
    float face = a.x > a.y && a.x > a.z ? 1 : (a.y > a.z ? 2 : 3);
    // The galaxy: a long veil that leans up from the clouds, knotted, brightest at its heart.
    float3 H = normalize(float3(sin(1.62) * cos(0.23), sin(0.23), -cos(1.62) * cos(0.23)));
    float3 X = normalize(cross(float3(0, 1, 0), H)), Y = cross(H, X);
    float2 g = float2(dot(d, X), dot(d, Y)) / max(dot(d, H), 0.05) * 1.75;
    g = float2(g.x * 0.848 - g.y * 0.530, g.x * 0.530 + g.y * 0.848);
    if (dot(d, H) < 0.05) g = 9;
    float2 warped = g + 0.10 * (float2(Fbm2(g * 5 + 1.7), Fbm2(g * 5 + 8.3)) - 0.5);
    float along = exp(-g.x * g.x / 0.30), across = warped.y + 0.05 * sin(g.x * 4.2);
    float veil = exp(-across * across / 0.0085) * along, wide = exp(-across * across / 0.045) * along;
    float knots = Fbm2(warped * float2(16, 26) + 3), fine = Fbm2(warped * float2(46, 70) + 11), lane = smoothstep(0.30, 0.62, Fbm2(warped * float2(9, 24) + 21));
    float heart = exp(-dot(g, g) / 0.0012) + 0.22 * exp(-dot(g, g) / 0.016);
    col += float3(0.17, 0.10, 0.52) * wide * (0.10 + 0.9 * knots * knots) * 0.42;
    col += lerp(float3(0.22, 0.24, 0.95), float3(0.95, 0.30, 0.95), smoothstep(0.35, 0.68, knots)) * veil * lane * lane * (0.05 + 2.2 * fine * fine * fine) * 1.15;
    col += float3(1.15, 0.66, 1.25) * heart * (0.55 + 0.7 * fine);
    [unroll] for (int k = 0; k < 2; k++)
    {
        float2 q = f * (k ? 118 : 46) + face * 31.7, i = floor(q), e = frac(q) - 0.5;
        float h = Hash(i + 3.1 * k), on = step(1 - (k ? 0.10 + 0.30 * wide : 0.085), h);
        float2 at = (float2(Hash(i + 7.3), Hash(i + 11.9)) - 0.5) * 0.7;
        float w = max(length(fwidth(q)) * 0.75, 0.045), s = on * exp(-dot(e - at, e - at) / (w * w)) * min(0.05 / w, 1);
        col += lerp(float3(1.0, 0.86, 0.72), float3(0.62, 0.80, 1.0), Hash(i + 5.7)) * s * (k ? 0.9 : 2.6) * (0.25 + pow(Hash(i + 17.3), 5) * 3.0);
    }
    // The great star: a white heart, a blue bloom, four long rays and four short.
    float s0 = max(dot(d, S), 0), away = sqrt(max(2 - 2 * s0, 0));
    float3 U = normalize(cross(float3(0, 1, 0), S)), V = cross(S, U);
    float2 q = float2(dot(d, U), dot(d, V)), c = float2(q.x + q.y, q.x - q.y) * 0.7071;
    float cross4 = exp(-abs(q.x) * 340) * exp(-abs(q.y) * 13) + exp(-abs(q.y) * 340) * exp(-abs(q.x) * 17), cross8 = exp(-abs(c.x) * 420) * exp(-abs(c.y) * 46) + exp(-abs(c.y) * 420) * exp(-abs(c.x) * 46);
    if (dot(d, S) > 0) col += float3(0.85, 0.94, 1.0) * 16 * smoothstep(0.0125, 0.0070, away) + float3(0.30, 0.58, 1.0) * (2.6 * exp(-away * 62) + 0.30 * exp(-away * 13)) + float3(0.62, 0.82, 1.0) * (2.4 * cross4 + 1.2 * cross8);
    float4 cloud = Vista(d);
    return col * cloud.a + cloud.rgb;
}

// The room's lines, its window and its walls along a mirrored ray.
float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.0125, 0.0070, 0.0085), float3(0.0060, 0.0036, 0.0042), smoothstep(0, 0.6, -r.y)) * LAMPS;
    float C = hall.z, top = C - 0.13;
    if (abs(r.x) > 0.01)
    {
        float t = (r.x > 0 ? hall.x - p.x : -hall.x - p.x) / r.x, soft = 0.004 + rough * t * 0.26;
        float3 q = p + t * r;
        float inside = step(q.y, C) * step(glowRect.w, q.z) * step(q.z, extra[3].y);
        if (r.x > 0)
        {
            float d = OctD(q.zy, extra[1].xz, extra[1].yw, extra[2].x), blur = 0.03 + rough * t * 0.5;
            float3 view = SkyBase(normalize(r + float3(0, 0.02, 0))) * 2.6 + float3(0.030, 0.060, 0.120) * smoothstep(0.22 + rough, -0.05 - rough, r.y);
            c = lerp(c, view * DAY, smoothstep(blur, -blur, d));
            c += LAMPS * GREENS * 13.0 * Streak(d - 0.150, 0.0135, soft);
            c += LAMPS * GREENS * 9.0 * inside * Streak(q.y - top, 0.011, soft);
        }
        else
        {
            float2 lo = float2(extra[2].z + 0.10, glowRect.w * 0 + misc.w + 0.2), hi = float2(extra[2].w - 0.10, top);
            c += LAMPS * REDS * 10.0 * inside * Streak(OctD(q.zy, lo, hi, 0.26), 0.011, soft);
            c += LAMPS * GREENS * 9.0 * inside * Streak(q.y - top, 0.011, soft) * smoothstep(extra[2].w + 0.1, extra[2].w + 0.4, q.z);
            float2 sign = abs(float2(q.z - 0.5 * (extra[2].z + extra[2].w), q.y - extra[3].x)) - float2(0.18, 0.50);
            c += LAMPS * REDS * 2.0 * exp(-pow(max(length(max(sign, 0)), 0) / (0.05 + soft), 2));
        }
    }
    if (r.y > 0.02 && p.y < C - 0.02)
    {
        // The ceiling's two steps.
        float t = (C - p.y) / r.y, soft = 0.004 + rough * t * 0.26;
        float2 q = p.xz + t * r.xz, H = extra[0].xy, z = float2(extra[0].z, extra[0].w);
        float d = OctD(q, float2(-H.x, z.x), float2(H.x, z.y), 0.68);
        c += LAMPS * GREENS * 13.0 * Streak(d - 0.045, 0.0135, soft);
        t = (C + 0.15 - p.y) / r.y; q = p.xz + t * r.xz;
        float e = OctD(q, float2(-H.x + 0.54, z.x + 0.54), float2(H.x - 0.54, z.y - 0.54), 0.52);
        c += LAMPS * REDS * 13.0 * Streak(e - 0.045, 0.0135, soft) * smoothstep(0.02 + soft, -0.02, d);
    }
    return c;
}
)HLSL";

static const char* kNeonMaterialsHlsl = R"HLSL(
    float now = misc.x, day = DAY * room; float3 power = LAMPS * room;
    float hollow = smoothstep(0.25, 0.95, i.lamp.w);
    if (mat == 43) { emission = SkyAt(-v, now) * day * 3.2; albedo = 0; coat = 0; }
    else if (mat == 89 || mat == 90 || mat == 6 || mat == 14)
    {
        // Glass with the gas alight in it: palest where you look through the most of it.
        bool red = mat == 89; float c = saturate(dot(n, v));
        emission = lerp(red ? REDS : GREENS, red ? float3(2.3, 0.26, 0.30) : float3(0.50, 1.70, 0.72), 0.50 * smoothstep(0.55, 1.0, c)) * power * (mat == 14 ? 0.7 : 4.6);
        albedo = 0.03; gloss = 0.8; coat = mat == 14 ? 0 : 1;
    }
    else if (mat == 91 || mat == 0)
    {
        float2 q = tuv / 1.6;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        albedo = c.rgb * float3(0.62, 0.66, 0.72) * lerp(0.55, 1, hollow); gloss = c.a; bump = 1; f0 = 0.045;
    }
    else if (mat == 3)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv / 1.8, 1));
        slope = normalMap.Sample(wrap, float3(i.uv / 1.8, 1)).xy * 2 - 1;
        albedo = c.rgb * 0.85; gloss = saturate(c.a * 1.14); bump = 1; f0 = 0.115;
    }
    else if (mat == 4)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1;
        slope = slope * 0.7 + (normalMap.Sample(wrap, float3(q * 0.23 + 0.37, 3)).xy * 2 - 1) * 0.45;
        albedo = float3(0.026, 0.025, 0.029) * (0.55 + 0.75 * c.r); gloss = c.a * 1.10; bump = 1; f0 = 0.080;
    }
    else if (mat == 84)
    {
        // Black lacquer, not quite flat.
        float w = Fbm2(tuv * 6);
        albedo = float3(0.0135, 0.0130, 0.0150) * (0.75 + 0.5 * w); gloss = 0.70 + 0.10 * (w - 0.5); f0 = 0.075;
    }
    else if (mat == 80)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv * float2(0.23, 0.17) / 0.10, 2));
        slope = normalMap.Sample(wrap, float3(i.uv * float2(0.23, 0.17) / 0.10, 2)).xy * 2 - 1;
        albedo = c.rgb * 0.25; metal = c.rgb * 0.6; gloss = c.a; bump = 1;
    }
    else if (mat == 92)
    {
        // Bamboo, lit green from its planter.
        float streak = Noise2(float2(i.uv.x * 40, i.uv.y * 3) + seed * 90), low = exp(-i.uv.y * 1.7);
        albedo = lerp(float3(0.120, 0.260, 0.045), float3(0.300, 0.330, 0.085), seed) * (0.70 + 0.5 * streak); gloss = 0.62;
        emission = float3(0.045, 0.62, 0.075) * (0.75 + 0.5 * streak) * (0.85 * low + 0.045) * power * 1.9;
    }
    else if (mat == 93)
    {
        // Its leaves: some have turned. The light comes through them.
        float rib = 0.72 + 0.28 * smoothstep(0.0, 0.25, i.uv.y), turned_ = step(0.80, seed);
        float3 leaf = lerp(lerp(float3(0.060, 0.190, 0.024), float3(0.150, 0.270, 0.040), frac(seed * 7.7)), float3(0.300, 0.050, 0.022), turned_);
        albedo = leaf * rib * 1.25; gloss = 0.45; sheen = 0.2;
        emission = leaf * rib * power * lerp(float3(0.35, 0.85, 0.35), float3(1.3, 0.35, 0.3), turned_) * 0.42;
    }
    else if (mat == 94)
    {
        // Paper with a lamp behind it: fibres, and brighter round the lamp.
        float2 q = float2(frac(i.uv.x) - 0.5, i.uv.y - 0.5);
        float fibre = 0.80 + 0.40 * Fbm2(float2(i.uv.x * 14, i.uv.y * 70)), lamp = 0.42 + 0.80 * exp(-dot(q * float2(1.3, 2.0), q * float2(1.3, 2.0)) * 2.6);
        emission = float3(1.75, 1.02, 0.42) * fibre * lamp * power * 2.6; albedo = 0.35; gloss = 0.2; coat = 0;
    }
    else if (mat == 15) { albedo = 0.02; metal = 0.42; gloss = 0.82; }
    else if (mat == 50) { float w = Fbm2(tuv * 30); albedo = float3(0.050, 0.034, 0.024) * (0.4 + 1.1 * w); gloss = 0.2; }
    else { albedo = mat == 9 && i.p.z < glowRect.w + 0.005 ? 0.012 : 0.006; gloss = 0.4; coat = 0; }
)HLSL";

static const char* kNeonLightMain = R"HLSL(
float4 main(VOut i, float4 at : SV_Position) : SV_Target
{
    float3 power = LAMPS * house.w * eye.w;
    if (i.mat.x == 40)
    {
        float3 v = normalize(eye.xyz - i.p), n = normalize(i.n), unused;
        float nv = abs(dot(n, v));
        if (OctD(i.p.zy, extra[1].xz, extra[1].yw, extra[2].x) > 0) return 0;
        float3 m = Mirrored(i.p, reflect(-v, dot(n, v) < 0 ? -n : n), 0.05, 0, unused);
        return float4(m * (0.035 + 0.6 * pow(1 - nv, 5)) * house.w * eye.w * 0.8, 0);
    }
    // uv.x: metres from the line. Its light on the surface, near and far, gone at 0.2 or at an edge.
    float d = abs(i.uv.x), fade = saturate(1 - d / 0.20);
    float g = (0.62 * exp(-d / 0.014) + 0.26 * exp(-d / 0.060)) * fade;
    float3 c = (i.mat.y ? GREENS : REDS) * g * power * 1.15;
    c += (Hash(at.xy) - 0.5) * 0.10 * c;
    return float4(max(c, 0), 0);
}
#endif
)HLSL";
