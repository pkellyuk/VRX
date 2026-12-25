#pragma once

// The barn's materials, its sunset sky and its lanterns' glass (XHALLS.md), for the halls' pixel
// shader (room_luxury_gpu.h, BARN defined).

static const char* kBarnAirHlsl = R"HLSL(
#define LAMP_HUE(l) WARM
static const float3 SUNLIT = float3(3.1, 1.12, 0.26), AMBIENT_LOW = float3(0.34, 0.170, 0.095), AMBIENT_HIGH = float3(0.38, 0.215, 0.250), MIST = 0, MIST_SUN = 0;
static const float HAZE = 3000, MISTY = 0, AIR_THICK = 0.006;
static const float3 AIR = float3(0.33, 0.115, 0.045);
static const float3 SEA_FAR = 0, SEA_NEAR = 0, SEA_LIGHT = 0, SEA_SUN = 0, SEA_EDGE = 0;
)HLSL";

static const char* kBarnHlsl = R"HLSL(
float3 SkyAt(float3 d, float now)
{
    float3 S = SunDir();
    float s = max(dot(d, S), 0), az = atan2(-d.x, -d.z), el = asin(clamp(d.y, -1, 1));
    float3 col = SkyBase(d);
    // A band of clear gold along the ground, the sun in it.
    float low = exp(-abs(el - 0.02) * 9.0), beside = exp(-abs(az - SUN_AZ) * 0.85);
    col += float3(1.05, 0.40, 0.055) * low * (0.22 + 0.95 * beside);
    // Long clouds, lit from beneath.
    if (d.y > 0.005)
        [unroll] for (int k = 0; k < 3; k++)
        {
            float height = 0.10 + 0.05 * k;
            float2 q = d.xz / (d.y + height) * (0.115 + 0.055 * k) + float2(now * 0.00045 * (1 + k), 0.37 * k);
            float2 e = float2(dot(q, float2(0.55, 0.83)) * 0.62, dot(q, float2(-0.83, 0.55)) * 1.75);
            float4 c = colourMap.Sample(wrap, float3(e, 4));
            float2 fine = colourMap.Sample(wrap, float3(e * 3.1 + 0.4, 4)).rg;
            float body = c.g * 0.55 + c.b * 0.45 + 0.22 * c.r + 0.16 * (fine.g - 0.5) + 0.10 * (fine.r - 0.5);
            float dens = smoothstep(0.50 - 0.02 * k, 0.70, body) * smoothstep(0.005, 0.06, d.y);
            float edge = smoothstep(0.78, 0.50, body), fire = exp(-abs(az - SUN_AZ) * 0.75) * exp(-el * 2.4);
            float3 dark = lerp(float3(0.230, 0.085, 0.190), float3(0.120, 0.078, 0.190), smoothstep(0.1, 0.9, el));
            float3 light = lerp(float3(0.80, 0.235, 0.215), float3(1.70, 0.58, 0.110), saturate(fire * 1.5)) * lerp(1.0, 0.50, smoothstep(0.25, 1.1, el));
            col = lerp(col, lerp(dark, light, saturate(0.14 + 0.72 * edge + 0.40 * (fine.r - 0.4))), dens * 0.88);
        }
    // The sun's disc and its light in the haze.
    col += float3(1.0, 0.58, 0.20) * (4.0 * smoothstep(0.99975, 0.99988, s) + 1.3 * pow(s, 1500) + 0.60 * pow(s, 160) + 0.25 * pow(s, 28));
    return col;
}
float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(float3(0.060, 0.026, 0.010), float3(0.030, 0.012, 0.005), smoothstep(0, 0.6, -r.y)) * lerp(LAMPS, DAY, 0.4);
    c += LAMPS * WARM * 0.10 * smoothstep(0.1, 0.9, r.y);
    if (r.x < -0.01)
    {
        float t = (-hall.x - p.x) / r.x;
        float3 q = p + t * r;
        float soft = 0.05 + rough * t * 0.6, sill = extra[2].x + 0.22 + (extra[2].y - extra[2].x) * smoothstep(extra[2].z, extra[2].w, q.z);
        float open = smoothstep(-soft, soft, q.y - sill) * smoothstep(-soft, soft, hall.z - 0.2 - q.y) * smoothstep(-soft, soft, q.z - glowRect.w) * smoothstep(-soft, soft, extra[3].y - q.z);
        float3 d = normalize(r + float3(0, 0.02, 0));
        c = lerp(c, (SkyBase(d) + float3(1.05, 0.40, 0.055) * exp(-abs(d.y) * 7.0) * 0.6) * 2.2 * DAY, open);
    }
    return c;
}
// A checked cloth in twill.
float3 Tartan(float2 q, float foot)
{
    float2 s = abs(frac(q / 0.150) - 0.5), t = abs(frac(q / 0.150 + 0.5) - 0.5);
    float2 broad = smoothstep(0.25, 0.235, s), fine = smoothstep(0.022, 0.012, t), pale = smoothstep(0.036, 0.026, abs(s - 0.36));
    float3 warpC = lerp(float3(0.275, 0.215, 0.205), float3(0.045, 0.040, 0.078), broad.x), weftC = lerp(float3(0.275, 0.215, 0.205), float3(0.045, 0.040, 0.078), broad.y);
    warpC = lerp(warpC, float3(0.60, 0.50, 0.40), max(fine.x, 0.5 * pale.x)); weftC = lerp(weftC, float3(0.60, 0.50, 0.40), max(fine.y, 0.5 * pale.y));
    float twill = step(0.5, frac((q.x + q.y) / 0.0035));
    return lerp(warpC, weftC, lerp(twill, 0.5, saturate(foot * 500)));
}
)HLSL";

static const char* kBarnMaterialsHlsl = R"HLSL(
    float now = misc.x, day = DAY * room, foot = max(fwidth(i.uv.x), fwidth(i.uv.y)); float3 power = LAMPS * room;
    if (OUTSIDE(mat))
    {
        float3 o;
        if (mat == 43) o = SkyAt(-v, now);
        else if (mat == 73)
        {
            // Mown meadow: stubble in rows, patches of green, far fields each their own colour.
            float2 q = i.p.xz;
            float a = Noise2(q * 0.09) * 0.6 + Noise2(q * 0.41) * 0.4, fine = Noise2(q * float2(9, 5)) * 0.5 + Noise2(q * float2(31, 17)) * 0.5;
            float rows = 0.5 + 0.5 * sin((q.x * 0.82 + q.y * 0.57) * 2.4 + 2.0 * Noise2(q * 0.05));
            float2 g = float2(dot(q, float2(0.8, 0.6)), dot(q, float2(-0.6, 0.8))) / 230.0; float field = Hash(floor(g + 0.3 * Noise2(q * 0.006)));
            float far = smoothstep(180, 330, dist);
            float3 near = lerp(float3(0.30, 0.215, 0.065), float3(0.135, 0.150, 0.040), smoothstep(0.35, 0.7, a)) * (0.62 + 0.55 * lerp(fine, 0.5, saturate(dist / 60)) + 0.16 * rows * saturate(1.3 - dist / 90));
            float3 away = lerp(lerp(float3(0.30, 0.20, 0.065), float3(0.075, 0.095, 0.035), step(0.45, field)), float3(0.20, 0.13, 0.06), step(0.8, field)) * (0.75 + 0.5 * a);
            float3 c = lerp(near, away, far);
            c = lerp(c, float3(0.030, 0.034, 0.018), smoothstep(700, 1500, dist) * smoothstep(0.35, 0.62, Noise2(q * 0.004) * 0.7 + 0.3 * Noise2(q * 0.02)));
            // The low sun strikes the tips of the grass, whichever way the ground lies.
            float glow = pow(saturate(dot(-v, SunDir())), 5) * (0.35 + 0.65 * fine);
            o = Outside(c, normalize(lerp(n, SunDir(), 0.28)), i.p, v, dist, c * float3(2.6, 1.1, 0.25) * glow, now);
        }
        else if (mat == 74)
        {
            float g = Noise2(i.uv * 1.7) * 0.35 + Noise2(i.uv * 5.3) * 0.35 + Noise2(i.uv * 13.0) * 0.30; g = saturate((g - 0.5) * 1.9 + 0.5);
            float back = pow(saturate(dot(-v, SunDir())), 4) * pow(1 - saturate(dot(n, v)), 2);
            o = Outside(float3(0.050, 0.058, 0.020) * (0.3 + 1.3 * g), normalize(n + float3(g - 0.5, 0.4 * (g - 0.5), Noise2(i.uv * 4.1 + 9) - 0.5) * 1.5), i.p, v, dist, float3(0.55, 0.19, 0.03) * back, now);
        }
        else if (mat == 75)
        {
            float g = Noise2(i.uv * float2(9, 60)) * 0.6 + Noise2(i.uv * float2(30, 14)) * 0.4;
            o = Outside(float3(0.66, 0.40, 0.125) * (0.55 + 0.95 * g), n, i.p, v, dist, 0, now);
        }
        else
        {
            float through = pow(saturate(dot(-v, SunDir())), 3);
            float3 c = lerp(float3(0.10, 0.115, 0.030), float3(0.50, 0.36, 0.12), saturate(i.uv.y * 0.8 + frac(seed * 5.1) * 0.35));
            o = Outside(c, normalize(float3(0, 1, 0) + SunDir()), i.p, v, dist, c * float3(3.0, 1.3, 0.35) * through * i.uv.y, now);
        }
        emission = o * day * 2.7; albedo = 0; coat = 0;
    }
    else if (mat == 61 || mat == 3 || mat == 0 || mat == 6)
    {
        float2 q = (mat == 6 ? float2(i.uv.y, i.uv.x) : tuv) / 1.35;
        float4 c = colourMap.Sample(wrap, float3(q, 0));
        slope = normalMap.Sample(wrap, float3(q, 0)).xy * 2 - 1;
        albedo = c.rgb * lerp(0.80, 1.20, frac(seed * 13.7)); gloss = mat == 3 ? c.a + 0.18 : c.a; bump = 1; f0 = mat == 3 ? 0.05 : 0.035;
    }
    else if (mat == 62)
    {
        float2 q = tuv / 0.62;
        float4 c = colourMap.Sample(wrap, float3(q, 1));
        slope = normalMap.Sample(wrap, float3(q, 1)).xy * 2 - 1;
        albedo = c.rgb * 1.05; gloss = 0.22; bump = 1; sheen = 0.25;
    }
    else if (mat == 63) { albedo = lerp(float3(0.46, 0.29, 0.095), float3(0.86, 0.66, 0.31), frac(seed * 9.3)); gloss = 0.35; }
    else if (mat == 64)
    {
        // Muslin: the light in the room above it comes through.
        float weave = lerp(0.5 + 0.25 * sin(i.uv.x * 5200) + 0.25 * sin(i.uv.y * 5200), 0.5, saturate(foot * 1400));
        albedo = float3(0.70, 0.565, 0.42) * (0.90 + 0.20 * weave) * lerp(0.82, 1.05, Noise2(i.uv * float2(38, 3))); gloss = 0.1; sheen = 0.5; coat = 0;
    }
    else if (mat == 65) { albedo = Tartan(i.uv + seed, foot) * 0.95; gloss = 0.08; sheen = 0.55; coat = 0; }
    else if (mat == 66)
    {
        // Cabled wool.
        float2 q = i.uv / float2(0.036, 0.013); q.y += abs(frac(q.x) - 0.5) * 1.3;
        float rib = sin(PI * frac(q.x)), st = lerp(0.55 + 0.45 * sin(6.2832 * q.y), 0.6, saturate(foot * 110));
        albedo = float3(0.62, 0.455, 0.305) * (0.45 + 0.62 * rib * st); gloss = 0.08; sheen = 0.6; coat = 0;
    }
    else if (mat == 67) { float w = lerp(Noise2(i.uv * 900), 0.5, saturate(foot * 700)); albedo = float3(0.62, 0.485, 0.345) * (0.82 + 0.35 * w); gloss = 0.1; sheen = 0.45; coat = 0; }
    else if (mat == 68)
    {
        float4 c = colourMap.Sample(wrap, float3(i.uv, 2));
        slope = normalMap.Sample(wrap, float3(i.uv, 2)).xy * 2 - 1;
        float nap = lerp(Noise2(i.p.xz * 420), 0.5, saturate(foot * 900));
        albedo = c.rgb * (0.75 + 0.5 * nap); gloss = 0.05; bump = 0.7; sheen = 0.4; coat = 0;
    }
    else if (mat == 4)
    {
        // Old saddle leather, worn pale where it is sat on.
        float2 q = tuv / 0.36;
        float4 c = colourMap.Sample(wrap, float3(q, 3));
        slope = normalMap.Sample(wrap, float3(q, 3)).xy * 2 - 1;
        slope = slope * 0.9 + (normalMap.Sample(wrap, float3(q * 0.23 + 0.37, 3)).xy * 2 - 1) * 0.5;
        float wear = colourMap.Sample(wrap, float3(q * 0.17 + 0.11, 3)).r * 0.6 + Noise2(tuv * 7) * 0.5;
        albedo = lerp(float3(0.044, 0.020, 0.013), float3(0.160, 0.080, 0.050), saturate(wear * 1.3 - 0.15)) * (0.6 + 0.7 * c.r); gloss = c.a; bump = 1; f0 = 0.05;
    }
    else if (mat == 69)
    {
        float c = saturate(dot(n, v));
        float flicker = 0.93 + 0.07 * sin(now * 9 + seed * 60) * sin(now * 5.3 + seed * 31);
        emission = lerp(float3(1.6, 0.62, 0.13), float3(2.2, 1.45, 0.62), pow(c, 1.3)) * power * 4.6 * flicker; albedo = 0; coat = 0;
    }
    else if (mat == 70)
    {
        // Wax, lit through by its own flame.
        albedo = float3(0.72, 0.56, 0.36); gloss = 0.5; sheen = 0.2;
        emission = float3(1.7, 0.80, 0.24) * (0.45 + 1.1 * smoothstep(0.0, 0.09, i.uv.y)) * power * 1.7;
    }
    else if (mat == 71) { float g = Noise2(i.uv * float2(4, 60)) * 0.5 + Noise2(i.uv * 40) * 0.5; albedo = float3(0.34, 0.135, 0.070) * (0.65 + 0.65 * g); gloss = 0.32; }
    else if (mat == 72) { albedo = lerp(float3(0.150, 0.060, 0.360), float3(0.420, 0.210, 0.620), frac(seed * 7.1) * 0.6 + 0.4 * i.uv.x); gloss = 0.15; coat = 0; emission = albedo * day * 0.22; }
    else if (mat == 49) { albedo = lerp(float3(0.045, 0.085, 0.020), float3(0.150, 0.165, 0.038), frac(seed * 3.3)) * (1 - 0.35 * saturate(1 - i.uv.y * 4)); gloss = 0.42; f0 = 0.04; emission = albedo * float3(1.2, 0.8, 0.4) * day * 0.22; }
    else if (mat == 50) { float g = Noise2(i.uv * float2(60, 14)); albedo = float3(0.115, 0.072, 0.040) * lerp(0.5, 1.5, g); gloss = 0.2; }
    else if (mat == 51) { albedo = float3(0.76, 0.62, 0.35) * lerp(0.82, 1.1, frac(seed * 7.7)); gloss = 0.25; }
    else if (mat == 22) { albedo = 0.012; metal = float3(0.085, 0.070, 0.058); gloss = 0.48; }
    else if (mat == 14) { emission = float3(1.3, 0.52, 0.12) * power * 0.9; albedo = 0.02; coat = 0; }
    else { albedo = 0.007; gloss = 0.5; coat = mat == 9 ? 0 : 1; }
)HLSL";

static const char* kBarnLightMain = R"HLSL(
float4 main(VOut i, float4 at : SV_Position) : SV_Target
{
    // The lanterns' glass: the flame's glow in it, strongest at its edge, and a glint.
    float3 v = normalize(eye.xyz - i.p), n = normalize(i.n);
    float nv = abs(dot(n, v)), y = i.uv.y;
    float3 power = LAMPS * house.w * eye.w;
    float3 c = float3(1.0, 0.46, 0.11) * (0.11 + 0.26 * pow(1 - nv, 2.5) + 0.10 * exp(-pow((y - 0.13) * 18, 2)));
    c += float3(1.0, 0.70, 0.35) * 0.10 * smoothstep(0.985, 1.0, nv);
    return float4(c * power * 3.6 * (0.95 + 0.05 * sin(misc.x * 7 + i.p.x * 9)), 0);
}
#endif
)HLSL";
