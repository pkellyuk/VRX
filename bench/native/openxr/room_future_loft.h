#pragma once

// Future Room eye pass. Distances are in room metres, with the game screen at z = 0.
// The furniture and dome are analytic surfaces. The city is laid out on cylindrical
// streets at several distances, so its nearer silhouettes move independently of the sky.
static constexpr char kFutureLoftHlsl[] = R"HLSL(
float LoftHash(float2 p)
{
    float3 q = frac(float3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y) * q.z);
}

float LoftNoise(float2 p)
{
    float2 cell = floor(p), f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(LoftHash(cell), LoftHash(cell + float2(1, 0)), f.x),
                lerp(LoftHash(cell + float2(0, 1)), LoftHash(cell + 1.0), f.x), f.y);
}

float LoftBand(float p, float width, float aa)
{
    return 1.0 - smoothstep(max(width - aa, 0.0), width + aa, abs(p));
}

float LoftBall(float3 o, float3 d, float3 center, float3 radius, bool farSide)
{
    float3 a = (o - center) / radius, b = d / radius;
    float bb = dot(b, b), ab = dot(a, b);
    float h = ab * ab - bb * (dot(a, a) - 1.0);
    if (h <= 0.0) return 1e8;
    float t = (-ab + (farSide ? 1.0 : -1.0) * sqrt(h)) / bb;
    return t > 0.001 ? t : 1e8;
}

static const float3 loftSun = float3(-0.5948, 0.1487, -0.7900);

float3 LoftSky(float3 d, float aa)
{
    float3 horizon = lerp(float3(0.43, 0.27, 0.38), float3(0.95, 0.54, 0.39),
                          pow(saturate(dot(d.xz, loftSun.xz) * 0.55 + 0.45), 3.0));
    float3 sky = lerp(horizon, float3(0.18, 0.23, 0.45), smoothstep(-0.03, 0.69, d.y));
    sky = lerp(sky, float3(0.19, 0.16, 0.29), smoothstep(0.0, 0.95, -d.y));
    float angle = length(d - loftSun);
    sky += float3(1.0, 0.49, 0.23) * (0.26 * exp(-angle * 8.0) +
           0.78 * (1.0 - smoothstep(0.026 - aa, 0.026 + aa, angle)));
    float2 p = d.xz / (0.43 + max(d.y, 0.0));
    float wisps = LoftNoise(p * float2(4.3, 8.8)) * 0.66 + LoftNoise(p * float2(10.0, 22.0)) * 0.34;
    return lerp(sky, horizon * 0.77 + float3(0.20, 0.09, 0.09),
                smoothstep(0.54, 0.84, wisps) * smoothstep(0.02, 0.24, d.y) * 0.45);
}

float3 LoftCity(float3 o, float3 d, float aa)
{
    float3 sky = LoftSky(d, aa);
    if (d.y > 0.32) return sky;
    float3 color = sky;
    // The base of the city is soft, lavender cloud. Sample it in world space so
    // the fog bank has parallax and does not stick to the eye as the head turns.
    float down = max(-d.y, 0.025);
    float2 cloudPoint = (o.xz + d.xz * (max(o.y + 52.0, 1.0) / down)) * 0.011;
    float2 billows = cloudPoint + float2(LoftNoise(cloudPoint * 1.6 + 9.2), LoftNoise(cloudPoint * 1.6 - 5.0)) * 0.73;
    float vapor = 0.53 * LoftNoise(billows) + 0.30 * LoftNoise(billows * 2.39 + 7.0) +
                  0.12 * LoftNoise(billows * 5.7 + 17.0) + 0.05 * LoftNoise(billows * 12.0);
    float3 cloud = lerp(float3(0.23, 0.23, 0.36), float3(0.84, 0.62, 0.66), smoothstep(0.23, 0.82, vapor));
    float silver = smoothstep(0.39, 0.66, vapor) * saturate(dot(d.xz, loftSun.xz));
    cloud += float3(0.12, 0.067, 0.042) * silver;
    color = lerp(color, cloud, smoothstep(0.024, 0.24, -d.y));
    float2 eye = o.xz - float2(0.0, 3.0);
    float planar = max(dot(d.xz, d.xz), 0.002);
    float b = dot(eye, d.xz);
    [loop] for (int layer = 3; layer >= 0; --layer)
    {
        float street = float(layer);
        float radius = 76.0 + street * (53.0 + 10.0 * street);
        float t = (-b + sqrt(max(b * b + planar * (radius * radius - dot(eye, eye)), 0.0))) / planar;
        float2 radial = eye + d.xz * t;
        float angle = atan2(radial.x, -radial.y) * (0.5 / PI) + 0.5;
        float lots = 48.0 + 34.0 * street;
        float address = frac(angle + 0.067 * street) * lots;
        float block = floor(address);
        float seed = LoftHash(float2(block, street + 14.0));
        float type = LoftHash(float2(block + 29.0, street));
        float slot = frac(address) - 0.5 + (seed - 0.5) * 0.15;
        float base = -51.0 - street * 23.0;
        float district = sin(angle * 2.0 * PI * 5.0 + street * 2.1) * 0.5 + 0.5;
        float top = base + lerp(16.0, 63.0 + street * 17.0, seed * (0.62 + 0.38 * district));
        float y = o.y + t * d.y;
        float height = saturate((y - base) / (top - base));
        float size = lerp(0.22, 0.43, type);
        float shoulder = 1.0 - 0.36 * height * height;
        if (type > 0.44) shoulder = 1.0 - 0.17 * smoothstep(0.57, 0.60, height) - 0.22 * smoothstep(0.83, 0.85, height);
        if (type > 0.84) shoulder *= 1.0 + 0.14 * LoftBand(height - 0.68, 0.10, 0.025);
        float aw = max(0.005, aa * lots * 0.17), ah = max(0.1, aa * t);
        float body = LoftBand(slot, size * shoulder, aw) * smoothstep(base - ah, base + ah, y) * (1.0 - smoothstep(top - ah, top + ah, y));
        float spire = LoftBand(slot - 0.035, 0.026, aw) * smoothstep(top - 1.4, top, y) *
                      (1.0 - smoothstep(top + 3.0, top + 6.0 + type * 5.0, y)) * step(0.68, type);
        float side = smoothstep(0.025, 0.11, slot + 0.03 * height);
        float3 facade = lerp(float3(0.16, 0.21, 0.34), float3(0.54, 0.40, 0.48), type);
        facade *= lerp(1.13, 0.62, side);
        facade += float3(0.20, 0.11, 0.09) * (height * 0.44 + LoftBand(slot + size * shoulder * 0.82, 0.016, aw) * 0.6);
        float row = (y - base) / (1.32 + 0.5 * type);
        float column = (slot + 0.5) * lerp(11.0, 17.0, type);
        float panel = LoftBand(frac(row) - 0.47, 0.235, min(0.48, ah * 0.44)) *
                      LoftBand(frac(column) - 0.5, 0.28, aw * 8.0);
        float occupied = step(0.54, LoftHash(float2(floor(row) + 17.0 * block, floor(column) + 47.0 * street)));
        float roomGlow = panel * occupied * (1.0 - smoothstep(0.27, 1.25, ah));
        float trim = max(LoftBand(y - top + 0.6, 0.31, ah), LoftBand(y - lerp(base, top, 0.69), 0.22, ah));
        trim = max(trim, type > 0.70 ? LoftBand(y - lerp(base, top, 0.57), 0.19, ah) : 0.0);
        facade += lerp(float3(0.29, 0.23, 0.12), float3(0.09, 0.24, 0.30), type) * (roomGlow + 0.55 * trim);
        float fog = saturate(0.07 + 0.17 * street + 0.88 * (1.0 - smoothstep(-57.0 + 12.0 * vapor, -29.0, y)));
        // Skybridges show through breaks in the lower cloud where two tall lots meet.
        if (type > 0.67 && seed > 0.56)
        {
            float bridge = LoftBand(y - lerp(base, top, 0.47), 0.65, ah) *
                           smoothstep(size * 0.54, size * 0.74, slot) * (1.0 - smoothstep(0.47, 0.51, slot));
            float3 edgeLight = 0.16 * LoftBand(frac(slot * 34.0) - 0.5, 0.13, aw * 4.0) * float3(1.0, 0.70, 0.48);
            color = lerp(color, lerp(float3(0.25, 0.24, 0.35) + edgeLight, cloud, fog), bridge);
        }
        color = lerp(color, lerp(facade, cloud, fog), saturate(body + spire));
    }
    return lerp(color, cloud, smoothstep(0.12, 0.74, -d.y) * smoothstep(0.43, 0.77, vapor) * 0.85);
}

void LoftTraffic(float3 o, float3 d, float aa, inout float3 color)
{
    // Slow transit, with a gap between passes. Spawn and exit well out of view;
    // all hull, wings and nacelles share a world position in both eyes.
    float time = lifeTime + 11.0;
    [unroll] for (int lane = 0; lane < 2; ++lane)
    {
        float phase = frac((time + 21.0 * lane) / (52.0 + 19.0 * lane));
        float visibility = smoothstep(0.02, 0.15, phase) * (1.0 - smoothstep(0.85, 0.98, phase));
        float3 p = float3(lerp(-140.0, 140.0, phase) * (lane == 0 ? 1.0 : -1.0),
                          10.0 + 10.0 * lane, -39.0 - 28.0 * lane);
        if (dot(d, normalize(p - o)) < 0.98) continue;
        float front = lane == 0 ? 1.0 : -1.0;
        float hull = LoftBall(o, d, p, float3(2.45, 0.47, 0.54), false);
        float wing = LoftBall(o, d, p - float3(0.56 * front, 0.08, 0), float3(1.30, 0.17, 1.52), false);
        float cabin = LoftBall(o, d, p + float3(0.38 * front, 0.34, 0), float3(1.04, 0.23, 0.34), false);
        float best = min(hull, min(wing, cabin));
        if (best < 1e7)
        {
            float3 q = o + d * best - p;
            float rim = smoothstep(-0.3, 0.42, q.y);
            float band = LoftBand(q.y + 0.076, 0.037, aa * best * 0.45);
            float3 hullColor = lerp(float3(0.12, 0.13, 0.21), float3(0.71, 0.58, 0.58), rim);
            hullColor += float3(0.10, 0.23, 0.29) * band;
            if (cabin == best) hullColor = float3(0.20, 0.35, 0.47) + 0.12 * rim;
            color = lerp(color, hullColor, visibility);
        }
        float3 lamp = normalize(p - float3(1.95 * front, 0.03, 0) - o);
        float dist = length(d - lamp);
        color += float3(0.31, 0.58, 0.81) * exp(-dist * dist / 0.000022) * (0.34 * visibility);
    }
}

float3 LoftFloor(float3 p, float3 d, float2 scale, float2 center, float aa)
{
    float2 q = p.xz - center;
    float2 uv = float2((p.x + X) * inv2X, (p.z + gap) * invFloorZ);
    float3 fill = lightmap.SampleLevel(samp, float3(saturate(uv), (float)ROOM_FACE_FLOOR), 0).rgb;
    float seams = max(LoftBand(frac(q.x / 1.22) - 0.5, 0.011, aa), LoftBand(frac(q.y / 2.45) - 0.5, 0.006, aa));
    float grain = LoftNoise(q * float2(1.9, 7.0));
    float3 tile = lerp(float3(0.19, 0.135, 0.13), float3(0.36, 0.26, 0.21), grain);
    float fineGrain = LoftNoise(p.xz * float2(73.0, 19.0)) * (1.0 - smoothstep(0.005, 0.025, aa));
    tile *= (1.0 - seams * 0.30) * (0.97 + 0.09 * fineGrain);
    float radius = length(q / scale);
    float rug = 1.0 - smoothstep(0.52 - aa, 0.52 + aa, radius);
    float stitch = LoftBand(radius - 0.488, 0.004, aa);
    float weave = LoftNoise(p.xz * 96.0) * (1.0 - smoothstep(0.004, 0.024, aa));
    float3 fabric = float3(0.24, 0.18, 0.23) + 0.085 * weave + float3(0.18, 0.10, 0.083) * stitch;
    float2 lounge = float2(abs(q.x) - scale.x * 0.52, (q.y - 0.23) * 0.81);
    float shade = 1.0 - 0.64 * exp(-1.58 * dot(lounge, lounge));
    float2 table = q - float2(scale.x * 0.30, -1.10);
    shade *= 1.0 - 0.42 * exp(-7.0 * dot(table, table));
    float3 color = (lerp(tile, fabric, rug) + fill * lerp(0.92, 0.60, rug)) * shade;
    float strip = LoftBand(radius - 0.951, 0.006, aa);
    float spill = exp(-abs(radius - 0.951) * 31.0);
    float inlay = LoftBand(radius - 0.978, 0.0024, aa);
    color += float3(0.73, 0.37, 0.22) * (strip * 0.78 + spill * 0.12 + inlay * 0.26);
    color += float3(0.42, 0.25, 0.24) * pow(1.0 - abs(d.y), 4.0) * (1.0 - rug) * 0.42;
    return color;
}
)HLSL" R"HLSL(
void LoftObject(float3 o, float3 d, float3 center, float3 radius, int id,
                inout float best, inout float3 normal, inout int material)
{
    float t = LoftBall(o, d, center, radius, false);
    if (t >= best) return;
    best = t;
    normal = normalize((o + d * t - center) / (radius * radius));
    material = id;
}

void LoftLeaf(float3 o, float3 d, float3 center, float2 azimuth, float rise,
              inout float best, inout float3 normal, inout int material)
{
    float3 stem = normalize(float3(azimuth.x, rise, azimuth.y));
    float3 across = float3(-azimuth.y, 0, azimuth.x);
    float3 face = cross(across, stem);
    float3 local = o - center;
    float3 eye = float3(dot(local, stem), dot(local, across), dot(local, face));
    float3 ray = float3(dot(d, stem), dot(d, across), dot(d, face));
    float3 radius = float3(0.245, 0.092, 0.026);
    float hit = LoftBall(eye, ray, 0.0, radius, false);
    if (hit >= best) return;
    best = hit;
    float3 n = (eye + ray * hit) / (radius * radius);
    normal = normalize(stem * n.x + across * n.y + face * n.z);
    material = 8;
}

float3 FutureLoft(float3 o, float3 d, float aa, uint e)
{
    float2 scale = float2(max(4.8, X + 0.95), max(4.7, zB * 0.90 + 1.0));
    float2 center = float2(0, zB * 0.39);
    float3 dome = float3(center.x, yF + 0.12, center.y), domeAxes = float3(scale.x, 4.0, scale.y);
    float tDome = LoftBall(o, d, dome, domeAxes, true);
    float tFloor = d.y < -0.0001 ? (yF - o.y) / d.y : 1e8;
    float3 floorP = o + d * tFloor;
    bool onFloor = tFloor > 0.0 && tFloor < 1e7 && length((floorP.xz - center) / scale) <= 1.0;
    float best = onFloor ? tFloor : 1e8;
    float3 n = float3(0, 1, 0);
    int material = 0;

    // Two upholstered chaise lounges with solid plinths, tufted backs and bolsters.
    [unroll] for (int seat = 0; seat < 2; ++seat)
    {
        float signX = seat == 0 ? -1.0 : 1.0;
        float3 base = float3(signX * scale.x * 0.52, yF, center.y + 0.23);
        float3 bound = base + float3(0, 0.50, 0.18);
        float3 extent = float3(1.16, 0.98, 1.42);
        float3 localEye = (o - bound) / extent;
        if (dot(localEye, localEye) > 1.0 && LoftBall(o, d, bound, extent, false) >= best) continue;
        LoftObject(o, d, base + float3(0, 0.19, 0), float3(0.92, 0.14, 1.02), 1, best, n, material);
        LoftObject(o, d, base + float3(0, 0.44, -0.12), float3(0.91, 0.29, 1.08), 2, best, n, material);
        LoftObject(o, d, base + float3(0, 0.78, 0.70), float3(0.87, 0.64, 0.36), 3, best, n, material);
        LoftObject(o, d, base + float3(0.66 * signX, 0.64, 0.00), float3(0.24, 0.22, 0.78), 2, best, n, material);
        LoftObject(o, d, base + float3(-0.24 * signX, 0.81, 0.43), float3(0.34, 0.28, 0.24), 4, best, n, material);
        LoftObject(o, d, base + float3(0.24 * signX, 0.84, 0.46), float3(0.24, 0.22, 0.19), 9, best, n, material);
    }
    float3 tableBase = float3(scale.x * 0.30, yF, center.y - 1.10);
    LoftObject(o, d, tableBase + float3(0, 0.20, 0), float3(0.27, 0.21, 0.27), 1, best, n, material);
    LoftObject(o, d, tableBase + float3(0, 0.43, 0), float3(0.56, 0.075, 0.46), 5, best, n, material);
    LoftObject(o, d, tableBase + float3(0.17, 0.53, 0.05), float3(0.14, 0.13, 0.14), 6, best, n, material);
    float3 pendant = float3(-scale.x * 0.42, yF + 2.57, center.y + 0.56);
    float2 anchor = (pendant.xz - center) / scale;
    float mountY = dome.y + domeAxes.y * sqrt(saturate(1.0 - dot(anchor, anchor)));
    float cable = max((mountY - pendant.y) * 0.5, 0.05);
    LoftObject(o, d, pendant + float3(0, 0.031, 0), float3(0.48, 0.090, 0.48), 7, best, n, material);
    LoftObject(o, d, pendant - float3(0, 0.022, 0), float3(0.44, 0.082, 0.44), 6, best, n, material);
    LoftObject(o, d, pendant + float3(0, cable, 0), float3(0.013, cable + 0.025, 0.013), 1, best, n, material);
    LoftObject(o, d, float3(pendant.x, mountY - 0.028, pendant.z), float3(0.11, 0.047, 0.11), 7, best, n, material);
    float3 planter = float3(-scale.x * 0.72, yF, center.y - 1.27);
    if (LoftBall(o, d, planter + float3(0, 0.58, 0), float3(0.68, 0.89, 0.68), false) < best)
    {
        LoftObject(o, d, planter + float3(0, 0.24, 0), float3(0.34, 0.27, 0.34), 7, best, n, material);
        LoftObject(o, d, planter + float3(0, 0.50, 0), float3(0.068, 0.36, 0.065), 8, best, n, material);
        [loop] for (int leaf = 0; leaf < 9; ++leaf)
        {
            float angle = 2.40 * float(leaf);
            float2 azimuth = float2(cos(angle), sin(angle));
            float rise = 0.081 * float(leaf);
            float offset = 0.26 - 0.14 * rise;
            float3 p = planter + float3(azimuth.x * offset, 0.56 + rise, azimuth.y * offset);
            LoftLeaf(o, d, p, azimuth, 0.12 + 0.85 * rise, best, n, material);
        }
    }

    if (best < min(tDome, 1e7))
    {
        float3 p = o + d * best;
        float footprint = clamp(aa * best, 0.001, 0.2);
        if (material == 0) return LoftFloor(p, d, scale, center, footprint);
        float rim = pow(1.0 - saturate(dot(n, -d)), 3.0);
        float key = saturate(dot(n, normalize(float3(-0.52, 0.72, -0.34))));
        float3 color = float3(0.19, 0.16, 0.22);
        if (material == 2 || material == 3 || material == 4 || material == 9)
        {
            color = material == 4 ? float3(0.46, 0.24, 0.23) : material == 9 ? float3(0.25, 0.31, 0.38) : float3(0.54, 0.43, 0.42);
            float piping = LoftBand(n.y - 0.13, 0.035, 0.028) * (1.0 - 0.6 * rim);
            float seams = material == 3 ? LoftBand(frac(p.x * 6.5) - 0.5, 0.031, footprint * 3.0) * saturate(-n.z) : 0.0;
            float pile = LoftNoise(p.xy * 135.0 + p.z * 70.0) * (1.0 - smoothstep(0.002, 0.012, footprint));
            color *= (0.43 + 0.60 * key + 0.085 * pile) * (1.0 - 0.17 * piping - 0.16 * seams);
        }
        if (material == 1) color = color * (0.55 + 0.56 * key);
        if (material == 5)
        {
            float3 through = refract(d, n, 1.0 / 1.46);
            float3 behind = p + through * ((p.y - yF) / max(-through.y, 0.09));
            float3 transmitted = LoftFloor(behind, d, scale, center, footprint) * float3(0.69, 0.90, 0.97);
            color = lerp(transmitted, LoftSky(reflect(d, n), aa), 0.12 + 0.79 * rim);
            color += float3(0.12, 0.24, 0.28) * rim;
        }
        if (material == 6) color = lerp(float3(0.71, 0.36, 0.25), float3(1.0, 0.82, 0.60), max(key, -n.y * 0.68));
        if (material == 7) color = lerp(float3(0.24, 0.15, 0.17), float3(0.52, 0.34, 0.27), key) + rim * float3(0.24, 0.15, 0.12);
        if (material == 8) color = lerp(float3(0.075, 0.15, 0.15), float3(0.24, 0.37, 0.28), key);
        float3 bounce = lightmap.SampleLevel(samp, float3(saturate(float2((p.x + X) * inv2X, (p.z + gap) * invFloorZ)), (float)ROOM_FACE_FLOOR), 0).rgb;
        return color + bounce * 0.43 + rim * float3(0.12, 0.11, 0.15);
    }

    float3 color = LoftCity(o, d, aa);
    LoftTraffic(o, d, aa, color);
    if (tDome >= 1e7) return color;
    float3 hit = o + d * tDome;
    float3 span = (hit - dome) / domeAxes;
    if (span.y < -0.04) return color;
    n = normalize(span / domeAxes);
    float az = atan2(span.x, -span.z) * (0.5 / PI);
    float rayWidth = clamp(aa * tDome / min(scale.x, scale.y), 0.001, 0.045);
    float rimLine = LoftBand(span.y - 0.025, 0.022, rayWidth);
    float collar = LoftBand(span.y - 0.82, 0.005, rayWidth);
    float rib = LoftBand(frac(az * 11.0 + 0.5) - 0.5, 0.009, rayWidth * 1.75) * (1.0 - smoothstep(0.81, 0.85, span.y));
    float3 reflected = reflect(d, n);
    float fresnel = 0.045 + 0.47 * pow(1.0 - saturate(dot(d, n)), 5.0);
    float3 interior = float3(0.25, 0.22, 0.32);
    float lampRef = LoftBall(hit, reflected, pendant, float3(0.56, 0.11, 0.56), false);
    if (lampRef < 1e7) interior += float3(0.80, 0.46, 0.24) * 0.71;
    if (reflected.y < -0.015)
    {
        float3 p = hit + reflected * ((yF - hit.y) / reflected.y);
        float radius = length((p.xz - center) / scale);
        float rail = LoftBand(radius - 0.951, 0.018, rayWidth * 2.0);
        interior += float3(0.87, 0.39, 0.20) * rail * 0.90;
    }
    float2 screenUV = 0.0;
    bool seesScreen = false;
    if (R > 0.0) seesScreen = RoomScreenH(hit, reflected, 1.0 / reflected, screenUV);
    else if (abs(reflected.z) > 0.0001)
    {
        float t = -hit.z / reflected.z;
        float2 p = hit.xy + reflected.xy * t;
        screenUV = p * float2(1.0 / screenW, -1.0 / screenH) + 0.5;
        seesScreen = t > 0.0 && all(screenUV >= 0.0) && all(screenUV <= 1.0);
    }
    if (seesScreen)
    {
        // A soft, curved reflection of the actual game picture, not a painted highlight.
        float2 blur = float2(0.012, 0.017);
        float2 edge = min(screenUV, 1.0 - screenUV);
        float mask = smoothstep(0.0, 0.035, min(edge.x, edge.y));
        float3 reflectedScreen = 0.5 * Dec(RoomColour(0, screenUV, 0.0, e));
        reflectedScreen += 0.25 * Dec(RoomColour(0, saturate(screenUV + blur), 0.0, e));
        reflectedScreen += 0.25 * Dec(RoomColour(0, saturate(screenUV - blur), 0.0, e));
        interior = lerp(interior, reflectedScreen + 0.10, mask * 0.78);
        fresnel = max(fresnel, 0.11 * mask);
    }
    float sheen = pow(saturate(dot(n, normalize(float3(-0.56, 0.61, -0.49)))), 24.0);
    float3 coating = lerp(float3(0.98, 0.99, 1.0), float3(0.90, 0.98, 1.03), saturate(fresnel * 2.0));
    color = lerp(color * coating, interior, fresnel);
    color += float3(0.16, 0.13, 0.17) * sheen;
    float structure = saturate(rimLine + collar + rib);
    float3 metal = lerp(float3(0.23, 0.19, 0.26), float3(0.70, 0.54, 0.57), sheen + 0.28 * saturate(n.y));
    return lerp(color, metal, structure * 0.84) + float3(0.46, 0.21, 0.16) * rimLine * 0.30;
}
)HLSL";

static constexpr char kFutureLoftComposeHlsl[] = R"HLSL(
    // Keep the original screen and flat-layer silhouette. Shade the architecture
    // once per pixel, even along the antialiased edge of the game picture.
    float2 screenSum = 0.0;
    int pictureSamples = 0, roomSamples = 0;
    [unroll] for (int k = 0; k < 4; ++k)
    {
        if (kind[k] == 0) { screenSum += uv[k]; ++pictureSamples; }
        else if (kind[k] != ROOM_KIND_FOOTPRINT) ++roomSamples;
    }
    if (pictureSamples != 0)
        col = RoomColour(0, screenSum / float(pictureSamples), 0.0, e) * (0.25 * float(pictureSamples));
    if (roomSamples != 0)
    {
        float3 o, d;
        Ray(e, (float)id.x + 0.5, (float)id.y + 0.5, o, d);
        float aa = max(length(Dx), length(Dy)) / length(d);
        float3 loft = Enc(saturate(FutureLoft(o, normalize(d), aa, e)));
        if ((flags & ROOM_FLAG_DITHER) != 0)
        {
            uint off = e != 0 ? 4 : 0;
            loft += (((float)BAYER[((id.x + off) & 7) + ((id.y + off) & 7) * 8] + 0.5) / 64.0 - 0.5) / 255.0;
        }
        col += loft * (0.25 * float(roomSamples));
    }
)HLSL";

static constexpr char kFutureLoftOverlaysHlsl[] = R"HLSL(
    if ((lifeFlags & 190) != 0 || vrexPanelCount > 0)
    {
        float3 o, d;
        Ray(e, (float)id.x + 0.5, (float)id.y + 0.5, o, d);
        float companionDepth = 0.0;
        if ((lifeFlags & 190) != 0)
            col = LifeCompose(col, kind[0], uv[0], guv[0], e, o, d, Dx, Dy, companionDepth);
        if (vrexPanelCount > 0)
            col = ComposePanels(col, o, normalize(d), Dx / length(d), Dy / length(d), companionDepth);
    }
)HLSL";
