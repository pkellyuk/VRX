#pragma once

// The salons' materials (XHALLS.md), for the halls' pixel shader (room_luxury_gpu.h, SALON
// defined). One shader text; each room's Look (room_salon.h) is written into it as numbers.
// kSalonLightMain draws what is only light: the glow of lines on what they lie on, and glass.

static const char* kSalonAirHlsl = R"HLSL(
#define LAMP_HUE(l) (lamps[l].w < 0 ? CYAN : WARM)
static const float3 SUNLIT = 0, AMBIENT_LOW = 0, AMBIENT_HIGH = 0, MIST = 0, MIST_SUN = 0;
static const float HAZE = 1e9, MISTY = 0;
)HLSL";

// The Look, as HLSL.
inline std::string SalonLook(int theme)
{
    const lux::Look& l = lux::LookOf(theme);
    std::string s;
    char t[400];
    auto v = [&](const char* name, const lux::V3& c) { snprintf(t, sizeof(t), "static const float3 %s = float3(%f, %f, %f);\n", name, c.x, c.y, c.z); s += t; };
    v("LOOK_WALL", l.wall); v("LOOK_UP", l.up); v("LOOK_DOWN", l.down); v("LOOK_COVE", l.cove); v("LOOK_LEFT", l.left); v("LOOK_RIGHT", l.right); v("LOOK_RING", l.ring); v("AIR", l.air);
    snprintf(t, sizeof(t), "static const float AIR_THICK = %f, TOE = %f, GAIN = %f;\nstatic const uint PAINTS = %d;\nstatic const float4 PAINT[%d] = {\n", l.thick, l.toe, l.gain, (int)l.paints.size(), (int)l.paints.size() * 4);
    s += t;
    for (const lux::Paint& p : l.paints)
    {
        // Leather, stone and weaves take the paint's colour: how bright and glossy their layer is on the whole.
        lux::P2 k{ 0, 0 };
        if (p.layer > 0 && p.layer < 4)
        {
            float c = 0, g = 0;
            for (int q = 0; q < 1024; q++) { const float x = ((float)(q % 32) + 0.37f) / 32, y = ((float)(q / 32) + 0.61f) / 32; const lux::Texel m = p.layer == 1 ? lux::AshlarTexel(x, y) : p.layer == 2 ? lux::MeshTexel(x, y) : lux::LeatherTexel(x, y); c += 0.2126f * m.colour.x + 0.7152f * m.colour.y + 0.0722f * m.colour.z; g += m.gloss; }
            k = { 1024 / lux::Max(c, 1e-3f), 1024 / lux::Max(g, 1e-3f) };
        }
        snprintf(t, sizeof(t), "float4(%f,%f,%f,%f),float4(%f,%f,%f,%f),float4(%f,%f,%f,%f),float4(%f,%f,%f,%f),\n", p.c.x, p.c.y, p.c.z, p.gloss, p.metal.x, p.metal.y, p.metal.z, p.sheen, p.emit.x, p.emit.y, p.emit.z, (float)p.finish, (float)p.layer, p.tile, k.a, k.b);
        s += t;
    }
    if (theme == lux::ThemeStudio) s = "#define STUDIO 1\n#define PAINT_CEILING " + std::to_string((int)lux::pCeiling) + "\n" + s;
    s += "};\nstatic const uint IS[" + std::to_string((int)lux::MaterialCount) + "] = {";
    for (int k = 0; k < lux::MaterialCount; k++) s += std::to_string((int)l.is[(size_t)k]) + ",";
    return s + "};\n";
}

static const char* kSalonHlsl = R"HLSL(
float Fbm2(float2 p) { return 0.50 * Noise2(p) + 0.26 * Noise2(p * 2.07 + 3.1) + 0.14 * Noise2(p * 4.3 + 7.7) + 0.10 * Noise2(p * 8.9 + 1.3); }
float3 SkyAt(float3 d, float now) { return 0; }
float Pane_(float2 q, float4 r, float soft)      // inside (lo.x, hi.x, lo.y, hi.y)
{
    if (r.y <= r.x) return 0;
    float2 e = max(r.xz - q, q - r.yw);
    return smoothstep(soft, -soft, max(e.x, e.y));
}
// The room's lights along a mirrored ray.
float3 ThemeMirror(float3 p, float3 r, float rough)
{
    float3 c = lerp(LOOK_WALL, r.y > 0 ? LOOK_UP : LOOK_DOWN, smoothstep(0, 0.7, abs(r.y))) * LAMPS;
    if (abs(r.x) > 0.01)
    {
        float t = (r.x > 0 ? hall.x - p.x : -hall.x - p.x) / r.x, soft = 0.03 + rough * t * 0.5;
        float3 q = p + t * r;
        c += LAMPS * (r.x > 0 ? LOOK_RIGHT * Pane_(q.zy, extra[2], soft) : LOOK_LEFT * Pane_(q.zy, extra[1], soft));
    }
    if (r.y > 0.02)
    {
        float C = extra[0].y;
        if (extra[0].x > 0 && p.y < C - 0.02)
        {
            float t = (C - p.y) / r.y, soft = 0.004 + rough * t * 0.26;
            float2 e = abs(p.xz + t * r.xz - float2(0, 0.5 * (extra[0].z + extra[0].w))) - (float2(extra[0].x, 0.5 * (extra[0].w - extra[0].z)) + 0.06);
            c += LAMPS * LOOK_COVE * (9.0 * Streak(max(e.x, e.y), 0.0165, soft) + 0.05 * smoothstep(0.02 + soft, -0.10 - soft, max(e.x, e.y)));
        }
        if (extra[3].w > 0 && p.y < extra[3].y)
        {
            float t = (extra[3].y - p.y) / r.y; float d = length(p.xz + t * r.xz - extra[3].xz);
            c += LAMPS * LOOK_RING * smoothstep(extra[3].w + 0.03 + rough * t * 0.4, extra[3].w - 0.10 - rough * t * 0.4, d);
        }
    }
    return c;
}
)HLSL";

static const char* kSalonMaterialsHlsl = R"HLSL(
    float now = misc.x, day = DAY * room; float3 power = LAMPS * room;
    float hollow = smoothstep(0.20, 0.95, i.lamp.w), nap = 0;
    float px = max(length(fwidth(i.uv)), 1e-5);
    float flicker = 0.94 + 0.06 * sin(now * 5.1 + i.p.x * 3) * sin(now * 7.7 + i.p.z * 2);
    uint own = mat == 121 ? i.mat.y : IS[min(mat, 124u)];
    own = min(own, PAINTS - 1);
    float4 P0 = PAINT[4 * own], P1 = PAINT[4 * own + 1], P2 = PAINT[4 * own + 2], P3 = PAINT[4 * own + 3];
    uint finish = (uint)P2.w;
    albedo = P0.rgb; gloss = P0.a; metal = P1.rgb; sheen = P1.a;
    float wear = Fbm2(tuv * 7);
    float layerGloss = 1;
    if (P3.x >= 0 && mat != 122)
    {
        // Its own weave or grain, from a layer; the paint tints it.
        float3 q = float3(i.uv / P3.y, P3.x);
        float4 c = colourMap.Sample(wrap, q);
        slope = normalMap.Sample(wrap, q).xy * 2 - 1; bump = 1;
        albedo *= P3.z > 0 ? Lum(c.rgb) * P3.z : c.rgb; layerGloss = c.a; gloss = saturate(P3.z > 0 ? gloss * lerp(1, c.a * P3.w, 0.8) : gloss * c.a * 2);
        if (finish == 13) { slope = slope * 0.8 + (normalMap.Sample(wrap, float3(q.xy * 0.23 + 0.37, P3.x)).xy * 2 - 1) * 0.5; f0 = 0.05; }
    }
    if (mat == 122)
    {
        // A picture.
        float4 c = colourMap.Sample(wrap, float3(i.uv, (float)i.mat.y));
        albedo = c.rgb; gloss = c.a; metal = 0; sheen = 0.2; f0 = 0.03; emission = c.rgb * power * 0.05;
    }
    else if (finish == 0) { albedo *= 0.88 + 0.24 * wear; }
    else if (finish == 1)
    {
        // Cloth with a pile: darker where you look into it, brightest at its edges.
        nap = Hash(floor(i.uv * float2(900, 340)));
        albedo *= lerp(0.92, 1.08, nap * saturate(1.5 - px * 700)) * (0.86 + 0.28 * wear) * lerp(0.42, 1, hollow);
        f0 = 0.03; coat = sheen > 0.7 ? 1 : 0;
    }
    else if (finish == 2)
    {
        // Metal with a hand's wear: bright on edges, dark in hollows.
        float fine = Fbm2(tuv * 31);
        metal *= (0.78 + 0.30 * wear + 0.14 * fine) * lerp(0.42, 1, hollow); albedo *= lerp(0.5, 1, hollow); gloss *= 0.92 + 0.12 * (fine - 0.5);
    }
    else if (finish == 3)
    {
        // Lit from within: palest where you look through the most of it.
        float c = saturate(dot(n, v));
        float3 hue = P2.rgb; float most = max(hue.r, max(hue.g, hue.b));
        emission = lerp(hue, lerp(hue, most.xxx, 0.30 * saturate(most / 3.6) * saturate(most / 3.6)) * 1.08, smoothstep(0.45, 1.0, c)) * power;
        coat = most > 6 ? 0 : 1;
    }
    else if (finish == 4)
    {
        // Wood, polished: long grain along v, figure across it.
        float2 q = i.uv.yx + seed * 3;
        float g = Noise2(q * float2(2.2, 95) + 2.5 * Noise2(q * float2(1.1, 7))) * 0.5 + Noise2(q * float2(5, 260)) * 0.28 + 0.34 * Noise2(q * float2(0.8, 11));
        albedo *= lerp(0.42, 1.62, saturate(g)) * lerp(0.5, 1, hollow); gloss *= 0.88 + 0.22 * g; f0 = 0.045;
    }
    else if (finish == 5)
    {
        // Dark marble, its veins in the paint's metal.
        float2 q = i.uv * 1.15 + float2(i.uv.y * 0.35, 0) + 40; float warp = Fbm2(q * 1.7 + 4);
        float a = abs(Noise2(q * 1.6 + 2.6 * warp) - 0.5), b = abs(Noise2(q * 3.9 + 3.1 * warp + 9) - 0.5), d = Fbm2(q * 0.9 + 17);
        float vein = smoothstep(0.022 + px, 0.0, a) * smoothstep(0.35, 0.62, d) + 0.55 * smoothstep(0.014 + px, 0.0, b) * smoothstep(0.50, 0.70, Fbm2(q * 1.4 + 31));
        albedo = lerp(albedo * (0.55 + 0.9 * Fbm2(q * 5)), P1.rgb * 0.55, saturate(vein)); metal = 0; f0 = 0.055;
    }
    else if (finish == 6)
    {
        // Paper or cloth round a lamp: uv.x how far round, uv.y how high.
        float fibre = 0.80 + 0.40 * Fbm2(float2(i.uv.x * 40, i.uv.y * 26)), h = i.uv.y;
        float glowing = 0.42 + 0.80 * exp(-pow((h - 0.45) / 0.34, 2)), c = saturate(dot(n, v));
        emission = P2.rgb * fibre * glowing * (0.55 + 0.55 * c) * power; coat = 0;
    }
    else if (finish == 7)
    {
        float glow_ = saturate(i.uv.y / 0.12);
        f0 = 0.04; emission = P2.rgb * (0.22 + 1.1 * glow_ * glow_) * power * flicker;
    }
    else if (finish == 8) { emission = lerp(P2.rgb, float3(1.25, 1.55, 3.2) * P2.rgb * 0.75, saturate(dot(n, v)) * 0.6) * power * flicker; albedo = 0; coat = 0; }
    else if (finish == 9)
    {
        // Carved: pale on its ridges, dirt in its folds.
        float fine = Fbm2(tuv * 19);
        albedo *= (0.70 + 0.42 * wear + 0.24 * fine) * lerp(0.28, 1, hollow); gloss *= 0.85 + 0.3 * fine;
    }
    else if (finish == 10)
    {
        // Coloured glass in lead, a light behind it: uv in metres.
        float2 d = float2(i.uv.x + i.uv.y * 0.62, i.uv.x - i.uv.y * 0.62) / P3.y, id = floor(d), g = frac(d) - 0.5;
        float w = max(max(fwidth(d.x), fwidth(d.y)), 1e-4), lead = smoothstep(0.450 - w * 0.6, 0.470 + w * 0.6, max(abs(g.x), abs(g.y)));
        float tone = 0.45 + 0.95 * Hash(id + 5.5), bend = Noise2(i.uv * 23 + id * 3), deep = Noise2(i.uv * 7 + id);
        emission = lerp(P2.rgb, P1.rgb, step(0.80, Hash(id + 1.7))) * tone * (0.62 + 0.45 * bend + 0.35 * deep) * (1 - lead) * power;
        metal = 0.06 * lead; albedo = 0.02; coat = 0;
    }
    else if (finish == 11)
    {
        // Thread: stitches across the shape.
        float stitch = 0.5 + 0.5 * cos((i.uv.x + i.uv.y) * 1500), near_ = saturate(1 - px * 330);
        albedo *= lerp(1, 0.72 + 0.46 * stitch, near_); metal *= lerp(1, 0.65 + 0.6 * stitch, near_); gloss *= 1; f0 = 0.05;
    }
    else if (finish == 12)
    {
        // Crystal: the room through it, bent by every facet and split into colours, over a light of its own.
        float3 q = reflect(-v, n), unused; float nv0 = saturate(abs(dot(n, v)));
        float3 a = refract(-v, dot(n, v) < 0 ? -n : n, 0.70), b2 = normalize(a + 0.05 * n), c2 = normalize(a - 0.05 * n);
        float3 inside = float3(Mirrored(i.p, a, 0.10, 0, unused).r, Mirrored(i.p, b2, 0.10, 0, unused).g, Mirrored(i.p, c2, 0.10, 0, unused).b);
        // Flaws and planes within, seen at a depth.
        float3 d1 = i.p * 9 + a * 2.6, d2 = i.p * 21 - a * 3.1;
        float veil = Noise2(d1.xy + d1.z * 0.7) * Noise2(d1.zy * 0.8 + 5), crack = smoothstep(0.045, 0.0, abs(Noise2(d2.xz + d2.y) - 0.5)) * smoothstep(0.35, 0.7, veil * 2);
        float fire = Hash(floor(n.xy * 23 + n.z * 11 + 40));
        float3 hue = lerp(P2.rgb, P1.rgb, saturate(fire * 0.75 + 0.45 * sin(i.p.y * 5 + fire * 6) * 0.5));
        float3 spark = 0.5 + 0.5 * cos(6.28 * (float3(0, 0.33, 0.67) + 1.7 * dot(a, n) + fire));
        // uv: across the face, and how high on the stone. The light comes from its root; edges catch it.
        float rim = min(i.uv.x, 1 - i.uv.x), root = lerp(1.9, 0.42, smoothstep(0.0, 0.75, i.uv.y)), edge = smoothstep(0.045 + fwidth(i.uv.x), 0.0, rim);
        float3 deep = hue * hue / max(max(hue.r, hue.g), max(hue.b, 0.01));
        emission = (deep * (0.07 + 1.25 * veil * veil + 0.55 * crack + 0.30 * fire * fire) * root + hue * (0.34 * pow(1 - nv0, 2.2) + 0.60 * edge) + spark * dot(P2.rgb, 0.33) * 0.12 * pow(fire, 3)) * power + inside * 0.75 * room;
        albedo = 0.05; metal = 0; gloss = 0.96; f0 = 0.07;
    }
    else if (finish == 14)
    {
        // Damask: a figure in the pile, by how it lies.
        float2 q = i.uv / 0.44; q.x += 0.5 * floor(frac(q.y * 0.5) * 2); float2 g = frac(q) - 0.5; g.x = abs(g.x);
        float a = atan2(g.y, g.x), m = length(g), leaf = m - 0.30 - 0.085 * cos(4 * a) - 0.05 * cos(8 * a + 1), eye_ = abs(m - 0.13) - 0.03;
        float mark = max(smoothstep(px * 3, -px * 3, abs(leaf) - 0.022), smoothstep(px * 3, -px * 3, eye_));
        albedo = lerp(albedo, P1.rgb, 0.75 * mark) * (0.86 + 0.28 * wear); metal = 0; coat = 0; gloss = 0.1;
    }
    else if (finish == 15)
    {
        float tip = i.uv.y, tone = i.uv.x;
        albedo *= lerp(0.35, 0.8 + 0.5 * tone, smoothstep(0.05, 1.0, tip)); coat = 0;
    }
    else if (finish == 16)
    {
        // A coarse weave: threads over and under, flecked; `tile` is a thread's width in millimetres.
        float2 q = i.uv / (P3.y * 0.001); q += 0.35 * float2(Noise2(q * 0.21), Noise2(q * 0.19 + 7)); float2 c = floor(q), g = frac(q) - 0.5;
        float over = fmod(abs(c.x + c.y), 2), near_ = saturate(1.35 - max(length(fwidth(q)), 1e-4) * 1.6);
        float2 t = over > 0.5 ? g : g.yx; float round_ = sqrt(saturate(1 - 3.2 * t.y * t.y)) * (0.80 + 0.20 * cos(t.x * 3.1));
        float fleck = Hash(over > 0.5 ? float2(c.y, floor(c.x * 0.13) + 3.1) : float2(c.x + 71.7, floor(c.y * 0.13)));
        albedo *= lerp(1, 0.34 + 0.90 * round_, near_) * lerp(1, 0.70 + 0.62 * fleck, saturate(near_ * 1.5)) * (0.84 + 0.32 * wear) * lerp(0.45, 1, hollow);
        f0 = 0.03; coat = 0; gloss = 0.08;
    }
    else if (finish == 17)
    {
        // Out of the window: stars, and a planet's edge with its air alight. All of it is far away.
        float3 d = -v; float2 q = d.yz / max(abs(d.x), 0.12); emission = 0; float fw = max(length(fwidth(q)), 1e-4);
        for (int s = 0; s < 3; s++)
        {
            float2 g = q * (s == 0 ? 38 : s == 1 ? 21 : 9) + 31.7 * s, id = floor(g); float h1 = Hash(id + 0.5), h2 = Hash(id + 19.3); float2 at_ = 0.2 + 0.6 * float2(Hash(id + 3.1), Hash(id + 7.7));
            float r = (s == 2 ? 0.020 : 0.045) + fw * (s == 0 ? 38 : s == 1 ? 21 : 9) * 0.6; float dot_ = smoothstep(r, 0, length(frac(g) - at_)) * step(s == 2 ? 0.80 : 0.55, h1);
            emission += dot_ * lerp(float3(0.70, 0.82, 1.25), float3(1.2, 0.95, 0.75), h2) * (0.25 + 2.2 * h2 * h2 * h2) * (s == 2 ? 2.6 : 1);
        }
        emission += float3(0.016, 0.010, 0.034) * pow(Fbm2(q * 2.3 + 5), 2) * 3;
        // The planet: a ball seen from low over it.
        float3 C = normalize(float3(0.62, -0.84, -0.20)); const float R = 0.955; float a = acos(clamp(dot(d, C), -1, 1)) - R;
        if (a < 0)
        {
            float sr = sin(R), b = dot(d, C), t = b - sqrt(max(b * b - 1 + sr * sr, 0)); float3 N = (d * t - C) / sr; float2 m = N.zx * 5.5 + float2(now * 0.0012, 3.0);
            float warp = Fbm2(m * 1.3 + 9), cloud = smoothstep(0.46, 0.74, Fbm2(m * float2(2.2, 4.0) + 2.4 * warp)) , wisp = smoothstep(0.42, 0.8, Fbm2(m * float2(9, 14) + 5 * warp)), land = smoothstep(0.52, 0.60, Fbm2(m * 1.9 + 17));
            float3 sea = lerp(float3(0.012, 0.050, 0.150), float3(0.055, 0.060, 0.052), land * 0.8), ground = lerp(sea, float3(0.62, 0.70, 0.86), saturate(cloud * 0.80 + 0.35 * wisp * cloud + 0.12 * wisp));
            float day_ = saturate(dot(N, normalize(float3(-0.30, 0.80, 0.52))) * 1.5 + 0.10), haze = exp(a / 0.055);
            emission = ground * (0.10 + 1.05 * day_) + float3(0.10, 0.34, 1.05) * haze * 0.95 + float3(0.55, 0.85, 1.3) * exp(a / 0.010) * 0.8;
        }
        else emission += float3(0.12, 0.42, 1.30) * exp(-a / 0.028) * 1.35 + float3(0.55, 0.85, 1.3) * exp(-a / 0.006) * 1.1;
        emission *= lerp(0.55, 1, saturate(LAMPS)) * room; albedo = 0; gloss = 0.95; coat = 0; f0 = 0.04;
    }
    if (mat == 9) { albedo = i.p.z < glowRect.w + 0.005 ? 0.012 : 0.006; coat = 0; emission = 0; metal = 0; }
)HLSL";

static const char* kSalonLightMain = R"HLSL(
float4 main(VOut i, float4 at : SV_Position) : SV_Target
{
    float3 power = LAMPS * house.w * eye.w;
    if (i.mat.x != 95)
    {
        // Glass: only what it reflects.
        float3 v = normalize(eye.xyz - i.p), n = normalize(i.n), unused;
        float nv = abs(dot(n, v));
        float3 m = Mirrored(i.p, reflect(-v, dot(n, v) < 0 ? -n : n), 0.04, 0, unused);
        return float4(m * (0.040 + 0.6 * pow(1 - nv, 5)) * house.w * eye.w, 0);
    }
    float d = abs(i.uv.x), fade = saturate(1 - d / 0.20);
    float g = (0.62 * exp(-d / 0.014) + 0.26 * exp(-d / 0.060)) * fade;
    float3 hue = PAINT[4 * min((uint)i.mat.y, PAINTS - 1) + 2].rgb; hue *= 1.7 / max(max(hue.r, hue.g), max(hue.b, 1e-3));
    float3 c = hue * g * power * 0.80;
    c += (Hash(at.xy) - 0.5) * 0.10 * c;
    return float4(max(c, 0), 0);
}
#endif
)HLSL";
