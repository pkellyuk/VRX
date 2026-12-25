#pragma once

// The Studio's materials (room_studio.h), in place of the salons' (room_salon_shader.h). The
// neon's pipes and the ceiling's LEDs are lines at known places: how near a point is to them
// gives their glow on the wall they hang on and their image in the floor, without a texture or
// a triangle. i.lamp.r is the white LEDs' light, i.lamp.b the neon's.

static const char* kStudioHlsl = R"HLSL(
#define NEON_HUE extra[3].rgb
static const float3 LED_HUE = float3(0.86, 0.93, 1.0);
float Fbm2(float2 p) { return 0.55 * Noise2(p) + 0.29 * Noise2(p * 2.07 + 3.1) + 0.16 * Noise2(p * 4.3 + 7.7); }
float3 SkyAt(float3 d, float now) { return 0; }
float Corner(float2 q, float r) { q += r; return length(max(q, 0)) + min(max(q.x, q.y), 0) - r; }
// How far a point of the side walls (z, y) or of the front wall (|x|, y) is from the middle between
// the two pipes: positive in front of and above them. y: how far beyond their end.
float2 PipesSide(float z, float y)
{
    float4 e = extra[1];
    float s = y > 0.5 * (e.x + e.y) ? Corner(float2(e.z - z, y - e.x), 0.13) : -Corner(float2(z - e.z, e.y - y), 0.13);
    return float2(s, max(z - extra[2].w, 0));
}
float2 PipesFront(float x, float y) { return float2(-Corner(float2(extra[1].w - x, extra[1].y - y), 0.13), 0); }
float RoofLine(float2 p)
{
    float2 q = abs(p - float2(0, 0.5 * (extra[0].z + extra[0].w))) - float2(extra[0].x, 0.5 * (extra[0].w - extra[0].z));
    return Corner(q, 0.20);
}
// The light of a line on the wall it hangs 5.5 cm off, by how far to the side.
float Near(float d) { return 0.055 * 0.055 / (d * d + 0.055 * 0.055); }
float PipesGlow(float2 s) { return Near(length(float2(s.x - 0.055, s.y))) + Near(length(float2(s.x + 0.055, s.y))); }
float PipesCore(float2 s, float soft)
{
    float cut = smoothstep(0.02 + soft, 0, s.y);
    return (Streak(s.x - 0.055, 0.0125, soft) + Streak(s.x + 0.055, 0.0125, soft)) * cut;
}
// The room along a mirrored ray: the wall, floor or ceiling it meets, and the lights there.
float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 inv = 1 / (abs(r) > 1e-4 ? r : 1e-4);
    float zF = glowRect.w, zB = extra[3].w, C = extra[0].y;
    float tx = ((r.x > 0 ? hall.x : -hall.x) - p.x) * inv.x, tz = ((r.z > 0 ? zB : zF) - p.z) * inv.z, ty = ((r.y > 0 ? C : misc.w) - p.y) * inv.y;
    float t = max(min(tx, min(ty, tz)), 0), soft = 0.002 + rough * rough * t * 0.16;
    float3 q = p + t * r;
    if (ty <= tx && ty <= tz)
    {
        if (r.y < 0) return LOOK_DOWN * LAMPS;
        float d = RoofLine(q.xz);
        float2 g = float2(abs(q.x) - extra[2].x, q.z - extra[2].y); g.y -= extra[2].z * clamp(round(g.y / max(extra[2].z, 0.1)), 0, 2);
        float spot = 0.055 * 0.055 / ((0.055 + soft) * (0.055 + soft)) * smoothstep(0.055 + soft, 0.045 - soft, length(g));
        return LAMPS * (LOOK_UP + LED_HUE * (4.5 * Streak(d, 0.012, soft) + 0.10 * Near(d) + 4.5 * spot));
    }
    float2 s = tx <= tz ? PipesSide(q.z, q.y) : r.z < 0 ? PipesFront(abs(q.x), q.y) : float2(9, 9);
    return LAMPS * (LOOK_WALL + NEON_HUE * (0.9 * PipesGlow(s) + 0.10 * exp(-abs(s.x) * 3.5) * step(s.y, 1)) + lerp(NEON_HUE, 1, 0.35) * 5.0 * PipesCore(s, soft));
}
)HLSL";

static const char* kStudioMaterialsHlsl = R"HLSL(
    float now = misc.x, day = DAY * room; float3 power = LAMPS * room;
    i.lamp.rgb = LED_HUE * i.lamp.r + NEON_HUE * i.lamp.b;
    uint own = min(mat == 121 ? i.mat.y : IS[min(mat, 124u)], PAINTS - 1);
    float4 P0 = PAINT[4 * own], P1 = PAINT[4 * own + 1], P2 = PAINT[4 * own + 2];
    uint finish = (uint)P2.w;
    albedo = P0.rgb; gloss = P0.a; metal = P1.rgb; sheen = P1.a;
    float px = max(length(fwidth(i.uv)), 1e-5), hollow = smoothstep(0.10, 0.80, i.lamp.w);
    [branch] if (finish == 20)
    {
        // Panels 1.2 m wide with a joint at 0.95, and the pipes' glow where they pass.
        bool side = abs(n.x) > 0.5;
        float a = side ? i.p.z - glowRect.w : i.p.x, y = i.p.y - misc.w;
        float2 g = float2(abs(frac(a / 1.2 + (side ? 0 : 0.5)) - 0.5), 0);
        g.x = (0.5 - g.x) * 1.2; g.y = abs(y - 0.95);
        float2 w = float2(fwidth(a), fwidth(y)) + 1e-4;
        float2 cut = saturate((0.0045 - g) / w + 0.5) * min(1, 0.009 / w), lip = saturate((0.0085 - g) / w + 0.5) * min(1, 0.009 / w);
        float joint = max(cut.x, cut.y);
        albedo *= 0.90 + 0.20 * Fbm2(float2(a, y) * 2.1 + (side ? 3 : 9)) + 0.05 * Hash(floor(float2(a / 1.2 + (side ? 0.5 : 0), step(0.95, y)) + 31));
        albedo *= 1 + 0.5 * max(lip.x, lip.y); albedo *= 1 - 0.88 * joint; gloss *= 1 - 0.7 * joint;
        if (n.z < 0.5 || side)
        {
            if (side) { float2 s = PipesSide(i.p.z, i.p.y); emission = NEON_HUE * (1.25 * PipesGlow(s) + 0.055 * exp(-(abs(s.x) + s.y) * 2.6)); }
        }
        else { float2 s = PipesFront(abs(i.p.x), i.p.y); emission = NEON_HUE * (1.25 * PipesGlow(s) + 0.055 * exp(-abs(s.x) * 2.6)); }
        emission *= power * (albedo / P0.rgb);
    }
    else if (finish == 21)
    {
        // The floor: dark and polished, hardly uneven.
        float f = Fbm2(i.p.xz * 1.7);
        albedo *= 0.8 + 0.4 * f; gloss += 0.02 * (f - 0.5); f0 = 0.10;
    }
    else if (finish == 22)
    {
        // Leather: a fine grain that fades with distance.
        float2 q = i.uv * 260; float near_ = saturate(1.4 - px * 330);
        if (near_ > 0) { float h0 = Noise2(q), hx = Noise2(q + float2(0.35, 0)), hy = Noise2(q + float2(0, 0.35)); slope = float2(h0 - hx, h0 - hy) * 0.55 * near_; bump = 1; }
        albedo *= (0.88 + 0.24 * Fbm2(i.uv * 9)) * lerp(0.5, 1, hollow); f0 = 0.05;
    }
    else if (finish == 23) { metal *= 0.90 + 0.16 * Noise2(i.uv * 40); albedo *= 0.5; }
    else if (finish == 24)
    {
        float nap = Noise2(i.uv * 330) - 0.5; albedo *= 1 + 0.75 * nap * saturate(1.5 - px * 420) + 0.25 * (Fbm2(i.uv * 6) - 0.5); f0 = 0.02; coat = 0;
    }
    else if (finish == 25 || finish == 27) { emission = LED_HUE * (finish == 27 ? 4.0 : lerp(2.2, 4.2, saturate(dot(n, v)))) * power; coat = 0; }
    else if (finish == 26)
    {
        // Glass full of light: white in the middle, its own colour at the edge.
        float c = saturate(dot(n, v)); emission = lerp(NEON_HUE * 2.2 + 0.08, lerp(NEON_HUE, 1, 0.62) * 4.2, smoothstep(0.15, 0.80, c)) * power; coat = 0;
    }
    else if (finish == 28) { emission = NEON_HUE * 0.10 * power; }
    else if (own == PAINT_CEILING)
    {
        float d = abs(RoofLine(i.p.xz)); emission = LED_HUE * (1.0 * 0.0009 / (d * d + 0.0009) + 0.045 * exp(-d * 5.0)) * power; coat = 0;
    }
    if (mat == 9) { albedo = 0.006; coat = 0; }
)HLSL";
