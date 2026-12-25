#pragma once

// The waifu cinema's materials (XHALLS.md), for the halls' pixel shader (room_luxury_gpu.h, WAIFU
// defined). kWaifuLightMain draws what is only light: the glow of every line on what it lies on,
// and what the case's glass reflects.

static const char* kWaifuAirHlsl = R"HLSL(
#define LAMP_HUE(l) WARM
static const float3 SUNLIT = 0, AMBIENT_LOW = 0, AMBIENT_HIGH = 0, MIST = 0, MIST_SUN = 0;
static const float HAZE = 1e9, MISTY = 0, AIR_THICK = 0.004;
static const float3 AIR = float3(0.050, 0.018, 0.045);
)HLSL";

static const char* kWaifuHlsl = R"HLSL(
static const float3 PINKS = float3(1.90, 0.150, 0.800), VIOLETS = float3(0.66, 0.130, 1.90), CORALS = float3(1.70, 0.36, 0.24);
float Fbm2(float2 p) { return 0.50 * Noise2(p) + 0.26 * Noise2(p * 2.07 + 3.1) + 0.14 * Noise2(p * 4.3 + 7.7) + 0.10 * Noise2(p * 8.9 + 1.3); }
float Ink(float d, float w) { return saturate(0.5 - d / max(w, 1e-6)); }
float Oval(float2 p, float2 c, float2 r) { float2 q = (p - c) / r; float k = length(q); return k * (k - 1) / max(length(q / r), 1e-4); }
float Along(float2 p, float2 a, float2 b, float r0, float r1) { float2 d = b - a; float t = saturate(dot(p - a, d) / dot(d, d)); return length(p - a - t * d) - lerp(r0, r1, t); }
// A cherry blossom of radius 1: less than nothing inside it.
float Bloom(float2 p, float turn)
{
    float q = length(p), a = (atan2(p.y, p.x) + turn) * 5 / (2 * PI), e = abs(a - floor(a) - 0.5) * 2;
    return q - (0.42 + 0.58 * pow(max(1 - e * e, 0), 0.45) - 0.16 * smoothstep(0.22, 0, e));
}
// Blossoms strewn over a plane, one to some of its cells: x how much of one is here, y how far from its heart, z which.
float3 Strewn(float2 p, float share, float w)
{
    float2 i = floor(p), f = p - i;
    float3 o = float3(0, 1, 0);
    [unroll] for (int k = 0; k < 4; k++)
    {
        float2 c = i + float2(k & 1, k >> 1) - step(f, 0.5) * 1.0;
        float h = Hash(c + 3.7), r = 0.26 + 0.20 * Hash(c + 9.1);
        if (h > share) continue;
        float2 d = (p - c - 0.5 - 0.42 * (float2(Hash(c + 1.3), Hash(c + 5.9)) - 0.5)) / r;
        float in_ = Ink(Bloom(d, 6.28 * Hash(c + 7.7)), w / r);
        if (in_ > o.x) o = float3(in_, length(d), Hash(c + 2.9));
    }
    return o;
}

float3 SkyAt(float3 d, float now) { return 0; }

// The room's lines, its paper screens and its case along a mirrored ray.
float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.0125, 0.0050, 0.0115), float3(0.0070, 0.0030, 0.0070), smoothstep(0, 0.6, -r.y)) * LAMPS;
    float C = extra[0].y, top = C - 0.075;
    if (abs(r.x) > 0.01)
    {
        float t = (r.x > 0 ? hall.x - p.x : -hall.x - p.x) / r.x, soft = 0.004 + rough * t * 0.26, blur = 0.03 + rough * t * 0.5;
        float3 q = p + t * r;
        float inside = step(q.y, C) * step(glowRect.w, q.z) * step(q.z, extra[3].y);
        c += LAMPS * VIOLETS * 8.0 * inside * Streak(q.y - top, 0.011, soft);
        float2 lo = r.x > 0 ? float2(extra[2].z, extra[3].x) : float2(extra[1].x, extra[1].z), hi = r.x > 0 ? float2(extra[2].w, extra[3].z) : float2(extra[1].y, extra[1].w);
        float2 e = max(lo - q.zy, q.zy - hi);
        float in_ = smoothstep(blur, -blur, max(e.x, e.y));
        c += LAMPS * in_ * (r.x > 0 ? float3(0.26, 0.10, 0.20) : lerp(float3(1.05, 0.30, 0.62), float3(0.62, 0.30, 0.95), saturate((q.y - lo.y) / (hi.y - lo.y))) * 0.95);
        if (r.x < 0)
        {
            e = max(float2(extra[2].x, extra[3].w) - q.zy, q.zy - float2(extra[2].y, extra[1].w));
            c += LAMPS * smoothstep(blur, -blur, max(e.x, e.y)) * float3(0.80, 0.28, 0.74);
        }
    }
    if (r.y > 0.02 && p.y < C - 0.02)
    {
        float t = (C - p.y) / r.y, soft = 0.004 + rough * t * 0.26;
        float2 q = p.xz + t * r.xz, m = float2(0, 0.5 * (extra[0].z + extra[0].w)), h = float2(extra[0].x, 0.5 * (extra[0].w - extra[0].z)) + 0.06, e = abs(q - m) - h;
        float d = max(e.x, e.y);
        c += LAMPS * CORALS * 11.0 * Streak(d, 0.0165, soft) + LAMPS * float3(0.115, 0.034, 0.066) * smoothstep(0.02 + soft, -0.10 - soft, d);
    }
    return c;
}
// Painted eyes and lips, on a face whose middle is at x = 0. rgb and how much of it covers the skin.
float4 Painted(float2 p, float3 iris, float3 brow, float w)
{
    float4 o = 0;
    float s = p.x < 0 ? -1 : 1; float2 q = float2(abs(p.x), p.y);
    #define COAT(tone_, much_) { float k_ = (much_); o.rgb = lerp(o.rgb, tone_, k_ / max(k_ + o.a * (1 - k_), 1e-4)); o.a = k_ + o.a * (1 - k_); }
    COAT(float3(0.80, 0.16, 0.16), 0.42 * smoothstep(1, 0.1, length((q - float2(0.048, 1.4475)) / float2(0.017, 0.0085))))
    float2 e = float2(0.0335, 1.4760);
    float lid = q.y - 1.4905 + 7.0 * (q.x - 0.036) * (q.x - 0.036), white = max(Oval(q, e, float2(0.0180, 0.0205)), lid);
    COAT(float3(0.86, 0.84, 0.88), Ink(white, w))
    float ball = max(Oval(q, e + float2(-0.0010, -0.0008), float2(0.0128, 0.0180)), max(lid, white));
    COAT(lerp(iris * 1.55, iris * 0.16, smoothstep(1.4640, 1.4880, q.y)), Ink(ball, w))
    COAT(iris * 0.10, Ink(abs(ball + 0.0007) - 0.0007, w) * 0.9)
    COAT(iris * 0.06, Ink(max(Oval(q, e + float2(-0.0010, 0.0005), float2(0.0052, 0.0085)), lid), w))
    // (The light in both eyes comes from the same side.)
    COAT(1.0, Ink(max(Oval(float2(s * q.x, q.y), float2(s * (e.x - 0.001) - 0.0050, e.y + 0.0070), float2(0.0042, 0.0052)), lid), w))
    COAT(0.9, 0.85 * Ink(Oval(float2(s * q.x, q.y), float2(s * (e.x - 0.001) + 0.0045, e.y - 0.0095), float2(0.0024, 0.0026)), w))
    float lash = abs(lid) - lerp(0.0009, 0.0021, saturate((q.x - 0.016) / 0.036));
    COAT(float3(0.022, 0.010, 0.016), Ink(max(lash, abs(q.x - 0.0345) - 0.0190), w))
    COAT(float3(0.022, 0.010, 0.016), Ink(Along(q, float2(0.0515, 1.4888), float2(0.0585, 1.4938), 0.0018, 0.0004), w))
    COAT(float3(0.25, 0.08, 0.08), 0.6 * Ink(max(abs(length((q - e - float2(0, 0.004)) / float2(0.0170, 0.0225)) - 1) * 0.018 - 0.0005, q.y - 1.4610), w))
    COAT(brow, 0.85 * Ink(abs(q.y - 1.5065 + 5.0 * (q.x - 0.031) * (q.x - 0.031)) - 0.0011 + step(0.019, abs(q.x - 0.034)), w))
    COAT(float3(0.62, 0.060, 0.085), Ink(Oval(q, float2(0, 1.4235), float2(0.0090, 0.0028)), w))
    COAT(float3(0.20, 0.015, 0.025), Ink(abs(q.y - 1.4240 - 6.0 * q.x * q.x) - 0.0004 + step(0.0105, q.x), w))
    return o;
}
static const float3 HAIR[7] = { float3(0.62, 0.55, 0.58), float3(0.60, 0.13, 0.30), float3(0.55, 0.50, 0.56), float3(0.030, 0.022, 0.034), float3(0.095, 0.060, 0.260), float3(0.50, 0.29, 0.10), float3(0.040, 0.020, 0.024) };
static const float3 ROBE[7] = { float3(0.050, 0.022, 0.075), float3(0.62, 0.50, 0.55), float3(0.36, 0.018, 0.050), float3(0.030, 0.050, 0.190), float3(0.60, 0.20, 0.32), float3(0.045, 0.150, 0.130), float3(0.55, 0.045, 0.060) };
static const float3 PRINT[7] = { float3(0.78, 0.24, 0.40), float3(0.72, 0.13, 0.30), float3(0.80, 0.52, 0.42), float3(0.74, 0.56, 0.62), float3(0.86, 0.72, 0.76), float3(0.84, 0.58, 0.60), float3(0.82, 0.62, 0.34) };
static const float3 SASH[7] = { float3(0.42, 0.026, 0.060), float3(0.070, 0.036, 0.170), float3(0.040, 0.026, 0.050), float3(0.62, 0.23, 0.10), float3(0.110, 0.045, 0.170), float3(0.52, 0.11, 0.17), float3(0.050, 0.040, 0.050) };
static const float3 IRIS[7] = { float3(0.60, 0.24, 0.06), float3(0.42, 0.10, 0.62), float3(0.62, 0.05, 0.08), float3(0.12, 0.24, 0.62), float3(0.10, 0.42, 0.60), float3(0.08, 0.46, 0.22), float3(0.52, 0.20, 0.06) };
)HLSL";

static const char* kWaifuMaterialsHlsl = R"HLSL(
    float day = DAY * room; float3 power = LAMPS * room;
    uint kind = min(i.mat.y, 6u);
    float hollow = smoothstep(0.25, 0.95, i.lamp.w);
    float px = max(length(fwidth(i.uv)), 1e-5);
    if (mat == 104 || mat == 105 || mat == 106 || mat == 6 || mat == 14 || mat == 119)
    {
        // Lines of light, palest where you look through the most of them.
        float c = saturate(dot(n, v));
        float3 hue = mat == 105 ? VIOLETS : (mat == 106 ? CORALS : (mat == 119 ? float3(1.6, 1.0, 1.35) : PINKS)), heart = mat == 105 ? float3(1.35, 0.75, 2.2) : (mat == 106 ? float3(2.2, 0.66, 0.42) : float3(2.3, 0.80, 1.45));
        emission = lerp(hue, heart, 0.55 * smoothstep(0.50, 1.0, c)) * power * (mat == 14 ? 1.0 : (mat == 6 ? 3.0 : (mat == 106 ? 2.4 : 4.4)));
        albedo = 0.03; gloss = 0.8; coat = mat == 14 ? 0 : 1;
    }
    else if (mat == 91 || mat == 0)
    {
        float2 q = tuv / 1.6;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        albedo = c.rgb * float3(0.66, 0.60, 0.74) * lerp(0.55, 1, hollow); gloss = c.a; bump = 1; f0 = 0.045;
    }
    else if (mat == 3)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv / 0.90, 1));
        slope = normalMap.Sample(wrap, float3(i.uv / 0.90, 1)).xy * 2 - 1;
        albedo = c.rgb * float3(0.44, 0.60, 0.62); gloss = 0.05; bump = 0.8; sheen = 0.35; coat = 0;
    }
    else if (mat == 4 || mat == 117)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1;
        slope = slope * 0.7 + (normalMap.Sample(wrap, float3(q * 0.23 + 0.37, 3)).xy * 2 - 1) * 0.45;
        albedo = (mat == 4 ? float3(0.026, 0.023, 0.028) : float3(0.560, 0.094, 0.245)) * (0.55 + 0.75 * c.r); gloss = c.a * (mat == 4 ? 1.10 : 0.95); bump = 1; f0 = mat == 4 ? 0.075 : 0.045;
    }
    else if (mat == 84)
    {
        float w = Fbm2(tuv * 6);
        albedo = float3(0.0140, 0.0118, 0.0155) * (0.75 + 0.5 * w); gloss = 0.68 + 0.10 * (w - 0.5); f0 = 0.070;
    }
    else if (mat == 80)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv * float2(0.23, 0.17) / 0.10, 2));
        slope = normalMap.Sample(wrap, float3(i.uv * float2(0.23, 0.17) / 0.10, 2)).xy * 2 - 1;
        albedo = c.rgb * 0.25; metal = c.rgb * 0.6; gloss = c.a; bump = 1;
    }
    else if (mat == 107)
    {
        // A petal: palest at its rim, deep pink at the heart, veined; light comes through it.
        float vein = 0.5 + 0.5 * cos(i.uv.x * (9 + 7 * i.uv.y)), root = smoothstep(0.42, 0.02, i.uv.y), rim = smoothstep(0.55, 1.0, i.uv.y);
        float3 tone = lerp(float3(0.86, 0.34, 0.50), float3(0.90, 0.56, 0.66), frac(seed * 5.3));
        albedo = lerp(lerp(tone, float3(0.92, 0.66, 0.74), 0.6 * rim), float3(0.62, 0.035, 0.150), root * 0.85) * (0.88 + 0.14 * vein);
        // Its stamens, with gold at their ends.
        float s = abs(frac(i.uv.x * 1.5 + 0.5) - 0.5);
        albedo = lerp(albedo, float3(0.90, 0.60, 0.20), smoothstep(0.16, 0.06, s) * smoothstep(0.30, 0.34, i.uv.y) * smoothstep(0.44, 0.40, i.uv.y));
        gloss = 0.35; sheen = 0.35; f0 = 0.03;
        emission = albedo * float3(1.0, 0.40, 0.62) * power * 0.16;
    }
    else if (mat == 108)
    {
        // Paper round a lamp, printed with a spray of blossom.
        float2 cell = float2(floor(i.uv.x), 0), q = float2((frac(i.uv.x) - 0.5) * 0.27, (i.uv.y - 0.5) * 0.40);
        float fibre = 0.82 + 0.36 * Fbm2(float2(i.uv.x * 12, i.uv.y * 60)), glowing = 0.36 + 0.86 * exp(-dot(q * float2(4.4, 4.6), q * float2(4.4, 4.6)));
        float w = max(px * 0.30, 0.0008), turn = 1.9 * (cell.x + seed * 9);
        float stem = min(Along(q, float2(0.030, -0.15), float2(-0.018, -0.04), 0.0036, 0.0028), Along(q, float2(-0.018, -0.04), float2(0.022, 0.125), 0.0028, 0.0010));
        stem = min(stem, min(Along(q, float2(-0.018, -0.04), float2(-0.060, 0.030), 0.0020, 0.0009), Along(q, float2(0.004, 0.050), float2(0.056, 0.082), 0.0016, 0.0008)));
        float print = 0.90 * Ink(stem, w), petal = 0, heart = 0;
        static const float3 at[7] = { float3(-0.020, -0.030, 0.040), float3(0.026, 0.040, 0.033), float3(-0.062, 0.036, 0.024), float3(0.018, 0.128, 0.024), float3(0.060, 0.086, 0.020), float3(0.044, -0.080, 0.022), float3(-0.050, 0.118, 0.012) };
        [unroll] for (int k = 0; k < 7; k++) { float2 d = (q - at[k].xy) / at[k].z; petal = max(petal, Ink(Bloom(d, turn + k), w / at[k].z)); heart = max(heart, exp(-dot(d, d) * 9)); }
        float3 lit = lerp(1, float3(0.36, 0.090, 0.050), print);
        lit = lerp(lit, lerp(float3(0.86, 0.155, 0.150), float3(0.50, 0.020, 0.045), heart), petal * 0.92);
        emission = float3(1.72, 1.02, 0.47) * fibre * glowing * lit * power * 2.5; albedo = 0.32 * lit; gloss = 0.2; coat = 0;
    }
    else if (mat == 109)
    {
        // Paper screens: rose below, lavender above, the shadow of a bough on them.
        float fibre = 0.86 + 0.28 * Fbm2(float2(i.uv.x * 26, i.uv.y * 60)), h = i.uv.y;
        float3 hue = lerp(float3(1.30, 0.42, 0.72), float3(0.74, 0.44, 1.12), smoothstep(0.05, 0.95, h + 0.12 * sin(i.uv.x * 1.7)));
        float3 b = Strewn(float2(i.uv.x, h * 2.1) * 4.2, 0.62 * smoothstep(0.35, 0.95, h + 0.25 * sin(i.uv.x * 2.3)), 0.12);
        float level2 = 0.62 + 0.50 * exp(-pow((h - 0.30) / 0.36, 2));
        emission = hue * fibre * level2 * (1 - 0.42 * b.x) * power * 0.82; albedo = 0.16; gloss = 0.15; coat = 0;
    }
    else if (mat == 110)
    {
        // Skin, as a sculptor paints it; a face when it is one.
        albedo = float3(0.80, 0.63, 0.57); gloss = 0.42; f0 = 0.035; sheen = 0.25;
        if (i.uv.y > 1.40 && abs(i.uv.x) < 0.10)
        {
            float4 c = Painted(i.uv, IRIS[kind], HAIR[kind] * 0.35, max(px * 0.9, 0.0002));
            albedo = lerp(albedo, c.rgb, c.a); gloss = lerp(gloss, 0.85, c.a * step(1.45, i.uv.y));
        }
        else if (i.uv.y < 1.05) albedo *= float3(1.0, 0.95, 0.94);
        emission = albedo * float3(0.9, 0.34, 0.30) * power * 0.020;
    }
    else if (mat == 111)
    {
        // Hair: strands, and the band of light across them.
        float strand = Noise2(float2(i.uv.x * 420, i.uv.y * 9)), lock_ = Noise2(float2(i.uv.x * 95, i.uv.y * 4));
        albedo = HAIR[kind] * (0.62 + 0.42 * strand + 0.26 * lock_) * lerp(0.55, 1, hollow); gloss = 0.60 + 0.12 * strand; f0 = 0.055; sheen = 0.3;
        slope = float2((strand - 0.5) * 0.55, 0); bump = 1;
        if (i.uv.y > 1.615 && kind != 3 && kind != 1 && kind != 6) { float inner = smoothstep(0.25, 0.75, n.x * 0 + dot(n, normalize(float3(v.x, 0, v.z)))) * smoothstep(1.625, 1.645, i.uv.y) * smoothstep(1.715, 1.690, i.uv.y); albedo = lerp(albedo, float3(0.80, 0.30, 0.36), 0.42 * inner); }
    }
    else if (mat == 112)
    {
        // The kimono: silk that deepens to the hem, blossoms falling thicker towards it, the lining at its edge.
        float2 q = i.uv; float low = smoothstep(1.05, 0.10, q.y);
        float3 cloth = ROBE[kind] * lerp(1.15, 0.62, low);
        cloth = lerp(cloth, PRINT[kind] * 0.55, 0.42 * smoothstep(0.34, 0.04, q.y + 0.04 * sin(q.x * 24)));
        float3 a = Strewn(q / 0.105 + 13 * kind, 0.20 + 0.70 * low, px * 9.5), b = Strewn(q / 0.052 + 31 + 7 * kind, 0.10 + 0.34 * low, px * 19);
        float3 flower = lerp(PRINT[kind] * 0.55, lerp(PRINT[kind], 0.85, 0.35 * a.z), smoothstep(0.08, 0.75, a.y));
        flower = lerp(flower, float3(0.85, 0.56, 0.16), smoothstep(0.20, 0.10, a.y));
        cloth = lerp(cloth, PRINT[kind] * 0.75, b.x * 0.8); cloth = lerp(cloth, flower, a.x);
        cloth = lerp(cloth, float3(0.58, 0.36, 0.11), smoothstep(px, 0, abs(q.y - 0.052) - 0.0035));
        float weave = 0.5 + 0.5 * cos(q.x * 5200) * cos(q.y * 5200);
        albedo = cloth * lerp(0.60, 1, hollow) * lerp(1, 0.9 + 0.2 * weave, saturate(1 - px * 1500)); gloss = 0.44; sheen = 0.55; f0 = 0.04;
    }
    else if (mat == 113)
    {
        float2 q = i.uv;
        if (q.y > 1.19) { albedo = lerp(PRINT[kind], 0.80, 0.55); gloss = 0.35; sheen = 0.4; }       // her collar
        else if (q.y < 0.06) { albedo = q.y > 0.030 ? 0.62 : SASH[kind] * 0.8; gloss = 0.4; }
        else
        {
            // Brocade: a lattice of gold on the sash, the cord plain.
            float2 g = abs(frac(float2(q.x + q.y, q.x - q.y) / 0.030) - 0.5);
            float gold_ = smoothstep(0.40 - px * 20, 0.40 + px * 20, max(g.x, g.y)); float2 cc = frac(float2(q.x + q.y, q.x - q.y) / 0.030) - 0.5;
            gold_ = max(gold_, Ink(length(cc) - 0.15, px * 34));
            bool cord = abs(q.y - 1.095) < 0.0085;
            albedo = lerp(SASH[kind], float3(0.42, 0.25, 0.07), cord ? 0 : 0.8 * gold_); metal = cord ? 0 : float3(0.50, 0.32, 0.11) * gold_;
            if (cord) albedo = lerp(PRINT[kind], 0.8, 0.3);
            gloss = 0.5; sheen = 0.3;
        }
    }
    else if (mat == 114)
    {
        // A lacquered night, painted with blossom that has a light behind it.
        float2 q = i.uv; float cloud = Fbm2(q * 1.3 + 4), fine = Fbm2(q * 5 + 9);
        albedo = lerp(float3(0.010, 0.008, 0.026), float3(0.050, 0.020, 0.066), smoothstep(0.35, 0.75, cloud)) * (0.7 + 0.6 * fine);
        float s = Hash(floor(q * 34)), d = length(frac(q * 34) - 0.5);
        emission = float3(0.9, 0.7, 1.0) * step(0.975, s) * smoothstep(0.16, 0.03, d) * power * 0.55 * saturate(1 - px * 24);
        float where_ = smoothstep(0.42, 0.66, Fbm2(q * 0.95 + 21));
        float3 a = Strewn(q * 7.5, 0.62 * where_, px * 7.5), b = Strewn(q * 12.5 + 40, 0.42 * where_, px * 12.5);
        float3 deep = lerp(float3(0.55, 0.030, 0.150), float3(0.92, 0.32, 0.52), smoothstep(0.05, 0.85, b.y)) * b.x * 0.35;
        deep = lerp(deep, lerp(float3(0.70, 0.045, 0.170), float3(1.0, 0.42, 0.60), smoothstep(0.05, 0.85, a.y)) * 0.75, a.x);
        if (i.mat.y == 1)
        {
            // Behind the round window of light: a moon.
            float m = length(q - float2(-0.20, 0.22)); emission += float3(0.80, 0.66, 0.78) * (smoothstep(0.215, 0.205, m) * (0.62 + 0.5 * Fbm2(q * 9)) + 0.18 * exp(-max(m - 0.21, 0) * 9)) * power * 0.7;
        }
        albedo += deep * 0.35; emission += deep * power * 0.42; gloss = 0.72; f0 = 0.045;
    }
    else if (mat == 115)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv, 4));
        albedo = c.rgb * 0.92; gloss = c.a; coat = 0.5; f0 = 0.03; emission = c.rgb * power * 0.035;
    }
    else if (mat == 116)
    {
        // Lacquer: the sheaths (0 to 2), their hilts wrapped in cord (8 to 10), the gate (16).
        uint which = i.mat.y;
        if (which == 16) { albedo = float3(0.46, 0.022, 0.020); gloss = 0.66; f0 = 0.05; }
        else if (which >= 8)
        {
            float2 g = frac(float2(i.uv.x / 0.35 * 2 + i.uv.y / 0.034, i.uv.x / 0.35 * 2 - i.uv.y / 0.034)) - 0.5;
            float skin_ = Ink(max(abs(g.x), abs(g.y)) - 0.20, px * 30);
            albedo = lerp(which == 9 ? float3(0.30, 0.030, 0.090) : float3(0.026, 0.020, 0.050), float3(0.62, 0.56, 0.52), skin_); gloss = 0.35; sheen = 0.3;
        }
        else
        {
            float3 base = which == 0 ? float3(0.040, 0.012, 0.070) : (which == 1 ? float3(0.180, 0.012, 0.045) : float3(0.012, 0.014, 0.050));
            float2 q = float2(i.uv.x * 0.30, i.uv.y);
            float3 a = Strewn(q / 0.040 + 9 * which, 0.50, px * 25);
            albedo = lerp(base, lerp(float3(0.70, 0.20, 0.32), float3(0.85, 0.55, 0.62), saturate(a.y)), a.x * 0.9); gloss = 0.86; f0 = 0.06;
        }
    }
    else if (mat == 118)
    {
        // Embroidered: satin stitch, running out from the heart.
        float stitch = 0.5 + 0.5 * cos(i.uv.x * 60), root = smoothstep(0.50, 0.05, i.uv.y);
        albedo = lerp(float3(0.86, 0.32, 0.47), float3(0.60, 0.050, 0.170), root) * lerp(1, 0.78 + 0.34 * stitch, saturate(1 - fwidth(i.uv.x) * 18)); gloss = 0.5; sheen = 0.6;
        emission = albedo * power * 0.10;
    }
    else if (mat == 11) { albedo = float3(0.22, 0.13, 0.05); metal = float3(0.72, 0.46, 0.20); gloss = 0.74; }
    else if (mat == 15) { albedo = 0.02; metal = 0.42; gloss = 0.82; }
    else if (mat == 50) { float w = Fbm2(float2(i.uv.x * 60, i.uv.y * 14) + seed * 30), ring_ = smoothstep(0.80, 0.95, Noise2(float2(i.uv.x * 6, i.uv.y * 120))); albedo = lerp(float3(0.070, 0.036, 0.034), float3(0.200, 0.110, 0.095), ring_) * (0.45 + 0.9 * w); gloss = 0.32; }
    else { albedo = mat == 9 && i.p.z < glowRect.w + 0.005 ? 0.012 : 0.006; gloss = 0.4; coat = 0; }
)HLSL";

static const char* kWaifuLightMain = R"HLSL(
float4 main(VOut i, float4 at : SV_Position) : SV_Target
{
    float3 power = LAMPS * house.w * eye.w;
    if (i.mat.x == 120)
    {
        // The case's glass.
        float3 v = normalize(eye.xyz - i.p), n = normalize(i.n), unused;
        float nv = abs(dot(n, v));
        float3 m = Mirrored(i.p, reflect(-v, dot(n, v) < 0 ? -n : n), 0.04, 0, unused);
        return float4(m * (0.040 + 0.6 * pow(1 - nv, 5)) * house.w * eye.w, 0);
    }
    // uv.x: metres from the line. Its light on the surface, near and far, gone at 0.2 or at an edge.
    float d = abs(i.uv.x), fade = saturate(1 - d / 0.20);
    float g = (0.62 * exp(-d / 0.014) + 0.26 * exp(-d / 0.060)) * fade;
    float3 c = (i.mat.y == 1 ? VIOLETS : (i.mat.y == 2 ? CORALS : PINKS)) * g * power * 0.85;
    c += (Hash(at.xy) - 0.5) * 0.10 * c;
    return float4(max(c, 0), 0);
}
#endif
)HLSL";
