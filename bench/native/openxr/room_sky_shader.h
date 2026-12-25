#pragma once

// The sky of the halls that have one (room_next.h, room_heaven.h, room_barn.h): its base colours by
// direction are room_luxury.h Air's, given to the shader by AirHlsl; a theme's own constants (the
// light outside, the sea of cloud) come before this, its clouds and what it mirrors after.

static const char* kSkyHlsl = R"HLSL(
float Noise2(float2 p)
{
    float2 i = floor(p), f = frac(p);
    f = f * f * (3 - 2 * f);
    return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + 1), f.x), f.y);
}
float Line(float d, float w) { return saturate(0.5 - d / max(w, 1e-5)); }
float3 SunDir() { return float3(-sin(SUN_AZ) * cos(SUN_EL), sin(SUN_EL), -cos(SUN_AZ) * cos(SUN_EL)); }


float3 SkyBase(float3 d)
{
    float g = exp(-max(d.y, 0) * FALL), s = max(dot(d, SunDir()), 0);
    float3 c = lerp(ZENITH, HORIZON, g) + GLOW * (g * pow(s, TIGHT));
    return d.y < 0 ? lerp(c, BELOW, smoothstep(0, 0.25, -d.y)) : c;
}

// A sea of cloud under the horizon, from its farthest bank to the nearest.
float3 CloudSea(float3 col, float az, float el, float now)
{
    [loop] for (int b = 0; b < 6; b++)
    {
        float near = b / 5.0, base = lerp(0.012, -0.36, near * near), amp = lerp(0.055, 0.20, near), f = lerp(1.55, 0.42, near);
        if (el > base + amp) continue;
        float2 uv = float2(az * f + b * 0.377 + now * 0.0004 * (1 + 2 * near), el * f * 1.55 + b * 0.231);
        float4 c = colourMap.Sample(wrap, float3(uv, 4));
        float2 slope = normalMap.Sample(wrap, float3(uv, 4)).xy * 2 - 1;
        float roll = colourMap.Sample(wrap, float3(az * f * 0.45 + b * 0.61, 0.13 * b, 4)).b;
        float under = base + amp * (1.35 * (roll - 0.36) + 0.75 * c.r) - el, dens = smoothstep(0, lerp(0.006, 0.020, near), under);
        float2 l = normalize(float2(SUN_AZ - az, SUN_EL + 0.30 - el));
        float toward = c.r - colourMap.Sample(wrap, float3(uv + float2(l.x, l.y * 1.55) * f * 0.045, 4)).r;
        float lit = saturate(0.10 + 0.22 * dot(slope, l) + 0.70 * toward + 1.25 * c.r), edge = exp(-max(under, 0) / lerp(0.012, 0.035, near));
        float warm = exp(-abs(az - SUN_AZ) * 1.5);
        float3 cc = lerp(lerp(SEA_FAR, SEA_NEAR, near), lerp(SEA_LIGHT, SEA_SUN, warm), lit * lerp(0.80, 0.70, near)) + SEA_EDGE * edge * (0.10 + 0.55 * warm) * lit;
        col = lerp(col, lerp(cc, col, 0.45 * (1 - near) * (1 - near)), dens);
    }
    return col;
}

// Something outside, lit by the low sun and the violet sky, with the air before it.
float3 Outside(float3 albedo, float3 n, float3 p, float3 v, float dist, float3 glowing, float now)
{
    float3 S = SunDir();
    float3 c = albedo * (SUNLIT * pow(saturate(dot(n, S) * 0.85 + 0.15), 1.3) + lerp(AMBIENT_LOW, AMBIENT_HIGH, n.y * 0.5 + 0.5)) + glowing;
    float3 d = -v, sky = SkyBase(normalize(float3(d.x, abs(d.y) * 0.3 + 0.01, d.z)));
    c = lerp(c, sky, 1 - exp(-dist / HAZE));
    float mist = Noise2(p.xz * 0.012 + p.y * 0.01 + now * 0.004) * 50;
    return lerp(c, MIST + MIST_SUN * pow(max(dot(d, S), 0), 6), MISTY * smoothstep(-25, -150, p.y + mist - 25));
}

float RoundRect(float2 p, float2 lo, float2 hi, float r) { float2 c = 0.5 * (lo + hi), h = 0.5 * (hi - lo) - r, q = abs(p - c) - h; return length(max(q, 0)) + min(max(q.x, q.y), 0) - r; }
// A line of light's reflection: as bright as it is wide, spread by the roughness.
float Streak(float d, float half, float soft) { float w = half + soft; return half / w * exp(-d * d / (w * w)); }

)HLSL";
