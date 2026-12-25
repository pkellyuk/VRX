#pragma once

// Heaven's materials and its sky (XHALLS.md), for the halls' pixel shader (room_luxury_gpu.h,
// HEAVEN defined).

static const char* kHeavenAirHlsl = R"HLSL(
#define LAMP_HUE(l) WARM
static const float3 SUNLIT = float3(2.05, 1.50, 0.98), AMBIENT_LOW = float3(0.52, 0.45, 0.58), AMBIENT_HIGH = float3(0.44, 0.52, 0.80), MIST = float3(0.80, 0.72, 0.86), MIST_SUN = float3(0.25, 0.14, 0.02);
static const float HAZE = 9000, MISTY = 0.95, AIR_THICK = 0.004;
static const float3 AIR = float3(1.0, 0.86, 0.70);
static const float3 SEA_FAR = float3(0.52, 0.50, 0.80), SEA_NEAR = float3(0.42, 0.42, 0.74), SEA_LIGHT = float3(1.12, 0.92, 0.98), SEA_SUN = float3(1.30, 1.04, 0.86), SEA_EDGE = float3(0.9, 0.62, 0.46);
)HLSL";

static const char* kHeavenHlsl = R"HLSL(
float3 SkyAt(float3 d, float now)
{
    float az = atan2(-d.x, -d.z), el = asin(clamp(d.y, -1, 1));
    float3 S = SunDir();
    float s = max(dot(d, S), 0);
    float3 col = SkyBase(d);
    col += float3(1.0, 0.86, 0.62) * (3.0 * smoothstep(0.9994, 0.9998, s) + 0.55 * pow(s, 260) + 0.18 * pow(s, 24));
    // Fair-weather cumulus over all of it, in two decks, round in their own light.
    if (d.y > 0.01)
        [unroll] for (int k = 0; k < 2; k++)
        {
            float2 q = d.xz / (d.y + (k ? 0.20 : 0.34)) * (k ? 0.30 : 0.42) + float2(0.13 + now * (k ? 0.0007 : 0.0004), 0.41 * k + 0.27);
            float4 c = colourMap.Sample(wrap, float3(q, 4));
            float big = colourMap.Sample(wrap, float3(q * 0.37 + 0.2, 4)).b;
            float dens = smoothstep(0.57, 0.70, c.r * 0.62 + big * 0.66) * smoothstep(0.01, 0.12, d.y) * (k ? 0.95 : 0.55);
            float toward = c.r - colourMap.Sample(wrap, float3(q + normalize(S.xz) * 0.035, 4)).r;
            float lit = saturate(0.46 + 1.5 * toward + 0.45 * c.r);
            float3 cc = lerp(float3(0.50, 0.50, 0.78), float3(1.18, 1.02, 0.96), lit) + float3(0.5, 0.30, 0.14) * pow(s, 8);
            col = lerp(col, cc, dens);
        }
    // Tall white heads on the horizon.
    [unroll] for (int j = 0; j < 2; j++)
    {
        float2 q = float2(az * (j ? 0.62 : 0.95) + 0.31 * j + now * 0.0003, el * (j ? 1.05 : 1.5));
        float4 c = colourMap.Sample(wrap, float3(q, 4));
        float roll = colourMap.Sample(wrap, float3(az * 0.28 + 0.4 * j, 0.37 + 0.2 * j, 4)).b;
        float under = (j ? 0.02 : 0.05) + (j ? 0.42 : 0.30) * (roll - 0.40) + 0.17 * c.r - el;
        float toward = c.r - colourMap.Sample(wrap, float3(q + float2(sign(SUN_AZ - az) * 0.02, 0.05), 4)).r;
        float lit = saturate(0.35 + 1.3 * toward + 0.75 * c.r);
        float3 cc = lerp(float3(0.58, 0.55, 0.84), float3(1.20, 1.02, 0.98), lit) + float3(0.9, 0.55, 0.35) * exp(-max(under, 0) / 0.02) * 0.20;
        col = lerp(col, lerp(cc, col, j ? 0.10 : 0.35), smoothstep(0, 0.022, under));
    }
    return CloudSea(col, az, el, now);
}

float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.50, 0.42, 0.34), float3(0.34, 0.28, 0.23), smoothstep(0, 0.6, -r.y)) * lerp(1, 0.8, abs(r.z));
    // The arcades: sky between their piers.
    float side = r.x < 0 ? -1 : 1, t = (side * hall.x - p.x) / (abs(r.x) < 1e-3 ? 1e-3 * side : r.x);
    float3 q = p + t * r;
    float soft = 0.025 + rough * t * 0.55, sill = extra[2].x + 0.42 + (extra[2].y - extra[2].x) * smoothstep(extra[2].z, extra[2].w, q.z);
    float along = (frac((q.z - glowRect.w) / extra[3].x) - 0.5) * extra[3].x, spring = extra[3].w, arch = extra[3].z;
    float in1 = q.y < spring ? arch - abs(along) : arch - length(float2(along, q.y - spring));
    float open = smoothstep(-soft, soft, in1) * smoothstep(-soft, soft, q.y - sill) * smoothstep(-soft, soft, q.z - glowRect.w) * smoothstep(-soft, soft, extra[3].y - q.z);
    c = lerp(c, SkyBase(normalize(r + float3(0, 0.05, 0))) * 2.6 + 0.25, open);
    c = lerp(c, float3(0.62, 0.40, 0.15), 0.55 * smoothstep(0.06 + soft, 0.02, abs(in1 + 0.06)) * smoothstep(sill, sill + 0.4, q.y) / (1 + 4 * soft));
    if (r.y > 0.02)
    {
        // The vault's eye and the lines of light round it.
        float u = (extra[0].y - p.y) / r.y;
        if (u > 0)
        {
            float d = length(p.xz + u * r.xz - extra[0].xz), sf = 0.01 + rough * u * 0.30, here = u < t ? 1 : 0;
            c = lerp(c, SkyBase(r) * 2.8 + 0.3, smoothstep(1.62 + sf, 1.62 - sf, d) * here);
            c += float3(1.35, 0.95, 0.55) * 5.0 * here * (Streak(d - 2.285, 0.025, sf) + Streak(d - 1.79, 0.022, sf));
        }
    }
    if (r.z < -0.02)
    {
        float u = (glowRect.w + 0.10 - p.z) / r.z;
        if (u > 0)
        {
            float2 w = p.xy + u * r.xy;
            float d = RoundRect(w, float2(-extra[1].x, extra[1].z), float2(extra[1].x, extra[1].y), 0.05), sf = 0.01 + rough * u * 0.28;
            c = lerp(c, float3(0.66, 0.43, 0.16), smoothstep(0.24 + sf, 0.20 - sf, abs(d)) * (u < t ? 1 : 0));
        }
    }
    return c * lampColour.w * 1.15;
}
)HLSL";

static const char* kHeavenMaterialsHlsl = R"HLSL(
    float now = misc.x, power = level * room;
    float hollow = smoothstep(0.30, 0.95, i.lamp.w);
    if (OUTSIDE(mat))
    {
        float3 o;
        if (mat == 43) o = SkyAt(-v, now);
        else if (mat == 44)
        {
            // Palaces of pale stone: pilasters, tall lit windows, gold at the storeys.
            float2 q = i.uv / float2(5.2, 11.0), f = frac(q), w = max(fwidth(q), 1e-4);
            float blur = saturate(max(w.x, w.y) * 1.3 - 0.35), h = Hash(floor(q) + seed * 191);
            float head = 0.62 + 0.20 * sqrt(saturate(1 - pow((f.x - 0.5) / 0.17, 2)));
            float pane = smoothstep(0.17, 0.13, abs(f.x - 0.5)) * smoothstep(0.16, 0.20, f.y) * smoothstep(head + 0.02, head - 0.02, f.y) * (abs(n.y) < 0.75 ? 1 : 0);
            float band = smoothstep(0.93, 0.97, f.y) * saturate(1.4 - w.y * 2);
            float3 a = lerp(float3(0.86, 0.78, 0.68), float3(0.96, 0.90, 0.82), frac(seed * 7));
            a = lerp(a, float3(0.80, 0.56, 0.24), max(band, abs(n.y) > 0.3 && abs(n.y) < 0.75 ? 0.75 : 0));
            float3 lit = lerp(pane, 0.22, blur) * float3(1.0, 0.70, 0.34) * (0.55 + 0.6 * h);
            o = Outside(lerp(a, a * 0.66, pane * (1 - blur)), n, i.p, v, dist, lit * 0.75 + a * 0.10, now);
        }
        else if (mat == 45)
        {
            float2 q = i.uv * 0.02;
            float grain = Noise2(q * 3 + seed * 9) * 0.5 + Noise2(q * 9) * 0.3 + Noise2(q * 27) * 0.2;
            float3 rock = float3(0.40, 0.33, 0.31) * (0.45 + 1.1 * grain) * (0.72 + 0.4 * Noise2(float2(i.p.y * 0.09, seed * 7 + grain * 2)));
            float green = smoothstep(0.35, 0.65, n.y + 0.25 * (grain - 0.5)) + 0.75 * smoothstep(0.45, 0.65, Noise2(i.uv * 0.09)) * step(-0.35, n.y);
            o = Outside(lerp(rock, float3(0.20, 0.34, 0.10) * (0.6 + 0.9 * grain), saturate(green)), n, i.p, v, dist, 0, now);
        }
        else if (mat == 46)
        {
            float a = Noise2(float2(i.uv.x * 0.55, i.uv.y * 0.035 - now * 0.55)) * 0.6 + Noise2(float2(i.uv.x * 1.6, i.uv.y * 0.09 - now * 1.1)) * 0.4;
            o = Outside(lerp(0.60, 1.0, a) * float3(0.86, 0.94, 1.0), n, i.p, v, dist, 0.10 + 0.20 * a, now);
        }
        else o = Outside(0.6, n, i.p, v, dist, 0, now);
        emission = o * power * 3.5; albedo = 0; coat = 0;
    }
    else if (mat == 57)
    {
        albedo = colourMap.Sample(wrap, float3(tuv / 2.6, 0)).rgb;
        gloss = 0.60; f0 = 0.045;
        albedo *= lerp(float3(0.92, 0.84, 0.74), 1.05, hollow);
    }
    else if (mat == 3)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv / 1.9, 1));
        slope = normalMap.Sample(wrap, float3(i.uv / 1.9, 1)).xy * 2 - 1;
        albedo = c.rgb * 0.92; gloss = c.a; bump = 0.6; f0 = 0.060;
    }
    else if (mat == 58 || mat == 6 || mat == 0 || mat == 11)
    {
        float4 c = colourMap.Sample(wrap, float3(tuv / 0.55, 2));
        slope = normalMap.Sample(wrap, float3(tuv / 0.55, 2)).xy * 2 - 1;
        albedo = c.rgb * float3(0.42, 0.36, 0.26); metal = c.rgb * float3(1.02, 0.95, 0.80) * lerp(0.55, 1, hollow); gloss = c.a; bump = 0.5;
    }
    else if (mat == 59 || mat == 60)
    {
        // Carved marble: old wax in its hollows.
        float veins = colourMap.Sample(wrap, float3(i.uv / 1.7, 0)).g;
        albedo = float3(0.86, 0.81, 0.76) * lerp(0.86, 1.04, veins) * lerp(float3(0.56, 0.38, 0.22), 1.04, hollow); gloss = mat == 60 ? 0.52 : 0.42; f0 = 0.045; sheen = 0.06;
    }
    else if (mat == 4)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = (normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1) * 0.55;
        albedo = float3(0.72, 0.63, 0.535) * (0.80 + 0.28 * c.r) * lerp(float3(0.80, 0.68, 0.56), 1, hollow); gloss = c.a - 0.08; bump = 1; f0 = 0.042; sheen = 0.12;
    }
    else if (mat == 53) { emission = float3(1.45, 1.10, 0.70) * power * 4.0; albedo = 0; coat = 0; }
    else if (mat == 14) { emission = float3(1.45, 1.05, 0.62) * power * 4.2; albedo = 0; coat = 0; }
    else if (mat == 52)
    {
        float y = i.uv.y, c = saturate(dot(n, v));
        emission = lerp(float3(1.25, 0.80, 0.38), float3(1.5, 1.18, 0.74), c) * (0.7 + 0.6 * exp(-pow(y * 14, 2))) * power * 3.4;
        albedo = 0.1; gloss = 0.8;
    }
    else if (mat == 48)
    {
        // Lilies and white blossom: a green throat, a rib down each petal.
        albedo = lerp(float3(0.62, 0.66, 0.30), float3(0.90, 0.88, 0.82), smoothstep(0.0, 0.42, i.uv.x)) * lerp(0.86, 1, smoothstep(0.0, 0.16, i.uv.y));
        gloss = 0.3; sheen = 0.15; emission = albedo * float3(1.0, 0.93, 0.80) * power * 0.24;
    }
    else if (mat == 49) { albedo = lerp(float3(0.060, 0.150, 0.030), float3(0.150, 0.260, 0.060), frac(seed * 3.3)) * (1 - 0.30 * saturate(1 - i.uv.y * 6)); gloss = 0.5; f0 = 0.045; emission = albedo * power * 0.30; }
    else if (mat == 50) { float g = Noise2(i.uv * float2(60, 14)); albedo = float3(0.105, 0.095, 0.040) * lerp(0.6, 1.4, g); gloss = 0.2; }
    else if (mat == 51) { albedo = float3(0.80, 0.48, 0.08); gloss = 0.3; emission = albedo * power * 0.2; }
    else { albedo = 0.007; gloss = 0.5; coat = mat == 9 ? 0 : 1; }
)HLSL";
