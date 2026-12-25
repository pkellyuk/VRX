#pragma once

// The Future Room's materials, sky and holograms (XHALLS.md): kNextHlsl goes into the halls'
// pixel shader (room_luxury_gpu.h, NEXT defined); kNextLightMain draws what is only light
// (holograms, the glass's reflections) and kNextGlareHlsl the lamps' glare, both added.

static const char* kNextAirHlsl = R"HLSL(
// (The frame's cyan ring is in ThemeMirror, so its lamps have no glint.)
#define LAMP_HUE(l) (lamps[l].w < 0 ? CYAN * (l > 8 && l < 13 ? 0.0 : 1.0) : WARM)
static const float3 SUNLIT = float3(2.6, 1.05, 0.46), AMBIENT_LOW = float3(0.30, 0.19, 0.36), AMBIENT_HIGH = float3(0.34, 0.34, 0.66), MIST = float3(0.42, 0.29, 0.50), MIST_SUN = float3(0.40, 0.16, 0.02);
static const float HAZE = 7500, MISTY = 0.96, AIR_THICK = 0.0065;
static const float3 AIR = float3(0.276, 0.204, 0.432);
static const float3 SEA_FAR = float3(0.190, 0.140, 0.360), SEA_NEAR = float3(0.110, 0.088, 0.270), SEA_LIGHT = float3(0.74, 0.44, 0.60), SEA_SUN = float3(1.10, 0.62, 0.42), SEA_EDGE = float3(1.0, 0.48, 0.24);
)HLSL";

static const char* kNextHlsl = R"HLSL(
float3 SkyAt(float3 d, float now)
{
    float az = atan2(-d.x, -d.z), el = asin(clamp(d.y, -1, 1));
    float3 S = SunDir();
    float s = max(dot(d, S), 0);
    float3 col = SkyBase(d);
    // The sun, veiled at its foot, and its light in the air.
    col += float3(1.0, 0.62, 0.30) * (1.6 * smoothstep(0.99972, 0.99986, s) + 0.55 * pow(s, 900) + 0.30 * pow(s, 90));
    // Stars high up, and long ribbons of light.
    float2 g = float2(az * cos(el), el) * 95, i = floor(g);
    float h = Hash(i + 9.7), foot = max(length(fwidth(g)), 1e-4), size = max(0.055, foot * 0.7);
    if (h < 0.16) { float2 c = 0.25 + 0.5 * float2(Hash(i + 1.3), Hash(i + 4.9)); col += smoothstep(0.35, 0.95, el) * (0.4 + 0.9 * frac(h * 57)) * 0.0040 / (size * size) * exp(-pow(length(g - i - c) / size, 2)) * float3(0.8, 0.85, 1.0); }
    for (int k = 0; k < 3; k++)
    {
        float bend = el - (0.62 + 0.17 * k) - 0.20 * sin(az * (1.3 + 0.3 * k) + 1.7 * k + now * 0.004);
        float along = 0.5 + 0.5 * sin(az * (2.1 + k) + k * 2.6 + now * 0.012);
        col += float3(0.75, 0.42, 0.85) * along * along * (0.16 * exp(-abs(bend) * 90) + 0.05 * exp(-abs(bend) * 14)) * (0.4 + 0.6 * Noise2(float2(az * 9 + k * 5, bend * 60)));
    }
    // Thin high cloud, lit from below.
    if (d.y > 0.02)
    {
        float2 q = d.xz / (d.y + 0.22);
        float4 c = colourMap.Sample(wrap, float3(q * float2(0.33, 0.15) + float2(now * 0.0005, 0), 4));
        float veil = smoothstep(0.46, 0.80, c.g * 0.7 + c.b * 0.45) * smoothstep(0.03, 0.20, d.y);
        col = lerp(col, float3(0.72, 0.38, 0.52) + float3(0.55, 0.22, 0.05) * pow(s, 4), veil * 0.42);
    }
    col = CloudSea(col, az, el, now);
    return col;
}

// The room's own lights and window along a mirrored ray.
float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.040, 0.036, 0.055), float3(0.012, 0.012, 0.018), smoothstep(0, 0.6, -r.y));
    if (r.x < -0.01)
    {
        // The window: the sky between its ribs.
        float t = (-hall.x * 0.93 - p.x) / r.x;
        float3 q = p + t * r;
        float sill = extra[2].x + 0.42 + (extra[2].y - extra[2].x) * smoothstep(extra[2].z, extra[2].w, q.z), soft = 0.05 + rough * t * 0.6;
        float in1 = smoothstep(-soft, soft, q.y - sill) * smoothstep(-soft, soft, q.z - glowRect.w) * smoothstep(-soft, soft, extra[3].y - q.z);
        float rib = abs(frac((q.z - glowRect.w) / extra[3].x + 0.5) - 0.5) * extra[3].x;
        c = lerp(c, SkyBase(normalize(r + float3(0, 0.02, 0))) * 3.0, in1 * (1 - 0.8 * smoothstep(0.05 + soft, 0.05, rib) / (1 + 8 * soft)));
    }
    else
    {
        float t = (hall.x * 0.92 - p.x) / max(r.x, 1e-3);
        float3 q = p + t * r;
        float rib = abs(frac((q.z - glowRect.w) / extra[3].x + 0.5) - 0.5) * extra[3].x;
        c += WARM * 7.0 * Streak(rib, 0.017, rough * t * 0.22) * smoothstep(-1.0, 0.0, q.y) * step(0.02, r.x);
    }
    if (r.y > 0.02)
    {
        float t = (extra[0].y - 0.40 - p.y) / r.y;
        if (t > 0)
        {
            float d = length(p.xz + t * r.xz - extra[0].xz), soft = 0.004 + rough * t * 0.30;
            c = lerp(c, float3(0.05, 0.05, 0.07), smoothstep(1.7, 1.6, d));
            c += WARM * 9.0 * Streak(d - 1.42, 0.030, soft) + float3(1.0, 0.72, 0.45) * 9.0 * Streak(d - 0.95, 0.035, soft) + float3(0.20, 0.75, 1.2) * 9.0 * Streak(d - 0.50, 0.030, soft) + CYAN * 1.2 * exp(-d * d / (0.09 + soft));
        }
    }
    if (r.z < -0.02)
    {
        float t = (glowRect.w + 0.10 - p.z) / r.z;
        if (t > 0)
        {
            float2 q = p.xy + t * r.xy;
            float d = RoundRect(q, float2(-extra[1].x, extra[1].z), float2(extra[1].x, extra[1].y), extra[1].w), soft = 0.004 + rough * t * 0.28;
            c += float3(0.18, 0.72, 1.2) * 9.0 * Streak(d, 0.022, soft) + WARM * 6.0 * Streak(d - 0.37, 0.014, soft);
        }
    }
    return c * lampColour.w;
}

// Thin printed circuits: runs of line with angled corners and pads, in a band u along, v across.
float Traces(float2 q, float2 aa)
{
    float a = 0;
    [unroll] for (int k = 0; k < 3; k++)
    {
        float2 g = q * float2(2.6 + 1.7 * k, 30) + float2(k * 3.7, k * 0.33), i = floor(g), f = frac(g);
        float h = Hash(i + k * 13.1), on = step(h, 0.34), kink = step(0.8, Hash(i + 5.3 + k));
        float y = f.y - 0.5 - kink * clamp((f.x - 0.5) * 4, -0.5, 0.5);
        float w = (k == 0 ? 0.20 : 0.09) + 0.0 * h;
        a = max(a, on * saturate(0.5 - (abs(y) - w) / max(aa.y * 30, 0.05)) * smoothstep(0.0, 0.06, f.x) * smoothstep(1.0, 0.94, f.x) * (k == 0 ? 1.0 : 0.6) * saturate(0.45 / max(aa.y * 30, 0.05)));
    }
    return a;
}
)HLSL";

static const char* kNextMaterialsHlsl = R"HLSL(
    float now = misc.x, power = level * room;
    if (mat >= 43 && mat <= 47)
    {
        // Outside.
        float3 o;
        if (mat == 43) o = SkyAt(-v, now);
        else if (mat == 44)
        {
            // Silver towers; their windows by the storey.
            float2 q = i.uv / float2(3.4, 4.6), cell = floor(q), f = frac(q), w = max(fwidth(q), 1e-4);
            float blur = saturate(max(w.x, w.y) * 1.3 - 0.35), h = Hash(cell + seed * 191);
            float pane = smoothstep(0.12, 0.22, f.x) * smoothstep(0.88, 0.78, f.x) * smoothstep(0.20, 0.30, f.y) * smoothstep(0.85, 0.75, f.y);
            float3 hue = frac(h * 31) < 0.75 ? float3(1.0, 0.60, 0.28) : float3(0.45, 0.80, 1.0);
            float3 lit = lerp(pane * step(0.60, h) * hue * (0.5 + 1.0 * frac(h * 17)), float3(0.80, 0.62, 0.45) * 0.13, blur);
            float band = smoothstep(0.90, 1.0, frac(i.uv.y / 37 + seed)) * saturate(1.5 - max(w.x, w.y));
            float3 a = lerp(float3(0.34, 0.33, 0.44), float3(0.20, 0.22, 0.34), frac(seed * 7)) * (0.85 + 0.15 * pane);
            if (abs(n.y) > 0.75) { lit = 0; band = 0; a = float3(0.24, 0.25, 0.32); }
            float3 mirror = SkyBase(reflect(-v, n)) * 0.42;
            o = Outside(a, n, i.p, v, dist, lit * 1.25 + band * float3(0.4, 0.8, 1.1) * 0.8 + mirror * pow(1 - saturate(dot(n, v)), 2) + mirror * 0.25, now);
        }
        else if (mat == 45)
        {
            float2 q = i.uv * 0.02;
            float grain = Noise2(q * 3 + seed * 9) * 0.5 + Noise2(q * 9) * 0.3 + Noise2(q * 27) * 0.2;
            float3 rock = float3(0.27, 0.215, 0.26) * (0.45 + 1.1 * grain) * (0.72 + 0.4 * Noise2(float2(i.p.y * 0.09, seed * 7 + grain * 2)));
            float green = smoothstep(0.35, 0.65, n.y + 0.25 * (grain - 0.5)) + 0.45 * smoothstep(-28, 4, i.p.y - 0.0 * dist) * smoothstep(0.55, 0.75, Noise2(i.uv * 0.09)) * step(-0.2, n.y);
            o = Outside(lerp(rock, float3(0.105, 0.20, 0.095) * (0.6 + 0.9 * grain), saturate(green)), n, i.p, v, dist, 0, now);
        }
        else if (mat == 46)
        {
            float a = Noise2(float2(i.uv.x * 0.55, i.uv.y * 0.035 - now * 0.55)) * 0.6 + Noise2(float2(i.uv.x * 1.6, i.uv.y * 0.09 - now * 1.1)) * 0.4;
            o = Outside(lerp(0.45, 0.95, a) * float3(0.80, 0.88, 1.0), n, i.p, v, dist, 0.10 + 0.16 * a, now);
        }
        else
        {
            float trim = seed > 0.01 ? step(0.93, frac(i.uv.x * 0.23 + seed)) : 0;
            float edge = seed < 0.01 && i.uv.y > 0.86 && i.uv.y < 0.97 ? 1 : 0;
            o = Outside(float3(0.36, 0.35, 0.44), n, i.p, v, dist, trim * float3(0.5, 0.9, 1.2) * 0.9 + edge * float3(0.35, 0.75, 1.1) * 0.55 + SkyBase(reflect(-v, n)) * 0.22, now);
        }
        emission = o * power * 3.5; albedo = 0; coat = 0;
    }
    else if (mat == 32)
    {
        float2 q = tuv / 1.9;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        albedo = c.rgb * 0.42; metal = c.rgb * 0.95; gloss = c.a; bump = 1;
    }
    else if (mat == 33 || mat == 34 || mat == 55)
    {
        float2 fine = i.uv * float2(38, 520);
        float brushed = lerp(0.5, Hash(floor(fine)) , 0.0) + (Noise2(fine) - 0.5) * saturate(1.2 - fwidth(fine.y));
        albedo = 0.03;
        if (mat == 33) { metal = float3(0.60, 0.585, 0.625) * (0.93 + 0.14 * brushed); gloss = 0.68 + 0.10 * (brushed - 0.5); }
        else { metal = mat == 34 ? float3(0.155, 0.150, 0.175) : 0.02; gloss = 0.62; }
        if (mat == 55) { metal = 0; }
    }
    else if (mat == 35)
    {
        // Pearl lacquer: a clear coat over a fine shimmer.
        float fleck = Hash(floor(i.uv * 900));
        albedo = float3(0.560, 0.545, 0.590) * lerp(1, 0.97 + 0.06 * fleck, saturate(1.5 - fwidth(i.uv.x) * 900)); gloss = 0.78; f0 = 0.055; sheen = 0.10;
    }
    else if (mat == 3)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv / 1.8, 1));
        slope = normalMap.Sample(wrap, float3(i.uv / 1.8, 1)).xy * 2 - 1;
        albedo = c.rgb * 0.8; gloss = c.a + 0.02; bump = 0.7; f0 = 0.075;
    }
    else if (mat == 36)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv / 0.42, 2));
        slope = normalMap.Sample(wrap, float3(i.uv / 0.42, 2)).xy * 2 - 1;
        albedo = c.rgb * 0.35; metal = c.rgb * 1.8; gloss = c.a + 0.1; bump = 1;
    }
    else if (mat == 4)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = (normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1) * 0.55;
        albedo = float3(0.026, 0.025, 0.044) * (0.6 + 0.65 * c.r); gloss = c.a - 0.12; bump = 1; f0 = 0.045; sheen = 0.16;
    }
    else if (mat == 37) { emission = float3(0.20, 0.80, 1.30) * power * 4.6; albedo = 0; coat = 0; }
    else if (mat == 14 || mat == 38) { emission = float3(1.55, 0.62, 0.13) * power * 4.0; albedo = 0; coat = 0; }
    else if (mat == 53) { emission = float3(1.40, 1.02, 0.66) * power * 4.6; albedo = 0; coat = 0; }
    else if (mat == 39)
    {
        // Black glass with lit traces in it; a pulse runs along them.
        float a = Traces(float2(i.uv.x, i.uv.y), max(fwidth(i.uv), 1e-5));
        float run = 0.65 + 0.35 * sin(i.uv.x * 2.2 - now * 1.3 + seed * 20);
        emission = float3(0.10, 0.60, 1.00) * a * run * power * 3.0;
        albedo = 0.006; gloss = 0.86; f0 = 0.06;
    }
    else if (mat == 54)
    {
        // The arm's touch pad.
        float2 q = (i.uv - 0.5) * float2(0.135, 0.15), w = max(fwidth(q), 1e-5);
        float aa = max(w.x, w.y), a = Line(abs(length(q - float2(0, 0.022)) - 0.034) - 0.0013, aa) + 0.6 * Line(abs(length(q - float2(0, 0.022)) - 0.024) - 0.0008, aa);
        a += 0.8 * Line(max(abs(abs(q.x) - 0.024) - 0.013, abs(q.y + 0.045) - 0.004), aa) + 0.7 * Line(abs(max(abs(q.x) - 0.060, abs(q.y) - 0.066)) - 0.0010, aa);
        emission = float3(0.12, 0.65, 1.05) * a * power * 3.4; albedo = 0.008; gloss = 0.88; f0 = 0.05;
    }
    else if (mat == 48)
    {
        // Petals: pale at the edge, deep at the heart, lit through.
        float3 c = lerp(float3(0.62, 0.055, 0.180), float3(0.90, 0.42, 0.60), saturate(i.uv.x * 1.15)) * lerp(0.85, 1.12, frac(seed * 5.7));
        albedo = c; gloss = 0.2; coat = 0; sheen = 0.25;
        emission = c * float3(0.75, 0.42, 0.55) * power * 0.33;
    }
    else if (mat == 49)
    {
        float rib = 1 - 0.35 * saturate(1 - i.uv.y * 6);
        albedo = lerp(float3(0.045, 0.115, 0.030), float3(0.105, 0.185, 0.050), frac(seed * 3.3)) * rib; gloss = 0.45; f0 = 0.04;
        emission = albedo * power * 0.35;
    }
    else if (mat == 50) { float g = Noise2(i.uv * float2(60, 14)) * 0.6 + Noise2(i.uv * float2(160, 40)) * 0.4; albedo = float3(0.085, 0.055, 0.042) * lerp(0.45, 1.5, g); gloss = 0.2; }
    else if (mat == 51) { albedo = float3(0.72, 0.60, 0.36) * lerp(0.82, 1.1, frac(seed * 7.7)); gloss = 0.25; }
    else if (mat == 52)
    {
        // Frosted glass round a flame-coloured light.
        float c = saturate(dot(n, v)), y = i.uv.y;
        emission = lerp(float3(1.1, 0.50, 0.16), float3(1.5, 1.02, 0.55), pow(c, 1.5)) * (0.65 + 0.6 * exp(-pow((y - 0.09) * 16, 2))) * power * 3.6;
        albedo = 0.05; gloss = 0.8;
    }
    else { albedo = 0.007; gloss = 0.5; coat = mat == 9 ? 0 : 1; }
)HLSL";

// What is only light: added over the hall.
static const char* kNextLightMain = R"HLSL(
float4 main(VOut i, float4 at : SV_Position) : SV_Target
{
    uint mat = i.mat.x;
    float now = misc.x, power = lampColour.w * house.w * eye.w, seed = i.mat.y / 255.0;
    float3 v = normalize(eye.xyz - i.p), n = normalize(i.n);
    float nv = abs(dot(n, v));
    if (mat == 40)
    {
        // The glass: the ring lamp, the frame's light and the picture in it, more at a glance.
        float3 r = reflect(-v, dot(n, v) < 0 ? -n : n), unused;
        float3 m = Mirrored(i.p, r, 0.05, 0, unused);
        float F = 0.035 + 0.6 * pow(1 - nv, 5);
        return float4(m * F * house.w * eye.w * 0.8, 0);
    }
    float3 c = 0;
    float scan = 0.80 + 0.20 * sin(i.p.y * 900 - now * 5), rim = pow(1 - nv, 2.2);
    if (mat == 41)
    {
        // A world: its grid, its lands as points, its edge.
        float2 g = float2(i.uv.x * 10 / 6.2831853 + now * 0.018, i.uv.y);
        float R = seed < 0.1 ? 0.27 : (seed < 0.2 ? 0.30 : 0.105), lat = asin(clamp(g.y / R, -1, 1));
        float2 q = float2(g.x * 24, lat * 24 / 3.14159), w = max(fwidth(q), 1e-4);
        float2 f = abs(frac(q + 0.5) - 0.5);
        float grid = max(Line(f.x - 0.025, w.x * 1.3) * step(abs(lat), 1.35), Line(f.y - 0.025, w.y * 1.3));
        float land = smoothstep(0.50, 0.58, Noise2(float2(g.x * 9, lat * 2.6) + 3) * 0.65 + Noise2(float2(g.x * 26, lat * 7)) * 0.35);
        float2 dq = float2(g.x * 110 * max(cos(lat), 0.2), lat * 36), dots = abs(frac(dq) - 0.5);
        float fine = saturate(1.4 - max(fwidth(dq.x), fwidth(dq.y)) * 1.6), dotted = lerp(0.35, smoothstep(0.38, 0.22, length(dots)), fine);
        c = float3(0.10, 0.62, 1.05) * (0.16 * grid + 0.75 * land * dotted + 0.055 + 0.85 * rim) * (dot(n, v) > 0 ? 1.0 : 0.4);
    }
    else if (mat == 42)
    {
        // A lit block, or a picture: its edges, its floors, and light rising through it.
        float2 q = i.uv, w = max(fwidth(q), 1e-5);
        float2 cells = abs(frac(q / float2(0.012, 0.016) + 0.5) - 0.5) * float2(0.012, 0.016);
        float lines = max(Line(cells.x - 0.0006, w.x * 1.4), Line(cells.y - 0.0006, w.y * 1.4)) * saturate(1.5 - max(w.x, w.y) * 160);
        float rise = pow(0.5 + 0.5 * sin(q.y * 26 - now * 1.7 + seed * 30), 6);
        c = float3(0.09, 0.60, 1.0) * (0.13 + 0.42 * lines + 0.22 * rise + 0.30 * exp(-q.y * 14));
    }
    else
    {
        float dash = smoothstep(0.30, 0.36, abs(frac(i.uv.x * 0.6 + seed + now * 0.05) - 0.5));
        c = float3(0.10, 0.65, 1.1) * (0.25 + 0.75 * dash) * 0.75;
    }
    return float4(c * scan * power * 3.3, 0);
}
#endif
)HLSL";

static const char* kNextGlareHlsl = R"HLSL(
cbuffer V : register(b0)
{
    float4 m0, m1, m2, m3, eye, lampColour, screen, glowRect, house, hall;
    float4 lamps[16];
};
struct G { float4 pos : SV_Position; float2 q : Q; nointerpolation float3 c : C; };
#ifdef LUXURY_VS
G main(uint id : SV_VertexID)
{
    static const float2 corner[6] = { float2(-1,-1), float2(1,-1), float2(1,1), float2(-1,-1), float2(1,1), float2(-1,1) };
    float4 lamp = lamps[id / 6];
    float3 to = normalize(eye.xyz - lamp.xyz), side = normalize(cross(float3(0, 1, 0), to)), up = cross(to, side);
    G o;
    o.q = corner[id % 6];
    o.c = lamp.w < 0 ? float3(0.05, 0.36, 0.72) : float3(1.0, 0.52, 0.20);
    float size = 1.25 * pow(abs(lamp.w), 0.42);
    float4 p = float4(lamp.xyz + to * 0.14 + (side * o.q.x + up * o.q.y) * size, 1);
    o.pos = float4(dot(m0, p), dot(m1, p), dot(m2, p), dot(m3, p));
    return o;
}
#else
float4 main(G i) : SV_Target
{
    float a = saturate(1 - length(i.q));
    return float4(i.c * (0.10 * a * a + 0.05 * pow(a, 5)) * saturate(lampColour.w * house.w * 3.0) * eye.w, 0);
}
#endif
)HLSL";
