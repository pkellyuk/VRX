#pragma once

// The dungeon cinema (XHALLS.md): the halls' rows (room_luxury.h) in a Gothic hall of rough
// stone. Ribbed pointed vaults on clustered columns, leaded lancets with the moon behind them,
// gargoyles on piers, a dragon carved over the screen, candle hoops on chains, braziers, a long
// Persian runner. Included at the end of room_luxury.h, after room_moon.h.

namespace lux
{
// ------------------------------------------------------------------- the vault's shape
inline float Springing(const Hall& h) { return h.cornice - 0.20f; }
// A pointed arch over -1..1, a little stilted: 1 at the middle, 0 at the ends.
inline float Pointed(float t)
{
    const float q = 1.75f, R = 0.5f * (1 + q * q), x = Min(std::fabs(t), 1.0f) + R - 1;
    return std::sqrt(Max(R * R - x * x, 0.0f)) / q;
}
inline float BarrelAt(const Hall& h, float x) { return Mix(Springing(h), h.apex, Pointed(x / h.hw)); }
inline float CrossAt(const Hall& h, float z) { const float q = (z - h.zF) / h.bay, c = q - std::floor(Min(Max(q, 0.0f), (float)h.bays - 1e-3f)) - 0.5f; return Mix(Springing(h), h.apex, Pointed(2 * c)); }
inline float VaultAt(const Hall& h, float x, float z) { return Max(BarrelAt(h, x), CrossAt(h, z)); }

// ------------------------------------------------------------------- the windows
struct Lancet
{
    float r, y0, spring, rise, R;       // R: its arcs' radius
    float Top(float s, float m = 0) const { const float x = std::fabs(s) + R - r; return spring + std::sqrt(Max((R + m) * (R + m) - x * x, 0.0f)); }
    std::vector<P2> Path(int cuts = 12) const { return GothicPath(r, y0, spring, rise, true, cuts); }
};
inline Lancet LancetOf(float r, float y0, float spring, float rise) { return { r, y0, spring, rise, (r * r + rise * rise) / (2 * r) }; }
inline Lancet WindowOf(const Hall& h)
{
    const float r = Min(0.50f, 0.5f * h.bay - 0.52f), rise = r * 1.95f, top = Min(h.apex - 0.62f, Springing(h) + 1.75f), sill = Max(h.t0 + 2 * h.riser + 1.02f, -0.45f);
    return LancetOf(r, Min(sill, top - rise - 0.7f), top - rise, rise);
}
inline V3 Moonbeam() { return Norm(V3(1.0f, -0.80f, 0.30f)); }
inline float BayMiddle(const Hall& h, int k) { return h.zF + ((float)k + 0.5f) * h.bay; }

// ------------------------------------------------------------------- where things stand
inline float StageHalf(const Hall& h) { return h.open + 0.30f; }
struct Hoop { V3 c; float r; int candles; };
inline std::vector<Hoop> Hoops(const Hall& h)
{
    const float R = 0.55f, r = 0.33f, z = Mix(h.zF, h.zB, 0.46f), zf = h.zF + 1.15f, x = Min(StageHalf(h) + 0.22f + r, h.hw - 1.05f);
    std::vector<Hoop> v{ { V3(0, Min(Max(SightLine(h, z) + 0.30f, h.apex - 1.25f), h.apex - 0.85f), z), R, 10 } };
    for (int e = -1; e <= 1; e += 2) v.push_back({ V3((float)e * x, Min(Max(h.top + 0.05f, 1.2f), BarrelAt(h, x) - 0.95f), zf), r, 7 });
    const float zr = Mix(h.zF, h.zB, 0.86f);
    v.push_back({ V3(0, Min(Max(SightLine(h, zr) + 0.42f, h.apex - 1.1f), h.apex - 0.8f), zr), 0.40f, 8 });
    return v;
}
inline V3 BrazierAt(const Hall& h, int side) { return V3((float)side * Min(StageHalf(h) + 0.30f, h.hw - 1.0f), h.floor, h.zF + 0.98f); }
struct Pier { V3 foot; float half, tall; V3 face; };
inline std::vector<Pier> Piers(const Hall& h)
{
    std::vector<Pier> v;
    for (int e = -1; e <= 1; e += 2)
    {
        const float sd = (float)e, z = h.zF + 1.62f, x = sd * (h.hw - 0.36f);
        v.push_back({ V3(x, h.floor, z), 0.27f, Min(1.75f, h.top + 0.05f - h.floor), V3(-sd, 0, 0.45f) });
        const float zr = h.zF + (float)(h.bays - 1) * h.bay, y = h.FloorAt(x, zr - 0.35f);
        v.push_back({ V3(sd * (h.hw - 0.42f), y, zr), 0.36f, Min(1.30f, Springing(h) - 1.32f - y), V3(-sd, 0, e < 0 ? -0.35f : 0.20f) });
    }
    return v;
}
struct WallLamp { V3 p; int side; };
inline std::vector<WallLamp> WallLamps(const Hall& h)
{
    std::vector<WallLamp> v;
    for (int e = -1; e <= 1; e += 2) for (int k = 1; k < h.bays; k++)
    {
        const float z = h.zF + (float)k * h.bay - 0.52f, x = (float)e * (h.hw - 0.27f);
        v.push_back({ V3(x, h.FloorAt(x, z) + 1.42f, z), e });
    }
    return v;
}
inline V3 CandleTable(const Hall& h, int side, int k) { const float z = BayMiddle(h, k) + 0.10f, x = (float)side * (h.hw - 0.30f); return V3(x, h.FloorAt(x - (float)side * 0.2f, z - 0.36f), z); }

inline void DungeonLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear(); h.spots.clear(); h.flames.clear();
    for (const Hoop& q : Hoops(h)) h.lamps.push_back({ q.c + V3(0, 0.20f, 0), q.r > 0.5f ? 0.40f : 0.22f });
    for (int e = -1; e <= 1; e += 2)
    {
        const V3 p = BrazierAt(h, e);
        h.flames.push_back({ p + V3(0, 1.17f, 0), 0.44f, 0.72f });
        h.lamps.push_back({ p + V3(0, 1.48f, 0), 0.72f });
    }
    for (const WallLamp& q : WallLamps(h)) if (h.lamps.size() < 12) h.lamps.push_back({ q.p + V3((float)-q.side * 0.06f, 0.14f, 0), 0.26f });
    for (int e = -1; e <= 1; e += 2) for (int r = 0; r < kRows; r += 2) h.lamps.push_back({ CrateAt(h, r, e) + V3(0, 0.78f, 0), 0.085f });
}

// ------------------------------------------------------------------- the beasts
// A winged beast crouched on (0, 0, 0), facing +z, its jaws open.
inline Blob Beast(float cell)
{
    return Net(V3(-0.90f, -0.05f, -0.82f), V3(0.90f, 1.48f, 0.86f), cell, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z);
        // Haunches, a lean ribbed body, a deep chest, a neck.
        float d = Egg(p, V3(0.07f, 0.30f, -0.34f), V3(0.200f, 0.210f, 0.220f));
        d = Join(d, Limb(p, V3(0, 0.36f, -0.30f), V3(0, 0.56f, 0.10f), 0.165f, 0.195f), 0.12f);
        d = Join(d, Egg(p, V3(0.06f, 0.55f, 0.17f), V3(0.150f, 0.185f, 0.150f)), 0.06f);
        d += 0.010f * std::sin(52.0f * (p.z + 0.25f * p.y)) * Smooth(0.10f, 0.16f, p.x) * Smooth(-0.22f, -0.12f, p.z) * Smooth(0.14f, 0.06f, p.z) * Smooth(0.72f, 0.62f, p.y);
        d = Join(d, Limb(p, V3(0, 0.66f, 0.16f), V3(0, 0.88f, 0.36f), 0.150f, 0.105f), 0.09f);
        // Forelegs, straight down to spread claws.
        d = Join(d, Egg(p, V3(0.175f, 0.56f, 0.15f), V3(0.085f, 0.135f, 0.105f)), 0.05f);
        d = Join(d, Limb(p, V3(0.195f, 0.50f, 0.16f), V3(0.215f, 0.27f, 0.21f), 0.072f, 0.052f), 0.04f);
        d = Join(d, Limb(p, V3(0.215f, 0.27f, 0.21f), V3(0.205f, 0.06f, 0.27f), 0.054f, 0.047f), 0.02f);
        for (int k = 0; k < 4; k++)
        {
            const float x = 0.145f + 0.042f * (float)k, z = 0.385f - 0.012f * (float)((k - 1) * (k - 2));
            d = Join(d, Limb(p, V3(0.205f, 0.050f, 0.28f), V3(x, 0.036f, z), 0.034f, 0.026f), 0.015f);
            d = Join(d, Limb(p, V3(x, 0.038f, z), V3(x, 0.004f, z + 0.060f), 0.018f, 0.004f), 0.008f);
        }
        // Hind legs, folded.
        d = Join(d, Limb(p, V3(0.17f, 0.30f, -0.32f), V3(0.285f, 0.36f, 0.00f), 0.150f, 0.090f), 0.06f);
        d = Join(d, Limb(p, V3(0.285f, 0.36f, 0.00f), V3(0.285f, 0.09f, -0.17f), 0.080f, 0.044f), 0.03f);
        d = Join(d, Limb(p, V3(0.285f, 0.055f, -0.17f), V3(0.300f, 0.040f, 0.02f), 0.050f, 0.040f), 0.03f);
        for (int k = 0; k < 3; k++) d = Join(d, Limb(p, V3(0.300f, 0.038f, 0.01f), V3(0.255f + 0.046f * (float)k, 0.008f, 0.130f), 0.028f, 0.005f), 0.015f);
        // The tail, round to the front.
        d = Join(d, Limb(q, V3(0, 0.16f, -0.52f), V3(0.24f, 0.05f, -0.62f), 0.060f, 0.046f), 0.05f);
        d = Join(d, Limb(q, V3(0.24f, 0.05f, -0.62f), V3(0.46f, 0.045f, -0.40f), 0.046f, 0.032f), 0.03f);
        d = Join(d, Limb(q, V3(0.46f, 0.045f, -0.40f), V3(0.50f, 0.05f, -0.14f), 0.032f, 0.008f), 0.02f);
        // The head: skull, brow, muzzle and a dropped jaw.
        float head = Egg(p, V3(0, 0.985f, 0.43f), V3(0.128f, 0.112f, 0.150f));
        head = Join(head, Limb(p, V3(0, 0.970f, 0.53f), V3(0, 0.945f, 0.68f), 0.082f, 0.058f), 0.04f);
        head = Join(head, Egg(p, V3(0.036f, 0.968f, 0.725f), V3(0.030f, 0.024f, 0.026f)), 0.015f);
        for (int k = 0; k < 3; k++) head = Join(head, Limb(p, V3(0, 1.012f - 0.004f * (float)k, 0.60f + 0.034f * (float)k), V3(0.060f, 0.975f, 0.585f + 0.034f * (float)k), 0.010f, 0.007f), 0.010f);
        head = Join(head, Limb(p, V3(0.022f, 1.040f, 0.590f), V3(0.120f, 1.085f, 0.470f), 0.028f, 0.030f), 0.020f);
        head = Carve(head, Egg(p, V3(0.072f, 1.012f, 0.572f), V3(0.034f, 0.021f, 0.036f)), 0.012f);
        head = Join(head, Egg(p, V3(0.066f, 1.012f, 0.560f), V3(0.019f, 0.017f, 0.022f)), 0.004f);
        head = Carve(head, Limb(p, V3(0, 0.868f, 0.52f), V3(0, 0.862f, 0.76f), 0.046f, 0.062f), 0.012f);
        float jaw = Limb(p, V3(0.074f, 0.875f, 0.42f), V3(0.020f, 0.765f, 0.655f), 0.040f, 0.028f);
        jaw = Join(jaw, Limb(p, V3(0, 0.840f, 0.45f), V3(0, 0.765f, 0.640f), 0.046f, 0.024f), 0.02f);
        head = Join(head, jaw, 0.022f);
        head = Join(head, Limb(p, V3(0, 0.852f, 0.50f), V3(0, 0.842f, 0.680f), 0.026f, 0.014f), 0.010f);
        for (int k = 0; k < 5; k++)
        {
            const float z = 0.565f + 0.034f * (float)k, x = 0.064f - 0.006f * (float)k, l = k == 4 ? 0.075f : k == 0 ? 0.045f : 0.030f;
            head = Min(head, Limb(p, V3(x, 0.922f, z), V3(x * 0.95f, 0.922f - l, z + 0.006f), 0.0125f, 0.002f));
            head = Min(head, Limb(p, V3(0.066f - 0.009f * (float)k, 0.835f - 0.013f * (float)k, 0.500f + 0.035f * (float)k), V3(0.064f - 0.009f * (float)k, 0.835f - 0.013f * (float)k + (k == 4 ? 0.060f : 0.028f), 0.506f + 0.035f * (float)k), 0.0110f, 0.002f));
        }
        // Ears swept back, a crest of locks behind the jaw.
        head = Join(head, Limb(p, V3(0.095f, 1.060f, 0.40f), V3(0.235f, 1.210f, 0.18f), 0.046f, 0.006f), 0.025f);
        head = Join(head, Sheet(p, V3(0.095f, 1.045f, 0.41f), V3(0.120f, 1.005f, 0.31f), V3(0.235f, 1.210f, 0.18f)) - 0.012f, 0.02f);
        for (int k = 0; k < 5; k++) { const float t = (float)k / 4; head = Join(head, Limb(p, V3(0.105f, Mix(1.00f, 0.80f, t), Mix(0.33f, 0.37f, t)), V3(Mix(0.205f, 0.170f, t), Mix(1.02f, 0.70f, t), Mix(0.10f, 0.22f, t)), 0.034f, 0.005f), 0.020f); }
        for (int k = 0; k < 6; k++) { const float t = (float)k / 5; head = Join(head, Limb(p, Mix(V3(0, 1.075f, 0.42f), V3(0, 0.62f, -0.12f), t), Mix(V3(0, 1.180f, 0.27f), V3(0, 0.70f, -0.26f), t), 0.030f, 0.005f), 0.020f); }
        d = Join(d, head, 0.035f);
        // Wings: up from the shoulder to a clawed wrist, then four fingers down and back.
        const V3 root(0.115f, 0.70f, 0.00f), elbow(0.300f, 0.96f, -0.13f), wrist(0.470f, 1.370f, -0.10f);
        const V3 tip[4] = { V3(0.800f, 0.780f, -0.460f), V3(0.670f, 0.470f, -0.610f), V3(0.500f, 0.300f, -0.660f), V3(0.310f, 0.260f, -0.580f) }, bow[4] = { V3(0.735f, 1.235f, -0.270f), V3(0.620f, 1.020f, -0.450f), V3(0.500f, 0.850f, -0.510f), V3(0.360f, 0.730f, -0.450f) };
        float wing = Join(Limb(p, root, elbow, 0.062f, 0.046f), Limb(p, elbow, wrist, 0.046f, 0.032f), 0.03f);
        for (int k = 0; k < 4; k++) wing = Join(wing, Join(Limb(p, wrist, bow[k], 0.028f, 0.020f), Limb(p, bow[k], tip[k], 0.020f, 0.007f), 0.01f), 0.018f);
        float skin = 9;
        for (int k = 0; k < 4; k++)
        {
            const V3 b1 = k < 3 ? bow[k + 1] : elbow, t1 = k < 3 ? tip[k + 1] : V3(0.150f, 0.480f, -0.300f), dip = Mix(Mix(tip[k], t1, 0.5f), Mix(bow[k], b1, 0.5f), 0.30f);
            skin = Min(skin, Min(Sheet(p, wrist, bow[k], b1), Min(Sheet(p, bow[k], b1, dip), Min(Sheet(p, bow[k], tip[k], dip), Sheet(p, b1, dip, t1)))));
        }
        skin = Min(skin, Sheet(p, root, elbow, V3(0.150f, 0.480f, -0.300f)));
        wing = Join(wing, skin - 0.0125f, 0.022f);
        wing = Join(wing, Limb(p, wrist, wrist + V3(-0.030f, 0.085f, 0.075f), 0.028f, 0.003f), 0.012f);
        d = Join(d, wing, 0.03f);
        return d + 0.008f * (Fbm3(q * 12.0f, 3, 3001) - 0.5f);
    });
}
// The dragon over the screen, carved half out of the wall behind z = 0; about 2 wide.
inline Blob DragonRelief(float cell)
{
    struct Knot { V3 p; float r; };
    auto smooth = [](std::vector<Knot> k)
    {
        // Through the knots, evenly bent.
        std::vector<Knot> out; const int n = (int)k.size();
        for (int i = 0; i + 1 < n; i++) for (int s = 0; s < 4; s++)
        {
            const Knot a = k[std::max(i - 1, 0)], b = k[i], c = k[i + 1], d = k[std::min(i + 2, n - 1)]; const float t = 0.25f * (float)s, t2 = t * t, t3 = t2 * t;
            auto cr = [&](float A, float B, float C, float D) { return 0.5f * (2 * B + (C - A) * t + (2 * A - 5 * B + 4 * C - D) * t2 + (3 * B - A - 3 * C + D) * t3); };
            out.push_back({ V3(cr(a.p.x, b.p.x, c.p.x, d.p.x), cr(a.p.y, b.p.y, c.p.y, d.p.y), cr(a.p.z, b.p.z, c.p.z, d.p.z)), Max(cr(a.r, b.r, c.r, d.r), 0.004f) });
        }
        out.push_back(k.back()); return out;
    };
    const std::vector<Knot> body = smooth({ { V3(0.20f, -0.78f, 0.03f), 0.006f }, { V3(0.16f, -0.60f, 0.06f), 0.034f }, { V3(0.25f, -0.38f, 0.10f), 0.062f }, { V3(0.27f, -0.18f, 0.13f), 0.084f }, { V3(0.13f, -0.02f, 0.15f), 0.100f },
                                 { V3(-0.08f, 0.02f, 0.13f), 0.104f }, { V3(-0.33f, -0.08f, 0.10f), 0.098f }, { V3(-0.58f, -0.10f, 0.09f), 0.088f }, { V3(-0.76f, 0.05f, 0.09f), 0.078f }, { V3(-0.74f, 0.25f, 0.09f), 0.066f }, { V3(-0.56f, 0.34f, 0.08f), 0.052f }, { V3(-0.44f, 0.25f, 0.07f), 0.036f }, { V3(-0.47f, 0.15f, 0.06f), 0.012f } });
    const std::vector<Knot> neck = smooth({ { V3(-0.02f, 0.02f, 0.12f), 0.100f }, { V3(0.12f, 0.20f, 0.15f), 0.098f }, { V3(0.14f, 0.40f, 0.18f), 0.090f }, { V3(0.03f, 0.53f, 0.21f), 0.082f }, { V3(-0.08f, 0.50f, 0.25f), 0.080f } });
    const std::vector<Knot> coil = smooth({ { V3(0.30f, -0.12f, 0.08f), 0.050f }, { V3(0.50f, -0.22f, 0.08f), 0.050f }, { V3(0.72f, -0.14f, 0.08f), 0.046f }, { V3(0.80f, 0.06f, 0.08f), 0.040f }, { V3(0.68f, 0.21f, 0.08f), 0.034f }, { V3(0.52f, 0.17f, 0.08f), 0.024f }, { V3(0.50f, 0.06f, 0.07f), 0.006f } });
    return Net(V3(-0.98f, -0.86f, -0.06f), V3(1.02f, 1.10f, 0.42f), cell, [&](const V3& p)
    {
        auto run = [&](const std::vector<Knot>& k, float ridge)
        {
            float d = 9, along = 0; const int n = (int)k.size();
            for (int i = 0; i + 1 < n; i++)
            {
                const V3 a = k[i].p, b = k[i + 1].p, e = b - a; const float t = Sat(Dot(p - a, e) / Dot(e, e)), l = Len(e), r = Mix(k[i].r, k[i + 1].r, t);
                const V3 o = p - (a + e * t); const float own = Len(o) - r;
                // Rings of scales, and a crest along the back.
                const float s = along + t * l, round_ = std::atan2(o.z, Dot(o, Norm(V3(-e.y, e.x, 0)))), row = s * 26.0f, q = Frac(row) - 0.5f, c = std::cos(7.0f * round_ + kPi * (float)((int)std::floor(row) & 1));
                d = Min(d, own + ridge * r * (0.10f * q * q * 4 + 0.05f * c) - 0.16f * r * std::exp(-12.0f * (round_ - 1.9f) * (round_ - 1.9f)) * (1 - 2 * std::fabs(q))); along += l;
            }
            return d;
        };
        float d = Join(run(body, 1), run(neck, 1), 0.05f);
        d = Join(d, run(coil, 1), 0.03f);
        // The head, hanging down to the left from the neck: long muzzle, brow, open jaw.
        const V3 crown(-0.10f, 0.47f, 0.27f), nose(-0.34f, 0.17f, 0.31f);
        float head = Egg(p, crown, V3(0.120f, 0.105f, 0.095f));
        head = Join(head, Limb(p, crown, Mix(crown, nose, 0.55f), 0.092f, 0.060f), 0.04f);
        head = Join(head, Limb(p, Mix(crown, nose, 0.5f), nose, 0.062f, 0.034f), 0.02f);
        head = Join(head, Limb(p, V3(-0.05f, 0.40f, 0.26f), V3(-0.205f, 0.125f, 0.28f), 0.050f, 0.018f), 0.012f);
        head = Join(head, Limb(p, V3(-0.20f, 0.44f, 0.35f), V3(-0.06f, 0.54f, 0.33f), 0.024f, 0.030f), 0.015f);
        head = Carve(head, Egg(p, V3(-0.165f, 0.395f, 0.360f), V3(0.034f, 0.024f, 0.026f)), 0.010f);
        for (int k = 0; k < 4; k++) head = Min(head, Limb(p, Mix(V3(-0.19f, 0.33f, 0.30f), V3(-0.30f, 0.17f, 0.30f), (float)k / 3), Mix(V3(-0.17f, 0.29f, 0.30f), V3(-0.27f, 0.135f, 0.30f), (float)k / 3), 0.0115f, 0.002f));
        // Horns and a mane of spines, swept up and back to the right.
        struct Horn { V3 a, m, e; float r; };
        static const Horn horns[] = { { V3(-0.03f, 0.55f, 0.29f), V3(0.16f, 0.74f, 0.26f), V3(0.50f, 0.86f, 0.16f), 0.046f }, { V3(0.00f, 0.50f, 0.29f), V3(0.24f, 0.60f, 0.26f), V3(0.60f, 0.62f, 0.15f), 0.040f }, { V3(0.02f, 0.44f, 0.27f), V3(0.26f, 0.46f, 0.23f), V3(0.52f, 0.40f, 0.14f), 0.034f },
                                      { V3(0.04f, 0.36f, 0.24f), V3(0.24f, 0.32f, 0.20f), V3(0.42f, 0.24f, 0.12f), 0.030f }, { V3(-0.07f, 0.58f, 0.27f), V3(0.02f, 0.78f, 0.24f), V3(0.22f, 1.00f, 0.13f), 0.040f }, { V3(-0.13f, 0.57f, 0.25f), V3(-0.13f, 0.74f, 0.21f), V3(-0.02f, 0.93f, 0.12f), 0.030f } };
        for (const Horn& k : horns) head = Join(head, Join(Limb(p, k.a, k.m, k.r, 0.72f * k.r), Limb(p, k.m, k.e, 0.72f * k.r, 0.004f), 0.02f), 0.018f);
        d = Join(d, head, 0.025f);
        // One wing, raised behind it to the left.
        const V3 root(-0.12f, 0.10f, 0.08f), wrist(-0.36f, 0.80f, 0.09f), tip[3] = { V3(-0.86f, 0.52f, 0.04f), V3(-0.72f, 0.42f, 0.04f), V3(-0.40f, 0.36f, 0.05f) };
        float wing = Limb(p, root, wrist, 0.044f, 0.030f);
        for (const V3& t : tip) wing = Join(wing, Limb(p, wrist, t, 0.024f, 0.007f), 0.02f);
        wing = Join(wing, Min(Sheet(p, wrist, tip[0], Mix(tip[1], wrist, 0.12f)), Min(Sheet(p, wrist, tip[1], tip[2]), Sheet(p, wrist, tip[2], root))) - 0.013f, 0.02f);
        wing = Join(wing, Limb(p, wrist, V3(-0.34f, 0.98f, 0.08f), 0.028f, 0.004f), 0.015f);
        d = Join(d, wing, 0.02f);
        // A clawed arm, down along the lintel.
        d = Join(d, Limb(p, V3(-0.10f, -0.02f, 0.16f), V3(-0.26f, -0.26f, 0.19f), 0.052f, 0.034f), 0.03f);
        for (int k = 0; k < 3; k++) d = Join(d, Limb(p, V3(-0.26f, -0.26f, 0.19f), V3(-0.38f + 0.07f * (float)k, -0.39f, 0.15f + 0.02f * (float)k), 0.022f, 0.004f), 0.010f);
        return d + 0.006f * (Fbm3(p * 15.0f, 2, 3003) - 0.5f);
    });
}

// ------------------------------------------------------------------- iron, wax and glass
// A six-sided lantern with a pointed roof standing on `at`, about 0.46 k high.
inline void HexLantern(Builder& b, const V3& at, float k)
{
    auto part = [&](uint8_t mat, std::vector<P2> p, int sides) { for (P2& q : p) { q.a *= k; q.b *= k; } b.mat = mat; b.NewPiece(); b.Lathe(at, p, sides); };
    part(Iron, { { 0.002f, 0.030f }, { 0.070f, 0.028f }, { 0.080f, 0.020f }, { 0.080f, 0.010f }, { 0.066f, 0.0f } }, 6);
    part(Iron, { { 0.004f, 0.460f }, { 0.010f, 0.440f }, { 0.006f, 0.422f }, { 0.016f, 0.408f }, { 0.012f, 0.392f }, { 0.034f, 0.350f }, { 0.062f, 0.300f }, { 0.088f, 0.268f }, { 0.088f, 0.256f }, { 0.060f, 0.252f } }, 6);
    const float r0 = 0.060f * k, r1 = 0.072f * k, y0 = 0.028f * k, y1 = 0.258f * k;
    for (int q = 0; q < 6; q++)
    {
        const float a = kPi * (float)q / 3, e = kPi * (float)(q + 1) / 3;
        const V3 A0 = at + V3(r0 * std::cos(a), y0, r0 * std::sin(a)), A1 = at + V3(r1 * std::cos(a), y1, r1 * std::sin(a)), B0 = at + V3(r0 * std::cos(e), y0, r0 * std::sin(e)), B1 = at + V3(r1 * std::cos(e), y1, r1 * std::sin(e));
        b.mat = Iron; b.NewPiece(); Spike(b, A0, A1, 0.0062f * k, 0.0062f * k, 6);
        Spike(b, A1 + V3(0, 0.004f, 0), A1 + V3(0, 0.050f * k, 0) + (A1 - at - V3(0, y1, 0)) * 0.30f, 0.0062f * k, 0.001f, 5);
        b.mat = Lantern; b.NewPiece();
        const V3 out = Norm(V3(std::cos(0.5f * (a + e)), 0, std::sin(0.5f * (a + e)))), mid = at + V3(0, 0.5f * y0, 0);
        b.Surface(1, 4, [&](float u, float v) { return Mix(Mix(A0, B0, u), Mix(A1, B1, u), v) - out * 0.004f * k; }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return V3(p.x - mid.x, 0, p.z - mid.z); });
    }
}
inline void WaxCandle(Builder& b, const V3& at, float r, float tall)
{
    b.mat = Candle; b.NewPiece();
    b.Lathe(at, { { 0.10f * r, tall - 0.006f }, { 0.70f * r, tall - 0.008f }, { 0.95f * r, tall }, { r, tall - 0.008f }, { 1.03f * r, 0.62f * tall }, { 1.0f * r, 0.3f * tall }, { 1.12f * r, 0.0f } }, 12);
    // Wax that ran.
    for (int k = 0; k < 3; k++) { const float a = 6.28f * Hash01(k, (uint32_t)(at.x * 977 + 5000), (uint32_t)(at.z * 991 + 5000)), l = tall * (0.3f + 0.5f * Hash01(k, 7)); const V3 o(std::cos(a) * r, 0, std::sin(a) * r); Spike(b, at + o + V3(0, tall - 0.006f, 0), at + o * 1.04f + V3(0, tall - l, 0), 0.18f * r, 0.26f * r, 5); }
    b.mat = Bulb; b.NewPiece(); b.Lathe(at + V3(0, tall, 0), { { 0.0f, 0.084f }, { 0.0045f, 0.064f }, { 0.0098f, 0.038f }, { 0.0088f, 0.020f }, { 0.001f, 0.004f } }, 8);
}
inline void BuildHoop(Builder& b, const Hall& h, const Hoop& q)
{
    const float R = q.r, k = R / 0.55f, H = 0.075f * k + 0.012f;
    // Two rims with a band between them, bosses, and an inner ring on spokes.
    b.mat = Iron; b.NewPiece();
    b.Lathe(q.c, { { R - 0.030f, H }, { R + 0.022f, H }, { R + 0.026f, H - 0.018f }, { R, H - 0.026f }, { R, -H + 0.026f }, { R + 0.026f, -H + 0.018f }, { R + 0.022f, -H }, { R - 0.030f, -H } }, 64);
    b.Lathe(q.c, { { R - 0.030f, -H }, { R - 0.020f, 0.0f }, { R - 0.030f, H } }, 64);
    for (int i = 0; i < 2 * q.candles; i++) { const float a = kPi * ((float)i + 0.5f) / q.candles; const V3 o(std::cos(a), 0, std::sin(a)); Stud(b, q.c + o * R, o, 0.018f * (0.6f + 0.4f * k)); }
    const V3 hub = q.c + V3(0, -0.04f, 0);
    b.mat = Iron; b.NewPiece();
    b.Lathe(hub, { { 0.010f, 0.17f * k }, { 0.026f, 0.13f * k }, { 0.018f, 0.10f * k }, { 0.050f * k + 0.01f, 0.05f * k }, { 0.085f * k, 0.0f }, { 0.075f * k, -0.055f * k }, { 0.030f, -0.13f * k }, { 0.040f * k + 0.01f, -0.17f * k }, { 0.020f, -0.215f * k }, { 0.026f, -0.24f * k }, { 0.001f, -0.32f * k } }, 18);
    for (int i = 0; i < 6; i++)
    {
        const float a = kPi * (float)i / 3 + 0.2f; const V3 o(std::cos(a), 0, std::sin(a));
        std::vector<V3> arm;
        for (int s = 0; s <= 10; s++) { const float t = (float)s / 10; arm.push_back(hub + o * Mix(0.06f * k, R - 0.01f, t) + V3(0, -0.085f * k * std::sin(kPi * t) + 0.03f * t, 0)); }
        b.mat = Iron; b.NewPiece(); b.Tube(arm, false, 0.0115f, 7);
        // Drops under the rim.
        Spike(b, q.c + o * R + V3(0, -H, 0), q.c + o * R + V3(0, -H - 0.09f * k, 0), 0.020f, 0.002f, 8, 2);
    }
    for (int i = 0; i < q.candles; i++)
    {
        const float a = 2 * kPi * (float)i / q.candles; const V3 p = q.c + V3(std::cos(a), 0, std::sin(a)) * R + V3(0, H, 0);
        b.mat = Iron; b.NewPiece(); b.Lathe(p, { { 0.020f, 0.020f }, { 0.044f, 0.030f }, { 0.046f, 0.022f }, { 0.022f, 0.004f }, { 0.018f, -0.01f } }, 14);
        WaxCandle(b, p + V3(0, 0.018f, 0), 0.0235f, 0.105f + 0.065f * Hash01(i, (uint32_t)(R * 1000), 3011));
    }
    // Chains to a ring, one up to the vault.
    const V3 eye = q.c + V3(0, Min(1.15f * R + 0.10f, 0.62f * (VaultAt(h, q.c.x, q.c.z) - q.c.y)), 0);
    for (int i = 0; i < 4; i++) { const float a = 0.5f * kPi * (float)i + 0.45f; Chain(b, q.c + V3(std::cos(a) * R, H, std::sin(a) * R), eye, 0.02f); }
    b.mat = Iron; b.NewPiece(); b.Lathe(eye, { { 0.010f, 0.05f }, { 0.040f, 0.02f }, { 0.040f, -0.02f }, { 0.012f, -0.05f } }, 14);
    Chain(b, eye + V3(0, 0.03f, 0), V3(q.c.x, VaultAt(h, q.c.x, q.c.z) + 0.02f, q.c.z), 0);
}
inline void Goblet(Builder& b, const V3& at)
{
    b.mat = Chrome; b.NewPiece();
    b.Lathe(at, { { 0.038f, 0.170f }, { 0.043f, 0.150f }, { 0.045f, 0.120f }, { 0.040f, 0.098f }, { 0.022f, 0.082f }, { 0.009f, 0.074f }, { 0.014f, 0.064f }, { 0.009f, 0.054f }, { 0.008f, 0.024f }, { 0.018f, 0.012f }, { 0.040f, 0.005f }, { 0.042f, 0.0f } }, 28);
    b.Lathe(at, { { 0.002f, 0.092f }, { 0.036f, 0.105f }, { 0.041f, 0.130f }, { 0.038f, 0.170f } }, 28);
}
// The tables at the rows' ends: a timber frame with lit lattices in it.
inline void LatticeTable(Builder& b, const V3& foot, float half, float tall, float turn)
{
    const float ca = std::cos(turn), sa = std::sin(turn);
    auto put = [&](const V3& p) { return foot + V3(p.x * ca + p.z * sa, p.y, -p.x * sa + p.z * ca); };
    auto dir = [&](const V3& p) { return V3(p.x * ca + p.z * sa, p.y, -p.x * sa + p.z * ca); };
    const float w = 0.052f, e0 = half - 0.5f * w;
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) Beam(b, put(V3((float)s * e0, 0, (float)t * e0)), put(V3((float)s * e0, tall - 0.03f, (float)t * e0)), w, w, dir(V3(1, 0, 0)));
    for (int k = 0; k < 4; k++)
    {
        const float a = 0.5f * kPi * (float)k; const V3 n(std::sin(a), 0, std::cos(a)), s(std::cos(a), 0, -std::sin(a));
        for (float y : { 0.045f, tall - 0.075f, tall - 0.155f }) Beam(b, put(s * -half + n * e0 + V3(0, y, 0)), put(s * half + n * e0 + V3(0, y, 0)), y < 0.1f ? 0.075f : 0.040f, 0.036f, dir(n));
        b.mat = Lantern; b.NewPiece(); b.seed = 200;
        const float g = half - w, y0 = 0.080f, y1 = tall - 0.172f;
        b.Surface(4, 6, [&](float u, float v) { return put(s * ((2 * u - 1) * g) + n * (e0 - 0.006f) + V3(0, Mix(y0, y1, v), 0)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return dir(n); });
        // The lattice itself, in iron-dark wood.
        const float cx[5] = { -1, 0, 1, 0, -1 }, cy[5] = { 0.5f, 1, 0.5f, 0, 0.5f };
        for (int q = 0; q < 4; q++) for (int t = 0; t < 2; t++)
        {
            const float m = t ? 0.52f : 1.0f; auto at = [&](int i) { return put(s * (cx[i] * m * g) + n * (e0 + 0.004f) + V3(0, Mix(y0, y1, 0.5f + (cy[i] - 0.5f) * m), 0)); };
            Beam(b, at(q), at(q + 1), 0.0125f, 0.012f, dir(n));
        }
        Beam(b, put(s * -g + n * (e0 + 0.003f) + V3(0, y0, 0)), put(s * g + n * (e0 + 0.003f) + V3(0, y1, 0)), 0.0125f, 0.012f, dir(n)); Beam(b, put(s * g + n * (e0 + 0.003f) + V3(0, y0, 0)), put(s * -g + n * (e0 + 0.003f) + V3(0, y1, 0)), 0.0125f, 0.012f, dir(n));
    }
    // Planks on top.
    for (int k = 0; k < 3; k++) { const float t = (2 * half + 0.05f) / 3; Beam(b, put(V3(-half - 0.028f, tall - 0.012f, ((float)k - 1) * t)), put(V3(half + 0.028f, tall - 0.012f, ((float)k - 1) * t)), t - 0.003f, 0.036f); }
}

// ------------------------------------------------------------------- stone
// A square pier laid in courses, a cornice and a foot.
inline void StonePier(Builder& b, const V3& foot, float half, float tall, uint32_t id)
{
    b.mat = Stone;
    auto slab = [&](float y0, float y1, float out, float round) { b.NewPiece(); Block(b, foot + V3(0, 0.5f * (y0 + y1), 0), V3(half + out, 0.5f * (y1 - y0), half + out), round, 6); };
    slab(0, 0.13f, 0.10f, 0.022f); slab(0.13f, 0.20f, 0.055f, 0.026f);
    const float y0 = 0.20f, y1 = tall - 0.23f; const int n = std::max(2, (int)std::lround((y1 - y0) / 0.225f));
    for (int j = 0; j < n; j++)
    {
        const float a = Mix(y0, y1, (float)j / n), e = Mix(y0, y1, (float)(j + 1) / n), split = (0.24f + 0.5f * Hash01(id, j)) * (j & 1 ? 1.0f : -1.0f) * half * 0.6f;
        for (int s = 0; s < 2; s++) for (int t = 0; t < 2; t++)
        {
            const float x0 = s ? split : -half, x1 = s ? half : split, g = 0.0035f, w = 0.010f * (Hash01(id, j, 10 + s + 2 * t) - 0.5f);
            const V3 c(0.5f * (x0 + x1), 0.5f * (a + e), 0.5f * half * (t ? 1.0f : -1.0f)), hf(0.5f * (x1 - x0) - g + w, 0.5f * (e - a) - g, 0.5f * half - g + w);
            b.NewPiece();
            const uint32_t q = Hash(id, j, s * 2 + t);
            b.Cushion(hf, 0.018f, 0.004f, 5, [&](const V3& p) { return foot + ((j & 1) ? V3(c.z + p.z, c.y + p.y, c.x + p.x) : c + p); }, [&](const V3& p) { return 0.014f * (Fbm3((p + c) * 11.0f + V3((float)(q & 63), 0, 0), 3, 3021) - 0.5f); });
        }
    }
    slab(y1, y1 + 0.05f, 0.030f, 0.020f); slab(y1 + 0.05f, y1 + 0.10f, 0.070f, 0.020f); slab(y1 + 0.10f, tall, 0.115f, 0.020f);
}
// A cluster of shafts against a wall, from the floor to the vault's foot.
inline void ClusterColumn(Builder& b, const V3& foot, float side, float y1)
{
    const float r = 0.150f, cap = 0.36f, base = 0.34f;
    b.mat = Stone; b.NewPiece();
    Block(b, foot + V3(0, 0.09f, 0), V3(0.34f, 0.10f, 0.34f), 0.020f, 5); Block(b, foot + V3(0, 0.225f, 0), V3(0.295f, 0.045f, 0.295f), 0.022f, 5);
    auto shaft = [&](float dx, float dz, float rr)
    {
        std::vector<P2> p;
        const float lo = foot.y + base - 0.08f, hi = y1 - cap; const int n = std::max(3, (int)((hi - lo) / 0.14f));
        p.push_back({ rr, hi - foot.y });
        for (int k = 1; k < n; k++) p.push_back({ rr, Mix(hi, lo, (float)k / n) - foot.y });
        p.push_back({ rr, lo - foot.y + 0.06f }); p.push_back({ rr * 1.22f, lo - foot.y + 0.045f }); p.push_back({ rr * 1.28f, lo - foot.y + 0.02f }); p.push_back({ rr * 1.16f, lo - foot.y });
        b.mat = Stone; b.NewPiece(); b.Lathe(foot + V3(dx, 0, dz), p, rr > 0.1f ? 22 : 14);
    };
    shaft(-side * 0.04f, 0, r);
    for (int e = -1; e <= 1; e += 2) { shaft(-side * 0.02f, (float)e * 0.200f, 0.068f); shaft(-side * 0.165f, (float)e * 0.120f, 0.058f); }
    // The capital: a bell with leaves round it, under a stepped abacus.
    const uint32_t from = (uint32_t)b.mesh.v.size();
    Capital(b, V3(foot.x - side * 0.03f, y1 - cap, foot.z), 0.205f, cap - 0.04f);
    for (size_t k = from; k < b.mesh.v.size(); k++) b.mesh.v[k].mat = Stone;
    b.mat = Stone; b.NewPiece(); Block(b, V3(foot.x - side * 0.02f, y1 - 0.045f, foot.z), V3(0.36f, 0.045f, 0.36f), 0.016f, 5);
}
inline const std::vector<P2>& RibSection(float w, float d)
{
    static thread_local std::vector<P2> p;
    p = { { -0.06f, w }, { 0.45f * d, w }, { 0.55f * d, 0.90f * w }, { 0.62f * d, 0.66f * w }, { 0.72f * d, 0.70f * w }, { 0.93f * d, 0.55f * w }, { d, 0.28f * w }, { d, -0.28f * w }, { 0.93f * d, -0.55f * w }, { 0.72f * d, -0.70f * w }, { 0.62f * d, -0.66f * w }, { 0.55f * d, -0.90f * w }, { 0.45f * d, -w }, { -0.06f, -w } };
    return p;
}
// Which of its walls have glass (1 the left, 2 the right), and whether moonbeams, banners in the
// blind windows, and room for the beasts at the last column are wanted.
struct Vaulted { int lit = 1; bool beams = true, banners = true, beasts = true; };
inline void BuildDungeonShell(Builder& b, const Hall& h, const Vaulted& how = Vaulted())
{
    const float S = Springing(h), hw = h.hw;
    const Lancet win = WindowOf(h);
    const Frame left{ V3(-hw, 0, 0), V3(0, 0, -1), V3(1, 0, 0) }, right{ V3(hw, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) };
    auto sheet = [&](const Frame& f, float s0, float s1, const std::function<float(float)>& lo, const std::function<float(float)>& hi, float d = 0)
    {
        b.mat = Rock; b.NewPiece();
        const int nu = std::max(2, (int)((s1 - s0) / 0.055f)), nv = 26;
        b.Surface(nu, nv, [&](float u, float v) { const float s = Mix(s0, s1, u); return f.At(s, Mix(lo(s), Max(hi(s), lo(s)), v), d); }, [&](float u, float v) { const float s = Mix(s0, s1, u); return P2{ s, Mix(lo(s), Max(hi(s), lo(s)), v) }; }, [&](const V3&) { return f.n; });
    };
    auto ground = [&](float) { return h.floor - 0.03f; };
    const float m = 0.11f, deep = 0.40f, rr = win.r + m;
    for (int side = -1; side <= 1; side += 2)
    {
        const Frame& f = side < 0 ? left : right;
        for (int k = 0; k < h.bays; k++)
        {
            const float zc = BayMiddle(h, k), sc = side < 0 ? -zc : zc, s0 = sc - 0.5f * h.bay, s1 = sc + 0.5f * h.bay;
            auto top = [&](float s) { return Mix(S, h.apex, Pointed((s - sc) / (0.5f * h.bay))) + 0.02f; };
            sheet(f, s0, sc - rr, ground, top); sheet(f, sc + rr, s1, ground, top);
            sheet(f, sc - rr, sc + rr, ground, [&](float) { return win.y0 - m; });
            sheet(f, sc - rr, sc + rr, [&](float s) { return win.Top(s - sc, m); }, top);
            // The splayed reveal with its order of mouldings, and a stone sill.
            const Frame g{ f.o + f.s * sc, f.s, f.n };
            b.mat = Stone; b.NewPiece();
            b.Sweep(g, win.Path(), true, { { -m - 0.195f, -0.01f }, { -m - 0.185f, 0.050f }, { -m - 0.140f, 0.062f }, { -m - 0.110f, 0.035f }, { -m - 0.065f, 0.030f }, { -m - 0.040f, 0.060f }, { -m, 0.052f }, { -m + 0.012f, 0.0f }, { -0.065f, -0.13f }, { -0.045f, -0.15f }, { -0.045f, -0.20f }, { -0.015f, -0.22f }, { 0.0f, -deep } }, 0.11f);
            Block(b, g.At(0, win.y0 - m - 0.035f, 0.045f), V3(0.10f, 0.045f, rr + 0.18f), 0.014f, 5);
            if (!(how.lit & (side < 0 ? 1 : 2)))
            {
                // Blind (the dungeon's right): a wall within, and a banner in it.
                b.mat = Rock; b.NewPiece();
                b.Surface(12, 24, [&](float u, float v) { const float s = (2 * u - 1) * (win.r + 0.01f); return g.At(s, Mix(win.y0 - 0.02f, win.Top(s) + 0.01f, v), -0.24f); }, [&](float u, float v) { return P2{ sc + (2 * u - 1) * win.r, Mix(win.y0, win.Top(0), v) }; }, [&](const V3&) { return f.n; });
                if (how.banners) BuildBanner(b, g.At(0, win.spring + 0.12f, -0.10f), f.n, 0.27f, Min(win.spring - win.y0 - 0.08f, 1.5f));
                continue;
            }
            // The glass, its two lights under an oculus.
            b.mat = Lattice; b.NewPiece();
            b.Surface(10, 20, [&](float u, float v) { const float s = (2 * u - 1) * (win.r + 0.01f); return g.At(s, Mix(win.y0 - 0.02f, win.Top(s) + 0.01f, v), -0.31f); }, [&](float u, float v) { const float s = (2 * u - 1) * win.r; return P2{ s, Mix(win.y0, win.Top(s), v) }; }, [&](const V3&) { return f.n; });
            const float lr = 0.5f * win.r - 0.018f, lift = 1.35f * lr, sp = win.spring - 0.10f, oy = sp + lift + 0.60f * lr, orad = 0.56f * lr + 0.02f;
            const std::vector<P2> bar{ { -0.030f, -0.300f }, { -0.030f, -0.245f }, { -0.018f, -0.225f }, { 0.0f, -0.225f }, { 0.012f, -0.245f }, { 0.012f, -0.300f } };
            b.mat = Stone;
            for (int e = -1; e <= 1; e += 2) { const Frame l{ g.o + g.s * ((float)e * (lr + 0.018f)), g.s, g.n }; b.NewPiece(); b.Sweep(l, GothicPath(lr, win.y0 - 0.02f, sp, lift, true, 8), false, bar, 0.10f); }
            std::vector<P2> eye, foil;
            for (int q = 0; q < 28; q++) { const float a = 2 * kPi * (float)q / 28; eye.push_back({ orad * std::cos(a), oy + orad * std::sin(a) }); }
            for (int q = 0; q < 48; q++) { const float a = 2 * kPi * (float)q / 48, r = orad * (0.62f + 0.24f * std::fabs(std::cos(2 * a))); foil.push_back({ r * std::cos(a), oy + r * std::sin(a) }); }
            b.NewPiece(); b.Sweep(g, eye, true, bar, 0.10f); b.NewPiece(); b.Sweep(g, foil, true, { { -0.022f, -0.300f }, { -0.022f, -0.262f }, { 0.004f, -0.262f }, { 0.004f, -0.300f } }, 0.10f);
            // Moonlight through each light: thin sheets along the beam (only light).
            if (!how.beams) continue;
            const V3 beam = Moonbeam(), upright = Norm(V3(0, 1, 0) - beam * beam.y), across = Cross(beam, upright);
            for (int e = -1; e <= 1; e += 2) for (int q = 0; q < 8; q++)
            {
                const float t = kPi * ((float)q + 0.25f) / 8; const V3 w = across * std::cos(t) + upright * std::sin(t), face = Cross(beam, w);
                const float half = std::sqrt(std::pow(0.30f * std::cos(t), 2.0f) + std::pow(0.80f * std::sin(t), 2.0f)); const V3 o = g.At((float)e * 0.5f * win.r, Mix(win.y0, win.spring, 0.62f), -0.20f);
                b.mat = Shaft; b.NewPiece();
                b.Surface(1, 6, [&](float u, float v) { return o + beam * (3.9f * v) + w * ((2 * u - 1) * half * (1 + 0.35f * v)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return face; });
            }
        }
    }
    // The end walls, up to the vault.
    const Frame front{ V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) }, back{ V3(0, 0, h.zB), V3(-1, 0, 0), V3(0, 0, -1) };
    auto gable = [&](float s) { return BarrelAt(h, s) + 0.02f; };
    sheet(back, -hw, hw, ground, gable);
    sheet(front, -hw, -h.open, ground, gable); sheet(front, h.open, hw, ground, gable);
    sheet(front, -h.open, h.open, ground, [&](float) { return h.bottom; }); sheet(front, -h.open, h.open, [&](float) { return h.top; }, gable);
    // The webs of the vault: coursed stone, sagging a little between the ribs.
    b.mat = Rock; b.NewPiece();
    const int per = 40, nx = 112;
    for (int k = 0; k < h.bays; k++)
        b.Surface(per, nx, [&](float u, float v) { const float z = h.zF + ((float)k + Min(Max(u, 1e-4f), 1 - 1e-4f)) * h.bay, x = Mix(-hw, hw, v); return V3(x, VaultAt(h, x, z), z); },
                  [&](float u, float v) { const float z = u * h.bay, x = Mix(-hw, hw, v); const bool barrel = BarrelAt(h, x) >= CrossAt(h, h.zF + z); return barrel ? P2{ z + (float)k * h.bay, 1.35f * x } : P2{ x, 1.5f * z }; }, [&](const V3& p) { return V3(-0.4f * p.x, -1, 0); });
    // Its ribs: the great arches at every column, the groins, a ridge, and arches along the walls.
    std::vector<P2> great;
    for (int q = 0; q <= 60; q++) { const float x = hw * std::cos(kPi * (float)q / 60); great.push_back({ x * 0.995f, BarrelAt(h, x) }); }
    for (int k = 0; k <= h.bays; k++)
    {
        const float z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.12f), h.zB - 0.12f);
        b.mat = Carved; b.NewPiece(); b.Sweep(Frame{ V3(0, 0, z), V3(1, 0, 0), V3(0, 0, 1) }, great, false, RibSection(0.175f, 0.235f), 0.12f);
    }
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < h.bays; k++)
    {
        const Frame& f = side < 0 ? left : right; const float zc = BayMiddle(h, k), sc = side < 0 ? -zc : zc;
        std::vector<P2> p; for (int q = 0; q <= 40; q++) { const float t = std::cos(kPi * (float)q / 40); p.push_back({ sc + 0.5f * h.bay * t * 0.99f, Mix(S, h.apex, Pointed(t)) }); }
        b.mat = Carved; b.NewPiece(); b.Sweep(f, p, false, RibSection(0.120f, 0.110f), 0.12f);
    }
    for (int k = 0; k < h.bays; k++)
    {
        // Where the two barrels meet: at |x| / hw = |z| / (bay / 2).
        for (int e = -1; e <= 1; e += 2)
        {
            std::vector<V3> g;
            for (int q = 0; q <= 48; q++) { const float t = std::cos(kPi * (float)q / 48) * 0.995f; g.push_back(V3(hw * t, Mix(S, h.apex, Pointed(t)) - 0.040f, BayMiddle(h, k) + (float)e * 0.5f * h.bay * t)); }
            b.mat = Carved; b.NewPiece(); b.Tube(g, false, 0.066f, 9);
            for (V3& p : g) p.y -= 0.052f;
            b.NewPiece(); b.Tube(g, false, 0.034f, 8);
        }
        const V3 boss(0, h.apex - 0.10f, BayMiddle(h, k));
        b.mat = Stone; b.NewPiece(); b.Lathe(boss, { { 0.13f, 0.10f }, { 0.19f, 0.06f }, { 0.21f, 0.0f }, { 0.17f, -0.05f }, { 0.12f, -0.055f }, { 0.10f, -0.085f }, { 0.001f, -0.12f } }, 20);
        for (int q = 0; q < 8; q++) { const float a = kPi * (float)q / 4; const V3 o(std::cos(a), 0, std::sin(a)); b.Cushion(V3(0.030f, 0.020f, 0.030f), 0.018f, 0, 3, [&](const V3& p) { return boss + o * 0.165f + V3(0, -0.055f, 0) + p; }); }
    }
    b.mat = Carved; b.NewPiece(); b.Tube({ V3(0, h.apex - 0.03f, h.zF), V3(0, h.apex - 0.03f, Mix(h.zF, h.zB, 0.33f)), V3(0, h.apex - 0.03f, Mix(h.zF, h.zB, 0.66f)), V3(0, h.apex - 0.03f, h.zB) }, false, 0.055f, 8);
    // Columns, but where a gargoyle's pier stands before the wall its column is set back behind it.
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k <= h.bays; k++)
    {
        const float sd = (float)side, z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.16f), h.zB - 0.20f), x = sd * (h.hw - 0.13f);
        if (k == h.bays - 1 && how.beasts)
        {
            // Above the gargoyle only a corbel.
            const uint32_t from = (uint32_t)b.mesh.v.size(); const float top = S + 0.01f;
            Capital(b, V3(x, top - 0.36f, z), 0.205f, 0.32f);
            for (size_t q = from; q < b.mesh.v.size(); q++) b.mesh.v[q].mat = Stone;
            b.mat = Stone; b.NewPiece(); Block(b, V3(x, top - 0.045f, z), V3(0.36f, 0.045f, 0.36f), 0.016f, 5);
            b.NewPiece(); b.Lathe(V3(x, top - 0.36f, z), { { 0.205f, 0.02f }, { 0.190f, -0.04f }, { 0.130f, -0.10f }, { 0.080f, -0.13f }, { 0.050f, -0.18f }, { 0.001f, -0.21f } }, 18);
            continue;
        }
        ClusterColumn(b, V3(x, h.FloorAt(x - sd * 0.2f, z - 0.30f) - 0.02f, z), sd, S + 0.01f);
    }
    // A string course along the walls under the windows.
    b.mat = Stone;
    for (int side = -1; side <= 1; side += 2)
    {
        const Frame& f = side < 0 ? left : right; const float a = side < 0 ? -h.zB : h.zF, e = side < 0 ? -h.zF : h.zB, y = win.y0 - m - 0.14f;
        b.NewPiece(); b.Sweep(f, { { e, y }, { a, y } }, false, { { -0.045f, 0.0f }, { -0.045f, 0.055f }, { -0.015f, 0.075f }, { 0.015f, 0.075f }, { 0.045f, 0.0f } }, 0.12f);
    }
}
// The wall round the screen: its black frame, the lintel, the truss of stone with the dragon.
inline void BuildDungeonFront(Builder& b, const Hall& h)
{
    const Frame f{ V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) };
    b.mat = Black; b.NewPiece();
    b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, -h.open - 0.25f, h.open + 0.25f, h.bottom - 0.25f, h.top + 0.25f, 0, false, 0.35f);
    ScreenSurface(b, h);
    b.mat = Black; b.NewPiece();
    b.Sweep(f, { { -h.open, h.bottom }, { h.open, h.bottom }, { h.open, h.top }, { -h.open, h.top } }, true, Outwards({ { 0.0f, -h.zF - 0.09f }, { 0.0f, 0.045f }, { 0.012f, 0.055f }, { 0.150f, 0.055f }, { 0.165f, 0.045f }, { 0.165f, -0.01f } }), 0.14f);
    // The lintel and its brackets.
    const float A = StageHalf(h) + 0.02f, y0 = h.top + 0.20f, y1 = y0 + 0.17f, crown = Max(Min(h.apex - 0.55f, y1 + 1.75f), y1 + 0.8f), rise = crown - y1;
    auto stone = [&](const V3& c, const V3& half, float r = 0.014f) { b.mat = Stone; b.NewPiece(); Block(b, c, half, r, 8); };
    stone(V3(0, 0.5f * (y0 + y1), h.zF + 0.09f), V3(A, 0.5f * (y1 - y0), 0.13f)); stone(V3(0, y1 + 0.018f, h.zF + 0.10f), V3(A + 0.03f, 0.022f, 0.16f)); stone(V3(0, y0 - 0.012f, h.zF + 0.09f), V3(A + 0.02f, 0.016f, 0.145f));
    for (int e = -1; e <= 1; e += 2) for (float t : { 1.0f, 0.80f })
    {
        const V3 c((float)e * (A - (1 - t) * 1.6f - 0.05f), y0 - 0.03f, h.zF + 0.13f);
        if (t < 1) continue;
        stone(c + V3(0, 0.12f, 0), V3(0.155f, 0.115f, 0.135f)); stone(c + V3(0, -0.02f, 0), V3(0.120f, 0.035f, 0.105f));
        for (int k = -1; k <= 1; k++) { b.mat = Stone; b.NewPiece(); b.Lathe(c + V3((float)k * 0.082f, -0.05f, 0), { { 0.036f, 0.03f }, { 0.040f, 0.0f }, { 0.026f, -0.03f }, { 0.033f, -0.05f }, { 0.018f, -0.075f }, { 0.001f, -0.13f } }, 12); }
    }
    // Two arcs to a point, with an inner one, and struts between them.
    auto arc = [&](float r, float up) { std::vector<P2> p; for (int q = 0; q <= 44; q++) { const float t = std::cos(kPi * (float)q / 44); p.push_back({ r * t, y1 + up * Pointed(t) }); } return p; };
    b.mat = Carved; b.NewPiece(); b.Sweep(Frame{ V3(0, 0, h.zF + 0.05f), V3(1, 0, 0), V3(0, 0, 1) }, arc(A - 0.02f, rise), false, { { -0.02f, 0.0f }, { -0.02f, 0.105f }, { 0.02f, 0.125f }, { 0.045f, 0.100f }, { 0.125f, 0.100f }, { 0.150f, 0.120f }, { 0.185f, 0.095f }, { 0.185f, -0.05f } }, 0.12f);
    b.NewPiece(); b.Sweep(Frame{ V3(0, 0, h.zF + 0.02f), V3(1, 0, 0), V3(0, 0, 1) }, arc(A - 0.44f, rise - 0.40f), false, { { -0.02f, 0.0f }, { -0.02f, 0.070f }, { 0.04f, 0.095f }, { 0.10f, 0.070f }, { 0.10f, -0.02f } }, 0.12f);
    for (int e = -1; e <= 1; e += 2) for (float t : { 0.30f, 0.52f, 0.72f })
    {
        const float x = (float)e * t * A, y = y1 + rise * Pointed(t) - 0.12f, foot = t < 0.4f ? y1 + (rise - 0.40f) * Pointed(x / (A - 0.44f)) : y1;
        Beam(b, V3(x, foot, h.zF + 0.07f), V3(x, y, h.zF + 0.07f), 0.095f, 0.10f, V3(0, 0, 1), Stone);
        if (t > 0.6f) Beam(b, V3(x - (float)e * 0.24f * A, y1 + 0.03f, h.zF + 0.05f), V3(x, y, h.zF + 0.05f), 0.080f, 0.075f, V3(0, 0, 1), Stone);
    }
    static const Blob dragon = DragonRelief(0.0125f);
    const float k = Min(1.10f, (crown - y0 - 0.02f) / 1.42f);
    b.mat = Gargoyles; b.NewPiece(); Stamp(b, dragon, Placed{ V3(0.02f, y0 + 0.44f * k, h.zF + 0.14f), V3(k, 0, 0), V3(0, k, 0), V3(0, 0, k) });
    for (int e = -1; e <= 1; e += 2) for (int c = 0; c < 4; c++) WaxCandle(b, V3((float)e * (A - 0.10f - 0.085f * (float)c), y1 + 0.038f, h.zF + 0.19f), 0.022f, 0.06f + 0.045f * Hash01(c, e + 5, 3035));
    // The stage: dressed stone with panels, and two steps before it.
    const float P = StageHalf(h) + 0.30f, ledge = h.bottom - 0.19f, tall = ledge - h.floor;
    if (tall > 0.18f)
    {
        const int n = std::max(6, (int)(2 * P / 0.46f)), rows = tall > 0.5f ? 2 : 1;
        for (int j = 0; j < rows; j++) for (int i = 0; i < n; i++)
        {
            const float a = Mix(-P, P, (float)i / n), e = Mix(-P, P, (float)(i + 1) / n), c0 = Mix(h.floor, ledge - 0.05f, (float)j / rows), c1 = Mix(h.floor, ledge - 0.05f, (float)(j + 1) / rows);
            b.mat = Stone; b.NewPiece(); b.Cushion(V3(0.5f * (e - a) - 0.004f, 0.5f * (c1 - c0) - 0.004f, 0.10f), 0.018f, 0.003f, 5, [&](const V3& p) { return p + V3(0.5f * (a + e), 0.5f * (c0 + c1), h.zF + 0.05f); }, [&](const V3& p) { return 0.012f * (Fbm3(p * 12.0f + V3((float)i, (float)j, 0), 3, 3031) - 0.5f); });
        }
        stone(V3(0, ledge - 0.02f, h.zF + 0.08f), V3(P + 0.03f, 0.032f, 0.135f), 0.012f);
    }
    for (int s = 0; s < 2; s++)
    {
        const float d = s ? 0.34f : 0.66f, top = Min(0.115f * (float)(s + 1), 0.35f * Max(tall, 0.2f) * (float)(s + 1)), base = Min(0.115f * (float)s, 0.35f * Max(tall, 0.2f) * (float)s); const int n = 9 - s;
        for (int i = 0; i < n; i++) { const float hx = (P - 0.10f * (float)s) / n; b.mat = Stone; b.NewPiece(); b.Cushion(V3(hx - 0.003f, 0.5f * (top - base) + 0.01f, 0.5f * d), 0.014f, 0.002f, 5, [&](const V3& p) { return p + V3((2 * (float)i + 1 - n) * hx, h.floor + 0.5f * (top + base) - 0.01f, h.zF + 0.12f + 0.5f * d); }, [&](const V3& p) { return 0.010f * (Fbm3(p * 10.0f + V3((float)(i + 20 * s), 0, 0), 3, 3033) - 0.5f); }); }
        for (int e = -1; e <= 1; e += 2) for (int c = 0; c < 2; c++) WaxCandle(b, V3((float)e * P * (0.36f + 0.34f * (float)s) + 0.075f * (float)c, h.floor + top, h.zF + 0.12f + d - 0.09f - 0.05f * (float)c), 0.024f, 0.035f + 0.035f * (float)c);
    }
}

// ------------------------------------------------------------------- the runner, the furs, the seats
// A carpet that follows the floor and the aisle's steps, from z0 back, `half` wide about x.
inline void Runner(Builder& b, const Hall& h, float x, float half, float z0, float z1)
{
    auto path = [&](float at)
    {
        std::vector<P2> p{ { z0, h.floor } };
        for (int k = 0; k < kRows; k++)
        {
            const float y = h.t0 + (float)k * h.riser, below = k == 0 ? h.floor : y - h.riser; const int steps = std::max(1, (int)std::ceil((y - below) / 0.205f - 1e-3f));
            for (int s = 1; s <= steps; s++) { const float z = h.Edge(k, at) - (s < steps ? 0.30f * (float)(steps - s) : 0.0f) - 0.020f; p.push_back({ z, below + (y - below) * (float)(s - 1) / steps }); p.push_back({ z, below + (y - below) * (float)s / steps }); }
        }
        p.push_back({ z1, h.t0 + 2 * h.riser });
        return p;
    };
    const std::vector<P2> mid = path(x);
    float run = 0;
    const V3 lift(0, 0.012f, 0);
    std::vector<std::vector<P2>> all;
    const int nu = 26;
    for (int i = 0; i <= nu; i++) all.push_back(path(x + half * (2 * (float)i / nu - 1)));
    for (size_t k = 0; k + 1 < mid.size(); k++)
    {
        const float l = std::hypot(mid[k + 1].a - mid[k].a, mid[k + 1].b - mid[k].b); if (l < 1e-3f) continue;
        const bool riser = std::fabs(mid[k + 1].b - mid[k].b) > 1e-3f;
        b.mat = Rug; b.NewPiece();
        b.Surface(nu, std::max(2, (int)(l / 0.07f)), [&](float u, float v) { const size_t i = (size_t)std::lround(u * nu); const P2 a = all[i][k], c = all[i][k + 1]; const float wave = riser ? 0.0f : 0.0035f * Noise3(V3(u * 5, v * l * 4, (float)k), 3041) * std::sin(kPi * v); return V3(x + half * (2 * u - 1), Mix(a.b, c.b, v) + wave, Mix(a.a, c.a, v)) + lift; },
                  [&](float u, float v) { return P2{ u, run + v * l }; }, [&](const V3&) { return riser ? V3(0, 0, -1) : V3(0, 1, 0); });
        run += l;
    }
    // Fringes at both ends.
    for (int e = 0; e < 2; e++) for (int k = 0; k < 90; k++) { const float px = x + half * (2 * ((float)k + 0.5f) / 90 - 1), z = e ? z1 : z0, y = e ? h.t0 + 2 * h.riser : h.floor; if (k % 15 == 0) b.NewPiece(); b.mat = Knit; Spike(b, V3(px, y + 0.010f, z), V3(px + 0.014f * (Hash01(k, e, 3043) - 0.5f), y + 0.004f, z + (e ? 0.065f : -0.065f)), 0.0032f, 0.0022f, 4); }
}
// A pelt over the surface at(u, v), `out` its way up: a skin and thousands of hairs.
inline void Pelt(Builder& b, const std::function<V3(float, float)>& at, const std::function<V3(const V3&)>& out, int hairs, float len, uint32_t id)
{
    b.mat = Fur; b.NewPiece();
    b.Surface(22, 44, at, [&](float u, float v) { return P2{ u * 0.1f, 0.15f }; }, out);
    for (int k = 0; k < hairs; k++)
    {
        if (k % 60 == 0) b.NewPiece();
        const float u = 0.005f + 0.99f * Hash01(id, k, 1), v = 0.002f + 0.996f * Hash01(id, k, 2), e = 0.012f;
        const V3 p = at(u, v), pu = at(Min(u + e, 1.0f), v) - at(Max(u - e, 0.0f), v), pv = at(u, Min(v + e, 1.0f)) - at(u, Max(v - e, 0.0f));
        V3 n = Norm(Cross(pu, pv)); if (Dot(n, out(p)) < 0) n = n * -1.0f;
        // Locks lie together, and hang; at the edges they reach out.
        const float lx = Noise3(V3(u * 16, v * 26, (float)(id & 15)), 3051) - 0.5f, ly = Noise3(V3(u * 16, v * 26, 9.0f + (float)(id & 15)), 3053) - 0.5f;
        const V3 s = Norm(pu), t = Norm(pv); const float edge = Smooth(0.10f, 0.0f, Min(u, 1 - u));
        V3 way = Norm(n * 0.40f + V3(0, -0.62f, 0) * (1 - Max(n.y, 0.0f)) + s * (1.5f * lx + (u > 0.5f ? 0.8f : -0.8f) * edge) + t * (1.3f * ly + 0.25f) + V3(Hash01(id, k, 3) - 0.5f, Hash01(id, k, 4) - 0.5f, Hash01(id, k, 5) - 0.5f) * 0.28f);
        const float l = len * (0.55f + 0.75f * Hash01(id, k, 6)) * (1 + 0.35f * lx), w = 0.0014f + 0.0009f * Hash01(id, k, 7);
        const V3 side = Norm(Cross(way, n + V3(0.01f, 0, 0.02f))), nn = Norm(n + way * 0.35f);
        const uint32_t base = (uint32_t)b.mesh.v.size();
        V3 q = p; const float tone = Hash01(id, k, 8);
        for (int j = 0; j < 4; j++) { const float f = (float)j / 3, ww = w * (1 - 0.85f * f); b.Add(q - side * ww, nn, tone, f); b.Add(q + side * ww, nn, tone, f); way = Norm(way + V3(0, -0.34f, 0) + n * (way.y < -0.7f ? 0.0f : 0.05f)); q = q + way * (l / 3); }
        for (int j = 0; j < 3; j++) { const uint32_t a = base + 2 * j; b.Quad(a, a + 1, a + 3, a + 2); }
        // Its light at the root and at the tip is enough.
        for (uint32_t j = 0; j < 8; j++) if (j != 1 && j != 7) b.mesh.like.push_back({ base + j, base + (j < 4 ? 1u : 7u) });
    }
}
inline void BuildDungeonSeat(Builder& b, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back)
{
    const float w = 0.5f * (kSeatPitch - 0.23f);
    const V3 o = back(V3(0, 0, 0)), face = Norm(back(V3(0, 0, 1)) - o);
    // Brass nails along the shell's edge, and the arms'.
    b.mat = Brass; b.NewPiece();
    const float X = w + 0.004f, y0 = 0.045f, y1 = 0.655f;
    for (int k = 0; k <= 13; k++) for (int e = -1; e <= 1; e += 2) Stud(b, back(V3((float)e * X, Mix(y0, y1, (float)k / 13), 0.1770f - 0.004f)), face, 0.0088f);
    for (int k = 1; k < 13; k++) Stud(b, back(V3(Mix(-X, X, (float)k / 13), y1, 0.173f)), face, 0.0088f);
    Print(b, Decal, 1, [&](float u, float v) { return back(V3((1 - 2 * u) * 0.128f, 0.350f + (2 * v - 1) * 0.205f, 0.2015f - 0.004f * std::pow(std::fabs(2 * v - 1), 3.0f))); }, face, 6);
    // Folds buttoned into the headrest.
    for (int k = -1; k <= 1; k++) { b.mat = Leather; b.NewPiece(); const V3 n = Norm(back(V3(0, 0, -1)) - o); for (float y : { 0.155f, 0.315f }) Stud(b, back(V3(0.17f * (float)k, y, -0.082f)), n, 0.0125f); }
    for (int e = -1; e <= 1; e += 2)
    {
        if (e > 0 && col != kSeatsPerRow - 1) continue;
        // The arm's end, behind and before: a carved stone-dark panel in a frame of nails.
        const float ax = 0.5f * (float)e * kSeatPitch;
        const V3 q = place(V3(0, 0, 0)), n = Norm(place(V3(0, 0, 1)) - q);
        b.mat = Timber; b.NewPiece(); b.Cushion(V3(0.104f, 0.235f, 0.014f), 0.010f, 0, 5, [&](const V3& p) { return place(p + V3(ax, 0.270f, 0.390f)); });
        Print(b, Decal, 2, [&](float u, float v) { return place(V3(ax + (1 - 2 * u) * 0.082f, 0.270f + (2 * v - 1) * 0.205f, 0.4055f)); }, n, 4);
        b.mat = Brass; b.NewPiece(); for (int k = 0; k < 8; k++) Stud(b, place(V3(ax + Mix(-0.090f, 0.090f, (float)k / 7), 0.535f, 0.386f)), n, 0.0075f);
    }
    const uint32_t id = Hash(row, col, 3061);
    if (row == 2 && col == 0)
    {
        // Thrown over the head of the seat (in the last row: in no one's way to the picture).
        const std::vector<P2> line{ { 0.545f, -0.108f }, { 0.640f, -0.100f }, { 0.700f, -0.046f }, { 0.731f, 0.030f }, { 0.736f, 0.120f }, { 0.706f, 0.192f }, { 0.620f, 0.212f }, { 0.470f, 0.214f } };
        const float x0 = col == 0 ? -0.33f : -0.20f, x1 = x0 + 0.46f;
        auto at = [&](float u, float v) { const float q = Min(v * 7, 6.999f), i = std::floor(q); const P2 a = line[(size_t)i], c = line[(size_t)i + 1]; const float ragged = v > 0.75f ? 0.10f * (Noise3(V3(u * 6, 1, (float)(id & 7)), 3063) - 0.4f) * (v - 0.75f) * 4 : 0.0f; return back(V3(Mix(x0, x1, u) + 0.02f * std::sin(5 * v + u), Mix(a.a, c.a, q - i) - ragged, Mix(a.b, c.b, q - i))); };
        Pelt(b, at, [&](const V3& p) { return p - back(V3(0.5f * (x0 + x1), 0.52f, 0.05f)); }, 15000, 0.066f, id);
    }
    if ((row == 2 && col == 1) || (row == 0 && col == 3) || (row == 1 && col == 2))
    {
        // Over the arm, down behind it.
        const float ax = -0.5f * kSeatPitch;
        const std::vector<P2> line{ { 0.628f, -0.10f }, { 0.634f, 0.08f }, { 0.632f, 0.26f }, { 0.618f, 0.365f }, { 0.560f, 0.418f }, { 0.420f, 0.432f }, { 0.270f, 0.434f }, { 0.130f, 0.430f } };
        auto at = [&](float u, float v) { const float q = Min(v * 7, 6.999f), i = std::floor(q); const P2 a = line[(size_t)i], c = line[(size_t)i + 1]; const float t = 2 * u - 1, flat = Smooth(0.62f, 0.40f, v); return place(V3(ax + 0.135f * t * (1 - 0.12f * v), Mix(a.a, c.a, q - i) - 0.055f * flat * std::pow(std::fabs(t), 3.0f), Mix(a.b, c.b, q - i) - (1 - flat) * 0.020f * t * t)); };
        Pelt(b, at, [&](const V3& p) { return p - place(V3(ax, 0.42f, 0.18f)); }, 15000, 0.066f, id);
    }
}

inline void BuildDungeon(Builder& b, const Hall& h)
{
    static const Blob beast = Beast(0.0135f);
    BuildDungeonShell(b, h);
    BuildDungeonFront(b, h);
    BuildFloor(b, h);
    for (const Hoop& q : Hoops(h)) BuildHoop(b, h, q);
    uint32_t id = 3101;
    for (const Pier& p : Piers(h))
    {
        StonePier(b, p.foot, p.half, p.tall, id++);
        b.mat = Gargoyles; b.NewPiece(); Stamp(b, beast, Facing(p.foot + V3(0, p.tall - 0.004f, 0), p.face, Min(0.80f, 2.0f * p.half + 0.08f)));
        for (int k = 0; k < 3; k++) WaxCandle(b, p.foot + V3((p.face.x > 0 ? 1.0f : -1.0f) * (p.half + 0.17f), 0, -0.15f + 0.13f * (float)k), 0.026f, 0.07f + 0.05f * (float)(k % 2));
    }
    for (int e = -1; e <= 1; e += 2)
    {
        // The brazier: a tall foot under the bowl.
        const V3 p = BrazierAt(h, e);
        b.mat = Iron; b.NewPiece();
        b.Lathe(p, { { 0.030f, 0.96f }, { 0.052f, 0.90f }, { 0.030f, 0.85f }, { 0.022f, 0.70f }, { 0.040f, 0.62f }, { 0.040f, 0.58f }, { 0.022f, 0.50f }, { 0.024f, 0.30f }, { 0.044f, 0.24f }, { 0.030f, 0.17f }, { 0.060f, 0.11f }, { 0.130f, 0.075f }, { 0.165f, 0.060f }, { 0.170f, 0.030f }, { 0.200f, 0.022f }, { 0.200f, 0.0f } }, 24);
        for (int k = 0; k < 3; k++) { const float a = 2 * kPi * (float)k / 3 + 0.4f; const V3 o(std::cos(a), 0, std::sin(a)); std::vector<V3> s; for (int q = 0; q <= 12; q++) { const float t = (float)q / 12; s.push_back(p + o * (0.035f + 0.19f * std::sin(0.5f * kPi * t) * t) + V3(0, 0.62f + 0.36f * t - 0.05f * std::sin(kPi * t), 0)); } b.Tube(s, false, 0.011f, 7); }
        BuildBrazier(b, p + V3(0, 0.92f, 0), 0.27f);
        // A banner on each side of the screen.
        const float free0 = StageHalf(h), room = h.hw - 0.30f - free0;
        if (room > 0.55f) BuildBanner(b, V3((float)e * (free0 + 0.42f * room), Min(h.top + 0.28f, BarrelAt(h, free0 + 0.5f * room) - 0.35f), h.zF + 0.34f), V3(0, 0, 1), Min(0.33f, 0.36f * room), 1.85f);
    }
    for (const WallLamp& q : WallLamps(h))
    {
        // An iron arm with a scroll, a plate on the wall, a lantern on it.
        const float sd = (float)q.side; const V3 wall(sd * (h.hw + 0.005f), q.p.y - 0.10f, q.p.z);
        b.mat = Iron; b.NewPiece(); b.Cushion(V3(0.014f, 0.15f, 0.048f), 0.008f, 0, 3, [&](const V3& p) { return wall + p; });
        Beam(b, wall + V3(0, 0.085f, 0), q.p + V3(-sd * 0.05f, -0.015f, 0), 0.026f, 0.026f, V3(0, 1, 0), Iron);
        std::vector<V3> s; for (int k = 0; k <= 16; k++) { const float t = (float)k / 16, r = 0.20f * (1 - t) + 0.03f; s.push_back(wall + V3(-sd * (0.02f + 0.20f * std::sin(0.5f * kPi * t) + 0.02f * std::sin(6 * t)), -0.13f + 0.20f * t * t + 0.02f * r, 0)); }
        b.mat = Iron; b.NewPiece(); b.Tube(s, false, 0.011f, 7);
        b.Lathe(q.p, { { 0.060f, 0.0f }, { 0.050f, -0.020f }, { 0.016f, -0.040f }, { 0.022f, -0.060f }, { 0.001f, -0.095f } }, 12);
        for (int e = -1; e <= 1; e += 2) Stud(b, wall + V3(-sd * 0.014f, (float)e * 0.115f, 0), V3(-sd, 0, 0), 0.012f);
        HexLantern(b, q.p, 0.80f);
    }
    // The back wall: long hangings, and lanterns on the floor between them.
    for (int e = -1; e <= 1; e++)
    {
        const float x = 0.52f * (float)e * h.hw, top = Min(BarrelAt(h, x) - 0.75f, h.t0 + 2 * h.riser + 3.6f);
        BuildBanner(b, V3(x, top, h.zB - 0.36f), V3(0, 0, -1), e ? 0.36f : 0.46f, e ? 1.9f : 2.2f);
        if (e) for (int k = -1; k <= 1; k += 2) HexLantern(b, V3(x + 0.62f * (float)k, h.t0 + 2 * h.riser, h.zB - 0.24f), 1.0f - 0.18f * (float)(k == e));
    }
    // Candles on narrow tables under the windows.
    for (int side = -1; side <= 1; side += 2) for (int k = side < 0 ? 0 : 1; k < h.bays; k++)
    {
        const V3 t = CandleTable(h, side, k); const float hx = 0.17f, hz = 0.36f, y = 0.74f;
        for (int q = 0; q < 2; q++) Beam(b, t + V3(((float)q - 0.5f) * hx * 1.02f, y, -hz), t + V3(((float)q - 0.5f) * hx * 1.02f, y, hz), hx, 0.040f);
        for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) Beam(b, t + V3((float)s * 0.115f, 0, (float)e * (hz - 0.06f)), t + V3((float)s * 0.115f, y - 0.02f, (float)e * (hz - 0.06f)), 0.040f, 0.040f, V3(1, 0, 0));
        for (int s = -1; s <= 1; s += 2) { Beam(b, t + V3((float)s * 0.115f, y - 0.065f, -hz + 0.06f), t + V3((float)s * 0.115f, y - 0.065f, hz - 0.06f), 0.060f, 0.022f, V3(1, 0, 0)); Beam(b, t + V3((float)s * 0.115f, 0.14f, -hz + 0.06f), t + V3((float)s * 0.115f, 0.14f, hz - 0.06f), 0.035f, 0.022f, V3(1, 0, 0)); }
        for (int q = 0; q < 7; q++) { const uint32_t r = Hash(k, q, 3121 + side); WaxCandle(b, t + V3(0.20f * (Hash01(r, 1) - 0.5f), y + 0.020f, Mix(-0.29f, 0.29f, ((float)q + 0.5f * Hash01(r, 2)) / 6.6f)), 0.017f + 0.012f * Hash01(r, 3), 0.045f + 0.15f * Hash01(r, 4) * Hash01(r, 5)); }
    }
    // At the rows' ends.
    for (int side = -1; side <= 1; side += 2) for (int r = 0; r < kRows; r++)
    {
        const float sd = (float)side, tall = 0.54f; const V3 c = CrateAt(h, r, side) + V3(sd * 0.02f, 0, 0), top = c + V3(0, tall + 0.007f, 0);
        LatticeTable(b, c, 0.185f, tall, sd * -0.08f);
        if (r != 2 || side < 0) HexLantern(b, top + V3(sd * 0.05f, 0, r == 2 ? 0.0f : -0.05f), 0.72f);
        if (r == 2 && side > 0) { Goblet(b, top + V3(-0.07f, 0, 0.03f)); WaxCandle(b, top + V3(0.05f, 0, -0.02f), 0.024f, 0.032f); WaxCandle(b, top + V3(0.10f, 0, 0.04f), 0.020f, 0.022f); }
        else if (r == 1) Goblet(b, top + V3(sd * -0.09f, 0, 0.08f));
        else WaxCandle(b, top + V3(sd * -0.10f, 0, 0.09f), 0.022f, 0.05f);
    }
    // The runner up the right aisle, and a rug of its make across the front.
    const float xa = AisleAt(h) + 0.42f, xb = h.hw - 0.74f, half = Min(0.5f * (xb - xa), 0.56f);
    if (half > 0.28f) Runner(b, h, 0.5f * (xa + xb), half, h.zF + 1.02f, h.zB - 0.55f);
}
inline std::vector<Glow> DungeonGlows(const Hall& h)
{
    std::vector<Glow> g;
    const Lancet w = WindowOf(h);
    const V3 moon = V3(0.145f, 0.250f, 0.430f), wax = V3(1.0f, 0.50f, 0.17f);
    for (int k = 0; k < h.bays; k++)
    {
        for (int j = 0; j < 3; j++) g.push_back({ V3(-h.hw - 0.05f, Mix(w.y0, w.spring + 0.3f, ((float)j + 0.5f) / 3), BayMiddle(h, k)), Norm(V3(1, -0.15f, 0)), 0.30f, 0.45f, moon, true });
        // Where its light falls on the floor.
        const V3 d = Moonbeam(), from(-h.hw, Mix(w.y0, w.spring, 0.5f), BayMiddle(h, k)); const float t = (from.y - h.FloorAt(-h.hw + 1.5f, from.z)) / -d.y;
        const V3 p = from + d * t; if (p.z < h.zB - 0.3f) g.push_back({ V3(p.x, h.FloorAt(p.x, p.z) + 0.05f, p.z), V3(0, 1, 0), 0.40f, 0.5f, moon * 0.16f, true });
        g.push_back({ CandleTable(h, -1, k) + V3(0, 0.90f, 0), V3(0, 0, 0), 0.0090f, 0.30f, wax * 6.0f });
        if (k) g.push_back({ CandleTable(h, 1, k) + V3(0, 0.90f, 0), V3(0, 0, 0), 0.0090f, 0.30f, wax * 6.0f });
    }
    for (int e = -1; e <= 1; e += 2)
    {
        const float P = StageHalf(h) + 0.30f;
        g.push_back({ V3((float)e * (StageHalf(h) - 0.20f), h.top + 0.56f, h.zF + 0.24f), V3(0, 0, 0), 0.0075f, 0.10f, wax * 6.0f });
        for (int s = 0; s < 2; s++) g.push_back({ V3((float)e * P * (0.36f + 0.34f * (float)s), h.floor + 0.30f, h.zF + (s ? 0.40f : 0.72f)), V3(0, 0, 0), 0.0040f, 0.08f, wax * 6.0f });
        // The lit lattices, on their four sides.
        for (int r = 0; r < kRows; r++) for (int q = 0; q < 4; q++) { const float a = 0.5f * kPi * (float)q; const V3 n(std::sin(a), 0, std::cos(a)); g.push_back({ CrateAt(h, r, e) + n * 0.22f + V3(0, 0.24f, 0), n, 0.050f, 0.12f, wax * 0.85f }); }
    }
    for (int e = -1; e <= 1; e += 2) for (int k = -1; k <= 1; k += 2) g.push_back({ V3(0.52f * (float)e * h.hw + 0.62f * (float)k, h.t0 + 2 * h.riser + 0.17f, h.zB - 0.24f), V3(0, 0, 0), 0.0085f, 0.05f, wax * 6.0f });
    for (const Pier& p : Piers(h)) g.push_back({ p.foot + V3((p.face.x > 0 ? 1.0f : -1.0f) * (p.half + 0.17f), 0.22f, 0), V3(0, 0, 0), 0.0040f, 0.10f, wax * 6.0f });
    return g;
}

// ------------------------------------------------------------------- its textures
inline Texel AshlarTexel(float u, float v)
{
    // Squared rubble: courses of uneven height, stones of uneven length, hewn faces, deep joints.
    static const float course[] = { 0, 0.115f, 0.215f, 0.345f, 0.440f, 0.570f, 0.665f, 0.790f, 0.885f, 1.0f };
    const float wu = Frac(u + 0.010f * (TileFbm(u, v, 9, 9, 3, 3201) - 0.5f) + 1), wv = Frac(v + 0.010f * (TileFbm(u, v, 9, 9, 3, 3203) - 0.5f) + 1);
    int j = 0; while (j < 8 && wv >= course[j + 1]) j++;
    const float h0 = course[j], h1 = course[j + 1];
    const int n = 4 + (int)(Hash((uint32_t)j, 3205) % 3);
    auto cut = [&](int i) { const int q = ((i % n) + n) % n; return ((float)i + 0.55f * (Hash01((uint32_t)j, (uint32_t)q, 3207) - 0.5f)) / (float)n; };
    const float x = Frac(wu + 0.37f * (float)(j % 3));
    int i = (int)std::floor(x * n); while (x < cut(i)) i--; while (x >= cut(i + 1)) i++;
    const uint32_t who = Hash((uint32_t)j, (uint32_t)(((i % n) + n) % n), 3209);
    const float ex = Min(x - cut(i), cut(i + 1) - x), ey = Min(wv - h0, h1 - wv), round = 0.016f, e = ex < round && ey < round ? round - std::hypot(round - ex, round - ey) : Min(ex, ey);
    const float joint = 1 - Smooth(0.0016f, 0.0058f, e), shoulder = Smooth(0.002f, 0.028f, e);
    const float grain = TileFbm(u, v, 46, 46, 4, 3211), rough = TileFbm(u, v, 13, 13, 5, 3213), stain = TileFbm(u, v, 4, 4, 5, 3215), chips = Smooth(0.60f, 0.72f, TileFbm(u, v, 24, 24, 3, 3217));
    const float tone = 0.62f + 0.62f * (float)(who & 255) / 255.0f, warm = (float)(who >> 8 & 255) / 255.0f;
    // A slope of its own for every face.
    const float lean = ((float)(who >> 16 & 15) / 15.0f - 0.5f) * (x - 0.5f * (cut(i) + cut(i + 1))) * n + ((float)(who >> 20 & 15) / 15.0f - 0.5f) * (wv - 0.5f * (h0 + h1)) * 8;
    V3 col = Mix(V3(0.150f, 0.125f, 0.104f), V3(0.225f, 0.182f, 0.138f), warm) * (tone * (0.48f + 0.55f * grain + 0.52f * rough)) * (1 - 0.40f * Smooth(0.50f, 0.74f, stain));
    col = col * (1 - 0.74f * joint) * (1 - 0.30f * chips) * (0.78f + 0.22f * shoulder);
    return { col, 0.30f + 0.16f * grain - 0.18f * joint, Sat(0.44f + 0.20f * shoulder + 0.34f * (rough - 0.5f) + 0.12f * (grain - 0.5f) + 0.10f * lean - 0.16f * chips - 0.40f * joint) };
}
inline Texel RunnerTexel(float u, float v)
{
    // A Persian runner, knot by knot: u across it, one medallion a repeat of v.
    const float ku = 260, kv = 320, x = (std::floor(u * ku) + 0.5f) / ku, y = (std::floor(v * kv) + 0.5f) / kv;
    const V3 wine(0.170f, 0.0140f, 0.0135f), dark(0.022f, 0.012f, 0.014f), tan(0.360f, 0.215f, 0.098f), rose(0.265f, 0.050f, 0.034f), navy(0.020f, 0.024f, 0.042f);
    const float a = std::fabs(x - 0.5f), edge = 0.5f - a; V3 c = wine;
    auto tri = [](float q) { return std::fabs(Frac(q) - 0.5f) * 2; };                         // 0..1..0
    if (edge < 0.012f) c = dark;
    else if (edge < 0.030f) c = tri(y * 40) > 0.5f ? tan : wine;
    else if (edge < 0.036f) c = dark;
    else if (edge < 0.118f)
    {
        // The broad border: linked rosettes on dark ground.
        const float p = (edge - 0.077f) / 0.041f, q = Frac(y * 8) * 2 - 1, d = std::fabs(p) + std::fabs(q) * 1.0f, r = std::hypot(p, q * 1.25f);
        c = navy; if (std::fabs(d - 0.92f) < 0.085f) c = tan; if (d < 0.70f) c = rose; if (d < 0.42f) c = tan; if (d < 0.20f) c = dark;
        if (std::fabs(q) > 0.80f && r > 0.9f && std::fabs(p) < 0.35f) c = rose; if (std::fabs(std::fabs(p) - 0.70f) < 0.12f && std::fabs(std::fabs(q) - 0.72f) < 0.13f) c = tan;
    }
    else if (edge < 0.124f) c = dark;
    else if (edge < 0.146f) c = tri(y * 26 + (x > 0.5f ? 0.25f : 0)) > (edge - 0.124f) / 0.022f ? tan : rose;
    else if (edge < 0.152f) c = dark;
    else
    {
        // The field: a stepped medallion, hooked diamonds between, small figures scattered.
        const float X = a / 0.348f, Y = std::fabs(y - 0.5f) / 0.5f, step = 1.0f / 22, sx = std::floor(X / step + 0.5f) * step, sy = std::floor(Y / step + 0.5f) * step, d = sx + sy * 1.08f;
        const float gx = Frac(X * 5.5f + 0.5f) - 0.5f, gy = Frac(Y * 7 + (std::fmod(std::floor(X * 5.5f + 0.5f), 2.0f) > 0.5f ? 0.5f : 0.0f)) - 0.5f, g = std::fabs(gx) + std::fabs(gy);
        if (g < 0.22f) c = tan * 0.72f; if (g < 0.11f) c = dark;
        if (d < 0.93f) c = dark; if (d < 0.89f) c = tan; if (d < 0.83f) c = rose; if (d < 0.74f) c = navy;
        if (d < 0.70f) { c = navy; if (std::fabs(gx) < 0.10f || std::fabs(gy) < 0.10f) c = tan * 0.6f; if (g < 0.2f) c = rose; }
        if (d < 0.46f) c = tan; if (d < 0.41f) c = wine; if (d < 0.27f) c = dark; if (d < 0.23f) c = tan; if (d < 0.14f) c = rose; if (d < 0.06f) c = dark;
        const float Z = 1 - Y, dc = sx + Z * 1.5f;                // a half diamond at the seam of two repeats
        if (d > 0.95f) { if (dc < 0.40f) c = tan; if (dc < 0.35f) c = navy; if (dc < 0.22f) c = rose; if (dc < 0.10f) c = tan; }
    }
    const float knot = Hash01((uint32_t)(u * ku), (uint32_t)(v * kv), 3221), worn = TileFbm(u, v, 5, 5, 5, 3223), rib = 0.5f - 0.5f * std::cos(2 * kPi * u * ku), row = 0.5f - 0.5f * std::cos(2 * kPi * v * kv);
    c = c * (0.70f + 0.34f * knot + 0.40f * (worn - 0.4f));
    return { c, 0.10f, 0.35f + 0.35f * rib * row + 0.2f * (knot - 0.5f) };
}
} // namespace lux
