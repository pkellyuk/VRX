#pragma once

// The xeno cinema's materials (XHALLS.md), for the halls' pixel shader (room_luxury_gpu.h, XENO
// defined). kXenoLightMain draws what is only light: the glow in the jars and the pod, and the
// lens under it.

static const char* kXenoAirHlsl = R"HLSL(
#define LAMP_HUE(l) (lamps[l].w < 0 ? CYAN * 0.8 : WARM)
static const float3 SUNLIT = 0, AMBIENT_LOW = 0, AMBIENT_HIGH = 0, MIST = 0, MIST_SUN = 0;
static const float HAZE = 1e9, MISTY = 0, AIR_THICK = 0.012;
static const float3 AIR = float3(0.040, 0.034, 0.030);
)HLSL";

static const char* kXenoHlsl = R"HLSL(
static const float3 EMBER = float3(1.70, 0.80, 0.235);
float Fbm2(float2 p) { return 0.50 * Noise2(p) + 0.26 * Noise2(p * 2.07 + 3.1) + 0.14 * Noise2(p * 4.3 + 7.7) + 0.10 * Noise2(p * 8.9 + 1.3); }

// The room along a mirrored ray: ribs lit from their feet, embers, and the ring overhead. extra[0]: the ring's half width and depth, height, z; extra[1]: the bays' pitch.
float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.030, 0.021, 0.0145), float3(0.0105, 0.0075, 0.0055), smoothstep(-0.05, 0.6, abs(r.y))) * LAMPS;
    if (abs(r.x) > 0.02)
    {
        float t = (r.x > 0 ? hall.x - 0.2 - p.x : 0.2 - hall.x - p.x) / r.x, soft = 0.05 + rough * abs(t) * 0.45;
        if (t > 0)
        {
            float3 q = p + t * r;
            float s = (frac((q.z - glowRect.w) / extra[1].x + 0.5) - 0.5) * extra[1].x, here = step(glowRect.w - 0.1, q.z) * step(q.z, extra[1].y);
            float low = lerp(misc.w, extra[1].z, saturate((q.z - glowRect.w) / (extra[1].y - glowRect.w)));
            c += LAMPS * here * float3(0.30, 0.185, 0.095) * exp(-s * s / (0.020 + soft * soft)) * (0.14 / (0.14 + soft)) * exp(-max(q.y - low - 0.2, 0) * 0.75);
            float2 e = float2(s, q.y - low - 0.32);
            c += LAMPS * here * EMBER * 2.8 * exp(-dot(e, e) / (0.0035 + soft * soft)) * (0.0035 / (0.0035 + soft * soft));
        }
    }
    if (r.y > 0.03 && p.y < extra[0].z)
    {
        float t = (extra[0].z - p.y) / r.y; float2 q = p.xz + t * r.xz;
        float d = length(float2(q.x, q.y - extra[0].w) / extra[0].xy), soft = 0.05 + rough * t * 0.45;
        c += LAMPS * float3(0.52, 0.56, 0.62) * smoothstep(1 + soft, 1 - soft, d) + LAMPS * EMBER * 0.35 * exp(-dot(float2(q.x - 0.4, q.y - extra[0].w), float2(q.x - 0.4, q.y - extra[0].w)) / (0.06 + soft * soft));
    }
    return c;
}
)HLSL";

static const char* kXenoMaterialsHlsl = R"HLSL(
    float now = misc.x, day = DAY * room; float3 power = LAMPS * room;
    float hollow = smoothstep(0.10, 0.80, i.lamp.w);
    if (mat == 96)
    {
        float2 q = i.uv / 1.30;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        albedo = c.rgb * 0.9 * lerp(0.25, 1.1, hollow); gloss = c.a * 1.15; bump = 1; metal = c.rgb * 2.2 + 0.03;
    }
    else if (mat == 97 || mat == 103 || mat == 6 || mat == 0)
    {
        float2 q = tuv / 0.62;
        float4 c = colourMap.Sample(wrap, float3(q, 1));
        slope = (normalMap.Sample(wrap, float3(q, 1)).xy * 2 - 1) * 0.8;
        float dark = mat == 97 ? 1.0 : 0.38;
        albedo = c.rgb * 0.80 * dark * lerp(0.30, 1.1, hollow); metal = (c.rgb * 2.0 + 0.03) * lerp(1, dark, 0.6); gloss = c.a * 1.14; bump = 1;
    }
    else if (mat == 98)
    {
        float w = Fbm2(tuv * float2(20, 14));
        float3 c = lerp(float3(0.036, 0.033, 0.031), float3(0.070, 0.056, 0.044), step(0.62, seed)) * (0.55 + 0.9 * w);
        albedo = c * lerp(0.4, 1.1, hollow); metal = c * 2.6 + 0.03; gloss = 0.74 - 0.20 * w;
    }
    else if (mat == 3)
    {
        // Panels of grating in heavy frames.
        float2 size = float2(0.62, 0.86), g = (frac(i.uv / size) - 0.5) * size, e = 0.5 * size - abs(g);
        float edge = min(e.x, e.y), w = max(fwidth(i.uv.x), fwidth(i.uv.y)), frame = smoothstep(0.040 + w, 0.036 - w * 0.5, edge), seam = smoothstep(0.006 + w, 0.003, edge);
        float2 q = i.uv / 0.40;
        float4 c = colourMap.Sample(wrap, float3(q, 2)), f = colourMap.Sample(wrap, float3(i.uv / 0.7, 1));
        slope = (normalMap.Sample(wrap, float3(q, 2)).xy * 2 - 1) * (1 - frame);
        albedo = lerp(c.rgb, f.rgb * 0.45, frame) * (1 - 0.85 * seam); metal = albedo * 1.3 + 0.012 * lerp(c.a, 1, frame); gloss = lerp(c.a, 0.62, frame) * (1 - 0.6 * seam); bump = 1;
        // (A little light from below.)
        emission = EMBER * power * 0.0035 * (1 - frame) * (1 - smoothstep(0.02, 0.06, c.g));
    }
    else if (mat == 4)
    {
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1;
        slope = slope * 0.55 + (normalMap.Sample(wrap, float3(q * 0.23 + 0.37, 3)).xy * 2 - 1) * 0.5;
        float worn = Fbm2(tuv * 7);
        albedo = lerp(float3(0.032, 0.025, 0.022), float3(0.050, 0.035, 0.026), smoothstep(0.25, 0.85, worn)) * (0.6 + 0.7 * c.r); gloss = saturate(c.a * 1.22 + 0.05); bump = 1; f0 = 0.085;
    }
    else if (mat == 84) { float w = Fbm2(tuv * 9); albedo = float3(0.030, 0.025, 0.022) * (0.6 + 0.8 * w); metal = float3(0.085, 0.070, 0.056) * (0.6 + 0.8 * w); gloss = 0.62 - 0.2 * w; }
    else if (mat == 99 || mat == 14)
    {
        float c = saturate(dot(n, v));
        emission = lerp(EMBER, float3(2.2, 1.65, 0.85), 0.55 * smoothstep(0.5, 1.0, c)) * power * (mat == 14 ? 0.30 : 3.0); albedo = 0.05; coat = 0;
    }
    else if (mat == 100)
    {
        // Pale flesh, lit through.
        float w = Fbm2(tuv * 24), rim = pow(1 - saturate(dot(n, v)), 2);
        albedo = lerp(float3(0.52, 0.34, 0.22), float3(0.34, 0.15, 0.10), smoothstep(0.45, 0.7, w)) * (i.p.y > extra[0].z ? 0.16 : 0.5); gloss = 0.66; f0 = 0.05; sheen = 0.3;
        emission = float3(1.0, 0.44, 0.17) * power * (0.050 + 0.30 * rim) * (0.7 + 0.6 * w);
    }
    else if (mat == 101)
    {
        // The chamber's roof: pale light behind struts and vapour.
        float a = i.uv.x * 6.2832, ribs = smoothstep(0.02, 0.10, abs(frac(i.uv.x * 14) - 0.5)) * smoothstep(0.02, 0.09, abs(frac(i.uv.y * 5 + 0.2) - 0.5));
        float2 q = float2(cos(a), sin(a)) * (1 - i.uv.y) * 3; float fog = Fbm2(q * 1.7 + float2(now * 0.02, 4));
        emission = float3(0.34, 0.42, 0.50) * (0.10 + 1.15 * fog * fog * 1.7) * lerp(0.16, 1, ribs) * power * 1.25; albedo = 0; coat = 0;
    }
    else { albedo = 0.006; gloss = 0.4; coat = 0; }
)HLSL";

static const char* kXenoLightMain = R"HLSL(
float4 main(VOut i, float4 at : SV_Position) : SV_Target
{
    float3 power = LAMPS * house.w * eye.w, v = normalize(eye.xyz - i.p), n = normalize(i.n), unused;
    float nv = abs(dot(n, v)), fres = 0.04 + 0.7 * pow(1 - nv, 5);
    float3 m = Mirrored(i.p, reflect(-v, dot(n, v) < 0 ? -n : n), 0.06, 0, unused) * fres * house.w * eye.w;
    if (i.mat.x == 40) return float4(m * 0.9, 0);
    // Only the near side counts: what the fluid behind it holds, by how much of it you look through.
    if (dot(n, v) < 0) return 0;
    float now = misc.x;
    bool pod = i.mat.y != 0;
    float murk = 0.65 + 0.7 * Fbm2(i.p.xy * (pod ? 5 : 17) + float2(0.03, -0.05) * now + i.p.z * 6);
    float3 c;
    if (pod) { float heart = exp(-dot(i.p.xz - float2(0.55, extra[0].w + 0.1), i.p.xz - float2(0.55, extra[0].w + 0.1)) / 0.16); c = float3(0.85, 0.50, 0.26) * (0.06 + 0.20 * pow(nv, 0.7) + 0.45 * heart) * murk + float3(1.0, 0.62, 0.33) * 0.16 * pow(1 - nv, 3); }
    else
    {
        c = float3(1.0, 0.70, 0.34) * (0.26 * pow(nv, 0.6)) * murk + float3(1.0, 0.72, 0.40) * 0.42 * pow(1 - nv, 3);
    }
    // Motes adrift in it.
    float2 q = float2(atan2(n.x, n.z) * 5, i.p.y * 34 - now * 0.12), g = floor(q), e = frac(q) - 0.5;
    float h = Hash(g + 3.7); c += float3(1.0, 0.80, 0.5) * step(0.72, h) * smoothstep(0.14, 0.02, length(e - 0.5 * (float2(Hash(g + 9.1), Hash(g + 5.3)) - 0.5))) * 0.22 * nv;
    c += (Hash(at.xy) - 0.5) * 0.06 * c;
    return float4(max(c * power + m, 0), 0);
}
#endif
)HLSL";
