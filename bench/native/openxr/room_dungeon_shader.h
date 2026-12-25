#pragma once

// The dungeon's materials, its emblem and its moonbeams (XHALLS.md), for the halls' pixel shader
// (room_luxury_gpu.h, DUNGEON defined).

static const char* kDungeonAirHlsl = R"HLSL(
#define LAMP_HUE(l) WARM
static const float3 SUNLIT = 0, AMBIENT_LOW = 0, AMBIENT_HIGH = 0, MIST = 0, MIST_SUN = 0;
static const float HAZE = 1e9, MISTY = 0, AIR_THICK = 0.010;
static const float3 AIR = float3(0.060, 0.036, 0.024);
static const float3 SEA_FAR = 0, SEA_NEAR = 0, SEA_LIGHT = 0, SEA_SUN = 0, SEA_EDGE = 0;
)HLSL";

static const char* kDungeonHlsl = R"HLSL(
static const float3 FLAMES = float3(1.55, 0.66, 0.155), MOON = float3(0.30, 0.56, 1.0);
float Fbm2(float2 p) { return 0.50 * Noise2(p) + 0.26 * Noise2(p * 2.07 + 3.1) + 0.14 * Noise2(p * 4.3 + 7.7) + 0.10 * Noise2(p * 8.9 + 1.3); }
float Segment(float2 p, float2 a, float2 b, float ra, float rb) { float2 q = p - a, e = b - a; float t = saturate(dot(q, e) / dot(e, e)); return length(q - e * t) - lerp(ra, rb, t); }

// A window's light at (s, y) on the wall: inside the lancet, between its bars and leads. extra[1]: half width, sill, spring, its arcs' radius.
float InWindow(float2 q, float soft, bool leads)
{
    float r = extra[1].x, R = extra[1].w;
    float x = abs(q.x), top = extra[1].z + sqrt(max(R * R - (x + R - r) * (x + R - r), 0));
    float a = smoothstep(soft, -soft, x - r) * smoothstep(-soft, soft, q.y - extra[1].y) * smoothstep(soft, -soft, q.y - top);
    if (leads)
    {
        a *= smoothstep(0.012 - soft * 0.5, 0.030 + soft, x);
        float2 d = float2(q.x + q.y * 0.52, q.x - q.y * 0.52) / 0.150, c = abs(frac(d) - 0.5);
        float w = soft / 0.150;
        a *= lerp(1, smoothstep(0.5 + w * 0.5, 0.40 - w, max(c.x, c.y)), saturate(1.3 - w * 2));
    }
    return a;
}
float BayOf(float z) { float b = extra[3].x; return (frac((z - glowRect.w) / b) - 0.5) * b; }

float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.050, 0.026, 0.012), float3(0.022, 0.012, 0.007), smoothstep(-0.1, 0.7, abs(r.y))) * lerp(LAMPS, DAY, 0.2);
    if (r.x < -0.02)
    {
        float t = (-hall.x - p.x) / r.x; float3 q = p + t * r;
        if (q.z > glowRect.w && q.z < extra[3].y) c += DAY * MOON * 1.5 * InWindow(float2(BayOf(q.z), q.y), 0.02 + rough * t * 0.45, false);
    }
    if (r.y > 0.02)
    {
        // The great hoop of candles.
        float t = (extra[0].y + 0.15 - p.y) / r.y;
        if (t > 0) { float d = length(p.xz + t * r.xz - extra[0].xz); c += LAMPS * FLAMES * 1.6 * Streak(d - extra[0].w, 0.035, 0.03 + rough * t * 0.35); }
    }
    return c;
}
// The house's mark: a dragon coiled in a lozenge, on -1..1. x: the lozenge's lines, y: the dragon.
float2 Emblem(float2 p)
{
    float d = abs(p.x) + abs(p.y) - 0.96, ring = min(abs(d) - 0.032, abs(d + 0.135) - 0.013) * 0.72;
    float b = 9;
    b = min(b, Segment(p, float2(0.06, -0.70), float2(0.20, -0.50), 0.004, 0.030)); b = min(b, Segment(p, float2(0.20, -0.50), float2(0.12, -0.32), 0.030, 0.048)); b = min(b, Segment(p, float2(0.12, -0.32), float2(-0.14, -0.20), 0.048, 0.066));
    b = min(b, Segment(p, float2(-0.14, -0.20), float2(-0.20, -0.02), 0.066, 0.078)); b = min(b, Segment(p, float2(-0.20, -0.02), float2(-0.02, 0.12), 0.078, 0.070)); b = min(b, Segment(p, float2(-0.02, 0.12), float2(0.13, 0.26), 0.070, 0.056));
    b = min(b, Segment(p, float2(0.13, 0.26), float2(0.06, 0.44), 0.056, 0.052)); b = min(b, Segment(p, float2(0.06, 0.44), float2(-0.16, 0.40), 0.056, 0.014)); b = min(b, Segment(p, float2(0.05, 0.40), float2(-0.10, 0.33), 0.030, 0.008));
    b = min(b, Segment(p, float2(0.09, 0.47), float2(0.17, 0.66), 0.032, 0.003)); b = min(b, Segment(p, float2(0.11, 0.42), float2(0.28, 0.52), 0.028, 0.003));
    // Its wing: a skin scalloped between three fingers; and spines down its back.
    float2 w = p - float2(0.02, 0.08); float wing = max(max(w.y - 0.42 * w.x - 0.06, -(w.y + 0.62 * w.x) + 0.02), max(w.x - 0.46, 0.13 - length(p - float2(0.47, 0.03))));
    wing = max(wing, 0.10 - length(p - float2(0.24, -0.17))); b = min(b, wing);
    b = min(b, Segment(p, float2(-0.24, 0.02), float2(-0.40, 0.12), 0.036, 0.003)); b = min(b, Segment(p, float2(-0.24, -0.10), float2(-0.42, -0.06), 0.034, 0.003)); b = min(b, Segment(p, float2(-0.18, -0.20), float2(-0.32, -0.27), 0.034, 0.003)); b = min(b, Segment(p, float2(-0.12, 0.09), float2(-0.24, 0.24), 0.034, 0.003));
    return float2(ring, b);
}
)HLSL";

static const char* kDungeonMaterialsHlsl = R"HLSL(
    float now = misc.x, day = DAY * room; float3 power = LAMPS * room;
    float hollow = smoothstep(0.20, 0.95, i.lamp.w);
    float flicker = 0.94 + 0.06 * sin(now * 5.1 + i.p.x * 3) * sin(now * 7.7 + i.p.z * 2);
    if (mat == 16)
    {
        float2 q = i.uv / 3.3;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        // Up close, the stone's own grain.
        float near_ = saturate(1.4 - fwidth(q.x) * 1800);
        slope += (normalMap.Sample(wrap, float3(i.uv / 0.47, 1)).xy * 2 - 1) * 0.35 * near_;
        albedo = c.rgb * 1.15 * (0.82 + 0.36 * Fbm2(i.uv * 0.9)) * lerp(0.45, 1, hollow); gloss = c.a; bump = 1; f0 = 0.04;
    }
    else if (mat == 17 || mat == 28 || mat == 1 || mat == 0 || mat == 14)
    {
        float2 q = (mat == 28 ? tuv * 1.5 : tuv) / 1.25;
        float4 c = colourMap.Sample(wrap, float3(q, 1));
        slope = normalMap.Sample(wrap, float3(q, 1)).xy * 2 - 1;
        albedo = lerp(c.rgb, Lum(c.rgb).xxx * float3(1.12, 1.0, 0.86), 0.65) * (mat == 28 ? 1.70 : 1.25) * (0.75 + 0.5 * Fbm2(tuv * 2.3)); gloss = c.a * 0.9; bump = mat == 28 ? 0.6 : 1; f0 = 0.04;
        albedo *= lerp(0.38, 1, hollow);
        if (mat == 1)
        {
            // Ribs are laid of single stones: a joint across them, each stone its own tone.
            float2 e = i.uv; float n0 = floor(e.x / 0.29), f = abs(frac(e.x / 0.29) - 0.5) * 0.29, w = fwidth(e.x);
            albedo *= (0.74 + 0.5 * Hash(float2(n0, 3.7))) * lerp(1, 0.30, smoothstep(0.137 - w, 0.1425, f));
        }
    }
    else if (mat == 3)
    {
        float2 q = i.uv / 2.3;
        float4 c = colourMap.Sample(wrap, float3(q, 4));
        slope = normalMap.Sample(wrap, float3(q, 4)).xy * 2 - 1;
        albedo = lerp(c.rgb, Lum(c.rgb).xxx * float3(1.15, 1.0, 0.86), 0.55) * 1.55; gloss = saturate(c.a * 1.10); bump = 1; f0 = 0.05;
    }
    else if (mat == 68)
    {
        float2 q = float2(i.uv.x, i.uv.y / 1.55);
        float4 c = colourMap.Sample(wrap, float3(q, 2));
        slope = (normalMap.Sample(wrap, float3(q, 2)).xy * 2 - 1) * 0.8; bump = 1;
        albedo = lerp(c.rgb, Lum(c.rgb).xxx, 0.18) * 0.92 * (0.86 + 0.28 * Noise2(i.uv * float2(5, 9))); gloss = 0.10; sheen = 0.45; coat = 0;
    }
    else if (mat == 4)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1;
        slope = slope * 0.8 + (normalMap.Sample(wrap, float3(q * 0.23 + 0.37, 3)).xy * 2 - 1) * 0.6;
        float worn = Fbm2(tuv * 7), rub = smoothstep(0.52, 0.75, worn);
        albedo = lerp(float3(0.047, 0.0245, 0.0155), float3(0.128, 0.066, 0.039), 0.42 * rub + 0.25 * c.r) * (0.70 + 0.6 * c.r); gloss = c.a * lerp(1.0, 0.86, rub); bump = 1; f0 = 0.05;
    }
    else if (mat == 86)
    {
        // Fur: dark at the root, pale at the tips.
        float tip = i.uv.y, tone = i.uv.x;
        albedo = lerp(float3(0.060, 0.032, 0.018), lerp(float3(0.27, 0.185, 0.115), float3(0.55, 0.43, 0.30), tone * tone), smoothstep(0.10, 1.0, tip)); gloss = 0.22; sheen = 0.5; coat = 0;
    }
    else if (mat == 61)
    {
        float g = Noise2(i.uv.yx * float2(90, 5)) * 0.55 + Noise2(i.uv.yx * float2(240, 11)) * 0.3 + 0.25 * Noise2(i.uv.yx * float2(18, 2));
        albedo = lerp(float3(0.040, 0.021, 0.012), float3(0.170, 0.088, 0.045), saturate(g)) * lerp(0.45, 1, hollow); gloss = 0.36 + 0.12 * g;
    }
    else if (mat == 22 || mat == 15 || mat == 6 || mat == 33 || mat == 34)
    {
        float wear = Fbm2(tuv * 14);
        metal = (mat == 6 ? float3(0.66, 0.44, 0.20) : (mat == 33 ? float3(0.66, 0.63, 0.58) : float3(0.215, 0.185, 0.160))) * (0.55 + 0.85 * wear); albedo = metal * 0.10; gloss = (mat == 33 ? 0.80 : 0.52) + 0.18 * (wear - 0.5);
        if (mat == 6 && i.n.y > 0.2 && i.uv.x > 1e3) metal *= 0.5;
    }
    else if (mat == 31)
    {
        // Old amber glass with a flame behind it.
        float2 q = i.uv, e = min(q, 1 - q); bool table_ = i.mat.y == 200;
        float2 f = (q - float2(0.5, 0.30)) * (table_ ? float2(1.0, 0.9) : float2(1.3, 1.0));
        float heart = exp(-dot(f, f) * (table_ ? 5.0 : 7.0)), wave = 0.80 + 0.35 * Noise2(q * float2(9, 14) + seed * 40);
        float3 c = lerp(float3(1.05, 0.34, 0.045), float3(1.75, 1.02, 0.36), saturate(heart * 1.15));
        float lead = 1;
        if (!table_) { float2 d = float2(q.x + q.y * 1.4, q.x - q.y * 1.4) * 1.5; float2 g = abs(frac(d) - 0.5); float wide = max(max(fwidth(d.x), fwidth(d.y)), 1e-4), near_ = saturate(1.6 - wide * 4); lead = lerp(0.88, smoothstep(0.5 + wide * 0.3, 0.462 - wide * 0.7, max(g.x, g.y)), near_); }
        emission = c * (0.20 + 1.15 * heart) * wave * lerp(0.05, 1, lead) * power * flicker * (table_ ? 2.6 : 4.4); albedo = 0.02; gloss = 0.7; coat = 0;
    }
    else if (mat == 87)
    {
        // Leaded panes against a snowy night; old glass, no two panes alike.
        float2 q = i.uv, d = float2(q.x + q.y * 0.52, q.x - q.y * 0.52) / 0.150, id = floor(d), g = frac(d) - 0.5;
        float w = max(max(fwidth(d.x), fwidth(d.y)), 1e-4), lead = smoothstep(0.455 - w * 0.6, 0.470 + w * 0.6, max(abs(g.x), abs(g.y)));
        float tone = 0.62 + 0.62 * Hash(id + 5.5), bend = Noise2(q * 26 + id * 3);
        float2 out_ = q + float2(-v.z, v.y) / max(abs(v.x), 0.25) * -1.4;
        float sky_ = Fbm2(out_ * float2(1.1, 1.5) + 2), hill = smoothstep(-0.10, 0.10, out_.y - 0.20 - 0.9 * Fbm2(float2(out_.x * 0.9, 1.7)) + 0.25);
        float3 c = lerp(float3(0.10, 0.17, 0.30), lerp(float3(0.10, 0.27, 0.72), float3(0.42, 0.78, 1.40), sky_ * sky_ * 1.5), 0.30 + 0.70 * hill) * tone * (0.75 + 0.5 * bend);
        c += float3(0.6, 0.8, 1.0) * 0.55 * smoothstep(0.50, 0.95, 1 - (q.y - extra[1].y) / 0.16 + 0.5 * Noise2(q * 40) - 0.35);
        emission = c * (1 - lead) * day * 1.75; albedo = 0.012 * lead; metal = 0.05 * lead; gloss = 0.6;
        float2 b = normalize(g + 1e-4) * smoothstep(0.42, 0.5, max(abs(g.x), abs(g.y))); slope = b * 0.5; coat = 0;
    }
    else if (mat == 21)
    {
        float2 q = i.uv;
        float weave = 0.5 + 0.5 * cos(q.x * 1500) * cos(q.y * 1500), wear = Noise2(q * 9 + seed * 31) * 0.6 + Noise2(q * 37) * 0.4;
        albedo = float3(0.105, 0.0070, 0.0100) * lerp(0.62, 1.15, wear) * lerp(1, 0.8 + 0.4 * weave, saturate(1 - fwidth(q.x) * 420)); gloss = 0.16; sheen = 0.55; coat = 0;
        float w = max(length(fwidth(q)) * 0.8, 0.0012);
        float2 m = Emblem(float2(q.x / 0.175, (0.72 - q.y) / 0.340)) * 0.19;
        float mark = max(Line(m.x, w), Line(m.y, w)), hem = Line(abs(abs(q.x) - 0.222) - 0.0045, w);
        albedo = lerp(albedo, float3(0.34, 0.215, 0.110) * lerp(0.7, 1.0, wear), saturate(mark + 0.75 * hem));
    }
    else if (mat == 79)
    {
        // The emblem, burnt into the leather and rubbed with gold; on the arms, a carved lozenge.
        float2 p = i.uv * 2 - 1; float w = max(length(fwidth(p)) * 0.7, 0.004);
        float4 c = colourMap.Sample(wrap, float3(i.uv * float2(0.71, 1.14), 3));
        albedo = lerp(float3(0.040, 0.0175, 0.0105), float3(0.080, 0.036, 0.020), Fbm2(i.uv * 6)) * (0.7 + 0.6 * c.r); gloss = c.a * 0.9; f0 = 0.05;
        float2 m = i.mat.y == 1 ? Emblem(p * 0.985) : float2(min(abs(abs(p.x) + abs(p.y) - 0.86) - 0.05, min(abs(abs(p.x) + abs(p.y) - 0.52) - 0.03, abs(max(abs(p.x), abs(p.y)) - 0.93) - 0.035)), 9);
        float d = min(m.x, m.y), ink = Line(d, w), rubbed = 0.55 + 0.6 * Noise2(i.uv * 70);
        float2 up_ = float2(ddx(d), ddy(d));
        albedo = lerp(albedo, float3(0.40, 0.245, 0.120) * rubbed, ink * 0.85); albedo *= 1 - 0.55 * smoothstep(0.05, 0.0, abs(d - 0.012)) * (1 - ink);
        if (i.mat.y != 1) { albedo = lerp(float3(0.045, 0.027, 0.017), float3(0.150, 0.088, 0.050), ink) * (0.7 + 0.6 * Noise2(i.uv * float2(60, 6))); gloss = 0.3; }
    }
    else if (mat == 23)
    {
        float2 q = i.uv * 13; float a = Noise2(q + 3), b = Noise2(q * 2.3 + float2(0, now * 0.12)), hot = smoothstep(0.42, 0.80, 0.6 * a + 0.6 * b);
        albedo = 0.02; emission = lerp(float3(0.20, 0.020, 0.002), float3(2.0, 0.72, 0.12), hot * hot) * power * 2.8 * flicker; coat = 0;
    }
    else if (mat == 69) { emission = lerp(float3(1.6, 0.68, 0.15), float3(2.3, 1.60, 0.75), saturate(dot(n, v))) * power * 5.0 * flicker; albedo = 0; coat = 0; }
    else if (mat == 70)
    {
        // Wax: lit through from its own flame.
        float glow_ = saturate(i.uv.y / 0.12);
        albedo = float3(0.66, 0.50, 0.31); gloss = 0.5; emission = float3(1.50, 0.62, 0.15) * (0.22 + 1.1 * glow_ * glow_) * power * 1.35 * flicker;
    }
    else if (mat == 66) { albedo = float3(0.42, 0.31, 0.19) * (0.7 + 0.5 * Hash(floor(i.uv * 900))); gloss = 0.08; sheen = 0.4; coat = 0; }
    else { albedo = 0.007; gloss = 0.4; coat = mat == 9 ? 0 : 1; }
    // Where the moon comes in, and what it has crossed: only what faces the windows takes it.
    if (coat >= 0 && mat != 87 && mat != 31 && mat != 9)
    {
        float t = (i.p.x + hall.x) / extra[2].x; float3 q = i.p - extra[2].xyz * t;
        if (t > 0.35 && t < 6.5 && q.z > glowRect.w && q.z < extra[3].y)
        {
            float in_ = InWindow(float2(BayOf(q.z), q.y), 0.012 + t * 0.011, true);
            emission += albedo * MOON * in_ * saturate(dot(n, -extra[2].xyz)) * smoothstep(0.30, 0.85, i.lamp.w) * day * 1.9;
        }
    }
)HLSL";

static const char* kDungeonLightMain = R"HLSL(
float4 main(VOut i, float4 at : SV_Position) : SV_Target
{
    // Moonlight in the dust: soft at its edges, thinning as it falls, gone where a sheet is seen edge on.
    float3 v = normalize(eye.xyz - i.p), n = normalize(i.n);
    float u = 2 * i.uv.x - 1, d = i.uv.y, power = DAY * house.w * eye.w;
    float soft = exp(-u * u * 4.2) - 0.015, fall = smoothstep(0.0, 0.05, d) * pow(saturate(1 - d), 1.35), face = smoothstep(0.05, 0.75, abs(dot(n, v)));
    // (No pattern to speak of: on a sheet it would look painted. Only a breath of dust, on the move.)
    float dust = 0.95 + 0.10 * Noise2(i.p.zy * 0.9 + i.p.x * 0.7 + float2(misc.x * 0.09, -misc.x * 0.05));
    float near_ = smoothstep(0.4, 1.6, length(eye.xyz - i.p));
    float3 c = MOON * saturate(soft) * fall * face * dust * near_ * 0.15 * power;
    c += (Hash(at.xy) - 0.5) * 0.12 * c;                 // (against bands; any more is grain)
    return float4(max(c, 0), 0);
}
#endif
)HLSL";
