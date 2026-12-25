#pragma once

// The moonbase's materials, prints and sky (XHALLS.md), for the halls' pixel shader
// (room_luxury_gpu.h, MOON defined).

static const char* kMoonAirHlsl = R"HLSL(
#define LAMP_HUE(l) (lamps[l].w < 0 ? CYAN * 0.4 : WARM)
static const float3 SUNLIT = 0, AMBIENT_LOW = 0, AMBIENT_HIGH = 0, MIST = 0, MIST_SUN = 0;
static const float HAZE = 1e9, MISTY = 0, AIR_THICK = 0.004;
static const float3 AIR = float3(0.070, 0.045, 0.030);
static const float3 SEA_FAR = 0, SEA_NEAR = 0, SEA_LIGHT = 0, SEA_SUN = 0, SEA_EDGE = 0;
)HLSL";

static const char* kMoonHlsl = R"HLSL(
static const float3 AMBERS = float3(1.55, 0.60, 0.12), ICE = float3(0.55, 1.05, 1.35);
float Fbm2(float2 p) { return 0.50 * Noise2(p) + 0.26 * Noise2(p * 2.07 + 3.1) + 0.14 * Noise2(p * 4.3 + 7.7) + 0.10 * Noise2(p * 8.9 + 1.3); }
float Segment(float2 p, float2 a, float2 b) { float2 q = p - a, e = b - a; return length(q - e * saturate(dot(q, e) / dot(e, e))); }
float BoxLine(float2 p, float2 c, float2 h) { float2 q = abs(p - c) - h; return abs(max(q.x, q.y)); }

float3 SkyAt(float3 d, float now)
{
    float3 S = SunDir(), col = 0;
    // Stars: cells on the sphere's six faces, one star in some of them; the galaxy's band has more.
    float3 a = abs(d);
    float2 f = a.x > a.y && a.x > a.z ? d.yz / a.x : (a.y > a.z ? d.xz / a.y : d.xy / a.z);
    float face = a.x > a.y && a.x > a.z ? 1 : (a.y > a.z ? 2 : 3);
    float band = exp(-pow(dot(d, normalize(float3(0.35, 0.62, -0.42))) * 4.2, 2)), dust = Fbm2(f * 5 + face * 7);
    col += float3(0.0105, 0.0110, 0.0165) * band * dust * dust * 2.4;
    [unroll] for (int k = 0; k < 2; k++)
    {
        float2 q = f * (k ? 150 : 62) + face * 31.7, i = floor(q), g = frac(q) - 0.5;
        float h = Hash(i + 3.1 * k), on = step(1 - (k ? 0.10 + 0.22 * band : 0.09), h);
        float2 at = (float2(Hash(i + 7.3), Hash(i + 11.9)) - 0.5) * 0.7;
        float w = max(length(fwidth(q)) * 0.75, 0.05), s = on * exp(-dot(g - at, g - at) / (w * w)) * min(0.05 / w, 1) ;
        float3 hue = lerp(float3(1.0, 0.80, 0.62), float3(0.72, 0.85, 1.0), Hash(i + 5.7));
        col += hue * s * (k ? 0.45 : 1.5) * (0.25 + pow(Hash(i + 17.3), 5) * 3.2);
    }
    // The Earth, half lit by the same sun: seas, land, swirls of cloud, its rim of air.
    float3 E = normalize(float3(-sin(0.86) * cos(0.185), sin(0.185), -cos(0.86) * cos(0.185))), X = normalize(cross(float3(0, 1, 0), E)), Y = cross(E, X);
    float2 e = float2(dot(d, X), dot(d, Y)) / 0.074;
    float r = length(e);
    if (dot(d, E) > 0 && r < 1.25)
    {
        float3 n = X * e.x + Y * e.y - E * sqrt(saturate(1 - r * r));
        float3 L = normalize(X * 0.72 - E * 0.62 + Y * 0.30);
        float2 m = float2(e.x * 0.94 - e.y * 0.34, e.x * 0.34 + e.y * 0.94); m = m / (0.62 + 0.38 * sqrt(saturate(1 - r * r)));
        float land = smoothstep(0.50, 0.56, Fbm2(m * 2.1 + 4.4)), cloud = smoothstep(0.46, 0.74, Fbm2(float2(m.x * 2.4 + 0.9 * Fbm2(m * 2.0 + 9), m.y * 4.6) + 1.7));
        float3 c = lerp(float3(0.012, 0.055, 0.190), lerp(float3(0.10, 0.12, 0.045), float3(0.26, 0.17, 0.085), Noise2(m * 5)), land);
        c = lerp(c, 0.78, cloud * 0.92);
        float lit = saturate(dot(n, L) * 1.15 + 0.06), w = fwidth(r);
        c = c * lit * 1.15 + float3(0.10, 0.30, 0.85) * pow(saturate(r), 7) * (lit + 0.02) * 0.9;
        float disc = smoothstep(1 + w, 1 - w, r);
        col = lerp(col, c, disc) + float3(0.08, 0.26, 0.80) * (1 - disc) * exp(-max(r - 1, 0) * 26) * saturate(dot(normalize(X * e.x + Y * e.y), L) + 0.35) * 0.55;
    }
    // The sun: a hard disc, and the rays the glass draws from it.
    float s = max(dot(d, S), 0), away = sqrt(max(2 - 2 * s, 0));
    float3 U = normalize(cross(float3(0, 1, 0), S)), V = cross(S, U);
    float an = atan2(dot(d, V), dot(d, U));
    float rays = pow(abs(cos(an * 3 + 0.3)), 240) * 1.0 + pow(abs(cos(an * 3 + 0.82)), 200) * 0.45 + pow(abs(cos(an * 11 + 0.7)), 40) * 0.12;
    col += float3(1.0, 0.92, 0.76) * 14 * smoothstep(0.0205, 0.0175, away);
    col += float3(1.0, 0.60, 0.25) * (0.75 * exp(-away * 24) + 0.060 * exp(-away * 7.0) + rays * (1.60 * exp(-away * 13) + 0.05 * exp(-away * 5)));
    return col;
}

float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.030, 0.026, 0.026), float3(0.014, 0.012, 0.012), smoothstep(0, 0.6, -r.y)) * lerp(LAMPS, DAY, 0.15);
    if (r.x < -0.01)
    {
        // The window: black sky, a bright plain under it, the sun.
        float t = (-hall.x - p.x) / r.x;
        float3 q = p + t * r;
        float soft = 0.03 + rough * t * 0.5, cut = max(0.36 * (extra[2].w - extra[2].z) - min(q.z - extra[2].x, extra[2].y - q.z), 0);
        float in1 = smoothstep(-soft, soft, q.z - extra[2].x) * smoothstep(-soft, soft, extra[2].y - q.z) * smoothstep(-soft, soft, q.y - extra[2].z - cut) * smoothstep(-soft, soft, extra[2].w - cut - q.y);
        float s = max(dot(r, SunDir()), 0);
        float3 view = float3(0.34, 0.33, 0.33) * smoothstep(0.03 + rough * 0.4, -0.03 - rough * 0.4, r.y - 0.05) + float3(0.012, 0.014, 0.020) + float3(1.0, 0.72, 0.42) * (2.2 * pow(s, 3 + 40 / (0.02 + rough)) + 0.35 * pow(s, 12));
        c = lerp(c, view * 0.42 * DAY, in1);
    }
    if (r.y > 0.02 && p.y < extra[0].y - 0.33)
    {
        float t = (extra[0].y - 0.32 - p.y) / r.y;
        float2 q = p.xz + t * r.xz;
        float d = length(q - extra[0].xz), soft = 0.006 + rough * t * 0.30;
        c = lerp(c, 0.025 * LAMPS, smoothstep(1.45, 1.35, d));
        c += LAMPS * float3(1.0, 0.70, 0.42) * 7.0 * Streak(d - 1.02, 0.105, soft);
        // The bars of ice between the ribs, the amber ones on the ribs.
        float x = abs(abs(q.x) - 0.56 * (hall.x - 1.05)), along = abs(frac((q.y - glowRect.w) / extra[3].x) - 0.5) * extra[3].x;
        if (d > 1.7) c += LAMPS * ICE * 3.4 * Streak(x - 0.13, 0.020, soft) * smoothstep(0.24 * extra[3].x + soft, 0.24 * extra[3].x - soft, along);
        float edge = abs(q.x) - (hall.x - 0.55), rib = 0.5 * extra[3].x - along;
        c += LAMPS * AMBERS * 3.2 * Streak(rib, 0.017, soft) * smoothstep(0.35 + soft, 0.25 - soft, abs(edge));
    }
    if (r.z < -0.02)
    {
        float t = (glowRect.w + 0.10 - p.z) / r.z;
        if (t > 0)
        {
            float2 q = p.xy + t * r.xy;
            float soft = 0.005 + rough * t * 0.28, X = extra[1].x, T = extra[1].y, B = extra[1].z, x = abs(q.x) / X, ym = (q.y - 0.5 * (T + B)) / (0.5 * (T - B));
            float se = soft / X;
            c += LAMPS * (ICE * smoothstep(0.31 - se, 0.33 + se, x) * smoothstep(0.70 + se, 0.68 - se, x) + AMBERS * smoothstep(0.16 + se, 0.14 - se, x)) * 5.0 * Streak(q.y - T, 0.024, soft);
            c += LAMPS * ICE * 3.0 * smoothstep(0.33 - se, 0.35 + se, x) * smoothstep(0.55 + se, 0.53 - se, x) * Streak(q.y - B, 0.018, soft);
            c += LAMPS * AMBERS * 4.6 * Streak(abs(q.x) - X, 0.024, soft) * smoothstep(0.78, 0.66, abs(ym)) * smoothstep(0.02, 0.10, abs(ym));
            c += LAMPS * AMBERS * 3.0 * Streak(q.y - extra[1].w, 0.014, soft) * smoothstep(0.50, 0.60, x) * smoothstep(1.25, 1.10, x);
        }
    }
    return c;
}

// A rocket in a ring, on -1..1.
float Rocket(float2 p)
{
    float2 q = float2(p.x * 0.80 - p.y * 0.60, p.x * 0.60 + p.y * 0.80);
    float t = saturate((q.y + 0.42) / 1.06), wide = 0.165 * sqrt(max(1 - t * t * t, 0)) * smoothstep(-0.35, 0.35, t);
    float d = max(abs(q.x) - wide, abs(q.y - 0.11) - 0.53);
    float2 f = float2(abs(q.x), q.y);
    d = min(d, max(max(f.x - 0.34 + (f.y + 0.46) * 0.55, -(f.y + 0.52) + 0.25 * f.x), max(0.08 - f.x, f.y + 0.02)));
    d = max(d, 0.055 - length(q - float2(0, 0.20)));
    d = min(d, max(abs(f.x - 0.03 * (1 + q.y)) - 0.03, abs(q.y + 0.62) - 0.12));
    float ring = abs(length(p) - 0.88) - 0.030;
    float swoosh = max(abs(length(p - float2(0.35, -0.55)) - 0.80) - 0.035, -p.x - 0.75);
    return min(min(d, ring), max(swoosh, 0.03 - d));
}
float Lander(float2 p)
{
    float2 q = float2(abs(p.x), p.y);
    float d = Segment(q, float2(0.20, -0.16), float2(0.52, -0.62));
    d = min(d, Segment(q, float2(0.30, 0.02), float2(0.52, -0.62))); d = min(d, Segment(q, float2(0.18, -0.34), float2(0.42, -0.40)));
    d = min(d, Segment(q, float2(0.43, -0.63), float2(0.61, -0.63)));
    d = min(d, Segment(q, float2(0, 0.03), float2(0.32, 0.03))); d = min(d, Segment(q, float2(0.32, 0.03), float2(0.32, -0.20))); d = min(d, Segment(q, float2(0, -0.20), float2(0.32, -0.20)));
    d = min(d, Segment(q, float2(0.10, 0.03), float2(0.10, -0.20))); d = min(d, Segment(q, float2(0.09, -0.21), float2(0.15, -0.36))); d = min(d, Segment(q, float2(0, -0.36), float2(0.15, -0.36)));
    d = min(d, Segment(q, float2(0.12, 0.05), float2(0.27, 0.17))); d = min(d, Segment(q, float2(0.27, 0.17), float2(0.27, 0.38))); d = min(d, Segment(q, float2(0.27, 0.38), float2(0.14, 0.52))); d = min(d, Segment(q, float2(0, 0.52), float2(0.14, 0.52)));
    d = min(d, abs(length(q - float2(0.0, 0.17)) - 0.075)); d = min(d, Segment(q, float2(0.09, 0.34), float2(0.19, 0.42))); d = min(d, Segment(q, float2(0.19, 0.42), float2(0.21, 0.30))); d = min(d, Segment(q, float2(0.21, 0.30), float2(0.09, 0.34)));
    d = min(d, abs(length(q - float2(0.36, 0.26)) - 0.045)); d = min(d, Segment(p, float2(0.10, 0.52), float2(0.18, 0.68))); d = min(d, abs(length(p - float2(0.20, 0.71)) - 0.05));
    d = min(d, Segment(p, float2(-0.32, 0.02), float2(-0.42, -0.60)));
    return d;
}
// Lines of small print: words as runs of marks.
float Text(float2 q, float rows, float cols, float2 aa)
{
    float2 g = q * float2(cols, rows), i = floor(g), f = frac(g);
    float word = step(0.24, Hash(float2(floor(i.x / 5 + Hash(i.yy) * 3), i.y))), end = step(i.x / cols, 0.55 + 0.45 * Hash(float2(i.y, 3.3)));
    float ink = step(0.18, f.x) * step(f.x, 0.80) * step(0.25, f.y) * step(f.y, 0.70) * step(0.30, Hash(floor(g * float2(3, 3)) + 0.7));
    float blur = saturate(max(aa.x * cols, aa.y * rows) * 1.6 - 0.4);
    return word * end * lerp(ink, 0.32 * step(0.25, f.y) * step(f.y, 0.70), blur);
}
)HLSL";

static const char* kMoonMaterialsHlsl = R"HLSL(
    float now = misc.x, day = DAY * room; float3 power = LAMPS * room;
    float hollow = smoothstep(0.25, 0.95, i.lamp.w);
    if (mat == 43) { emission = SkyAt(-v, now) * day * 3.4; albedo = 0; coat = 0; }
    else if (mat == 81)
    {
        // Dust and rock in raw sunlight: no air, so no softness.
        float2 q = i.p.xz;
        float3 S = normalize(float3(-0.42, 0.36, -0.84)), b = n;
        [unroll] for (int k = 0; k < 3; k++)
        {
            float f = k == 0 ? 0.55 : (k == 1 ? 2.6 : 11.0), fade = saturate(1.6 - fwidth(q.x + q.y) * f * 1.1) * (k == 0 ? 0.45 : 0.34), e = 0.22;
            float h0 = Noise2(q * f + 3.7 * k), hx = Noise2(q * f + 3.7 * k + float2(e, 0)), hz = Noise2(q * f + 3.7 * k + float2(0, e));
            b += float3(h0 - hx, 0, h0 - hz) / e * fade * 0.62;
        }
        b = normalize(b);
        float tone = 0.62 + 0.42 * Fbm2(q * 0.035) + 0.22 * Fbm2(q * 1.3) + 0.25 * Fbm2(q * 0.0021);
        float lit = pow(saturate(dot(b, S)), 0.72) * i.uv.x;
        emission = tone * (float3(1.0, 0.965, 0.92) * lit * 0.62 + float3(0.0035, 0.0048, 0.0075)) * day * 3.6; albedo = 0; coat = 0;
    }
    else if (mat == 32 || mat == 0)
    {
        float2 q = tuv / 1.6;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        albedo = c.rgb * 0.62 * lerp(0.55, 1, hollow); metal = c.rgb * 0.75; gloss = c.a; bump = 1;
    }
    else if (mat == 34 || mat == 33 || mat == 15 || mat == 6)
    {
        float4 c = colourMap.Sample(wrap, float3(tuv * 1.7, 0));
        float wear = Fbm2(tuv * 9), brushed = Noise2(i.uv * float2(42, 460)) - 0.5;
        slope = (normalMap.Sample(wrap, float3(tuv * 1.7 + 0.3, 1)).xy * 2 - 1) * 0.12;
        float3 base = mat == 34 || mat == 6 ? float3(0.205, 0.205, 0.215) : (mat == 15 ? float3(0.42, 0.415, 0.41) : float3(0.60, 0.60, 0.62));
        metal = base * (0.62 + 0.62 * wear) * (1 + 0.10 * brushed) * lerp(0.45, 1, hollow); albedo = base * 0.24 * (0.7 + 0.6 * wear); gloss = (mat == 33 ? 0.72 : 0.60) - 0.16 * (wear - 0.5) + 0.06 * brushed; bump = 1;
    }
    else if (mat == 83)
    {
        float t = Fbm2(tuv * float2(7, 30));
        metal = lerp(float3(0.36, 0.145, 0.070), float3(0.80, 0.40, 0.235), t) * lerp(0.4, 1, hollow); albedo = metal * 0.16; gloss = 0.62 - 0.2 * (1 - t);
    }
    else if (mat == 3)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv / 1.8, 1));
        slope = normalMap.Sample(wrap, float3(i.uv / 1.8, 1)).xy * 2 - 1;
        albedo = c.rgb * 0.50; metal = c.rgb * 1.9 + 0.012; gloss = saturate(c.a * 1.12); bump = 1; f0 = 0.055;
    }
    else if (mat == 80)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv / 0.40, 2));
        slope = normalMap.Sample(wrap, float3(i.uv / 0.40, 2)).xy * 2 - 1;
        albedo = c.rgb * 0.4; metal = c.rgb; gloss = c.a; bump = 1;
    }
    else if (mat == 4)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1;
        slope = slope * 0.8 + (normalMap.Sample(wrap, float3(q * 0.23 + 0.37, 3)).xy * 2 - 1) * 0.45;
        albedo = float3(0.0165, 0.0150, 0.0145) * (0.55 + 0.75 * c.r); gloss = c.a; bump = 1; f0 = 0.05;
    }
    else if (mat == 85) { float g = Noise2(i.uv * float2(260, 90)); albedo = float3(0.62, 0.170, 0.020) * (0.75 + 0.4 * g); gloss = 0.38; sheen = 0.2; }
    else if (mat == 66)
    {
        // Orange wool: a twill with a soft nap.
        float foot = max(fwidth(i.uv.x), fwidth(i.uv.y));
        float tw = lerp(0.5 + 0.5 * sin((i.uv.x + i.uv.y) * 1900), 0.5, saturate(foot * 900)), nap = Noise2(i.uv * float2(320, 190));
        albedo = float3(0.66, 0.190, 0.018) * (0.66 + 0.30 * tw + 0.22 * nap) * lerp(0.6, 1, hollow); gloss = 0.08; sheen = 0.6; coat = 0;
    }
    else if (mat == 77)
    {
        // The suit's cloth; helmet and mug wear the same white.
        float2 q = tuv * 260; float foot = saturate(max(fwidth(q.x), fwidth(q.y)) * 0.8);
        float weave = lerp(0.5 + 0.25 * sin(q.x * 6.283) + 0.25 * sin(q.y * 6.283), 0.5, foot), dirt = Fbm2(tuv * 5);
        albedo = float3(0.74, 0.725, 0.69) * (0.90 + 0.12 * weave) * lerp(0.80, 1.05, dirt) * lerp(float3(0.42, 0.38, 0.34), 1, hollow); gloss = 0.32; sheen = 0.12; coat = 0;
    }
    else if (mat == 78) { metal = float3(1.0, 0.62, 0.20) * 0.95; albedo = float3(0.10, 0.045, 0.008); gloss = 0.94; }
    else if (mat == 84)
    {
        float w = Fbm2(tuv * 8), grain = lerp(Noise2(tuv * 420), 0.5, saturate(fwidth(tuv.x) * 420));
        albedo = float3(0.046, 0.049, 0.057) * (0.62 + 0.5 * w + 0.35 * grain); gloss = 0.44 + 0.12 * (w - 0.5);
        albedo += 0.05 * smoothstep(0.70, 0.80, Noise2(tuv * float2(60, 9))) * smoothstep(0.55, 0.75, w);
    }
    else if (mat == 79)
    {
        // Prints, by number.
        uint what = i.mat.y;
        float2 q = i.uv, p = q * 2 - 1, aa = max(fwidth(q), 1e-5);
        float w = max(aa.x, aa.y) * 2;
        gloss = 0.35;
        if (what == 1 || what == 12)
        {
            float ink = Line(Rocket(p), w * 1.2) * (what == 1 ? 0.75 : 0.92) * (0.72 + 0.4 * Noise2(q * 90));
            albedo = lerp(what == 1 ? float3(0.018, 0.017, 0.017) : float3(0.040, 0.043, 0.050), float3(0.46, 0.45, 0.43), ink);
        }
        else if (what == 2)
        {
            float r = length(p), moon = max(length(p - float2(-0.02, 0.02)) - 0.55, 0.50 - length(p - float2(0.26, 0.18))), stars = 9;
            [unroll] for (int k = 0; k < 7; k++) { float2 a = float2(Hash(float2(k, 1.3)), Hash(float2(k, 5.1))) * 1.3 - 0.65; float2 e = abs(p - a); stars = min(stars, max(e.x * 3 + e.y, e.x + e.y * 3) - 0.055); }
            float sail = max(max(p.x - 0.12 - 0.35 * (p.y + 0.35), -(p.x + 0.12) - 0.15 * p.y), max(abs(p.y - 0.02) - 0.36, -9));
            albedo = float3(0.012, 0.018, 0.040) * (0.8 + 0.5 * Fbm2(q * 30));
            albedo = lerp(albedo, float3(0.66, 0.64, 0.60), max(Line(moon, w), Line(stars, w)));
            albedo = lerp(albedo, float3(0.62, 0.20, 0.03), Line(abs(r - 0.93) - 0.022, w));
            albedo = lerp(albedo, float3(0.55, 0.54, 0.50), Line(abs(r - 0.86) - 0.012, w) + 0.7 * step(abs(r - 0.76), 0.055) * step(p.y, -0.35) * step(0.35, Hash(floor(float2(atan2(p.y, p.x) * 22, 1)))));
        }
        else if (what == 3)
        {
            // The lander's blueprint.
            p.y *= 1.25;
            float line_ = Line(Lander(p * 0.98 + float2(0, 0.02)) - 0.0035, w * 0.8), grid = 0.10 * Line(min(abs(frac(q.x * 12) - 0.5) / 12, abs(frac(q.y * 15) - 0.5) / 15) - 0.0004, w * 0.5);
            line_ = max(line_, 0.65 * Line(BoxLine(p, 0, float2(0.93, 1.17)) - 0.003, w)); line_ = max(line_, 0.7 * Text(float2((q.x - 0.07) / 0.30, (q.y - 0.90) / 0.05), 1, 16, aa * float2(3.3, 20)) * step(0.07, q.x) * step(q.x, 0.37) * step(0.90, q.y) * step(q.y, 0.95));
            line_ = max(line_, 0.55 * Text(float2((q.x - 0.62) / 0.31, (q.y - 0.055) / 0.11), 5, 26, aa * float2(3.2, 9)) * step(0.62, q.x) * step(q.x, 0.93) * step(0.055, q.y) * step(q.y, 0.165));
            line_ = max(line_, 0.45 * Text(float2((q.x - 0.07) / 0.25, (q.y - 0.055) / 0.085), 4, 22, aa * float2(4, 11)) * step(0.07, q.x) * step(q.x, 0.32) * step(0.055, q.y) * step(q.y, 0.14));
            line_ = max(line_, 0.4 * Line(min(Segment(p, float2(-0.70, -0.62), float2(-0.70, 0.60)), Segment(p, float2(-0.58, -0.76), float2(0.58, -0.76))) - 0.002, w * 0.7));
            albedo = lerp(float3(0.012, 0.019, 0.034) * (0.8 + 0.5 * Fbm2(q * 9)), float3(0.52, 0.56, 0.60), saturate(line_ + grid)); emission = line_ * float3(0.5, 0.6, 0.7) * power * 0.05; gloss = 0.55;
        }
        else if (what == 6) { albedo = lerp(float3(0.05, 0.05, 0.053), 0.42, Text((q - float2(0.12, 0.2)) / float2(0.76, 0.6), 2, 18, aa * 1.6) * step(0.12, q.x) * step(q.x, 0.88)); metal = 0.12; }
        else if (what == 7)
        {
            // A flag: a rocket on orange and white.
            float stripe = step(0.5, frac(q.y * 3)); albedo = lerp(float3(0.62, 0.17, 0.02), float3(0.66, 0.65, 0.62), stripe);
            if (q.x < 0.45) albedo = lerp(float3(0.015, 0.028, 0.075), 0.66, Line(Rocket(float2(q.x / 0.225 - 1, p.y)), w * 2));
        }
        else
        {
            // A front of dials, knobs and switches.
            float cells = what == 5 ? 4 : 6; float2 g = float2(q.x * cells, q.y * 2), id = floor(g), f = (frac(g) - 0.5) * 2; float kind = Hash(id + what * 3.7);
            albedo = 0.030; metal = 0.035; float hot = 0;
            float d = length(f), ww = w * 2.4;
            if (kind < 0.36) { float an = 1.2 + 4 * Hash(id + 9.1); albedo = lerp(albedo, 0.008, Line(d - 0.66, ww)); albedo = lerp(albedo, 0.36, Line(abs(d - 0.74) - 0.03, ww) + Line(Segment(f, 0.25 * float2(cos(an), sin(an)), 0.58 * float2(cos(an), sin(an))) - 0.05, ww)); }
            else if (kind < 0.62) { float a = Line(max(abs(f.x) - 0.78, abs(f.y) - 0.55), ww); albedo = lerp(albedo, float3(0.05, 0.04, 0.03), a); float an = 0.6 + 1.9 * Hash(id + 4.1); hot = a * (0.10 + Line(Segment(f, float2(0, -0.5), float2(0, -0.5) + 0.85 * float2(cos(an), sin(an))) - 0.02, ww) + 0.6 * step(0.35, abs(frac(f.x * 6) - 0.5)) * step(0.36, f.y) * step(f.y, 0.48)); }
            else { float2 s = float2(frac(q.x * cells * 3), frac(q.y * 4)) - 0.5; float h = Hash(floor(float2(q.x * cells * 3, q.y * 4)) + 1.9); albedo = lerp(albedo, 0.30, Line(max(abs(s.x) - 0.16, abs(s.y) - 0.24), ww)); hot = step(0.62, h) * Line(max(abs(s.x) - 0.12, abs(s.y - 0.12) - 0.08), ww) * 1.6; }
            emission = float3(1.3, 0.55, 0.12) * hot * power * 1.6; gloss = 0.5;
        }
        albedo *= lerp(0.7, 1, hollow);
    }
    else if (mat == 82)
    {
        uint what = i.mat.y; float2 q = i.uv, aa = max(fwidth(q), 1e-5); float w = max(aa.x, aa.y);
        albedo = 0.006; gloss = 0.82; f0 = 0.05;
        if (what == 9)
        {
            // Amber glass with bars across it.
            float bars = smoothstep(0.30, 0.22, abs(frac(q.y * 4) - 0.5)) * step(0.06, q.x) * step(q.x, 0.94), sign = 0.55 + 0.45 * step(0.35, Hash(floor(q * float2(7, 4)) + seed));
            emission = AMBERS * lerp(0.12, sign, bars) * power * 2.5;
        }
        else
        {
            float2 e = min(q, 1 - q); float in1 = smoothstep(0.02, 0.05, min(e.x, e.y));
            float3 c = float3(0.010, 0.035, 0.060);
            float grid = Line(min(abs(frac(q.x * 8) - 0.5) / 8, abs(frac(q.y * 6) - 0.5) / 6) - 0.001, w * 1.2);
            c += float3(0.02, 0.10, 0.14) * grid;
            if (what == 10)
            {
                float2 p = (q - float2(0.34, 0.52)) * float2(1.3, 1); float r = length(p), turn = atan2(p.y, p.x) + now * 0.35;
                c += float3(0.10, 0.55, 0.85) * (Line(abs(r - 0.30) - 0.004, w * 1.5) + 0.6 * Line(abs(r - 0.18) - 0.003, w * 1.5) + 0.35 * step(r, 0.30) * pow(frac(turn / 6.2832), 6));
                c += float3(0.18, 0.62, 0.85) * step(r, 0.30) * smoothstep(0.55, 0.62, Fbm2(p * 14 + 3)) * 0.5;
                c += float3(0.25, 0.75, 0.95) * Text((q - float2(0.68, 0.15)) / float2(0.26, 0.7), 9, 12, aa * float2(4, 1.5)) * step(0.68, q.x) * step(q.x, 0.94) * step(0.15, q.y) * step(q.y, 0.85) * 0.8;
            }
            else
                [unroll] for (int k = 0; k < 3; k++) { float y = 0.24 + 0.26 * k + 0.075 * sin(q.x * (17 + 9 * k) - now * (0.8 + 0.4 * k)) * (0.4 + 0.6 * Noise2(float2(q.x * 7 - now * 0.3, k))); c += (k == 1 ? float3(0.9, 0.42, 0.10) : float3(0.15, 0.65, 0.95)) * Line(abs(q.y - y) * 0.6 - 0.004, w * 1.4); }
            emission = c * in1 * (0.90 + 0.10 * sin(q.y * 420)) * power * 3.6;
        }
    }
    else if (mat == 37) { emission = ICE * power * 4.4; albedo = 0; coat = 0; }
    else if (mat == 38 || mat == 14) { emission = AMBERS * power * 3.6; albedo = 0; coat = 0; }
    else if (mat == 53) { emission = lerp(float3(1.45, 1.02, 0.62), float3(1.5, 1.25, 0.95), smoothstep(0, 0.35, 0.5 - abs(i.uv.y - 0.5))) * power * 4.2; albedo = 0; coat = 0; }
    else if (mat == 69) { emission = lerp(float3(1.6, 0.62, 0.13), float3(2.2, 1.45, 0.62), saturate(dot(n, v))) * power * 4.6; albedo = 0; coat = 0; }
    else if (mat == 70) { albedo = float3(0.72, 0.56, 0.36); gloss = 0.5; emission = float3(1.7, 0.80, 0.24) * (0.45 + 1.1 * smoothstep(0.0, 0.09, i.uv.y)) * power * 1.7; }
    else if (mat == 22) { albedo = 0.012; metal = float3(0.095, 0.092, 0.090); gloss = 0.55; }
    else if (mat == 50) { albedo = float3(0.030, 0.014, 0.007); gloss = 0.7; }
    else { albedo = 0.007; gloss = 0.5; coat = mat == 9 ? 0 : 1; }
)HLSL";
