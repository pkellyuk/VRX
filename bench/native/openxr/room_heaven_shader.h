#pragma once

// Heaven's materials and its sky (XHALLS.md), for the halls' pixel shader (room_luxury_gpu.h,
// HEAVEN defined).

static const char* kHeavenAirHlsl = R"HLSL(
#define LAMP_HUE(l) WARM
static const float3 SUNLIT = float3(2.05, 1.50, 0.98), AMBIENT_LOW = float3(0.52, 0.45, 0.58), AMBIENT_HIGH = float3(0.44, 0.52, 0.80), MIST = float3(0.80, 0.72, 0.86), MIST_SUN = float3(0.25, 0.14, 0.02);
static const float HAZE = 9000, MISTY = 0.95, AIR_THICK = 0.004;
static const float3 AIR = float3(1.0, 0.86, 0.70);
)HLSL";

static const char* kHeavenHlsl = R"HLSL(
float3 SkyAt(float3 d, float now)
{
    float3 S = SunDir(), side = normalize(cross(S, float3(0, 1, 0))), up = cross(side, S);
    float s = max(dot(d, S), 0), off = acos(min(s, 1));
    float3 col = SkyBase(d);
    // A few high wisps.
    if (d.y > 0.02)
    {
        float2 q = d.xz / (d.y + 0.30);
        float4 c = colourMap.Sample(wrap, float3(q * float2(0.30, 0.12) + float2(now * 0.0004, 0.31), 4));
        col = lerp(col, float3(1.05, 0.98, 1.00) + float3(0.35, 0.18, 0.02) * pow(s, 6), 0.42 * smoothstep(0.50, 0.86, c.g * 0.7 + c.b * 0.45) * smoothstep(0.05, 0.30, d.y));
    }
    // The sun: its disc, its glory, and long soft rays that turn very slowly.
    float turn = atan2(dot(d, up), dot(d, side));
    float rays = 0.5 + 0.28 * sin(turn * 11 + 1.3 + now * 0.010) + 0.22 * sin(turn * 17 - now * 0.007 + 2 * sin(turn * 3));
    float3 radiance = float3(1.0, 0.86, 0.60) * (6.0 * smoothstep(0.030, 0.024, off) + 1.30 * exp(-off * 16) + 0.42 * exp(-off * 4.6) + 0.50 * rays * rays * exp(-off * 3.6) * smoothstep(0.02, 0.10, off));
    float4 cloud = Vista(d);
    // (The glory shines through the clouds' edges, and a little before them.)
    return (col + radiance) * cloud.a + cloud.rgb + radiance * (1 - cloud.a) * 0.22 * smoothstep(0.0, 0.10, off);
}

float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.50, 0.42, 0.34), float3(0.34, 0.28, 0.23), smoothstep(0, 0.6, -r.y)) * lerp(1, 0.8, abs(r.z)) * lerp(LAMPS, DAY, 0.7);
    // The arcades: sky between their piers.
    float side = r.x < 0 ? -1 : 1, t = (side * hall.x - p.x) / (abs(r.x) < 1e-3 ? 1e-3 * side : r.x);
    float3 q = p + t * r;
    float soft = 0.025 + rough * t * 0.55, sill = extra[2].x + 0.42 + (extra[2].y - extra[2].x) * smoothstep(extra[2].z, extra[2].w, q.z);
    float along = (frac((q.z - glowRect.w) / extra[3].x) - 0.5) * extra[3].x, spring = extra[3].w, arch = extra[3].z;
    float in1 = q.y < spring ? arch - abs(along) : arch - length(float2(along, q.y - spring));
    float open = smoothstep(-soft, soft, in1) * smoothstep(-soft, soft, q.y - sill) * smoothstep(-soft, soft, q.z - glowRect.w) * smoothstep(-soft, soft, extra[3].y - q.z);
    c = lerp(c, SkyBase(normalize(r + float3(0, 0.05, 0))) * (2.6 * DAY) + 0.25 * DAY, open);
    c = lerp(c, float3(0.62, 0.40, 0.15) * lerp(LAMPS, DAY, 0.7), 0.55 * smoothstep(0.06 + soft, 0.02, abs(in1 + 0.06)) * smoothstep(sill, sill + 0.4, q.y) / (1 + 4 * soft));
    if (r.y > 0.02)
    {
        // The vault's eye and the lines of light round it.
        float u = (extra[0].y - p.y) / r.y;
        if (u > 0)
        {
            float d = length(p.xz + u * r.xz - extra[0].xz), sf = 0.01 + rough * u * 0.30, here = u < t ? 1 : 0;
            c = lerp(c, (SkyBase(r) * 2.8 + 0.3) * DAY, smoothstep(1.62 + sf, 1.62 - sf, d) * here);
            c += LAMPS * float3(1.35, 0.95, 0.55) * 5.0 * here * (Streak(d - 2.285, 0.025, sf) + Streak(d - 1.79, 0.022, sf));
        }
    }
    if (r.z < -0.02)
    {
        float u = (glowRect.w + 0.10 - p.z) / r.z;
        if (u > 0)
        {
            float2 w = p.xy + u * r.xy;
            float d = RoundRect(w, float2(-extra[1].x, extra[1].z), float2(extra[1].x, extra[1].y), 0.05), sf = 0.01 + rough * u * 0.28;
            c = lerp(c, float3(0.66, 0.43, 0.16) * lerp(LAMPS, DAY, 0.6), smoothstep(0.24 + sf, 0.20 - sf, abs(d)) * (u < t ? 1 : 0));
        }
    }
    return c * 1.15;
}
)HLSL";

static const char* kHeavenMaterialsHlsl = R"HLSL(
    float now = misc.x, day = DAY * room; float3 power = LAMPS * room;
    float hollow = smoothstep(0.30, 0.95, i.lamp.w);
    if (OUTSIDE(mat))
    {
        float3 o;
        if (mat == 43) o = SkyAt(-v, now);
        else o = Outside(0.6, n, i.p, v, dist, 0, now);
        emission = o * day * 3.5; albedo = 0; coat = 0;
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
        gloss = 0.3; sheen = 0.15; emission = albedo * float3(1.0, 0.93, 0.80) * day * 0.24;
    }
    else if (mat == 49) { albedo = lerp(float3(0.060, 0.150, 0.030), float3(0.150, 0.260, 0.060), frac(seed * 3.3)) * (1 - 0.30 * saturate(1 - i.uv.y * 6)); gloss = 0.5; f0 = 0.045; emission = albedo * day * 0.30; }
    else if (mat == 50) { float g = Noise2(i.uv * float2(60, 14)); albedo = float3(0.105, 0.095, 0.040) * lerp(0.6, 1.4, g); gloss = 0.2; }
    else if (mat == 51) { albedo = float3(0.80, 0.48, 0.08); gloss = 0.3; emission = albedo * day * 0.2; }
    else { albedo = 0.007; gloss = 0.5; coat = mat == 9 ? 0 : 1; }
)HLSL";
