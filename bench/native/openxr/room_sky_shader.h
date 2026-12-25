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

// The cloudscape in direction d (room_vista.h DrawVista): its light, and what it lets through.
float4 Vista(float3 d)
{
    float el = asin(clamp(d.y, -1, 1));
    float2 uv = float2(atan2(-d.x, -d.z) / (2 * PI) + 0.5, 0.5 - 0.5 * sign(el) * sqrt(abs(el) / (0.5 * PI)));
    float2 x = ddx(uv), y = ddy(uv);
    x.x -= round(x.x); y.x -= round(y.x);
    float4 c = vista.SampleGrad(wrap, uv, x, y);
    return float4(c.rgb * 1.6, c.a);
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
