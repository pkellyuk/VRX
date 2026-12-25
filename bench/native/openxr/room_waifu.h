#pragma once

// The waifu cinema (XHALLS.md): the halls' rows (room_luxury.h) in a black room lit in pink and
// violet. A tray of cherry branches in the ceiling, paper lanterns, paper screens with a light
// behind them, a figure in a kimono in her niche, and across from her a neon cat, three swords, a
// little gate, a glass case of figures and a painted scroll. Included at the end of
// room_luxury.h, after room_neon.h (lines of light) and room_xeno.h (round bodies).

namespace lux
{
static const V3 kSakura(1.0f, 0.085f, 0.40f), kViolet(0.42f, 0.085f, 1.0f), kCoral(1.0f, 0.27f, 0.15f), kLantern(1.0f, 0.58f, 0.26f);

// ------------------------------------------------------------------- the layout
struct Plot { float z0, z1, y0, y1; };          // a rectangle on a side wall
static const float kWaifuTray = 0.34f;
inline Plot WaifuTray(const Hall& h) { return { h.zF + 1.00f, h.zB - 0.95f, -h.hw + 0.98f, h.hw - 0.98f }; }      // on z and x
inline Plot SwordPanel(const Hall& h) { return { h.zF + 0.30f, h.zF + 1.62f, h.floor + 0.12f, h.cornice - 0.16f }; }
inline Plot FigureCase(const Hall& h)
{
    const float z0 = SwordPanel(h).z1 + 0.10f, z1 = z0 + 1.46f;
    return { z0, z1, h.FloorAt(h.hw, z1 + 0.1f) + 0.46f, h.cornice - 0.20f };
}
inline Plot Niche(const Hall& h)
{
    // Beside the middle row's step, where she is seen from every seat.
    const float z = h.Edge(1, h.hw) + 0.34f;
    return { z - 0.56f, z + 0.56f, h.t0 + h.riser + 0.10f, h.cornice - 0.18f };
}
static const float kNicheDeep = 0.44f, kCaseDeep = 0.34f;
inline float StatueTall(const Hall& h) { const Plot n = Niche(h); return Min(1.22f, (n.y1 - n.y0 - 0.24f) / 1.76f); }
inline float ScrollMiddle(const Hall& h) { return FigureCase(h).z1 + 0.62f; }
struct Screened { bool left; float s0, s1, y0, y1; };       // paper screens: along z
inline std::vector<Screened> PaperScreens(const Hall& h)
{
    std::vector<Screened> v;
    const Plot n = Niche(h);
    const float y1 = h.cornice - 0.24f, a = h.zF + 0.98f;
    if (n.z0 - 0.12f - a > 0.5f) v.push_back({ true, a, n.z0 - 0.12f, h.FloorAt(-h.hw, n.z0) + 0.16f, y1 });
    const float c = n.z1 + 0.12f, d = h.zB - 0.12f;
    if (d - c > 0.5f) v.push_back({ true, c, d, h.t0 + 2 * h.riser + 0.16f, y1 });
    const float e = ScrollMiddle(h) + 0.62f;
    if (d - e > 0.5f) v.push_back({ false, e, d, h.t0 + 2 * h.riser + 0.16f, y1 });
    return v;
}
// Round lanterns that hang by the walls, and square ones on the floor.
inline std::vector<V3> HangingLanterns(const Hall& h)
{
    const float x = h.hw - 0.34f, y = h.cornice - 0.58f;
    std::vector<V3> v;
    v.push_back(V3(-x, y, h.zF + 1.55f)); v.push_back(V3(-x, y, Niche(h).z0 - 0.22f)); v.push_back(V3(-x, y, h.zB - 1.10f));
    v.push_back(V3(x, y, h.zF + 1.66f)); v.push_back(V3(x, y, FigureCase(h).z1 + 0.13f)); v.push_back(V3(x, y, h.zB - 1.10f));
    return v;
}
inline std::vector<V3> FloorLanterns(const Hall& h)
{
    std::vector<V3> v;
    const float x = h.hw - 0.22f;
    v.push_back(V3(-x, h.floor + 0.001f, h.zF + 1.02f));
    v.push_back(V3(-x, h.t0 + h.riser, Niche(h).z1 + 0.22f));
    for (int e = -1; e <= 1; e += 2) v.push_back(V3((float)e * x, h.t0 + 2 * h.riser, h.zB - 0.30f));
    return v;
}
inline void WaifuLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear();
    h.cornice = h.apex - kWaifuTray;
    for (const V3& p : HangingLanterns(h)) h.lamps.push_back({ p, 0.105f });
    for (const V3& p : FloorLanterns(h)) h.lamps.push_back({ p + V3(0, 0.36f, 0), 0.075f });
}

// ------------------------------------------------------------------- cherry blossom
// One flower: five notched petals, cupped round n. Its heart is painted (SakuraPetal).
inline void OnePetal(Builder& b, const V3& c, const V3& n, const V3& d, float r, float cup)
{
    const V3 e = Cross(n, d);
    const float wide[5] = { 0.20f, 0.66f, 0.98f, 0.84f, 0.36f };
    const uint32_t base = (uint32_t)b.mesh.v.size();
    for (int j = 0; j < 5; j++) for (int i = -1; i <= 1; i++)
    {
        const float v = (float)j / 4, w = 0.385f * r * wide[j], out = r * (0.05f + 0.95f * v - (j == 4 && i == 0 ? 0.13f : 0.0f)), curl = 0.10f * r * (float)(i * i) * (0.4f + v);
        b.Add(c + d * out + e * (w * (float)i) + n * (cup * r * v * v + curl), Norm(n - d * (1.5f * cup * v) - e * (0.42f * (float)i)), (float)i, v);
    }
    for (uint32_t j = 0; j < 4; j++) for (uint32_t i = 0; i < 2; i++) { const uint32_t a = base + 3 * j + i; b.Quad(a, a + 1, a + 4, a + 3); }
}
inline void Flower(Builder& b, const V3& c, const V3& face, float r, uint32_t id)
{
    const V3 n = Norm(face), s = Norm(Cross(n, std::fabs(n.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), t = Cross(n, s);
    b.mat = SakuraPetal; b.NewPiece();
    const float turn = 6.2832f * Hash01(id, 11), cup = 0.12f + 0.34f * Hash01(id, 12);
    for (int k = 0; k < 5; k++) { const float a = turn + 2 * kPi * (float)k / 5; OnePetal(b, c + n * (0.0012f * (float)(k % 2)), n, s * std::cos(a) + t * std::sin(a), r, cup); }
}
inline V3 Scatter(uint32_t id) { const float z = 2 * Hash01(id, 1) - 1, a = 6.2832f * Hash01(id, 2), r = std::sqrt(Max(1 - z * z, 0.0f)); return V3(r * std::cos(a), z, r * std::sin(a)); }
// A branch through `ctrl`, with twigs of flowers that lean towards `face`; `pull`: how far they are kept from going against it.
inline void CherryBranch(Builder& b, const std::vector<V3>& ctrl, float r0, float r1, const V3& face, uint32_t id, float every = 0.085f, float size = 0.040f)
{
    const std::vector<V3> path = Through(ctrl, 0.035f);
    b.mat = Bark; b.NewPiece();
    const float phase = 6.28f * Hash01(id, 3);
    Limbed(b, path, 9, [&](float s, float total, float a) { const float knot = std::pow(0.5f + 0.5f * std::sin(s * 37 + phase), 6.0f); return Mix(r0, r1, s / total) * (1 + 0.22f * knot + 0.09f * std::sin(3 * a + 5 * s) + 0.05f * std::sin(7 * a - 11 * s)); });
    float run = 0, next = 0.5f * every;
    for (size_t k = 1; k + 1 < path.size(); k++)
    {
        run += Len(path[k] - path[k - 1]);
        if (run < next) continue;
        next += every;
        const uint32_t who = Hash(id, (uint32_t)k, 7);
        const V3 along = Norm(path[k + 1] - path[k - 1]);
        V3 d = Scatter(who); d = Norm(d - along * (0.6f * Dot(d, along)) + face * 0.55f + along * 0.45f);
        const float reach = 0.05f + 0.20f * Hash01(who, 4) * Hash01(who, 5);
        const V3 from = path[k], mid = from + d * (0.55f * reach) + Scatter(who + 9) * (0.10f * reach), to = from + d * reach + Scatter(who + 5) * (0.22f * reach);
        b.mat = Bark; b.NewPiece(); Spike(b, from, mid, 0.0042f, 0.0030f, 5); Spike(b, mid, to, 0.0030f, 0.0016f, 5);
        const int flowers = 2 + (int)(4.4f * Hash01(who, 6));
        for (int q = 0; q < flowers; q++)
        {
            const uint32_t f = Hash(who, (uint32_t)q, 31);
            const V3 off = Norm(Scatter(f) + face * 0.75f), at = Mix(mid, to, (float)(q + 1) / (float)flowers) + off * (0.022f + 0.022f * Hash01(f, 8));
            const float r = size * (0.72f + 0.50f * Hash01(f, 9));
            Spike(b, Mix(mid, to, (float)(q + 1) / (float)flowers), at, 0.0011f, 0.0013f, 4);
            if (Hash01(f, 10) < 0.13f) { b.mat = SakuraPetal; b.NewPiece(); b.Cushion(V3(0.24f * r, 0.32f * r, 0.24f * r), 0.23f * r, 0, 1, [&](const V3& p) { return at + p; }); }     // a bud
            else Flower(b, at, Norm(off + face * 0.5f), r, f);
            b.mat = Bark; b.NewPiece();
        }
    }
}

// ------------------------------------------------------------------- figures
// A woman in a long-sleeved kimono, 1.72 m to her ears' tips, facing +z: four bodies, one to a
// material. Which hair, ears and colours she has is `kind`'s (the shader has the colours).
enum Tress { TressLong = 0, TressTails = 1, TressBun = 2, TressBob = 3 };
struct Figure { Blob skin, hair, cloth, sash; };
inline float Column(const V3& p, float grow)
{
    static const float at[9][3] = { { 0.02f, 0.205f, 0.165f }, { 0.12f, 0.178f, 0.142f }, { 0.50f, 0.158f, 0.128f }, { 0.84f, 0.168f, 0.126f }, { 1.02f, 0.132f, 0.100f }, { 1.16f, 0.142f, 0.106f }, { 1.27f, 0.158f, 0.086f }, { 1.335f, 0.105f, 0.062f }, { 1.375f, 0.050f, 0.048f } };
    int k = 0;
    while (k < 7 && p.y > at[k + 1][0]) k++;
    const float t = Smooth(at[k][0], at[k + 1][0], p.y), a = Mix(at[k][1], at[k + 1][1], t) + grow, c = Mix(at[k][2], at[k + 1][2], t) + grow;
    const float r = std::hypot(p.x / a, (p.z + 0.004f) / c);
    return Max(Max((r - 1) * Min(a, c), p.y - 1.375f), 0.02f - p.y);
}
inline Figure MakeFigure(int tress, bool ears, float cell)
{
    Figure f;
    const V3 lo(-0.36f, -0.02f, -0.32f), hi(0.36f, 1.80f, 0.27f);
    // Her head, throat and hands.
    f.skin = Net(V3(-0.13f, 0.93f, -0.12f), V3(0.13f, 1.64f, 0.23f), 0.80f * cell, [](const V3& p)
    {
        const V3 m(std::fabs(p.x), p.y, p.z);
        float d = Join(Egg(m, V3(0, 1.505f, 0.004f), V3(0.083f, 0.094f, 0.090f)), Egg(m, V3(0, 1.440f, 0.030f), V3(0.046f, 0.046f, 0.052f)), 0.045f);
        d = Join(d, Egg(m, V3(0, 1.4490f, 0.0880f), V3(0.0045f, 0.0060f, 0.0070f)), 0.012f);
        d = Join(d, Limb(p, V3(0, 1.30f, -0.012f), V3(0, 1.43f, -0.002f), 0.036f, 0.030f), 0.016f);
        d = Join(d, Egg(m, V3(0, 1.285f, 0.012f), V3(0.090f, 0.060f, 0.060f)), 0.02f);
        // One hand laid over the other.
        d = Min(d, Join(Egg(p, V3(0.012f, 1.010f, 0.176f), V3(0.044f, 0.020f, 0.017f)), Egg(p, V3(-0.018f, 0.996f, 0.186f), V3(0.042f, 0.018f, 0.015f)), 0.006f));
        for (int k = 0; k < 4; k++) d = Join(d, Limb(p, V3(-0.030f, 1.006f - 0.009f * (float)k, 0.196f), V3(0.022f, 1.000f - 0.0095f * (float)k, 0.197f), 0.0058f, 0.0046f), 0.003f);
        return d;
    });
    f.hair = Net(V3(-0.36f, tress == TressBob ? 1.28f : 0.60f, -0.32f), hi, cell, [=](const V3& p)
    {
        const V3 m(std::fabs(p.x), p.y, p.z);
        const float an = std::atan2(p.x, -p.z), comb = 0.0034f * std::sin(an * 34) + 0.0020f * std::sin(an * 71 + 2);
        float d = Egg(m, V3(0, 1.522f, -0.012f), V3(0.106f, 0.119f, 0.112f)) + 0.6f * comb;
        d = Carve(d, Egg(m, V3(0, 1.448f, 0.105f), V3(0.079f, 0.092f, 0.080f)), 0.012f);
        d = Carve(d, Egg(m, V3(0, 1.38f, 0.045f), V3(0.066f, 0.085f, 0.090f)), 0.012f);
        // The fringe: locks from the crown that part over her brow; longer ones beside her face.
        for (int k = -3; k <= 3; k++)
        {
            const float x = 0.0215f * (float)k + 0.004f, w = 1 - 0.05f * (float)(k * k), low = 1.516f - 0.0035f * (float)(k * k) - (k == 0 ? 0.012f : 0.0f);
            const V3 root(0.50f * x, 1.606f - 0.0020f * (float)(k * k), 0.024f), knee(1.02f * x, 1.572f, 0.086f * w + 0.006f), tip(1.25f * x + 0.006f, low, 0.097f * w + 0.004f);
            d = Join(d, Min(Limb(p, root, knee, 0.019f, 0.0165f), Limb(p, knee, tip, 0.0165f, 0.0025f)), 0.006f);
        }
        const float side = tress == TressBob ? 1.385f : (tress == TressBun ? 1.36f : 1.17f);
        d = Join(d, Min(Limb(m, V3(0.078f, 1.575f, 0.040f), V3(0.096f, 1.45f, 0.052f), 0.021f, 0.018f), Limb(m, V3(0.096f, 1.45f, 0.052f), V3(0.103f, side, 0.074f), 0.018f, 0.003f)), 0.008f);
        if (tress == TressLong || tress == TressBob)
        {
            // Down her back, broad and flat, its ends uneven.
            const float end = tress == TressBob ? 1.36f : 0.72f + 0.05f * std::sin(p.x * 60), y = Max(p.y, end), t = Sat((1.57f - y) / 0.85f);
            const float hx = 0.098f + 0.060f * std::sin(kPi * Min(0.75f * t + 0.12f, 1.0f)), hz = 0.050f - 0.014f * t, cz = -0.060f - 0.080f * Smooth(0.10f, 0.42f, t);
            const float strand = 0.0022f * std::sin(p.x * 190 + 2.5f * std::sin(p.y * 9)) + 0.0012f * std::sin(p.x * 410 + p.y * 14);
            const float body = Max((std::hypot(p.x / hx, (p.z - cz) / hz) - 1) * hz * 0.85f + strand, Max(end - p.y, p.y - 1.57f));
            d = Join(d, body, 0.045f);
        }
        if (tress == TressTails)
        {
            const float twist = 0.0045f * std::sin(std::atan2(m.x - 0.2f, p.z) * 7 + p.y * 20);
            d = Join(d, Min(Min(Limb(m, V3(0.098f, 1.575f, -0.030f), V3(0.200f, 1.50f, -0.055f), 0.027f, 0.043f), Limb(m, V3(0.200f, 1.50f, -0.055f), V3(0.262f, 1.18f, -0.070f), 0.043f, 0.046f)), Limb(m, V3(0.262f, 1.18f, -0.070f), V3(0.235f, 0.80f, -0.035f), 0.046f, 0.004f)) + twist, 0.012f);
        }
        if (tress == TressBun)
        {
            d = Join(d, Egg(p, V3(0, 1.640f, -0.075f), V3(0.064f, 0.052f, 0.060f)) + comb, 0.010f);
            d = Min(d, Limb(p, V3(-0.105f, 1.672f, -0.055f), V3(0.105f, 1.622f, -0.090f), 0.0038f, 0.0038f));
            d = Min(d, Egg(p, V3(-0.110f, 1.674f, -0.054f), V3(0.013f, 0.013f, 0.013f)));
        }
        if (ears)
        {
            const V3 q(m.x - 0.058f - 0.16f * (m.y - 1.60f), m.y, 1.5f * (m.z + 0.004f));
            float ear = Limb(q, V3(0, 1.595f, 0), V3(0.012f, 1.722f, 0), 0.0400f, 0.0035f);
            ear = Carve(ear, Limb(q, V3(0.001f, 1.610f, 0.040f), V3(0.012f, 1.690f, 0.026f), 0.0290f, 0.0040f), 0.005f);
            d = Join(d, ear, 0.006f);
        }
        return d;
    });
    f.cloth = Net(lo, V3(hi.x, 1.42f, hi.z), cell, [](const V3& p)
    {
        const V3 m(std::fabs(p.x), p.y, p.z);
        const float an = std::atan2(p.x, p.z), low = Smooth(0.95f, 0.05f, p.y);
        // The skirt hangs in long folds; the left side laps over the right.
        float d = Column(p, 0.0f) + low * (0.0070f * std::sin(an * 9 + 1.2f) + 0.0035f * std::sin(an * 17 + 6 * p.y)) + 0.0025f * std::sin(p.y * 60 + 3 * p.x) * Smooth(1.0f, 1.2f, p.y);
        const float lap = p.x + 0.035f + 0.045f * (0.9f - p.y);
        d += p.z > 0 && p.y < 1.0f ? 0.0065f * Smooth(-0.004f, 0.004f, -lap) : 0.0f;
        // Open at her throat, in a V.
        d = Carve(d, Max(m.x - 0.54f * (p.y - 1.250f), Max(1.250f - p.y, -p.z)), 0.004f);
        // Arms, bent to the front, and the sleeves that hang from them.
        const float arm = Join(Limb(m, V3(0.128f, 1.285f, -0.008f), V3(0.205f, 1.060f, 0.022f), 0.052f, 0.054f), Limb(m, V3(0.205f, 1.060f, 0.022f), V3(0.066f, 1.006f, 0.158f), 0.053f, 0.040f), 0.02f);
        const V3 w(0.7130f, 0, -0.7010f), c(0.146f, 0.0f, 0.088f);
        const V3 q = V3(m.x, 0, m.z) - c;
        const float along = Dot(q, w), across = std::fabs(q.x * 0.7010f + q.z * 0.7130f), top = 1.03f, deep = 0.60f + 0.05f * Smooth(-0.09f, 0.09f, along);
        const float wave = 0.0045f * std::sin(along * 75 + 4 * p.y) * Smooth(1.0f, 0.75f, p.y);
        const V3 e(Max(std::fabs(along) - 0.082f, 0.0f), Max(Max(p.y - top, deep - p.y), 0.0f), Max(across - 0.011f + wave, 0.0f));
        d = Join(d, arm + 0.003f * std::sin(p.y * 85 + 20 * p.z), 0.010f);
        d = Join(d, Len(e) - 0.013f, 0.022f);
        // The mouth of the sleeve.
        return Carve(d, Limb(m, V3(0.055f, 1.004f, 0.170f), V3(0.092f, 1.012f, 0.134f), 0.030f, 0.024f), 0.004f);
    });
    f.sash = Net(V3(-0.24f, -0.02f, -0.27f), V3(0.24f, 1.44f, 0.24f), 0.85f * cell, [](const V3& p)
    {
        const V3 m(std::fabs(p.x), p.y, p.z);
        // The sash, its cord and knot; the bow behind; the collar; her sandals.
        float d = Max(Column(p, 0.006f), std::fabs(p.y - 1.095f) - 0.080f);
        d = Min(d, Max(Column(p, 0.012f), std::fabs(p.y - 1.095f) - 0.0065f));
        d = Join(d, Egg(p, V3(0, 1.095f, 0.128f), V3(0.016f, 0.014f, 0.012f)), 0.004f);
        float bow = Join(Egg(m, V3(0.085f, 1.150f, -0.160f), V3(0.090f, 0.070f, 0.036f)), Egg(p, V3(0, 1.120f, -0.150f), V3(0.042f, 0.052f, 0.040f)), 0.012f);
        bow = Join(bow, Max(std::fabs(m.x - 0.052f) - 0.040f, Max(std::fabs(p.z + 0.158f) - 0.010f, std::fabs(p.y - 0.95f) - 0.15f)), 0.014f);
        d = Min(d, bow);
        d = Min(d, Join(Join(Limb(m, V3(0.046f, 1.383f, -0.045f), V3(0.062f, 1.350f, 0.034f), 0.0105f, 0.0110f), Limb(m, V3(0.062f, 1.350f, 0.034f), V3(0.036f, 1.290f, 0.074f), 0.0110f, 0.0110f), 0.016f), Limb(m, V3(0.036f, 1.290f, 0.074f), V3(0.000f, 1.190f, 0.096f), 0.0110f, 0.0105f), 0.016f));
        return Min(d, Join(Egg(m, V3(0.050f, 0.020f, 0.105f), V3(0.040f, 0.022f, 0.085f)), m.y - 0.004f + 100 * Sat(std::fabs(m.x - 0.05f) - 0.04f), 0.004f));
    });
    return f;
}
// Where she stands; `kind` is her colours' number. (Texture: round her and up her; on her face, across it.)
inline void StampFigure(Builder& b, const Figure& f, const Placed& at, int kind)
{
    const std::array<std::pair<const Blob*, uint8_t>, 4> parts{ { { &f.skin, FigSkin }, { &f.hair, FigHair }, { &f.cloth, FigCloth }, { &f.sash, FigSash } } };
    for (const auto& part : parts)
    {
        b.mat = part.second; b.NewPiece(); b.seed = (uint8_t)kind;
        const uint32_t base = (uint32_t)b.mesh.v.size();
        const Blob& s = *part.first;
        for (size_t k = 0; k < s.p.size(); k++) { const V3& p = s.p[k]; b.Add(at.P(p), at.N(s.n[k]), part.second == FigSkin ? (s.n[k].z > 0 ? p.x : p.x + (p.x < 0 ? -3.0f : 3.0f)) : 0.16f * std::atan2(p.x, p.z), p.y); }
        for (uint32_t i : s.i) b.mesh.i.push_back(base + i);
    }
}

// ------------------------------------------------------------------- lines of light
inline std::vector<Run> WaifuRuns(const Hall& h)
{
    std::vector<Run> all;
    const float C = h.cornice;
    auto wall = [&](float x, const std::vector<P2>& q, uint8_t mat, bool closed = false, float wa = 0.16f, float wb = 0.16f, float r = 0.011f)
    { Run u; u.closed = closed; u.n = V3(x < 0 ? 1.0f : -1.0f, 0, 0); u.mat = mat; u.wa = wa; u.wb = wb; u.r = r; for (const P2& p : q) u.p.push_back(V3(x, p.b, p.a)); all.push_back(u); };
    // The tray's edge.
    {
        const Plot t = WaifuTray(h); const float m = 0.060f;
        Run u; u.closed = true; u.n = V3(0, -1, 0); u.mat = SakuraCove; u.r = 0.0165f; u.wa = 0.055f; u.wb = 0.26f;
        u.p = { V3(t.y0 - m, C, t.z0 - m), V3(t.y1 + m, C, t.z0 - m), V3(t.y1 + m, C, t.z1 + m), V3(t.y0 - m, C, t.z1 + m) };
        all.push_back(u);
    }
    // Violet under the ceiling on both sides.
    const float top = C - 0.075f;
    for (int e = -1; e <= 1; e += 2) wall((float)e * h.hw, { { h.zF + 0.10f, top }, { h.zB - 0.06f, top } }, SakuraViolet, false, 0.07f, 0.15f);
    // The panel with the swords: over the cat, over them, under the gate.
    const Plot s = SwordPanel(h);
    const float x = h.hw - 0.060f;
    for (float y : { Mix(s.y0, s.y1, 0.655f), Mix(s.y0, s.y1, 0.165f) }) wall(x, { { s.z0 + 0.03f, y }, { s.z1 - 0.03f, y } }, SakuraPink, false, 0.16f, 0.16f, 0.0125f);
    // Round the niche.
    const Plot n = Niche(h);
    wall(-h.hw + 0.040f, { { n.z0 - 0.05f, n.y0 - 0.05f }, { n.z0 - 0.05f, n.y1 + 0.045f }, { n.z1 + 0.05f, n.y1 + 0.045f }, { n.z1 + 0.05f, n.y0 - 0.05f } }, SakuraPink, true, 0.035f, 0.05f, 0.0095f);
    // Along the skirting, terrace by terrace.
    for (int side = -1; side <= 1; side += 2) for (int k = -1; k < kRows; k++)
    {
        const float xx = (float)side * h.hw, y = (k < 0 ? h.floor : h.t0 + (float)k * h.riser) + 0.075f;
        const float a = k < 0 ? h.zF + 0.74f : h.Edge(k, xx) + 0.05f, e = k + 1 < kRows ? h.Edge(k + 1, xx) - 0.42f : h.zB - 0.06f;
        if (e - a > 0.25f) wall(xx, { { a, y }, { e, y } }, SakuraPink, false, 0.072f, 0.20f);
    }
    // The back wall's round window of light.
    {
        const float y = h.t0 + 2 * h.riser + Min(1.46f, 0.5f * (C - h.t0 - 2 * h.riser));
        for (int k = 0; k < 2; k++)
        {
            Run u; u.closed = true; u.n = V3(0, 0, -1); u.mat = k ? SakuraViolet : SakuraPink; u.r = k ? 0.009f : 0.014f; u.wa = u.wb = k ? 0.07f : 0.12f;
            const float r = k ? 0.70f : 0.80f;
            for (int q = 0; q < 72; q++) { const float a = 2 * kPi * (float)q / 72; u.p.push_back(V3(r * std::cos(a), y + r * std::sin(a), h.zB - 0.030f)); }
            all.push_back(u);
        }
    }
    // The stage's edge, and the floor before it.
    {
        const float xx = h.hw - 0.02f, y = h.floor + NeonStage(h), z = h.zF + 0.70f;
        Run u; u.closed = false; u.n = V3(0, 0, 1); u.mat = SakuraPink; u.wa = 0.03f; u.wb = 0.10f; u.p = { V3(-xx, y - 0.028f, z), V3(xx, y - 0.028f, z) }; all.push_back(u);
        u.n = V3(0, 1, 0); u.mat = SakuraViolet; u.wa = 0.03f; u.wb = 0.22f; u.p = { V3(xx, h.floor, z + 0.03f), V3(-xx, h.floor, z + 0.03f) }; all.push_back(u);
    }
    return all;
}
// The cat, on a square of -1 to 1.
inline std::vector<std::pair<std::vector<P2>, bool>> CatStrokes()
{
    std::vector<std::pair<std::vector<P2>, bool>> all;
    std::vector<P2> head;
    // Round the head from one ear to the other, and over the ears.
    for (int k = 0; k <= 26; k++) { const float a = 2.50f + (2 * kPi - 1.86f) * (float)k / 26; head.push_back({ 0.86f * std::cos(a), -0.12f + 0.74f * std::sin(a) }); }
    head.push_back({ 0.76f, 0.62f }); head.push_back({ 0.66f, 0.93f }); head.push_back({ 0.58f, 0.90f }); head.push_back({ 0.29f, 0.60f });
    head.push_back({ 0.0f, 0.635f }); head.push_back({ -0.29f, 0.60f }); head.push_back({ -0.58f, 0.90f }); head.push_back({ -0.66f, 0.93f }); head.push_back({ -0.76f, 0.62f });
    all.push_back({ head, true });
    auto arc = [&](float cx, float cy, float rx, float ry, float a0, float a1, int n) { std::vector<P2> p; for (int k = 0; k <= n; k++) { const float a = Mix(a0, a1, (float)k / n); p.push_back({ cx + rx * std::cos(a), cy + ry * std::sin(a) }); } all.push_back({ p, false }); };
    arc(-0.34f, 0.02f, 0.13f, 0.15f, 0.15f, kPi - 0.15f, 8); arc(0.34f, 0.02f, 0.13f, 0.15f, 0.15f, kPi - 0.15f, 8);
    arc(-0.115f, -0.20f, 0.115f, 0.13f, kPi, 2 * kPi, 8); arc(0.115f, -0.20f, 0.115f, 0.13f, kPi, 2 * kPi, 8);
    for (float e : { -1.0f, 1.0f }) for (int k = 0; k < 2; k++) all.push_back({ { { e * 0.60f, -0.13f - 0.15f * (float)k }, { e * 1.04f, -0.06f - 0.24f * (float)k } }, false });
    return all;
}

// ------------------------------------------------------------------- what stands and hangs in it
// A round paper lantern on a cord, printed with blossom.
inline void HangLantern(Builder& b, const V3& c, float ceiling)
{
    const float R = 0.128f, H = 0.185f;
    auto wide = [&](float v) { const float t = 2 * v - 1; return R * (0.70f + 0.30f * std::sqrt(Max(1 - t * t, 0.0f))); };
    b.mat = SakuraPaper; b.NewPiece();
    b.Surface(48, 22, [&](float u, float v) { const float a = 2 * kPi * u, r = wide(v) * (1 + 0.010f * std::cos(8 * a)) + 0.0014f * std::cos(2 * kPi * v * 22); return c + V3(r * std::cos(a), H * (2 * v - 1), r * std::sin(a)); }, [&](float u, float v) { return P2{ 3 * u, v }; }, [&](const V3& p) { return V3(p.x - c.x, 0, p.z - c.z); });
    for (int k = 0; k < 8; k++) { std::vector<V3> p; const float a = 2 * kPi * ((float)k + 0.5f) / 8; for (int q = 0; q <= 12; q++) { const float v = (float)q / 12, r = wide(v) * 0.994f + 0.0035f; p.push_back(c + V3(r * std::cos(a), H * (2 * v - 1), r * std::sin(a))); } b.mat = Case; b.NewPiece(); b.Tube(p, false, 0.0042f, 6); }
    for (float v : { 0.20f, 0.80f }) { std::vector<V3> p; const float r = wide(v) + 0.003f; for (int q = 0; q < 32; q++) { const float a = 2 * kPi * (float)q / 32; p.push_back(c + V3(r * std::cos(a), H * (2 * v - 1), r * std::sin(a))); } b.mat = Case; b.Tube(p, true, 0.0038f, 6); }
    b.mat = Case; b.NewPiece();
    const float r0 = 0.70f * R;
    b.Lathe(c, { { 0.012f, H + 0.040f }, { r0 * 0.8f, H + 0.036f }, { r0 + 0.012f, H + 0.020f }, { r0 + 0.012f, H - 0.006f }, { r0 - 0.004f, H - 0.008f } }, 32);
    b.Lathe(c, { { r0 - 0.004f, -H + 0.008f }, { r0 + 0.012f, -H + 0.006f }, { r0 + 0.012f, -H - 0.018f }, { r0 * 0.75f, -H - 0.030f }, { 0.010f, -H - 0.032f } }, 32);
    Spike(b, c + V3(0, H + 0.036f, 0), V3(c.x, ceiling, c.z), 0.0038f, 0.0038f, 6);
    b.Lathe(V3(c.x, ceiling, c.z), { { 0.040f, 0.0f }, { 0.038f, -0.014f }, { 0.006f, -0.022f } }, 20);
    // The tassel.
    b.mat = PinkHide; b.NewPiece();
    b.Lathe(c, { { 0.004f, -H - 0.030f }, { 0.011f, -H - 0.044f }, { 0.011f, -H - 0.056f }, { 0.007f, -H - 0.062f }, { 0.015f, -H - 0.150f }, { 0.002f, -H - 0.152f } }, 14);
}
// A square one that stands on the floor.
inline void StandLantern(Builder& b, const V3& at)
{
    const float w = 0.115f, y0 = 0.11f, y1 = 0.66f;
    const Frame f{ at, V3(1, 0, 0), V3(0, 0, 1) };
    b.mat = Case; b.NewPiece(); Block(b, at + V3(0, 0.050f, 0), V3(w + 0.030f, 0.050f, w + 0.030f), 0.010f); Block(b, at + V3(0, y1 + 0.022f, 0), V3(w + 0.026f, 0.022f, w + 0.026f), 0.008f);
    for (int k = 0; k < 4; k++)
    {
        const float a = 0.5f * kPi * (float)k; const V3 n(std::sin(a), 0, std::cos(a)), s(std::cos(a), 0, -std::sin(a));
        const Frame q{ at, s, n };
        b.mat = SakuraPaper; b.NewPiece();
        b.Surface(6, 14, [&](float u, float v) { return q.At(Mix(-w, w, u), Mix(y0, y1, v), w - 0.004f); }, [&](float u, float v) { return P2{ (float)k + u, v }; }, [&](const V3&) { return n; });
        Beam(b, q.At(-w, y0 - 0.02f, w), q.At(-w, y1 + 0.01f, w), 0.020f, 0.020f, n, Case);
        for (float y : { y0 + 0.02f, y1 - 0.02f }) Beam(b, q.At(-w, y, w), q.At(w, y, w), 0.014f, 0.014f, n, Case);
        Beam(b, q.At(-w, Mix(y0, y1, 0.80f), w), q.At(w, Mix(y0, y1, 0.80f), w), 0.007f, 0.008f, n, Case);
    }
    (void)f;
}
inline void BuildSwords(Builder& b, const Hall& h)
{
    const Plot s = SwordPanel(h);
    const Frame f{ V3(h.hw - 0.060f, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) };
    const float mid = 0.5f * (s.z0 + s.z1), y0 = Mix(s.y0, s.y1, 0.36f), step = Min(0.125f, 0.075f * (s.y1 - s.y0));
    for (float e : { -0.26f, 0.26f })
    {
        b.mat = Case; b.NewPiece(); b.Box(f, mid + e - 0.022f, mid + e + 0.022f, y0 - 0.07f, y0 + 2 * step + 0.10f, 0, 0.022f, 0.08f);
        for (int k = 0; k < 3; k++) { const float y = y0 + step * (float)k - 0.012f; std::vector<V3> hook{ f.At(mid + e, y - 0.012f, 0.018f), f.At(mid + e, y - 0.020f, 0.050f), f.At(mid + e, y - 0.014f, 0.074f), f.At(mid + e, y + 0.012f, 0.084f) }; b.mat = Case; b.NewPiece(); b.Tube(Through(hook, 0.008f), false, 0.0075f, 7); }
    }
    for (int k = 0; k < 3; k++)
    {
        // A sheath and a wrapped hilt on one long curve, the guard between them.
        const float y = y0 + step * (float)k + 0.010f, half = 0.50f, guard = 0.235f;
        auto on = [&](float t) { return f.At(mid + half * t, y + 0.030f * t * t - 0.004f, 0.050f); };
        auto part = [&](float a, float e, float r, uint8_t which) { std::vector<V3> p; for (int q = 0; q <= 30; q++) p.push_back(on(Mix(a, e, (float)q / 30))); b.mat = Lacquer; b.NewPiece(); b.seed = which; Limbed(b, p, 14, [&](float, float, float a2) { const float c = std::cos(a2); return r * (0.72f + 0.28f * c * c); }); };
        const float g = 1 - 2 * guard;
        part(-1.0f, g - 0.012f, 0.0165f, (uint8_t)k); part(g + 0.012f, 1.0f, 0.0160f, (uint8_t)(8 + k));
        const V3 d = Norm(on(g + 0.01f) - on(g - 0.01f));
        b.mat = Brass; b.NewPiece(); b.mat = Gold; LatheOn(b, on(g), d, { { 0.004f, 0.005f }, { 0.034f, 0.004f }, { 0.037f, 0.0f }, { 0.034f, -0.004f }, { 0.004f, -0.005f } }, 28);
        for (float t : { -1.0f, 1.0f }) { const V3 e = Norm(on(t) - on(t * 0.98f)); LatheOn(b, on(t), e, { { 0.0175f, -0.030f }, { 0.0185f, -0.004f }, { 0.012f, 0.006f }, { 0.001f, 0.008f } }, 18); }
        // The cord tied round the sheath.
        b.mat = PinkHide; b.NewPiece(); for (float t : { 0.40f, 0.43f, 0.46f }) { std::vector<V3> p; for (int q = 0; q < 14; q++) { const float a = 2 * kPi * (float)q / 14; p.push_back(on(t - 0.02f) + V3(0.018f * std::cos(a), 0.018f * std::sin(a), 0)); } b.Tube(p, true, 0.0035f, 5); }
    }
    // The gate, on its shelf.
    const float ys = Mix(s.y0, s.y1, 0.165f) + 0.030f, tall = Min(0.34f, y0 - ys - 0.16f);
    b.mat = Case; b.NewPiece(); b.Box(f, s.z0 + 0.02f, s.z1 - 0.02f, ys - 0.012f, ys + 0.012f, 0, 0.190f, 0.08f);
    const float g = ys + 0.012f, d = 0.105f, w = 0.62f * tall;
    for (float e : { -1.0f, 1.0f })
    {
        b.mat = Lacquer; b.NewPiece(); b.seed = 16; Spike(b, f.At(mid + e * w, g, d), f.At(mid + e * 0.88f * w, g + tall, d), 0.0135f, 0.0115f, 16, 6);
        b.mat = Case; b.NewPiece(); Spike(b, f.At(mid + e * w, g, d), f.At(mid + e * 0.994f * w, g + 0.045f, d), 0.0165f, 0.0160f, 16);
    }
    auto bar = [&](float y, float reach, float rise, float r, uint8_t mat) { std::vector<V3> p; for (int q = 0; q <= 16; q++) { const float t = 2 * (float)q / 16 - 1; p.push_back(f.At(mid + reach * t, y + rise * t * t, d)); } b.mat = mat; b.NewPiece(); if (mat == Lacquer) b.seed = 16; Limbed(b, p, 12, [&](float, float, float a) { const float c = std::fabs(std::cos(a)), q = std::fabs(std::sin(a)); return r / Max(Max(c * 0.75f, q), 0.6f) * 0.75f; }); };
    bar(g + 0.74f * tall, 1.12f * w, 0.0f, 0.0125f, Lacquer); bar(g + 0.965f * tall, 1.26f * w, 0.020f, 0.0135f, Lacquer); bar(g + 1.035f * tall, 1.38f * w, 0.026f, 0.0150f, Case);
    b.mat = Lacquer; b.NewPiece(); b.seed = 16; Block(b, f.At(mid, g + 0.85f * tall, d), V3(0.012f, 0.10f * tall, 0.012f), 0.004f);
}
inline void HangScroll(Builder& b, const Frame& f, float mid, float y1, float wide, float tall, int which)
{
    auto at = [&](float s, float v) { return f.At(mid + s, y1 - tall * (1 - v), 0.022f + 0.012f * std::sin(kPi * v) + 0.003f * std::sin(9 * v + 5 * s)); };
    b.mat = ScrollArt; b.NewPiece(); b.seed = (uint8_t)which;
    b.Surface(12, 26, [&](float u, float v) { return at(Mix(-wide, wide, u), v); }, [&](float u, float v) { return P2{ 0.5f * ((float)which + Mix(0.004f, 0.996f, u)), Mix(0.002f, 0.998f, v) }; }, [&](const V3&) { return f.n; });
    for (int k = 0; k < 2; k++)
    {
        const V3 c = at(0, k ? 1.0f : 0.0f), e = f.s * (wide + 0.035f);
        b.mat = Case; b.NewPiece(); Spike(b, c - e, c + e, 0.0140f, 0.0140f, 16, 6);
        for (float s : { -1.0f, 1.0f }) { b.mat = Gold; b.NewPiece(); LatheOn(b, c + e * s, f.s * s, { { 0.016f, -0.004f }, { 0.019f, 0.006f }, { 0.017f, 0.020f }, { 0.001f, 0.025f } }, 16); }
    }
    b.mat = PinkHide; b.NewPiece();
    const V3 hook = f.At(mid, y1 + 0.13f, 0.014f);
    b.Tube({ at(-0.6f * wide, 1), hook, at(0.6f * wide, 1) }, false, 0.0030f, 5);
    b.mat = Gold; Block(b, hook, V3(0.007f, 0.010f, 0.007f), 0.003f);
}

// ------------------------------------------------------------------- the shell
inline void BuildWaifuCeiling(Builder& b, const Hall& h)
{
    const Plot t = WaifuTray(h);
    const float C = h.cornice, top = C + kWaifuTray;
    auto flat = [&](float x0, float x1, float z0, float z1, float y, uint8_t mat) { b.mat = mat; b.NewPiece(); b.seed = 0; b.Surface(std::max(2, (int)((x1 - x0) / 0.13f)), std::max(2, (int)((z1 - z0) / 0.13f)), [&](float u, float v) { return V3(Mix(x0, x1, u), y, Mix(z0, z1, v)); }, [&](float u, float v) { return P2{ Mix(x0, x1, u), Mix(z0, z1, v) }; }, [&](const V3&) { return V3(0, -1, 0); }); };
    flat(-h.hw, h.hw, h.zF, t.z0, C, Case); flat(-h.hw, h.hw, t.z1, h.zB, C, Case); flat(-h.hw, t.y0, t.z0, t.z1, C, Case); flat(t.y1, h.hw, t.z0, t.z1, C, Case);
    flat(t.y0, t.y1, t.z0, t.z1, top, NightPanel);
    // Its sides, with a moulded lip that hides nothing of the line below.
    const Frame up{ V3(0, C, 0), V3(1, 0, 0), V3(0, 1, 0) };
    (void)up;
    const V3 c[4] = { V3(t.y0, C, t.z0), V3(t.y1, C, t.z0), V3(t.y1, C, t.z1), V3(t.y0, C, t.z1) };
    for (int k = 0; k < 4; k++)
    {
        const V3 a = c[k], e = c[(k + 1) % 4], mid = V3(0, 0, 0.5f * (t.z0 + t.z1));
        b.mat = Case; b.NewPiece();
        b.Surface(std::max(2, (int)(Len(e - a) / 0.13f)), 3, [&](float u, float v) { return Mix(a, e, u) + V3(0, kWaifuTray * v, 0); }, [&](float u, float v) { return P2{ u * Len(e - a), v * kWaifuTray }; }, [&](const V3& p) { return V3(mid.x - p.x, 0, mid.z - p.z); });
        const V3 in = Norm(Cross(V3(0, 1, 0), e - a)) * (Dot(Cross(V3(0, 1, 0), e - a), mid - a) > 0 ? 1.0f : -1.0f);
        Beam(b, a + V3(0, 0.150f, 0) + in * 0.012f, e + V3(0, 0.150f, 0) + in * 0.012f, 0.030f, 0.050f, V3(0, 1, 0), Case);
        Beam(b, a + V3(0, 0.030f, 0) + in * 0.008f, e + V3(0, 0.030f, 0) + in * 0.008f, 0.022f, 0.030f, V3(0, 1, 0), Case);
    }
    // Small lamps in the border.
    for (int side = -1; side <= 1; side += 2) for (int k = 1; k < h.bays; k++)
    {
        const V3 p((float)side * (h.hw - 0.66f), C, h.zF + (float)k * h.bay);
        b.mat = Case; b.NewPiece(); b.Lathe(p, { { 0.056f, 0.0f }, { 0.054f, -0.007f }, { 0.040f, -0.009f }, { 0.036f, 0.004f } }, 28);
        b.mat = SakuraCove; b.NewPiece(); b.Lathe(p, { { 0.037f, -0.003f }, { 0.001f, -0.004f } }, 24);
    }
    // The branches: they lie in the tray, over a painted night.
    const float y = C + 0.215f;
    auto P = [&](float u, float v, float dy) { return V3(Mix(t.y0, t.y1, u), y + dy, Mix(t.z0, t.z1, v)); };
    const V3 down(0, -1, 0);
    CherryBranch(b, { P(0.00f, 0.03f, 0), P(0.13f, 0.07f, 0.02f), P(0.27f, 0.06f, -0.03f), P(0.42f, 0.12f, 0.01f), P(0.56f, 0.10f, 0.0f) }, 0.024f, 0.006f, down, 901);
    CherryBranch(b, { P(0.13f, 0.07f, 0.02f), P(0.20f, 0.13f, 0.0f), P(0.32f, 0.17f, -0.02f), P(0.40f, 0.24f, 0.0f) }, 0.014f, 0.004f, down, 902);
    CherryBranch(b, { P(1.00f, 0.13f, 0.01f), P(0.88f, 0.18f, -0.01f), P(0.76f, 0.17f, 0.02f), P(0.62f, 0.23f, 0.0f) }, 0.021f, 0.005f, down, 903);
    CherryBranch(b, { P(1.00f, 0.42f, 0.0f), P(0.87f, 0.38f, 0.01f), P(0.74f, 0.42f, -0.02f), P(0.60f, 0.38f, 0.0f), P(0.47f, 0.42f, 0.0f) }, 0.023f, 0.005f, down, 904);
    CherryBranch(b, { P(0.00f, 0.36f, 0.0f), P(0.10f, 0.42f, -0.01f), P(0.22f, 0.41f, 0.02f), P(0.35f, 0.48f, 0.0f) }, 0.020f, 0.005f, down, 905);
    CherryBranch(b, { P(0.00f, 0.72f, 0.0f), P(0.15f, 0.68f, 0.01f), P(0.30f, 0.73f, -0.02f), P(0.46f, 0.68f, 0.0f), P(0.60f, 0.72f, 0.0f) }, 0.023f, 0.005f, down, 906);
    CherryBranch(b, { P(1.00f, 0.88f, 0.0f), P(0.86f, 0.82f, 0.01f), P(0.72f, 0.86f, -0.02f), P(0.56f, 0.92f, 0.0f) }, 0.022f, 0.005f, down, 907);
}
inline void BuildWaifuShell(Builder& b, const Hall& h)
{
    const float C = h.cornice + 0.005f, G = h.floor - 0.03f;
    const Frame left{ V3(-h.hw, 0, 0), V3(0, 0, -1), V3(1, 0, 0) }, right{ V3(h.hw, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) }, back{ V3(0, 0, h.zB), V3(-1, 0, 0), V3(0, 0, -1) };
    auto sheet = [&](const Frame& f, float s0, float s1, float y0, float y1) { if (s1 - s0 < 1e-3f || y1 - y0 < 1e-3f) return; b.mat = Slat; b.NewPiece(); b.seed = 0; b.Panel(f, s0, s1, y0, y1, 0, false, 0.115f); };
    // A recess: its edges, back, top and foot.
    auto recess = [&](const Frame& f, float s0, float s1, float y0, float y1, float deep, uint8_t behind)
    {
        b.mat = behind; b.NewPiece(); b.seed = 0; b.Panel(f, s0, s1, y0, y1, -deep, false, 0.07f);
        b.mat = Case; b.NewPiece();
        b.Panel(Frame{ f.At(s0, 0, 0), f.n, f.s }, -deep, 0, y0, y1, 0, false, 0.07f); b.Panel(Frame{ f.At(s1, 0, 0), f.n, f.s * -1.0f }, -deep, 0, y0, y1, 0, false, 0.07f);
        b.Slab(f, s0, s1, -deep, 0, y0, 1, 0.07f); b.Slab(f, s0, s1, -deep, 0, y1, -1, 0.07f);
    };
    const Plot n = Niche(h), c = FigureCase(h), s = SwordPanel(h);
    sheet(left, -h.zB, -n.z1, G, C); sheet(left, -n.z0, -h.zF, G, C); sheet(left, -n.z1, -n.z0, G, n.y0); sheet(left, -n.z1, -n.z0, n.y1, C);
    sheet(right, h.zF, c.z0, G, C); sheet(right, c.z1, h.zB, G, C); sheet(right, c.z0, c.z1, G, c.y0); sheet(right, c.z0, c.z1, c.y1, C);
    sheet(back, -h.hw, h.hw, G, C);
    recess(left, -n.z1, -n.z0, n.y0, n.y1, kNicheDeep, NightPanel); recess(right, c.z0, c.z1, c.y0, c.y1, kCaseDeep, Case);

    // The niche's frame and plinth.
    {
        const float a = -n.z1, e = -n.z0, w = 0.050f;
        for (float q : { a - w, e + w }) Beam(b, left.At(q, n.y0 - w - 0.05f, 0.012f), left.At(q, n.y1 + w + 0.05f, 0.012f), 0.100f, 0.050f, left.n, Case);
        for (float y : { n.y0 - w, n.y1 + w }) Beam(b, left.At(a - 0.10f, y, 0.012f), left.At(e + 0.10f, y, 0.012f), 0.100f, 0.050f, left.n, Case);
        const V3 p = left.At(0.5f * (a + e), n.y0, -0.5f * kNicheDeep + 0.01f);
        b.mat = Case; b.NewPiece(); b.Lathe(p, { { 0.001f, 0.060f }, { 0.205f, 0.060f }, { 0.215f, 0.052f }, { 0.215f, 0.012f }, { 0.225f, 0.0f } }, 56);
        b.mat = SakuraPink; b.NewPiece(); std::vector<V3> ring; for (int k = 0; k < 56; k++) { const float t = 2 * kPi * (float)k / 56; ring.push_back(p + V3(0.219f * std::cos(t), 0.030f, 0.219f * std::sin(t))); } b.Tube(ring, true, 0.0055f, 6);
        b.mat = SakuraCove; b.NewPiece(); b.Lathe(V3(p.x + 0.10f, n.y1, p.z), { { 0.036f, -0.002f }, { 0.001f, -0.003f } }, 24);
        // A branch comes round the edge above her.
        const float k = kNicheDeep - 0.07f, x0 = -h.hw - k;
        CherryBranch(b, { V3(x0, n.y0 + 0.60f * (n.y1 - n.y0), n.z1 - 0.03f), V3(x0 + 0.02f, Mix(n.y0, n.y1, 0.80f), n.z1 - 0.10f), V3(x0 + 0.02f, n.y1 - 0.16f, n.z1 - 0.32f), V3(x0 + 0.02f, n.y1 - 0.10f, n.z0 + 0.22f) }, 0.013f, 0.004f, V3(1, 0, 0), 921, 0.075f, 0.030f);
    }
    // The case: posts, shelves, a lit strip over every cell, glass in front.
    {
        const float mid = 0.5f * (c.z0 + c.z1), cell = (c.y1 - c.y0) / 3;
        const float w = 0.034f;
        for (float q : { c.z0 - w, c.z1 + w }) Beam(b, right.At(q, c.y0 - 2 * w, 0.012f), right.At(q, c.y1 + 2 * w, 0.012f), 0.068f, 0.056f, right.n, Case);
        for (float y : { c.y0 - w, c.y1 + w }) Beam(b, right.At(c.z0 - 2 * w, y, 0.012f), right.At(c.z1 + 2 * w, y, 0.012f), 0.068f, 0.056f, right.n, Case);
        Beam(b, right.At(mid, c.y0, 0.004f), right.At(mid, c.y1, 0.004f), 0.018f, 0.018f, right.n, Case);
        for (int k = 1; k < 3; k++) { b.mat = Case; b.NewPiece(); b.Box(Frame{ right.At(0, 0, -kCaseDeep), right.s, right.n }, c.z0, c.z1, c.y0 + cell * (float)k - 0.010f, c.y0 + cell * (float)k + 0.010f, 0, kCaseDeep - 0.02f, 0.06f); }
        for (int k = 1; k <= 3; k++) { b.mat = SakuraShelf; b.NewPiece(); const float y = c.y0 + cell * (float)k - (k < 3 ? 0.010f : 0.0f); b.Tube({ right.At(c.z0 + 0.02f, y - 0.007f, -0.035f), right.At(c.z1 - 0.02f, y - 0.007f, -0.035f) }, false, 0.0065f, 8); }
        b.mat = ShowGlass; b.NewPiece(); b.Panel(right, c.z0, c.z1, c.y0, c.y1, -0.008f, false, 0.4f);
        for (float e : { -0.035f, 0.035f }) { b.mat = Steel; b.NewPiece(); Spike(b, right.At(mid + e, Mix(c.y0, c.y1, 0.45f), 0.016f), right.At(mid + e, Mix(c.y0, c.y1, 0.55f), 0.016f), 0.0045f, 0.0045f, 8); }
    }
    // The panel the cat and the swords hang on.
    b.mat = Case; b.NewPiece(); b.Box(right, s.z0, s.z1, s.y0, s.y1, 0, 0.060f, 0.10f);
    // Paper screens: a light behind them, a lattice before.
    for (const Screened& p : PaperScreens(h))
    {
        const Frame& f = p.left ? left : right;
        const float a = p.left ? -p.s1 : p.s0, e = p.left ? -p.s0 : p.s1;
        b.mat = Shoji; b.NewPiece(); b.seed = 0;
        b.Surface(std::max(3, (int)((e - a) / 0.10f)), 16, [&](float u, float v) { return f.At(Mix(a, e, u), Mix(p.y0, p.y1, v), 0.016f); }, [&](float u, float v) { return P2{ Mix(a, e, u), v }; }, [&](const V3&) { return f.n; });
        const int leaves = std::max(1, (int)std::lround((e - a) / 0.84f));
        const float wide = (e - a) / (float)leaves;
        for (int k = 0; k <= leaves; k++) { const float q = a + wide * (float)k; Beam(b, f.At(q, p.y0 - 0.03f, 0.026f), f.At(q, p.y1 + 0.03f, 0.026f), 0.050f, 0.044f, f.n, Case); }
        for (float y : { p.y0, p.y1 }) Beam(b, f.At(a - 0.02f, y, 0.028f), f.At(e + 0.02f, y, 0.028f), 0.054f, 0.046f, f.n, Case);
        const int rows = std::max(3, (int)std::lround((p.y1 - p.y0) / 0.29f));
        for (int k = 0; k < leaves; k++) for (int q = 1; q < 3; q++) { const float z = a + wide * ((float)k + (float)q / 3); Beam(b, f.At(z, p.y0, 0.022f), f.At(z, p.y1, 0.022f), 0.011f, 0.014f, f.n, Case); }
        for (int q = 1; q < rows; q++) { const float y = Mix(p.y0, p.y1, (float)q / rows); Beam(b, f.At(a, y, 0.021f), f.At(e, y, 0.021f), 0.011f, 0.014f, f.n, Case); }
    }
    // The back wall: a disc inside the rings of light, and a branch across it.
    {
        const float y = h.t0 + 2 * h.riser + Min(1.46f, 0.5f * (h.cornice - h.t0 - 2 * h.riser)), z = h.zB;
        b.mat = NightPanel; b.NewPiece(); b.seed = 1;
        b.Surface(56, 7, [&](float u, float v) { const float t = 2 * kPi * u; return V3(0.76f * v * std::cos(t), y + 0.76f * v * std::sin(t), z - 0.022f); }, [&](float u, float v) { const float t = 2 * kPi * u; return P2{ 0.76f * v * std::cos(t), 0.76f * v * std::sin(t) }; }, [&](const V3&) { return V3(0, 0, -1); });
        b.mat = Case; b.NewPiece(); LatheOn(b, V3(0, y, z), V3(0, 0, -1), { { 0.88f, 0.0f }, { 0.88f, 0.026f }, { 0.87f, 0.030f }, { 0.75f, 0.030f }, { 0.75f, 0.018f } }, 72);
        CherryBranch(b, { V3(1.12f, y - 0.42f, z - 0.060f), V3(0.70f, y - 0.14f, z - 0.085f), V3(0.30f, y + 0.02f, z - 0.070f), V3(-0.12f, y + 0.24f, z - 0.085f), V3(-0.52f, y + 0.26f, z - 0.070f) }, 0.022f, 0.005f, V3(0, 0, -1), 931, 0.080f, 0.036f);
        HangScroll(b, back, -Min(1.62f, h.hw - 0.75f), y + 0.72f, 0.30f, 1.32f, 1);
        HangScroll(b, back, Min(1.62f, h.hw - 0.75f), y + 0.72f, 0.30f, 1.32f, 0);
    }
    NeonScreen(b, h);
}

// What it adds to a recliner: pink wings, a blossom on its back, lines of light.
inline void BuildWaifuSeat(Builder& b, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back)
{
    const float w = 0.5f * (kSeatPitch - 0.23f);
    for (float e : { -1.0f, 1.0f })
    {
        b.mat = PinkHide; b.NewPiece();
        b.Cushion(V3(0.043f, 0.366f, 0.112f), 0.038f, 0.008f, 9, [&](const V3& p) { return back(p + V3(e * (w + 0.018f), 0.342f, 0.052f)); }, [&](const V3& p) { return -0.006f * std::exp(-std::pow((p.y - 0.140f) / 0.007f, 2.0f)); });
        b.Cushion(V3(0.040f, 0.050f, 0.300f), 0.036f, 0.010f, 5, [&](const V3& p) { return place(p + V3(e * (w - 0.040f), 0.4385f, -0.130f)); });
    }
    // The shell's own back, as BuildSeat has it.
    auto shell = [&](float x, float y, float d) { const float a = x / (w + 0.03f), c = (y - 0.33f) / 0.36f; return back(V3(x, y, 0.1770f + d + 0.022f * std::sqrt(Sat((1 - a * a) * (1 - c * c))))); };
    const V3 behind = back(V3(0, 0, 1)) - back(V3(0, 0, 0));
    const float ey = 0.505f;
    for (int k = 0; k < 5; k++)
    {
        const float an = 0.5f * kPi + 2 * kPi * (float)k / 5, c = std::cos(an), s = std::sin(an), R = 0.066f;
        b.mat = Emblem; b.NewPiece();
        b.Surface(8, 8, [&](float u, float v)
        {
            const float t = 2 * u - 1, wide = 0.40f * R * std::pow(Max(std::sin(kPi * std::pow(0.06f + 0.86f * v, 0.86f)), 0.0f), 0.72f), notch = 0.13f * R * Smooth(0.75f, 1.0f, v) * (1 - std::fabs(t));
            const float q = R * (0.09f + 0.91f * v) - notch, o = t * wide;
            return shell(c * q - s * o, ey + s * q + c * o, 0.0012f + 0.0034f * (1 - t * t) * std::sqrt(Sat(4 * v * (1.02f - v))));
        }, [&](float u, float v) { return P2{ 2 * u - 1, v }; }, [&](const V3&) { return behind; });
    }
    auto tube = [&](const std::vector<V3>& p, bool closed, uint8_t mat, float r) { b.mat = mat; b.NewPiece(); b.Tube(p, closed, r, 7); };
    b.mat = Gold; b.NewPiece(); b.Cushion(V3(0.0075f, 0.0075f, 0.0030f), 0.0029f, 0, 2, [&](const V3& p) { return shell(p.x, ey + p.y, 0.0030f + p.z); });
    // A line across its foot, and the glow of that on the leather.
    std::vector<V3> p;
    for (int k = 0; k <= 12; k++) { const float x = Mix(-0.27f, 0.27f, (float)k / 12), a = x / (w + 0.028f); p.push_back(place(V3(x, 0.115f, 0.3505f + 0.010f * std::sqrt((1 - a * a) * 0.63f)))); }
    tube(p, false, SakuraPink, 0.0085f);
    b.mat = Halo; b.NewPiece(); b.seed = 0;
    b.Surface(14, 12, [&](float u, float v) { const float hx = w + 0.010f, x = Mix(-hx, hx, u), y = Mix(0.075f, 0.375f, v), a = x / (w + 0.03f), c = (y - 0.225f) / 0.185f, in = Max(Max(std::fabs(x) - (hx - 0.022f), y - 0.353f), 0.0f); return place(V3(x, y, 0.3545f + 0.010f * std::sqrt(Sat((1 - a * a) * (1 - c * c))) - 9.0f * in * in)); },
              [&](float u, float v) { const float x = Mix(-(w + 0.010f), w + 0.010f, u); return P2{ std::hypot(Max(std::fabs(x) - 0.27f, 0.0f), Mix(0.075f, 0.375f, v) - 0.115f), 0 }; }, [&](const V3&) { return behind; });
    for (int side = -1; side <= 1; side += 2)
    {
        if (side > 0 && col != kSeatsPerRow - 1) continue;
        const float ax = (float)side * 0.5f * kSeatPitch, X = 0.114f, Z = 0.421f, rr = 0.035f;
        // Round the pad's foot, and down the arm's two ends.
        p.clear();
        for (int k = 0; k < 4; k++)
        {
            for (int q = 0; q <= 5; q++) { const float a = 0.5f * kPi * ((float)k + (float)q / 5), cx = (k == 0 || k == 3 ? 1.0f : -1.0f) * (X - rr), cz = (k < 2 ? 1.0f : -1.0f) * (Z - rr); p.push_back(place(V3(ax + cx + rr * std::cos(a), 0.531f, -0.040f + cz + rr * std::sin(a)))); }
            if (k % 2) for (int q = 1; q < 6; q++) p.push_back(place(V3(ax + (k == 1 ? -X : X), 0.531f, -0.040f + (k == 1 ? 1.0f : -1.0f) * Mix(Z - rr, -(Z - rr), (float)q / 6))));
        }
        tube(p, true, SakuraPink, 0.0075f);
        for (float z : { 0.3835f, -0.4535f }) for (float e : { -0.080f, 0.080f }) { p.clear(); for (int k = 0; k <= 6; k++) p.push_back(place(V3(ax + e, Mix(0.085f, 0.520f, (float)k / 6), z - (z > 0 ? 0.0065f : -0.0065f)))); tube(p, false, SakuraPink, 0.0065f); }
    }
}

struct CaseCell { V3 p; float tall; int kind, tress; bool ears; };
inline std::vector<CaseCell> CaseCells(const Hall& h)
{
    const Plot c = FigureCase(h);
    const float cell = (c.y1 - c.y0) / 3;
    static const int kind[6] = { 1, 2, 3, 4, 5, 6 }, tress[6] = { TressTails, TressLong, TressBun, TressTails, TressBob, TressLong };
    static const bool ears[6] = { false, true, false, true, true, false };
    std::vector<CaseCell> v;
    for (int k = 0; k < 6; k++) v.push_back({ V3(h.hw + 0.5f * kCaseDeep + 0.005f, c.y0 + cell * (float)(k / 2) + (k > 1 ? 0.010f : 0.0f), Mix(c.z0, c.z1, k % 2 ? 0.75f : 0.25f)), Min(0.70f, cell - 0.13f), kind[k], tress[k], ears[k] });
    return v;
}
inline void BuildWaifu(Builder& b, const Hall& h)
{
    BuildWaifuShell(b, h);
    BuildWaifuCeiling(b, h);
    BuildFloor(b, h);
    for (const Run& r : WaifuRuns(h)) Strip(b, r);
    // The cat.
    {
        const Plot s = SwordPanel(h);
        const float mid = 0.5f * (s.z0 + s.z1), y = Mix(s.y0, s.y1, 0.825f), size = Min(0.34f, 0.150f * (s.y1 - s.y0));
        for (const auto& stroke : CatStrokes())
        {
            Run r; r.closed = stroke.second; r.n = V3(-1, 0, 0); r.mat = SakuraPink; r.r = 0.0095f; r.wa = r.wb = 0.045f;
            for (const P2& p : stroke.first) r.p.push_back(V3(h.hw - 0.062f, y + size * p.b, mid + size * p.a));
            Strip(b, r);
        }
    }
    BuildSwords(b, h);
    for (const V3& p : HangingLanterns(h)) HangLantern(b, p, h.cornice);
    for (const V3& p : FloorLanterns(h)) StandLantern(b, p);
    for (int side = -1; side <= 1; side += 2) BuildTower(b, TowerAt(h, side), Min(1.32f, h.cornice - h.floor - 0.6f), SakuraPink, SakuraViolet);
    {
        const float y = h.FloorAt(h.hw, ScrollMiddle(h));
        const float tall = Min(1.62f, h.cornice - y - 0.62f);
        HangScroll(b, Frame{ V3(h.hw, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) }, ScrollMiddle(h), h.cornice - 0.32f, 0.26f * tall, tall, 0);
    }
    // Those in the case, and she in the niche.
    std::array<Figure, 8> made;
    const Figure tallOne = MakeFigure(TressLong, true, 0.0062f);
    for (const CaseCell& c : CaseCells(h))
    {
        Figure& f = made[(size_t)(c.tress * 2 + (c.ears ? 1 : 0))];
        if (f.skin.p.empty()) f = MakeFigure(c.tress, c.ears, 0.0125f);
        b.mat = Case; b.NewPiece(); b.Lathe(c.p, { { 0.001f, 0.016f }, { 0.094f, 0.016f }, { 0.098f, 0.012f }, { 0.100f, 0.0f } }, 36);
        const float turn = 0.35f * (2 * Hash01((uint32_t)c.kind, 941) - 1);
        StampFigure(b, f, Facing(c.p + V3(0, 0.014f, 0), Norm(V3(-1, 0, turn - 0.15f)), c.tall / 1.76f), c.kind);
    }
    {
        const Plot n = Niche(h);
        StampFigure(b, tallOne, Facing(V3(-h.hw - 0.5f * kNicheDeep + 0.01f, n.y0 + 0.058f, 0.5f * (n.z0 + n.z1)), Norm(V3(1, 0, -0.22f)), StatueTall(h)), 0);
    }
    // Two great branches lean in over the aisles, high up.
    const float y = h.cornice, x = h.hw;
    CherryBranch(b, { V3(-x + 0.02f, y - 0.62f, h.zF + 2.05f), V3(-x + 0.10f, y - 0.36f, h.zF + 2.25f), V3(-x + 0.24f, y - 0.20f, h.zF + 2.62f), V3(-x + 0.44f, y - 0.17f, h.zF + 3.05f), V3(-x + 0.66f, y - 0.24f, h.zF + 3.50f), V3(-x + 0.80f, y - 0.30f, h.zF + 3.95f) }, 0.030f, 0.006f, Norm(V3(0.6f, -0.7f, 0.2f)), 911, 0.060f, 0.046f);
    CherryBranch(b, { V3(x - 0.02f, y - 0.52f, h.zB - 0.40f), V3(x - 0.10f, y - 0.28f, h.zB - 0.70f), V3(x - 0.28f, y - 0.16f, h.zB - 1.15f), V3(x - 0.50f, y - 0.14f, h.zB - 1.60f) }, 0.028f, 0.006f, Norm(V3(-0.6f, -0.7f, -0.2f)), 912, 0.060f, 0.046f);
    CherryBranch(b, { V3(-x + 0.02f, y - 0.56f, h.zB - 0.35f), V3(-x + 0.10f, y - 0.30f, h.zB - 0.62f), V3(-x + 0.30f, y - 0.19f, h.zB - 1.10f), V3(-x + 0.62f, y - 0.20f, h.zB - 1.70f), V3(-x + 0.98f, y - 0.30f, h.zB - 2.20f), V3(-x + 1.30f, y - 0.34f, h.zB - 2.75f) }, 0.028f, 0.006f, Norm(V3(0.6f, -0.7f, -0.2f)), 913, 0.060f, 0.046f);
    // Petals that have come down.
    for (uint32_t k = 0; k < 230; k++)
    {
        const float px = (k & 1 ? 1.0f : -1.0f) * Mix(AisleAt(h) + 0.05f, h.hw - 0.05f, Hash01(k, 951)), pz = Mix(h.zF + 0.8f, h.zB - 0.1f, Hash01(k, 952)), a = 6.2832f * Hash01(k, 953);
        bool edge = false;
        for (int q = 0; q < kRows; q++) edge = edge || (pz > h.Edge(q, px) - 0.70f && pz < h.Edge(q, px) + 0.05f);
        if (edge) continue;
        b.mat = SakuraPetal; b.NewPiece(); OnePetal(b, V3(px, h.FloorAt(px, pz) + 0.004f, pz), V3(0, 1, 0), V3(std::cos(a), 0, std::sin(a)), 0.026f, 0.15f);
    }
}

// All that light as patches, for the bake.
inline std::vector<Glow> WaifuGlows(const Hall& h)
{
    std::vector<Glow> g;
    auto hue = [](uint8_t mat) { return mat == SakuraViolet ? kViolet * 2.6f : (mat == SakuraCove ? kCoral * 3.4f : kSakura * 3.6f); };
    for (const Run& r : WaifuRuns(h))
    {
        const size_t n = r.p.size();
        // (A ring's short sides are taken together.)
        if (n > 40) { for (size_t k = 0; k < n; k += 6) g.push_back({ r.p[k] + r.n * 0.06f, r.n, 0.0235f * 0.40f, 0, hue(r.mat) }); continue; }
        for (size_t k = 0; k < (r.closed ? n : n - 1); k++)
        {
            const V3 a = r.p[k], e = r.p[(k + 1) % n], d = e - a;
            const float l = Len(d);
            if (l < 0.10f) continue;
            const int cuts = std::max(1, (int)std::lround(l / 0.62f));
            const bool along = std::fabs(d.z) > 0.95f * l;
            for (int q = 0; q < cuts; q++) g.push_back({ Mix(a, e, ((float)q + 0.5f) / cuts) + r.n * 0.055f, r.n, 0.0235f * l / (float)cuts, along ? l / (float)cuts : 0.0f, hue(r.mat) });
        }
    }
    const Plot t = WaifuTray(h), s = SwordPanel(h), n = Niche(h);
    // The cove throws as much up into the tray.
    for (int k = 0; k < 12; k++)
    {
        const float z = Mix(t.z0, t.z1, ((float)(k / 2) + 0.5f) / 6);
        g.push_back({ V3(k & 1 ? t.y1 - 0.07f : t.y0 + 0.07f, h.cornice + 0.02f, z), V3(0, 0, 0), 0.030f, (t.z1 - t.z0) / 6, kCoral * 1.5f + kSakura * 1.2f });
    }
    g.push_back({ V3(h.hw - 0.20f, Mix(s.y0, s.y1, 0.825f), 0.5f * (s.z0 + s.z1)), V3(-1, 0, 0), 0.050f, 0.35f, kSakura * 3.0f });
    for (const V3& p : HangingLanterns(h)) for (float y : { -0.10f, 0.10f }) for (float e : { -1.0f, 1.0f }) g.push_back({ p + V3(0, y, 0.150f * e), V3(0, 0, 0), 0.015f, 0, kLantern * 1.0f });
    for (const V3& p : FloorLanterns(h)) for (int k = 0; k < 4; k++) { const float a = 0.5f * kPi * (float)k; const V3 q(std::sin(a), 0, std::cos(a)); g.push_back({ p + q * 0.16f + V3(0, 0.38f, 0), q, 0.040f, 0, kLantern * 1.2f }); }
    for (const Screened& p : PaperScreens(h))
    {
        const int cuts = std::max(1, (int)std::lround((p.s1 - p.s0) / 0.7f));
        const float x = p.left ? -h.hw + 0.09f : h.hw - 0.09f;
        for (int k = 0; k < cuts; k++) for (int q = 0; q < 3; q++) g.push_back({ V3(x, Mix(p.y0, p.y1, ((float)q + 0.5f) / 3), Mix(p.s0, p.s1, ((float)k + 0.5f) / cuts)), V3(p.left ? 1.0f : -1.0f, 0, 0), 0.10f, (p.s1 - p.s0) / (float)cuts, Mix(kSakura * 1.1f + V3(0.10f, 0.12f, 0.10f), kViolet * 0.9f, (float)q / 2) * 0.62f });
    }
    // In the case, a strip over every cell; in the niche, a lamp over her and pink from below.
    for (const CaseCell& c : CaseCells(h)) g.push_back({ V3(h.hw + 0.055f, c.p.y + (FigureCase(h).y1 - FigureCase(h).y0) / 3 - 0.060f, c.p.z), V3(0, 0, 0), 0.016f, 0.45f, V3(1.0f, 0.62f, 0.86f) * 2.1f });
    const float mid = 0.5f * (n.z0 + n.z1);
    for (float e : { -0.30f, 0.30f }) g.push_back({ V3(-h.hw + 0.02f, n.y1 - 0.06f, mid + e), Norm(V3(-0.35f, -1, -0.5f * e)), 0.030f, 0, V3(1.0f, 0.66f, 0.62f) * 4.2f });
    g.push_back({ V3(-h.hw + 0.10f, n.y0 + 0.50f, n.z0 - 0.05f), V3(0, 0, 0), 0.020f, 0, kSakura * 1.8f }); g.push_back({ V3(-h.hw + 0.10f, n.y0 + 0.90f, n.z1 + 0.05f), V3(0, 0, 0), 0.020f, 0, kViolet * 1.5f });
    for (int side = -1; side <= 1; side += 2)
    {
        const V3 p = TowerAt(h, side); const float tall = Min(1.32f, h.cornice - h.floor - 0.6f);
        g.push_back({ p + V3(0, 0.63f * tall, 0.22f), V3(0, 0, 1), 0.013f, 0, kSakura * 2.3f }); g.push_back({ p + V3(0, 0.37f * tall, 0.22f), V3(0, 0, 1), 0.008f, 0, kViolet * 1.6f });
    }
    // The seats' lines.
    for (int row = 0; row < kRows; row++) for (int col = 0; col < kSeatsPerRow; col++)
    {
        const float an = (float)(col - kSeatsPerRow / 2) * kSeatPitch / kRowRadius, ca = std::cos(an), sa = std::sin(an);
        const V3 c(h.cx + kRowRadius * sa, h.t0 + (float)row * h.riser, h.z0 + (float)row * h.pitch - kRowRadius * (1 - ca)), q(sa, 0, ca);
        g.push_back({ c + q * 0.47f + V3(0, 0.13f, 0), q, 0.013f, 0, kSakura * 3.0f });
        g.push_back({ c + V3(-0.47f * ca, 0.64f, 0.47f * sa), V3(0, 1, 0), 0.010f, 0.5f, kSakura * 2.2f });
    }
    return g;
}

// ------------------------------------------------------------------- its textures
inline Texel PlushTexel(float u, float v)
{
    // The carpet: short plush in smoky violet, combed this way and that.
    const float tuft = TileNoise(u * 260, v * 260, 260, 260, 4101), comb = TileFbm(u, v, 5, 5, 4, 4103), wool = TileFbm(u, v, 48, 48, 3, 4107);
    return { V3(0.128f, 0.092f, 0.140f) * ((0.62f + 0.60f * tuft) * (0.70f + 0.60f * comb)), 0.06f, 0.20f + 0.60f * tuft + 0.20f * wool };
}
// The two scrolls, side by side; each is one across and two up.
struct Brush
{
    V3 c; float soft = 0.0030f;
    void Over(const V3& with, float d, float a = 1) { c = Mix(c, with, a * Smooth(soft, -soft, d)); }
    void Line(const V3& with, float d, float w, float a = 1) { Over(with, std::fabs(d) - w, a); }
};
inline float Oval(float x, float y, float cx, float cy, float rx, float ry) { const float a = (x - cx) / rx, b = (y - cy) / ry, k = std::hypot(a, b), g = std::hypot(a / rx, b / ry); return k < 1e-4f ? -Min(rx, ry) : k * (k - 1) / Max(g, 1e-4f); }
inline float Stroke(float x, float y, float ax, float ay, float bx, float by, float r0, float r1)
{
    const float dx = bx - ax, dy = by - ay, t = Sat(((x - ax) * dx + (y - ay) * dy) / Max(dx * dx + dy * dy, 1e-9f));
    return std::hypot(x - ax - t * dx, y - ay - t * dy) - Mix(r0, r1, t);
}
inline float Bend(float x, float y, float ax, float ay, float mx, float my, float bx, float by, float r0, float r1)
{
    float d = 9; float px = ax, py = ay, pr = r0;
    for (int k = 1; k <= 7; k++) { const float t = (float)k / 7, qx = Mix(Mix(ax, mx, t), Mix(mx, bx, t), t), qy = Mix(Mix(ay, my, t), Mix(my, by, t), t), r = Mix(r0, r1, t); d = Min(d, Stroke(x, y, px, py, qx, qy, pr, r)); px = qx; py = qy; pr = r; }
    return d;
}
inline float Bloom(float x, float y, float cx, float cy, float r, float turn)
{
    const float dx = x - cx, dy = y - cy, q = std::hypot(dx, dy);
    if (q > 1.2f * r) return q - 1.1f * r;
    const float a = (std::atan2(dy, dx) + turn) * 5 / (2 * kPi), e = std::fabs(a - std::floor(a) - 0.5f) * 2;         // 0 on a petal's middle, 1 between two
    return q - r * (0.42f + 0.58f * std::pow(Max(1 - e * e, 0.0f), 0.45f) - 0.16f * Smooth(0.22f, 0.0f, e));
}
inline void PaintBloom(Brush& b, float x, float y, float cx, float cy, float r, float turn, const V3& tone, const V3& heart)
{
    if (std::hypot(x - cx, y - cy) > 1.3f * r) return;
    const float d = Bloom(x, y, cx, cy, r, turn), q = std::hypot(x - cx, y - cy) / r;
    b.Over(Mix(heart, tone, Smooth(0.05f, 0.75f, q)), d);
    b.Line(heart, d, 0.0016f, 0.55f);
    const float a = (std::atan2(y - cy, x - cx) + turn) * 15 / (2 * kPi);
    if (q < 0.46f) b.Over(V3(0.55f, 0.05f, 0.10f), (std::fabs(a - std::floor(a) - 0.5f) - 0.10f) * q * r * 0.4f, 0.8f);
    b.Over(V3(0.95f, 0.62f, 0.16f), q * r - 0.11f * r);
}
inline V3 PaintLady(float x, float y)
{
    Brush b;
    const V3 paper(0.800f, 0.600f, 0.560f), pink(0.860f, 0.300f, 0.370f), pale(0.930f, 0.700f, 0.700f), skin(0.900f, 0.640f, 0.520f), shade(0.760f, 0.400f, 0.340f), ink(0.018f, 0.012f, 0.022f), red(0.520f, 0.020f, 0.045f), gold(0.700f, 0.400f, 0.100f), white(0.90f, 0.84f, 0.82f);
    b.c = Mix(paper, pale, 0.5f + 0.5f * std::sin(3 * y + 1.5f * x)) * (0.94f + 0.12f * TileFbm(x + 0.5f, 0.5f * y, 30, 60, 3, 4201));
    b.Over(V3(0.93f, 0.66f, 0.60f), std::hypot(x + 0.12f, y - 1.52f) - 0.30f, 0.7f);          // a pale sun
    // Branches behind her.
    const V3 bark(0.110f, 0.045f, 0.050f);
    b.Over(bark, Bend(x, y, 0.52f, 1.62f, 0.22f, 1.78f, -0.30f, 1.72f, 0.018f, 0.004f)); b.Over(bark, Bend(x, y, 0.20f, 1.745f, 0.05f, 1.86f, -0.12f, 1.88f, 0.008f, 0.003f)); b.Over(bark, Bend(x, y, -0.52f, 0.92f, -0.40f, 1.12f, -0.38f, 1.36f, 0.012f, 0.003f));
    static const float flower[16][3] = { { 0.40f, 1.70f, 0.062f }, { 0.27f, 1.78f, 0.050f }, { 0.12f, 1.73f, 0.058f }, { -0.02f, 1.80f, 0.044f }, { -0.16f, 1.72f, 0.052f }, { -0.30f, 1.74f, 0.040f }, { 0.03f, 1.89f, 0.040f }, { -0.11f, 1.88f, 0.034f }, { -0.42f, 1.08f, 0.050f }, { -0.39f, 1.22f, 0.044f }, { -0.38f, 1.37f, 0.034f }, { 0.44f, 1.56f, 0.040f }, { 0.36f, 1.24f, 0.026f }, { -0.27f, 1.54f, 0.022f }, { 0.42f, 1.02f, 0.024f }, { -0.44f, 1.64f, 0.030f } };
    for (int k = 0; k < 16; k++) PaintBloom(b, x, y, flower[k][0], flower[k][1], flower[k][2], 1.7f * (float)k, V3(0.95f, 0.62f, 0.66f), V3(0.80f, 0.16f, 0.26f));
    // Her hair, behind: gathered up, with a long fall over one shoulder.
    b.Over(ink, Oval(x, y, 0.02f, 1.385f, 0.205f, 0.205f)); b.Over(ink, Oval(x, y, 0.10f, 1.575f, 0.120f, 0.085f)); b.Over(ink, Oval(x, y, -0.03f, 1.555f, 0.085f, 0.060f));
    b.Over(ink, Bend(x, y, 0.17f, 1.36f, 0.27f, 1.10f, 0.20f, 0.78f, 0.060f, 0.012f)); b.Over(ink, Bend(x, y, -0.14f, 1.34f, -0.20f, 1.18f, -0.16f, 1.02f, 0.036f, 0.004f));
    // Throat and shoulders of the kimono.
    b.Over(shade, Max(std::fabs(x - 0.005f) - 0.062f, std::fabs(y - 1.14f) - 0.12f)); b.Over(skin, Max(std::fabs(x + 0.010f) - 0.050f, std::fabs(y - 1.12f) - 0.12f));
    const float slope = 1.075f - 1.05f * std::pow(Max(std::fabs(x) - 0.05f, 0.0f), 1.25f), body = Max(y - slope, std::fabs(x) - (0.345f + 0.14f * Smooth(0.95f, 0.45f, y)));
    b.Over(white, body);
    // Its cloth: white over red, with blossoms, darker in the folds.
    if (body < 0.01f)
    {
        const float hem = Smooth(0.78f, 0.12f, y + 0.18f * std::sin(5 * x + 1));
        b.Over(Mix(V3(0.900f, 0.720f, 0.700f), red, hem), body);
        for (int k = 0; k < 26; k++) { const float fx = -0.46f + 0.92f * Hash01((uint32_t)k, 4211), fy = 0.08f + 0.88f * Hash01((uint32_t)k, 4212), fr = 0.026f + 0.034f * Hash01((uint32_t)k, 4213); Brush t = b; PaintBloom(t, x, y, fx, fy, fr, 6 * Hash01((uint32_t)k, 4214), k % 3 ? V3(0.92f, 0.42f, 0.48f) : V3(0.93f, 0.80f, 0.74f), k % 3 ? V3(0.55f, 0.02f, 0.07f) : V3(0.75f, 0.24f, 0.22f)); if (body < 0) b.c = t.c; }
        for (int e = -1; e <= 1; e += 2) { b.Line(red * 0.5f, Bend(x, y, (float)e * 0.27f, 0.95f, (float)e * 0.20f, 0.72f, (float)e * 0.26f, 0.42f, 0, 0), 0.0035f, 0.7f); b.Line(red * 0.5f, Bend(x, y, (float)e * 0.38f, 0.74f, (float)e * 0.30f, 0.46f, (float)e * 0.36f, 0.16f, 0, 0), 0.0030f, 0.6f); }
        b.Line(ink, body, 0.0028f, 0.8f);
    }
    // The V of skin, the collars, the sash.
    b.Over(skin, Max(std::fabs(x) - 0.42f * (y - 0.93f), y - 1.10f));
    for (int k = 0; k < 2; k++) { const float w = 0.024f - 0.004f * (float)k, o = 0.030f * (float)k; b.Over(k ? red : white, Stroke(x, y, 0.105f + o, 1.085f - 0.5f * o, -0.045f + 1.4f * o, 0.80f, w, w)); b.Over(k ? red : white, Stroke(x, y, -0.105f - o, 1.085f - 0.5f * o, 0.055f - 0.4f * o, 0.80f, w, w)); b.Line(ink, Stroke(x, y, -0.105f - o, 1.085f - 0.5f * o, 0.055f - 0.4f * o, 0.80f, w, w), 0.0016f, 0.7f); }
    const float sash = Max(std::fabs(y - 0.655f - 0.02f * std::cos(3 * x)) - 0.135f, std::fabs(x) - 0.225f);
    if (sash < 0.01f)
    {
        const float qx = 14 * x + 14 * y, qy = 14 * x - 14 * y, weave = Max(std::fabs(qx - std::floor(qx) - 0.5f), std::fabs(qy - std::floor(qy) - 0.5f));
        b.Over(Mix(V3(0.050f, 0.018f, 0.040f), gold, Smooth(0.40f, 0.46f, weave)), sash); b.Over(red, Max(std::fabs(y - 0.665f) - 0.017f, std::fabs(x) - 0.225f)); b.Over(gold, Oval(x, y, 0, 0.665f, 0.030f, 0.026f)); b.Line(ink, sash, 0.0024f, 0.8f);
    }
    // Sleeves crossed below, and her hand with a fan.
    for (int e = 1; e >= -1; e -= 2)
    {
        const float fx = (float)e;
        const float sleeve = Min(Bend(x, y, fx * 0.36f, 0.72f, fx * 0.34f, 0.42f, fx * 0.03f, 0.44f, 0.085f, 0.058f), Max(Oval(x, y, fx * 0.20f, 0.27f, 0.165f, 0.215f), y - 0.44f));
        b.Over(Mix(V3(0.92f, 0.76f, 0.73f), red, Smooth(0.46f, 0.10f, y)), sleeve);
        for (int k = 0; k < 6; k++) { Brush t = b; PaintBloom(t, x, y, fx * (0.10f + 0.24f * Hash01((uint32_t)k, 4221 + (uint32_t)(e + 1))), 0.14f + 0.46f * Hash01((uint32_t)k, 4231 + (uint32_t)(e + 1)), 0.040f, (float)k, V3(0.94f, 0.55f, 0.58f), V3(0.70f, 0.08f, 0.14f)); if (sleeve < 0) b.c = t.c; }
        b.Line(ink, sleeve, 0.0026f, 0.85f);
    }
    b.Over(skin, Oval(x, y, 0.015f, 0.455f, 0.050f, 0.030f)); for (int k = 0; k < 4; k++) b.Line(shade, Stroke(x, y, -0.025f, 0.468f - 0.012f * (float)k, 0.030f, 0.470f - 0.012f * (float)k, 0, 0), 0.0013f, 0.8f);
    {
        const float dx = x + 0.02f, dy = y - 0.455f, r = std::hypot(dx, dy), a = std::atan2(dy, dx), fan = Max(Max(r - 0.27f, 0.09f - r), Max(1.05f - a, a - 2.75f) * r);
        b.Over(Mix(V3(0.93f, 0.70f, 0.60f), V3(0.70f, 0.08f, 0.16f), Smooth(0.12f, 0.27f, r)), fan); b.Line(gold, fan, 0.0035f); if (fan < 0) { const float s = a * 9.4f; b.Line(V3(0.40f, 0.05f, 0.07f), (std::fabs(s - std::floor(s) - 0.5f)) * r * 0.10f, 0.0012f, 0.7f); }
    }
    // Her face, turned a little to one side.
    const float face = Min(Oval(x, y, 0.000f, 1.345f, 0.133f, 0.140f), Oval(x, y, -0.010f, 1.262f, 0.076f, 0.088f));
    b.Over(skin, face); b.Over(V3(0.88f, 0.46f, 0.42f), Oval(x, y, -0.085f, 1.283f, 0.034f, 0.018f), 0.45f); b.Over(V3(0.88f, 0.46f, 0.42f), Oval(x, y, 0.070f, 1.283f, 0.034f, 0.018f), 0.45f);
    for (int e = -1; e <= 1; e += 2)
    {
        const float cx = -0.010f + 0.063f * (float)e, cy = 1.328f, eye = Oval(x, y, cx, cy, 0.031f, 0.034f);
        b.Over(V3(0.93f, 0.90f, 0.90f), Max(eye, y - cy - 0.024f));
        const float iris = Max(Oval(x, y, cx - 0.004f, cy - 0.002f, 0.0205f, 0.030f), y - cy - 0.024f);
        b.Over(Mix(V3(0.62f, 0.20f, 0.12f), V3(0.080f, 0.018f, 0.028f), Smooth(cy - 0.025f, cy + 0.020f, y)), iris); b.Over(ink, Oval(x, y, cx - 0.004f, cy, 0.0085f, 0.014f)); b.Over(white, Oval(x, y, cx - 0.012f, cy + 0.011f, 0.0065f, 0.0080f)); b.Over(white, Oval(x, y, cx + 0.004f, cy - 0.015f, 0.0035f, 0.0040f), 0.8f);
        b.Over(ink, Bend(x, y, cx - 0.034f * (float)e, cy + 0.010f, cx, cy + 0.046f, cx + 0.036f * (float)e, cy + 0.006f, 0.0035f, 0.0055f)); b.Over(ink, Stroke(x, y, cx + 0.034f * (float)e, cy + 0.010f, cx + 0.046f * (float)e, cy + 0.020f, 0.004f, 0.001f));
        b.Over(V3(0.07f, 0.03f, 0.04f), Bend(x, y, cx - 0.026f * (float)e, cy + 0.058f, cx, cy + 0.070f, cx + 0.034f * (float)e, cy + 0.055f, 0.0026f, 0.0014f));
    }
    b.Line(shade, Stroke(x, y, -0.018f, 1.277f, -0.013f, 1.270f, 0, 0), 0.0022f, 0.8f);
    b.Over(V3(0.66f, 0.040f, 0.070f), Oval(x, y, -0.012f, 1.229f, 0.0175f, 0.0065f)); b.Line(V3(0.25f, 0.01f, 0.03f), Stroke(x, y, -0.030f, 1.230f, 0.006f, 1.230f, 0, 0), 0.0012f);
    // The fringe, swept across; locks at her cheeks; pins and flowers.
    b.Over(ink, Max(Oval(x, y, 0.010f, 1.440f, 0.150f, 0.085f), 1.392f + 0.032f * std::fabs(std::sin(22 * x + 0.6f)) - y));
    b.Over(ink, Bend(x, y, -0.125f, 1.43f, -0.150f, 1.32f, -0.112f, 1.19f, 0.022f, 0.003f)); b.Over(ink, Bend(x, y, 0.135f, 1.43f, 0.150f, 1.32f, 0.118f, 1.17f, 0.022f, 0.003f));
    for (int k = 0; k < 7; k++) b.Line(V3(0.16f, 0.09f, 0.15f), Bend(x, y, -0.10f + 0.035f * (float)k, 1.46f, -0.03f + 0.030f * (float)k, 1.53f, 0.06f + 0.018f * (float)k, 1.565f, 0, 0), 0.0013f, 0.55f);
    b.Over(gold, Stroke(x, y, -0.02f, 1.600f, 0.255f, 1.515f, 0.0042f, 0.0042f)); b.Over(red, Oval(x, y, 0.262f, 1.513f, 0.016f, 0.016f));
    PaintBloom(b, x, y, 0.160f, 1.480f, 0.050f, 0.4f, V3(0.94f, 0.56f, 0.60f), red); PaintBloom(b, x, y, 0.205f, 1.420f, 0.036f, 1.4f, V3(0.94f, 0.76f, 0.74f), red);
    for (int k = 0; k < 3; k++) { b.Over(gold, Stroke(x, y, 0.185f + 0.020f * (float)k, 1.40f, 0.188f + 0.020f * (float)k, 1.335f - 0.014f * (float)k, 0.0016f, 0.0016f)); b.Over(V3(0.90f, 0.40f, 0.46f), Oval(x, y, 0.188f + 0.020f * (float)k, 1.330f - 0.014f * (float)k, 0.0075f, 0.0095f)); }
    (void)pink;
    return b.c;
}
inline V3 PaintNight(float x, float y)
{
    // A tower among the hills under a great moon.
    Brush b;
    const V3 ink(0.020f, 0.016f, 0.050f);
    b.c = Mix(V3(0.340f, 0.095f, 0.330f), V3(0.022f, 0.026f, 0.130f), Smooth(0.45f, 1.70f, y));
    const float star = Hash01((uint32_t)(int)((x + 1) * 90), (uint32_t)(int)(y * 90), 4301); b.c += V3(0.7f, 0.7f, 0.9f) * (star > 0.988f && y > 0.9f ? Smooth(0.35f, 0.1f, std::hypot(Frac((x + 1) * 90) - 0.5f, Frac(y * 90) - 0.5f)) : 0.0f);
    const float moon = std::hypot(x - 0.10f, y - 1.38f);
    b.c += V3(0.36f, 0.24f, 0.34f) * std::exp(-Max(moon - 0.20f, 0.0f) / 0.11f); b.Over(V3(0.92f, 0.82f, 0.76f) * (0.82f + 0.26f * TileFbm(Frac(x + 0.5f), Frac(y), 7, 7, 4, 4303)), moon - 0.205f);
    for (int k = 0; k < 4; k++) { const float yy = 0.98f - 0.17f * (float)k, ridge = yy + 0.12f * (TileNoise((x + 2) * (3.0f + (float)k), 0.5f, 64, 1, 4310 + (uint32_t)k) - 0.4f) + 0.035f * (TileNoise((x + 2) * 14, 0.5f, 64, 1, 4320 + (uint32_t)k) - 0.5f); b.Over(Mix(V3(0.250f, 0.110f, 0.330f), V3(0.045f, 0.022f, 0.085f), (float)k / 3), y - ridge); b.Over(V3(0.44f, 0.20f, 0.44f), Max(y - ridge, ridge - 0.10f - y), 0.10f); }
    // Five roofs, each smaller than the one below.
    for (int k = 0; k < 5; k++)
    {
        const float y0 = 0.34f + 0.135f * (float)k, w = 0.150f - 0.018f * (float)k, cx = -0.13f;
        b.Over(V3(0.140f, 0.030f, 0.055f), Max(std::fabs(x - cx) - w, std::fabs(y - y0 - 0.045f) - 0.046f));
        const float s = (x - cx) / w * 2.5f; b.Over(V3(1.0f, 0.52f, 0.20f), Max(std::fabs(s - std::floor(s) - 0.5f) * w / 2.5f - 0.26f * w / 2.5f, Max(std::fabs(y - y0 - 0.043f) - 0.022f, std::fabs(x - cx) - 0.88f * w)));
        const float t = std::fabs(x - cx) / (w + 0.080f), eave = y0 + 0.088f + 0.030f * t * t * t; b.Over(ink, Max(eave - y, y - (y0 + 0.150f - 0.052f * std::pow(t, 0.7f) + 0.016f * t * t * t))); if (t < 1.02f) b.Line(V3(0.55f, 0.16f, 0.24f), y - eave, 0.0022f, t < 1 ? 0.8f : 0.0f);
    }
    b.Over(ink, Stroke(x, y, -0.13f, 1.00f, -0.13f, 1.18f, 0.007f, 0.002f)); for (int k = 0; k < 5; k++) b.Over(ink, Oval(x, y, -0.13f, 1.06f + 0.020f * (float)k, 0.016f - 0.002f * (float)k, 0.004f));
    // Water at its foot, with the moon on it.
    if (y < 0.32f) { const float r = 0.5f + 0.5f * std::sin(260 * y + 5 * std::sin(17 * x) + 9 * x); b.Over(Mix(V3(0.060f, 0.030f, 0.120f), V3(0.30f, 0.12f, 0.30f), 0.35f * r), y - 0.32f); b.c += V3(0.62f, 0.42f, 0.44f) * (r * r * std::exp(-std::pow((x - 0.10f) / 0.10f, 2.0f)) * Smooth(0.32f, 0.28f, y) * 0.6f); }
    const V3 bark(0.045f, 0.018f, 0.032f);
    b.Over(bark, Bend(x, y, 0.55f, 1.05f, 0.34f, 1.52f, -0.16f, 1.74f, 0.034f, 0.005f)); b.Over(bark, Bend(x, y, 0.38f, 1.40f, 0.18f, 1.50f, 0.04f, 1.46f, 0.012f, 0.003f)); b.Over(bark, Bend(x, y, 0.22f, 1.58f, 0.16f, 1.76f, 0.24f, 1.88f, 0.012f, 0.003f)); b.Over(bark, Bend(x, y, 0.55f, 0.20f, 0.36f, 0.30f, 0.20f, 0.24f, 0.020f, 0.003f));
    for (int k = 0; k < 74; k++)
    {
        const uint32_t i = (uint32_t)k; const float t = Hash01(i, 4331), o = 0.075f * (Hash01(i, 4332) - 0.5f) * 2, p = 0.075f * (Hash01(i, 4333) - 0.5f) * 2;
        float cx, cy;
        if (k < 40) { cx = Mix(Mix(0.55f, 0.34f, t), Mix(0.34f, -0.16f, t), t); cy = Mix(Mix(1.05f, 1.52f, t), Mix(1.52f, 1.74f, t), t); } else if (k < 52) { cx = Mix(0.38f, 0.04f, t); cy = 1.40f + 0.09f * std::sin(kPi * t); } else if (k < 62) { cx = 0.20f + 0.03f * t; cy = Mix(1.60f, 1.88f, t); } else { cx = Mix(0.52f, 0.20f, t); cy = 0.26f; }
        PaintBloom(b, x, y, cx + o, cy + p, 0.022f + 0.022f * Hash01(i, 4334), 6 * Hash01(i, 4335), Mix(V3(0.92f, 0.42f, 0.56f), V3(0.96f, 0.68f, 0.76f), Hash01(i, 4336)), V3(0.62f, 0.07f, 0.22f));
    }
    return b.c;
}
inline Texel ScrollTexel(float u, float v)
{
    const int which = u < 0.5f ? 0 : 1;
    const float a = 2 * u - (float)which, x = a - 0.5f, y = 2 * v, side = 0.5f - std::fabs(x), end = Min(y - 0.17f, 1.80f - y);
    const float weave = 0.5f + 0.25f * std::sin(a * 2 * kPi * 128) * std::sin(v * 2 * kPi * 256);
    // Its silk mount: a pattern of scales, a gold line round the picture.
    const float d = Min(side - 0.055f, end);
    V3 c;
    if (d > 0) { const float sx = 1 / 0.89f; c = which ? PaintNight(x * sx, 0.05f + (y - 0.17f) * 1.16f) : PaintLady(x * sx, 0.05f + (y - 0.17f) * 1.16f); }
    else
    {
        const float px = a * 14, py = v * 28, row = std::floor(py * 2), qx = Frac(px + 0.5f * (float)((int)row & 1)) - 0.5f, qy = Frac(py * 2) * 0.5f, r = std::hypot(qx, qy), ring = std::fabs(Frac(r * 6) - 0.5f);
        c = (which ? V3(0.105f, 0.040f, 0.150f) : V3(0.330f, 0.050f, 0.095f)) * (0.75f + 0.8f * Smooth(0.18f, 0.30f, ring));
        if (d > -0.013f) c = V3(0.55f, 0.34f, 0.10f);
    }
    return { c * (0.88f + 0.24f * weave), 0.20f + (d > 0 ? 0.0f : 0.15f), 0.4f + 0.2f * weave };
}
} // namespace lux
