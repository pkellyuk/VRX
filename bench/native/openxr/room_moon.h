#pragma once

// The moonbase cinema (XHALLS.md): the halls' rows (room_luxury.h) in a gunmetal module on the
// Moon. An eight-sided window on a cratered plain with the sun and the Earth over it, a screen in
// a chamfered frame with bars of light, copper pipes, a ring lamp, a suit in its lit case, flight
// cases, a telescope. Included at the end of room_luxury.h, after room_barn.h.

namespace lux
{
static const V3 kAmber(1.0f, 0.42f, 0.10f), kIce(0.36f, 0.76f, 1.0f), kLampWhite(1.0f, 0.72f, 0.44f);
static const float kMoonSlope = 1.05f, kMoonRing = 1.02f;

// ------------------------------------------------------------------- eight-sided openings
// A rectangle with its corners cut off, on a wall's own axes.
struct Oct
{
    float s0, s1, y0, y1, c;
    float Cut(float s) const { return Max(c - Min(s - s0, s1 - s), 0.0f); }
    float Lo(float s) const { return s <= s0 || s >= s1 ? 0.5f * (y0 + y1) : y0 + Cut(s); }
    float Hi(float s) const { return s <= s0 || s >= s1 ? 0.5f * (y0 + y1) : y1 - Cut(s); }
    std::vector<P2> Path() const { return { { s0 + c, y0 }, { s1 - c, y0 }, { s1, y0 + c }, { s1, y1 - c }, { s1 - c, y1 }, { s0 + c, y1 }, { s0, y1 - c }, { s0, y0 + c } }; }
    Oct Grown(float m) const { return { s0 - m, s1 + m, y0 - m, y1 + m, c + 0.586f * m }; }
};
inline Oct MoonWindow(const Hall& h)            // on the left wall, whose s runs along -z
{
    const float z0 = h.zF + 1.05f, z1 = Mix(h.zF, h.zB, 0.66f), y1 = h.cornice - 0.20f, y0 = Min(h.FloorAt(-h.hw, z1) + 0.46f, y1 - 1.35f);
    return { -z1, -z0, y0, y1, 0.36f * (y1 - y0) };
}
inline Oct MoonScreen(const Hall& h)
{
    const float low = h.bottom - h.floor, m = Min(0.20f, 0.30f * low);
    return { -h.open - 0.20f, h.open + 0.20f, h.bottom - m, h.top + 0.20f, m + 0.19f };
}
inline float MoonBand(const Hall& h) { return Max(Min(0.40f, MoonScreen(h).y0 - h.floor - 0.16f), 0.14f); }      // how broad the screen's frame is
inline float MoonCeil(const Hall& h, float x) { return Mix(h.cornice, h.apex, Sat((h.hw - std::fabs(x)) / kMoonSlope)); }
inline V3 SuitAt(const Hall& h) { const float z = -MoonWindow(h).s0 + 1.12f, x = -h.hw + 0.42f; return V3(x, h.FloorAt(x + 0.3f, z - 0.45f), z); }

inline void MoonLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear();
    h.cornice = Min(h.cornice + 0.55f, h.apex - 0.75f);              // the wall stands higher, for its window
    const V3 c = RingMiddle(h);
    for (int k = 0; k < 8; k++) { const float a = 2 * kPi * ((float)k + 0.5f) / 8; h.lamps.push_back({ c + V3(kMoonRing * std::cos(a), -0.42f, kMoonRing * std::sin(a)), 0.105f }); }
    const Oct o = MoonScreen(h);
    const float w = 0.5f * MoonBand(h), z = h.zF + 0.32f;
    for (int e = -1; e <= 1; e += 2)
    {
        h.lamps.push_back({ V3((float)e * 0.60f * o.s1, o.y1 + w, z), -0.21f });
    }
    h.lamps.push_back({ SuitAt(h) + V3(0.22f, 2.02f, 0), 0.07f });
    h.lamps.push_back({ CrateAt(h, 2, -1) + V3(0, 0.62f, 0), 0.05f });
    h.lamps.push_back({ CrateAt(h, 0, 1) + V3(0, 0.62f, 0), 0.045f });
}

// ------------------------------------------------------------------- small parts
// A printed mark: `what` is the shader's number for it (room_moon_shader.h Print).
inline void Print(Builder& b, uint8_t mat, uint8_t what, const std::function<V3(float, float)>& at, const V3& face, int cuts = 3)
{
    b.mat = mat; b.NewPiece(); b.seed = what;
    b.Surface(cuts, cuts, [&](float u, float v) { return at(u, v); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return face; });
}
// A bar of light in its housing, from p to q on a surface facing n.
inline void LightBar(Builder& b, const V3& p, const V3& q, const V3& n, float wide, uint8_t mat)
{
    const V3 t = Norm(q - p);
    Beam(b, p - t * 0.035f + n * 0.008f, q + t * 0.035f + n * 0.008f, wide + 0.040f, 0.034f, n, Gunmetal);
    Beam(b, p + n * 0.022f, q + n * 0.022f, wide, 0.022f, n, mat);
}
// A flight case, `half` its half size, its front towards `turn` (0: +z).
inline void FlightCase(Builder& b, const V3& foot, const V3& half, float turn, uint8_t mark, uint32_t id)
{
    const float ca = std::cos(turn), sa = std::sin(turn);
    auto put = [&](const V3& p) { return foot + V3(p.x * ca + p.z * sa, p.y + half.y, -p.x * sa + p.z * ca); };
    auto dir = [&](const V3& p) { return V3(p.x * ca + p.z * sa, p.y, -p.x * sa + p.z * ca); };
    b.mat = Case; b.NewPiece(); b.Cushion(half - V3(0.006f, 0.006f, 0.006f), 0.004f, 0, 4, put);
    const float r = 0.030f, X = half.x, Y = half.y, Z = half.z, lid = 0.36f * Y;
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2)
    {
        const float fs = (float)s, ft = (float)t;
        Beam(b, put(V3(-X, fs * Y, ft * Z)), put(V3(X, fs * Y, ft * Z)), r, r, V3(0, 1, 0), Steel);
        Beam(b, put(V3(fs * X, -Y, ft * Z)), put(V3(fs * X, Y, ft * Z)), r, r, dir(V3(1, 0, 0)), Steel);
        Beam(b, put(V3(fs * X, ft * Y, -Z)), put(V3(fs * X, ft * Y, Z)), r, r, V3(0, 1, 0), Steel);
        for (int e = -1; e <= 1; e += 2)
        {
            b.mat = Steel; b.NewPiece(); b.Cushion(V3(0.036f, 0.036f, 0.036f), 0.022f, 0, 2, [&](const V3& p) { return put(p + V3(fs * (X - 0.016f), ft * (Y - 0.016f), (float)e * (Z - 0.016f))); });
        }
    }
    // The lid's rails, the latches and a handle.
    for (int e = -1; e <= 1; e += 2)
    {
        for (float dy : { -0.014f, 0.014f }) Beam(b, put(V3(-X, lid + dy, (float)e * Z)), put(V3(X, lid + dy, (float)e * Z)), 0.016f, 0.024f, V3(0, 1, 0), Steel), Beam(b, put(V3((float)e * X, lid + dy, -Z)), put(V3((float)e * X, lid + dy, Z)), 0.016f, 0.024f, V3(0, 1, 0), Steel);
        for (int k = -1; k <= 1; k += 2)
        {
            const V3 at((float)k * 0.62f * X, lid, (float)e * (Z + 0.012f));
            b.mat = Steel; b.NewPiece(); b.Cushion(V3(0.040f, 0.052f, 0.009f), 0.005f, 0, 2, [&](const V3& p) { return put(p + at); });
            b.Cushion(V3(0.015f, 0.026f, 0.010f), 0.006f, 0, 2, [&](const V3& p) { return put(p + at + V3(0, -0.008f, (float)e * 0.013f)); });
        }
        std::vector<V3> grip;
        for (int k = 0; k <= 10; k++) { const float t = kPi * (float)k / 10; grip.push_back(put(V3((float)e * (X + 0.012f + 0.030f * std::sin(t)), -0.12f * Y, 0.075f * std::cos(t)))); }
        b.mat = Black; b.NewPiece(); b.Tube(grip, false, 0.009f, 6);
    }
    if (mark)
    {
        const float m = Min(0.62f * X, 0.50f * Y);
        Print(b, Decal, mark, [&](float u, float v) { return put(V3((2 * u - 1) * m, -0.30f * Y + (2 * v - 1) * m, Z + 0.0025f)); }, dir(V3(0, 0, 1)));
        if (id & 1) LightBar(b, put(V3(-X - 0.004f, -0.45f * Y, 0.55f * Z)), put(V3(-X - 0.004f, 0.15f * Y, 0.55f * Z)), dir(V3(-1, 0, 0)), 0.022f, Amber);
    }
}
// Raised plates, vents and fittings over a stretch of wall; `clear` says where there is room.
inline void Plating(Builder& b, const Frame& f, float s0, float s1, float y0, float y1, uint32_t id, const std::function<bool(float, float, float, float)>& clear)
{
    const int ns = std::max(1, (int)std::lround((s1 - s0) / 0.72f)), ny = std::max(1, (int)std::lround((y1 - y0) / 0.62f));
    for (int j = 0; j < ny; j++) for (int i = 0; i < ns; i++)
    {
        const uint32_t w = Hash(i, j, id);
        const float g = 0.022f, a0 = Mix(s0, s1, (float)i / ns) + g, a1 = Mix(s0, s1, (float)(i + 1) / ns) - g, b0 = Mix(y0, y1, (float)j / ny) + g, b1 = Mix(y0, y1, (float)(j + 1) / ny) - g;
        if (!clear(a0 - 0.02f, a1 + 0.02f, b0 - 0.02f, b1 + 0.02f)) continue;
        const float d = 0.018f + 0.035f * (float)(w & 3) / 3;
        const int kind = (int)(w >> 4) % 7;
        b.mat = kind == 5 ? Gunmetal : Hull; b.NewPiece();
        if (kind == 1) { const float m = Mix(a0, a1, 0.62f); b.Box(f, a0, m - g, b0, b1, 0, d); b.NewPiece(); b.Box(f, m + g, a1, b0, b1, 0, d + 0.02f); }
        else if (kind == 2) { const float m = Mix(b0, b1, 0.38f); b.Box(f, a0, a1, m + g, b1, 0, d); b.NewPiece(); b.Box(f, a0, a1, b0, m - g, 0, d + 0.025f); }
        else b.Box(f, a0, a1, b0, b1, 0, d);
        // Bolts at its corners.
        b.mat = Steel; b.NewPiece();
        for (int e = 0; e < 4; e++) Stud(b, f.At(e & 1 ? a1 - 0.028f : a0 + 0.028f, e & 2 ? b1 - 0.028f : b0 + 0.028f, d), f.n, 0.0085f);
        const float cs = 0.5f * (a0 + a1), cy = 0.5f * (b0 + b1);
        if (kind == 3 || kind == 5)
        {
            // Louvres.
            b.mat = Black; b.NewPiece(); b.Panel(f, cs - 0.19f, cs + 0.19f, cy - 0.13f, cy + 0.13f, d + 0.002f);
            for (int q = 0; q < 6; q++) Beam(b, f.At(cs - 0.19f, cy - 0.11f + 0.044f * (float)q, d + 0.010f), f.At(cs + 0.19f, cy - 0.11f + 0.044f * (float)q, d + 0.010f), 0.022f, 0.008f, Norm(f.n + V3(0, 0.9f, 0)), Gunmetal);
        }
        else if (kind == 4)
        {
            // A box with a cable down from it.
            b.mat = Gunmetal; b.NewPiece(); b.Box(f, cs - 0.13f, cs + 0.13f, cy - 0.02f, cy + 0.17f, d, d + 0.085f);
            Print(b, Decal, 5, [&](float u, float v) { return f.At(cs - 0.10f + 0.20f * u, cy + 0.01f + 0.13f * v, d + 0.087f); }, f.n);
            for (int q = 0; q < 3; q++) { std::vector<V3> p; const float s = cs - 0.08f + 0.08f * (float)q; for (int t = 0; t <= 8; t++) p.push_back(f.At(s + 0.02f * std::sin(0.8f * (float)t + (float)q), Mix(cy - 0.02f, b0 - 0.02f, (float)t / 8), d + 0.03f)); b.mat = q == 1 ? Copper : Black; b.NewPiece(); b.Tube(p, false, 0.0095f, 6); }
        }
        else if (kind == 6)
        {
            // A small lit sign.
            b.mat = Gunmetal; b.NewPiece(); b.Box(f, cs - 0.085f, cs + 0.085f, cy - 0.115f, cy + 0.115f, d, d + 0.030f);
            Print(b, Monitor, 9, [&](float u, float v) { return f.At(cs - 0.060f + 0.12f * u, cy - 0.090f + 0.18f * v, d + 0.032f); }, f.n);
        }
    }
}

// ------------------------------------------------------------------- the suit, the helmet, the glove
inline float Brick(const V3& p, const V3& c, const V3& half, float r) { const V3 q(std::fabs(p.x - c.x) - half.x + r, std::fabs(p.y - c.y) - half.y + r, std::fabs(p.z - c.z) - half.z + r); return Len(V3(Max(q.x, 0.0f), Max(q.y, 0.0f), Max(q.z, 0.0f))) + Min(Max(q.x, Max(q.y, q.z)), 0.0f) - r; }
inline Blob SpaceSuit(float cell)               // facing +z, standing on y = 0; without its helmet
{
    return Net(V3(-0.52f, -0.03f, -0.40f), V3(0.52f, 1.52f, 0.34f), cell, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z);
        const float ripple = 0.0065f * std::sin(92.0f * p.y + 3.0f * std::sin(17.0f * q.x)), crease = 0.012f * (Fbm3(q * 9.0f, 3, 2001) - 0.5f);
        float body = Limb(p, V3(0, 1.06f, 0.0f), V3(0, 1.30f, -0.005f), 0.178f, 0.190f);
        body = Join(body, Egg(p, V3(0.10f, 1.36f, -0.01f), V3(0.150f, 0.090f, 0.125f)), 0.07f);
        body = Join(body, Egg(p, V3(0, 0.955f, 0.0f), V3(0.185f, 0.115f, 0.150f)), 0.06f);
        float arm = Limb(p, V3(0.225f, 1.355f, -0.01f), V3(0.335f, 1.110f, 0.015f), 0.092f, 0.082f);
        arm = Join(arm, Limb(p, V3(0.335f, 1.110f, 0.015f), V3(0.365f, 0.870f, 0.095f), 0.082f, 0.066f), 0.03f);
        arm += ripple * Smooth(0.24f, 0.30f, p.x);
        float leg = Limb(p, V3(0.105f, 0.93f, 0.0f), V3(0.135f, 0.535f, 0.025f), 0.122f, 0.100f);
        leg = Join(leg, Limb(p, V3(0.135f, 0.535f, 0.025f), V3(0.140f, 0.185f, -0.005f), 0.102f, 0.088f), 0.03f);
        leg += 1.1f * ripple * Smooth(0.90f, 0.80f, p.y);
        float d = Join(body, arm, 0.05f);
        d = Join(d, leg, 0.045f);
        // Boots, with a lip and a sole.
        float boot = Join(Limb(p, V3(0.140f, 0.165f, -0.010f), V3(0.142f, 0.095f, -0.012f), 0.085f, 0.086f), Limb(p, V3(0.142f, 0.075f, -0.035f), V3(0.150f, 0.062f, 0.140f), 0.082f, 0.072f), 0.04f);
        boot = Max(boot, 0.004f - p.y);
        boot = Join(boot, Max(Max(Limb(p, V3(0.142f, 0.03f, -0.035f), V3(0.150f, 0.03f, 0.145f), 0.098f, 0.088f), p.y - 0.034f), -p.y), 0.006f);
        d = Min(d, boot);
        // Hands.
        float hand = Egg(p, V3(0.372f, 0.775f, 0.125f), V3(0.046f, 0.066f, 0.050f));
        for (int k = 0; k < 4; k++) hand = Join(hand, Limb(p, V3(0.374f, 0.735f, 0.095f + 0.024f * (float)k), V3(0.362f, 0.665f - 0.006f * (float)(k == 1), 0.105f + 0.022f * (float)k), 0.0165f, 0.0135f), 0.010f);
        hand = Join(hand, Limb(p, V3(0.350f, 0.790f, 0.165f), V3(0.330f, 0.715f, 0.185f), 0.019f, 0.015f), 0.014f);
        d = Join(d, hand, 0.015f);
        // The pack on the back and the harness.
        d = Min(d, Brick(p, V3(0, 1.19f, -0.265f), V3(0.205f, 0.285f, 0.095f), 0.035f));
        d = Join(d, Limb(p, V3(0.115f, 1.41f, 0.085f), V3(0.120f, 1.05f, 0.180f), 0.020f, 0.020f), 0.012f);
        return d + crease;
    });
}
inline Blob SpaceGlove(float cell)              // lying palm down, its fingers towards +z
{
    return Net(V3(-0.11f, -0.01f, -0.17f), V3(0.11f, 0.11f, 0.17f), cell, [](const V3& p)
    {
        float d = Egg(p, V3(0, 0.040f, 0.0f), V3(0.052f, 0.034f, 0.060f));
        for (int k = 0; k < 4; k++) { const float x = -0.039f + 0.026f * (float)k, l = k == 0 ? 0.105f : k == 2 ? 0.140f : 0.128f; d = Join(d, Limb(p, V3(x, 0.044f, 0.040f), V3(1.25f * x, 0.052f, 0.5f * (0.04f + l)), 0.0155f, 0.0145f), 0.010f); d = Join(d, Limb(p, V3(1.25f * x, 0.052f, 0.5f * (0.04f + l)), V3(1.35f * x, 0.020f, l), 0.0145f, 0.012f), 0.006f); }
        d = Join(d, Limb(p, V3(0.045f, 0.040f, -0.010f), V3(0.088f, 0.028f, 0.055f), 0.018f, 0.0135f), 0.014f);
        d = Join(d, Limb(p, V3(0, 0.045f, -0.050f), V3(0, 0.048f, -0.140f), 0.043f, 0.052f) + 0.004f * std::sin(150 * p.z), 0.02f);
        return Max(d, 0.002f - p.y) + 0.006f * (Fbm3(p * 24.0f, 2, 2003) - 0.5f);
    });
}
// A helmet round (0, 0, 0) of `at`, its visor towards +z.
inline void Helmet(Builder& b, const Placed& at)
{
    auto shell = [&](uint8_t mat, float r, float a0, float a1, float e0, float e1, float push, int nu, int nv)
    {
        b.mat = mat; b.NewPiece();
        b.Surface(nu, nv, [&](float u, float v) { const float a = Mix(a0, a1, u), e = Mix(e0, e1, v); return at.P(V3(r * std::sin(a) * std::cos(e), 1.04f * r * std::sin(e), r * std::cos(a) * std::cos(e) + push)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p - at.P(V3(0, 0, push)); });
    };
    shell(Suit, 0.165f, 0, 2 * kPi, -1.05f, 0.5f * kPi, 0, 44, 22);
    shell(Visor, 0.160f, -1.18f, 1.18f, -0.62f, 0.72f, 0.016f, 30, 18);
    // The visor's rim, and the shade over it.
    std::vector<V3> rim;
    const float r = 0.166f;
    for (int k = 0; k < 60; k++)
    {
        const float t = 2 * kPi * (float)k / 60, cs = std::cos(t), sn = std::sin(t), a = 1.20f * std::copysign(std::pow(std::fabs(cs), 0.55f), cs), e = 0.05f + 0.68f * std::copysign(std::pow(std::fabs(sn), 0.62f), sn);
        rim.push_back(at.P(V3(r * std::sin(a) * std::cos(e), 1.04f * r * std::sin(e), r * std::cos(a) * std::cos(e) + 0.012f)));
    }
    b.mat = Suit; b.NewPiece(); b.Tube(rim, true, 0.0105f * Len(at.x), 7);
    for (int e = -1; e <= 1; e += 2) { LatheOn(b, at.P(V3((float)e * 0.150f, 0.0f, -0.010f)), at.N(V3((float)e, 0, 0)), { { 0.001f, 0.034f }, { 0.024f, 0.033f }, { 0.034f, 0.026f }, { 0.040f, 0.0f } }, 20); }
    const V3 up = at.N(V3(0, 1, 0));
    b.mat = Steel; b.NewPiece(); LatheOn(b, at.P(V3(0, -0.150f, 0)), up, { { 0.112f, 0.030f }, { 0.132f, 0.024f }, { 0.136f, 0.0f }, { 0.128f, -0.016f } }, 36);
    b.mat = Suit; b.NewPiece(); LatheOn(b, at.P(V3(0, -0.168f, 0)), up, { { 0.128f, 0.012f }, { 0.150f, 0.004f }, { 0.152f, -0.014f } }, 36);
}
inline void BuildSuitCase(Builder& b, const Hall& h)
{
    const V3 at = SuitAt(h);
    const float W = 0.52f, D = 0.40f, foot = 0.17f, top = Min(2.16f, h.cornice - at.y - 0.02f);
    // It stands with its back to the left wall: its own x runs along z.
    auto put = [&](const V3& p) { return at + V3(p.z, p.y, -p.x); };
    auto post = [&](const V3& p, const V3& q, float w, uint8_t mat) { Beam(b, put(p), put(q), w, w, V3(0.3f, 1, 0.2f), mat); };
    b.mat = Gunmetal; b.NewPiece(); b.Cushion(V3(W + 0.03f, 0.5f * foot, D + 0.02f), 0.012f, 0, 4, [&](const V3& p) { return put(p + V3(0, 0.5f * foot, 0)); });
    b.NewPiece(); b.Cushion(V3(W + 0.03f, 0.10f, D + 0.02f), 0.012f, 0, 4, [&](const V3& p) { return put(p + V3(0, top - 0.10f, 0)); });
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) post(V3((float)s * W, foot, (float)t * D), V3((float)s * W, top - 0.18f, (float)t * D), 0.055f, Gunmetal);
    b.mat = Hull; b.NewPiece();
    b.Surface(8, 14, [&](float u, float v) { return put(V3((2 * u - 1) * W, Mix(foot, top - 0.18f, v), -D + 0.02f)); }, [&](float u, float v) { return P2{ u * 2 * W, v * top }; }, [&](const V3&) { return V3(1, 0, 0); });
    LightBar(b, put(V3(-0.6f * W, 0.5f * foot, D + 0.02f)), put(V3(0.6f * W, 0.5f * foot, D + 0.02f)), V3(1, 0, 0), 0.030f, Amber);
    LightBar(b, put(V3(-0.55f * W, top - 0.205f, 0.18f)), put(V3(0.55f * W, top - 0.205f, 0.18f)), V3(0, -1, 0), 0.050f, Amber);
    for (int s = -1; s <= 1; s += 2) LightBar(b, put(V3((float)s * (W - 0.03f), 0.75f, -D + 0.06f)), put(V3((float)s * (W - 0.03f), 1.45f, -D + 0.06f)), Norm(V3(1, 0, (float)s * 0.6f)), 0.022f, Amber);
    Print(b, Decal, 6, [&](float u, float v) { return put(V3(-0.20f + 0.40f * u, top - 0.145f + 0.09f * v, D + 0.023f)); }, V3(1, 0, 0));
    // The suit.
    static const Blob suit = SpaceSuit(0.0135f);
    const float k = Min(1.0f, (top - 0.24f - foot) / 1.80f);
    const Placed s = Facing(at + V3(0.02f, foot, 0), V3(1, 0, -0.22f), k);
    b.mat = Suit; b.NewPiece(); Stamp(b, suit, s);
    Helmet(b, Placed{ s.P(V3(0, 1.605f, 0.015f)), s.x, s.y, s.z });
    b.mat = Steel; b.NewPiece(); LatheOn(b, s.P(V3(0, 1.445f, 0)), V3(0, 1, 0), { { 0.128f * k, 0.018f }, { 0.150f * k, 0.010f }, { 0.150f * k, -0.022f } }, 32);
    for (int e = -1; e <= 1; e += 2) LatheOn(b, s.P(V3((float)e * 0.367f, 0.850f, 0.102f)), s.N(V3(0, 1, -0.33f)), { { 0.060f * k, 0.014f }, { 0.071f * k, 0.008f }, { 0.071f * k, -0.012f }, { 0.060f * k, -0.016f } }, 22);
    // The control box on the chest, its switches; two hoses; patches.
    b.mat = Suit; b.NewPiece(); b.Cushion(V3(0.105f, 0.072f, 0.036f), 0.012f, 0, 3, [&](const V3& p) { return s.P(p + V3(0, 1.205f, 0.215f)); });
    Print(b, Decal, 5, [&](float u, float v) { return s.P(V3(-0.090f + 0.18f * u, 1.145f + 0.12f * v, 0.2525f)); }, s.N(V3(0, 0, 1)));
    for (int e = -1; e <= 1; e += 2)
    {
        std::vector<V3> hose;
        for (int q = 0; q <= 14; q++) { const float t = (float)q / 14; hose.push_back(s.P(V3((float)e * Mix(0.085f, 0.205f, std::sin(0.5f * kPi * t)), 1.150f - 0.10f * std::sin(kPi * t) + 0.02f * t, 0.225f - 0.36f * t * t + 0.045f * std::sin(kPi * t)))); }
        b.mat = e < 0 ? Copper : Steel; b.NewPiece(); b.Tube(hose, false, 0.0125f, 7);
        Print(b, Decal, e < 0 ? 7 : 2, [&](float u, float v) { return s.P(V3((float)e * (0.110f + (e < 0 ? -1.0f : 1.0f) * 0.028f * (2 * u - 1)), 1.345f + 0.026f * (2 * v - 1), 0.142f - 0.10f * (0.0f))); }, s.N(V3(0, 0, 1)));
    }
}

// ------------------------------------------------------------------- what stands about
inline void Telescope(Builder& b, const V3& foot, const V3& aim)
{
    const V3 hub = foot + V3(0, 1.06f, 0), d = Norm(aim);
    for (int k = 0; k < 3; k++)
    {
        const float a = 0.5f + 2 * kPi * (float)k / 3; const V3 o(std::cos(a), 0, std::sin(a)), knee = hub + o * 0.19f - V3(0, 0.52f, 0);
        b.mat = Steel; b.NewPiece(); Spike(b, hub + o * 0.035f - V3(0, 0.03f, 0), knee, 0.0165f, 0.0165f, 8);
        b.mat = Black; b.NewPiece(); Spike(b, knee + V3(0, 0.05f, 0) - o * 0.018f, foot + o * 0.40f, 0.012f, 0.009f, 7);
        Spike(b, knee, foot + V3(0, 0.50f, 0), 0.006f, 0.006f, 5);
    }
    b.mat = Black; b.NewPiece(); b.Lathe(hub, { { 0.030f, 0.12f }, { 0.042f, 0.10f }, { 0.045f, 0.02f }, { 0.060f, 0.0f }, { 0.060f, -0.05f }, { 0.020f, -0.07f }, { 0.018f, -0.55f }, { 0.002f, -0.57f } }, 20);
    const V3 c = hub + V3(0, 0.17f, 0);
    b.mat = Suit; b.NewPiece(); LatheOn(b, c, d, { { 0.052f, 0.40f }, { 0.052f, -0.26f } }, 28);
    b.mat = Black; b.NewPiece();
    LatheOn(b, c, d, { { 0.050f, 0.60f }, { 0.066f, 0.60f }, { 0.068f, 0.41f }, { 0.053f, 0.395f } }, 28); LatheOn(b, c, d, { { 0.001f, 0.44f }, { 0.050f, 0.60f } }, 28);
    LatheOn(b, c, d, { { 0.055f, -0.255f }, { 0.055f, -0.29f }, { 0.030f, -0.32f }, { 0.028f, -0.44f }, { 0.036f, -0.445f }, { 0.036f, -0.50f }, { 0.002f, -0.51f } }, 24);
    b.mat = Steel; b.NewPiece();
    for (float t : { 0.05f, -0.12f }) LatheOn(b, c + d * t, d, { { 0.053f, 0.018f }, { 0.061f, 0.014f }, { 0.061f, -0.014f }, { 0.053f, -0.018f } }, 28);
    const V3 f = c + Norm(Cross(d, Cross(V3(0, 1, 0), d))) * 0.088f;
    LatheOn(b, f, d, { { 0.002f, 0.03f }, { 0.019f, 0.03f }, { 0.017f, -0.20f }, { 0.002f, -0.20f } }, 14);
}
inline void Radio(Builder& b, const Frame& f, float s, float y, float d, const V3& half, uint8_t mat, uint8_t art, bool screen)
{
    b.mat = mat; b.NewPiece(); b.Cushion(half, 0.010f, 0, 3, [&](const V3& p) { return f.At(s + p.x, y + half.y + p.y, d + p.z); });
    Print(b, screen ? Monitor : Decal, art, [&](float u, float v) { return f.At(s + (2 * u - 1) * 0.90f * half.x, y + half.y + (2 * v - 1) * 0.84f * half.y, d + half.z + 0.0015f); }, f.n);
    for (int e = -1; e <= 1; e += 2) Beam(b, f.At(s + (float)e * 0.98f * half.x, y + 0.02f, d + half.z + 0.014f), f.At(s + (float)e * 0.98f * half.x, y + 2 * half.y - 0.02f, d + half.z + 0.014f), 0.010f, 0.010f, f.n, Steel);
}
inline void EquipmentRack(Builder& b, const V3& foot, float half, float tall)
{
    const Frame f{ foot, V3(1, 0, 0), V3(0, 0, 1) };
    const float D = 0.44f;
    for (int s = -1; s <= 1; s += 2) for (float z : { 0.02f, D }) Beam(b, f.At((float)s * half, 0, z), f.At((float)s * half, tall, z), 0.045f, 0.045f, V3(1, 0, 0), Gunmetal);
    b.mat = Hull; b.NewPiece(); b.Panel(f, -half, half, 0, tall, 0.012f);
    const float ys[4] = { 0.46f, 0.90f, 1.28f, 1.66f };
    for (float y : ys)
    {
        if (y > tall) break;
        b.mat = Gunmetal; b.NewPiece(); b.Box(f, -half, half, y - 0.035f, y, 0.0f, D + 0.02f, 0.10f);
        LightBar(b, f.At(-0.7f * half, y - 0.037f, D - 0.05f), f.At(0.7f * half, y - 0.037f, D - 0.05f), V3(0, -1, 0), 0.018f, Amber);
    }
    FlightCase(b, f.At(0, 0, 0.25f), V3(half - 0.05f, 0.20f, 0.20f), 0, 0, 0);
    Radio(b, f, -0.44f * half, ys[0], 0.22f, V3(0.44f * half, 0.115f, 0.15f), Gunmetal, 5, false); Radio(b, f, 0.50f * half, ys[0], 0.24f, V3(0.36f * half, 0.085f, 0.13f), Steel, 8, false);
    Radio(b, f, -0.05f * half, ys[1], 0.22f, V3(0.70f * half, 0.10f, 0.15f), Hull, 8, false);
    if (tall > 1.6f) { Radio(b, f, -0.48f * half, ys[2], 0.22f, V3(0.38f * half, 0.09f, 0.14f), Steel, 5, false); Radio(b, f, 0.42f * half, ys[2], 0.22f, V3(0.42f * half, 0.10f, 0.14f), Gunmetal, 8, false); }
    if (tall >= 1.66f) { Radio(b, f, -0.40f * half, ys[3], 0.22f, V3(0.52f * half, 0.155f, 0.16f), Gunmetal, 10, true); Radio(b, f, 0.58f * half, ys[3], 0.22f, V3(0.36f * half, 0.125f, 0.15f), Gunmetal, 11, true); }
}

// ------------------------------------------------------------------- the module
inline void BuildMoonShell(Builder& b, const Hall& h)
{
    const Oct win = MoonWindow(h), scr = MoonScreen(h);
    const Frame left{ V3(-h.hw, 0, 0), V3(0, 0, -1), V3(1, 0, 0) }, right{ V3(h.hw, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) }, front{ V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) }, back{ V3(0, 0, h.zB), V3(-1, 0, 0), V3(0, 0, -1) };
    auto sheet = [&](const Frame& f, float s0, float s1, const std::function<float(float)>& lo, const std::function<float(float)>& hi)
    {
        if (s1 - s0 < 1e-3f) return;
        b.mat = Hull; b.NewPiece();
        b.Surface(std::max(2, (int)((s1 - s0) / 0.11f)), 24, [&](float u, float v) { const float s = Mix(s0, s1, u); return f.At(s, Mix(lo(s), Max(hi(s), lo(s)), v), 0); }, [&](float u, float v) { const float s = Mix(s0, s1, u); return P2{ s, Mix(lo(s), hi(s), v) }; }, [&](const V3&) { return f.n; });
    };
    auto ground = [&](float) { return h.floor - 0.03f; };
    auto eave = [&](float) { return h.cornice + 0.01f; };
    auto gable = [&](float s) { return MoonCeil(h, s) + 0.02f; };
    auto holed = [&](const Frame& f, float s0, float s1, const Oct& o, const std::function<float(float)>& hi)
    {
        sheet(f, s0, o.s0, ground, hi); sheet(f, o.s1, s1, ground, hi);
        for (int k = 0; k < 3; k++)
        {
            const float a = k == 0 ? o.s0 + 1e-4f : k == 1 ? o.s0 + o.c : o.s1 - o.c, e = k == 0 ? o.s0 + o.c : k == 1 ? o.s1 - o.c : o.s1 - 1e-4f;
            sheet(f, a, e, ground, [&](float s) { return o.Lo(s); }); sheet(f, a, e, [&](float s) { return o.Hi(s); }, hi);
        }
    };
    holed(left, -h.zB, -h.zF, win, eave); sheet(right, h.zF, h.zB, ground, eave);
    holed(front, -h.hw, h.hw, scr, gable); sheet(back, -h.hw, h.hw, ground, gable);
    // The slopes and the ceiling.
    const float in = h.hw - kMoonSlope;
    b.mat = Hull; b.NewPiece();
    const int nz = (int)((h.zB - h.zF) / 0.13f);
    for (int e = -1; e <= 1; e += 2) b.Surface(nz, 12, [&](float u, float v) { return V3((float)e * Mix(h.hw, in, v), Mix(h.cornice, h.apex, v), Mix(h.zF, h.zB, u)); }, [&](float u, float v) { return P2{ Mix(h.zF, h.zB, u), v * 1.5f }; }, [&](const V3&) { return V3((float)-e, -1, 0); });
    b.Surface(nz, (int)(2 * in / 0.13f), [&](float u, float v) { return V3(Mix(-in, in, v), h.apex, Mix(h.zF, h.zB, u)); }, [&](float u, float v) { return P2{ Mix(h.zF, h.zB, u), Mix(-in, in, v) }; }, [&](const V3&) { return V3(0, -1, 0); });

    // The window: a deep reveal, nested mouldings, bolts and a bright inner rim.
    b.mat = Gunmetal; b.NewPiece();
    b.Sweep(left, win.Path(), true, Outwards({ { 0.0f, -0.50f }, { 0.0f, 0.035f }, { 0.045f, 0.075f }, { 0.13f, 0.075f }, { 0.155f, 0.045f }, { 0.185f, 0.045f }, { 0.215f, 0.125f }, { 0.335f, 0.125f }, { 0.395f, 0.040f }, { 0.44f, 0.0f } }), 0.16f);
    b.mat = Chrome; b.NewPiece();
    b.Sweep(left, win.Path(), true, Outwards({ { -0.055f, -0.36f }, { -0.055f, -0.27f }, { -0.035f, -0.25f }, { 0.002f, -0.25f } }), 0.16f);
    b.Sweep(left, win.Path(), true, Outwards({ { 0.155f, 0.046f }, { 0.162f, 0.058f }, { 0.178f, 0.058f }, { 0.185f, 0.046f } }), 0.16f);
    auto bolts = [&](const Frame& f, const Oct& o, float d, float step, float r)
    {
        const std::vector<P2> p = o.Path();
        b.mat = Steel;
        for (size_t k = 0; k < p.size(); k++)
        {
            const P2 a = p[k], e = p[(k + 1) % p.size()]; const float l = std::hypot(e.a - a.a, e.b - a.b); const int n = std::max(1, (int)(l / step));
            b.NewPiece(); for (int q = 0; q < n; q++) { const float t = ((float)q + 0.5f) / n; Stud(b, f.At(Mix(a.a, e.a, t), Mix(a.b, e.b, t), d), f.n, r); }
        }
    };
    bolts(left, win.Grown(0.275f), 0.125f, 0.34f, 0.015f);
    // Gusset plates over the frame's joints.
    auto gussets = [&](const Frame& f, const Oct& o, float d, float size)
    {
        const std::vector<P2> p = o.Path();
        for (size_t k = 0; k < p.size(); k++)
        {
            const P2 a = p[(k + 7) % 8], c = p[k], e = p[(k + 1) % 8]; const float la = std::hypot(a.a - c.a, a.b - c.b), le = std::hypot(e.a - c.a, e.b - c.b);
            for (int s = 0; s < 2; s++) { const P2 q = s ? P2{ (e.a - c.a) / le, (e.b - c.b) / le } : P2{ (a.a - c.a) / la, (a.b - c.b) / la }; Beam(b, f.At(c.a, c.b, d), f.At(c.a + q.a * size, c.b + q.b * size, d), 0.105f, 0.024f, f.n, Steel); }
        }
    };
    gussets(left, win.Grown(0.275f), 0.128f, 0.17f);

    // The screen: black, with the chamfered frame and its lights.
    const float band = MoonBand(h);
    b.mat = Black; b.NewPiece();
    b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, scr.s0 - 0.2f, scr.s1 + 0.2f, scr.y0 - 0.2f, scr.y1 + 0.2f, 0, false, 0.35f);
    ScreenSurface(b, h);
    // The mask from the opening's edge out to the frame.
    b.NewPiece(); b.mat = Black;
    const Frame fz{ V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) };
    b.Sweep(fz, { { -h.open, h.bottom }, { h.open, h.bottom }, { h.open, h.top }, { -h.open, h.top } }, true, Outwards({ { 0.0f, -h.zF - 0.09f }, { 0.0f, 0.004f }, { 0.22f, 0.012f } }), 0.2f);
    b.mat = Gunmetal; b.NewPiece();
    b.Sweep(fz, scr.Path(), true, Outwards({ { -0.012f, 0.005f }, { -0.012f, 0.085f }, { 0.02f * 1.0f, 0.115f }, { 0.20f * band, 0.115f }, { 0.24f * band, 0.090f }, { 0.76f * band, 0.090f }, { 0.80f * band, 0.140f }, { 0.94f * band, 0.140f }, { band, 0.080f }, { band, -0.02f } }), 0.14f);
    bolts(fz, scr.Grown(0.87f * band), 0.140f, 0.36f, 0.011f);
    gussets(fz, scr.Grown(0.5f * band), 0.106f, 0.15f);
    const float mid = 0.5f * band, d = 0.094f, X = scr.s1 + mid, T = scr.y1 + mid, B = scr.y0 - mid, wide = Min(0.050f, 0.22f * band);
    auto across = [&](float x0, float x1, float y, uint8_t mat) { LightBar(b, fz.At(x0, y, d), fz.At(x1, y, d), V3(0, 0, 1), wide, mat); };
    auto up = [&](float x, float y0, float y1, uint8_t mat) { LightBar(b, fz.At(x, y0, d), fz.At(x, y1, d), V3(0, 0, 1), wide, mat); };
    across(-0.80f * scr.s1, -0.38f * scr.s1, T, Neon); across(-0.17f * scr.s1, 0.17f * scr.s1, T, Amber); across(0.38f * scr.s1, 0.80f * scr.s1, T, Neon);
    if (band > 0.2f) { across(-0.62f * scr.s1, -0.40f * scr.s1, B, Neon); across(0.40f * scr.s1, 0.62f * scr.s1, B, Neon); }
    const float ym = 0.5f * (scr.y0 + scr.y1), yh = 0.5f * (scr.y1 - scr.y0) - scr.c;
    for (int e = -1; e <= 1; e += 2) { up((float)e * X, ym + 0.12f * yh, ym + 0.88f * yh, Amber); up((float)e * X, ym - 0.88f * yh, ym - 0.12f * yh, Amber); }
    // The step under it.
    const float ph = Max(Min(scr.y0 - band - h.floor - 0.015f, 0.24f), 0.10f), px = scr.s1 + band + 0.22f;
    b.mat = Gunmetal; b.NewPiece(); b.Box(fz, -px, px, h.floor - 0.01f, h.floor + ph, 0, 0.40f, 0.10f);
    b.NewPiece(); b.Box(fz, -px - 0.03f, px + 0.03f, h.floor + ph - 0.045f, h.floor + ph + 0.008f, 0, 0.44f, 0.10f);
    for (int e = -1; e <= 1; e += 2) LightBar(b, fz.At((float)e * 0.50f * px, h.floor + 0.45f * ph, 0.40f), fz.At((float)e * 0.93f * px, h.floor + 0.45f * ph, 0.40f), V3(0, 0, 1), 0.028f, Amber);
    b.mat = Grate; b.NewPiece(); b.Panel(fz, -0.42f * px, 0.42f * px, h.floor + 0.022f, h.floor + ph - 0.055f, 0.403f, true);

    // Plates over what is left of the walls.
    const Oct W = win.Grown(0.46f), S = scr.Grown(band + 0.03f);
    auto outside = [](const Oct& o, float a, float c, float y0, float y1) { return c < o.s0 || a > o.s1 || y1 < o.y0 || y0 > o.y1; };
    const float suit = SuitAt(h).z;
    Plating(b, left, -h.zB + 0.02f, -h.zF - 0.02f, h.floor + 0.05f, h.cornice - 0.04f, 2101, [&](float a, float c, float y0, float y1) { return outside(W, a, c, y0, y1) && (c < -suit - 0.56f || a > -suit + 0.56f) && y1 > h.FloorAt(-h.hw, -c) + 0.1f; });
    Plating(b, right, h.zF + 0.02f, h.zB - 0.02f, h.floor + 0.05f, h.cornice - 0.04f, 2102, [&](float a, float c, float y0, float y1) { const float pz = h.zF + 1.75f; return y1 > h.FloorAt(h.hw, c) + 0.1f && !(c > pz - 0.62f && a < pz + 0.62f && y1 > -0.95f); });
    Plating(b, front, -h.hw + 0.04f, h.hw - 0.04f, h.floor + 0.05f, h.cornice + 0.02f, 2103, [&](float a, float c, float y0, float y1) { return outside(S, a, c, y0, y1) && !(y0 < h.floor + ph + 0.02f && a < px && c > -px); });
    Plating(b, back, -h.hw + 0.04f, h.hw - 0.04f, h.t0 + 2 * h.riser + 0.03f, h.cornice + 0.02f, 2104, [&](float, float, float, float) { return true; });
}

inline void BuildMoonRoof(Builder& b, const Hall& h)
{
    const Oct win = MoonWindow(h);
    const float in = h.hw - kMoonSlope;
    const V3 c = RingMiddle(h);
    // Ribs: up the walls, over the slopes, across.
    for (int k = 0; k <= h.bays; k++)
    {
        const float z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.13f), h.zB - 0.13f);
        for (int e = -1; e <= 1; e += 2)
        {
            const float sd = (float)e, foot = h.FloorAt(sd * h.hw, z) - 0.02f;
            const V3 n = Norm(V3(-sd * (h.apex - h.cornice), -kMoonSlope, 0));
            const bool glazed = e < 0 && z > -win.s1 - 0.45f && z < -win.s0 + 0.45f;
            if (!glazed)
            {
                Beam(b, V3(sd * (h.hw - 0.055f), foot, z), V3(sd * (h.hw - 0.055f), h.cornice, z), 0.22f, 0.15f, V3(sd, 0, 0), Gunmetal);
                Beam(b, V3(sd * (h.hw - 0.13f), foot, z), V3(sd * (h.hw - 0.13f), h.cornice - 0.05f, z), 0.095f, 0.05f, V3(sd, 0, 0), Hull);
                if (k > 0 && k < h.bays) LightBar(b, V3(sd * (h.hw - 0.158f), Mix(foot, h.cornice, 0.52f), z), V3(sd * (h.hw - 0.158f), Mix(foot, h.cornice, 0.74f), z), V3(-sd, 0, 0), 0.026f, Amber);
            }
            const V3 p(sd * h.hw, h.cornice - 0.06f, z), q(sd * in, h.apex, z);
            Beam(b, p + n * 0.06f, q + n * 0.06f, 0.26f, 0.17f, n, Gunmetal);
            Beam(b, Mix(p, q, 0.05f) + n * 0.155f, Mix(p, q, 0.95f) + n * 0.155f, 0.13f, 0.05f, n, Hull);
            LightBar(b, Mix(p, q, 0.22f) + n * 0.182f, Mix(p, q, 0.80f) + n * 0.182f, n, 0.034f, Amber);
            // A knuckle where they meet.
            b.mat = Steel; b.NewPiece(); b.Cushion(V3(0.16f, 0.11f, 0.155f), 0.025f, 0, 3, [&](const V3& o) { return o + V3(sd * (in - 0.02f), h.apex - 0.07f, z); });
        }
        Beam(b, V3(-in, h.apex - 0.06f, z), V3(in, h.apex - 0.06f, z), 0.24f, 0.16f, V3(0, 1, 0), Gunmetal);
        Beam(b, V3(-in, h.apex - 0.15f, z), V3(in, h.apex - 0.15f, z), 0.12f, 0.05f, V3(0, 1, 0), Hull);
    }
    auto free = [&](float x, float z, float r) { return (x - c.x) * (x - c.x) + (z - c.z) * (z - c.z) > (1.42f + r) * (1.42f + r); };
    // Between them: ducts, boxes, lights, and pipes that run the length of it.
    for (int k = 0; k < h.bays; k++)
    {
        const float za = h.zF + (float)k * h.bay + 0.17f, zb = za + h.bay - 0.34f, zm = 0.5f * (za + zb);
        for (int e = -1; e <= 1; e += 2)
        {
            const float sd = (float)e, x = sd * 0.56f * in;
            const V3 n = Norm(V3(-sd * (h.apex - h.cornice), -kMoonSlope, 0)), foot(sd * h.hw, h.cornice, 0), head(sd * in, h.apex, 0);
            if (free(x, zm, 0.30f))
            {
                b.mat = Hull; b.NewPiece(); Block(b, V3(x, h.apex - 0.045f, zm), V3(0.36f, 0.05f, 0.40f * h.bay), 0.012f, 4);
                for (float dx : { -0.13f, 0.13f }) LightBar(b, V3(x + dx, h.apex - 0.097f, zm - 0.24f * h.bay), V3(x + dx, h.apex - 0.097f, zm + 0.24f * h.bay), V3(0, -1, 0), 0.040f, (k + e) & 1 ? Neon : Neon);
            }
            for (int q = 0; q < 9; q++)
            {
                const uint32_t id = Hash(k, q, 2200 + e);
                const float hx = 0.05f + 0.13f * Hash01(id, 1), hz = 0.05f + 0.15f * Hash01(id, 2), X = sd * Mix(0.12f, in - 0.2f, Hash01(id, 3)), Z = Mix(za + hz, zb - hz, Hash01(id, 4)), t = 0.025f + 0.05f * Hash01(id, 5);
                if (!free(X, Z, 0.2f)) continue;
                b.mat = q % 3 ? Hull : Gunmetal; b.NewPiece(); Block(b, V3(X, h.apex - t + 0.005f, Z), V3(hx, t, hz), 0.008f, 2);
            }
            // On the slope: a sign, a hatch, louvres.
            auto on = [&](float t, float z, float d) { return Mix(foot, head, t) + V3(0, 0, z) + n * d; };
            const V3 along = Norm(head - foot);
            b.mat = Hull; b.NewPiece(); b.Cushion(V3(0.33f * h.bay, 0.46f, 0.025f), 0.010f, 0, 4, [&](const V3& p) { return on(0.52f, zm + p.x, 0.02f + p.z) + along * p.y; });
            if ((k + (e > 0)) % 2 == 0)
            {
                b.mat = Gunmetal; b.NewPiece(); b.Cushion(V3(0.24f, 0.13f, 0.035f), 0.010f, 0, 3, [&](const V3& p) { return on(0.42f, zm + p.x, 0.07f + p.z) + along * p.y; });
                Print(b, Monitor, 9, [&](float u, float v) { return on(0.42f, zm + 0.20f * (2 * u - 1), 0.108f) + along * (0.095f * (2 * v - 1)); }, n);
            }
            else for (float t : { 0.36f, 0.56f }) LightBar(b, on(t, zm - 0.26f, 0.050f), on(t, zm + 0.26f, 0.050f), n, 0.036f, Neon);
        }
    }
    for (int e = -1; e <= 1; e += 2)
    {
        const float sd = (float)e;
        const V3 n = Norm(V3(-sd * (h.apex - h.cornice), -kMoonSlope, 0)), foot(sd * h.hw, h.cornice, 0), head(sd * in, h.apex, 0);
        struct Run { float t, d, r; uint8_t mat; };
        for (const Run& r : { Run{ 0.86f, 0.235f, 0.034f, Copper }, Run{ 0.97f, 0.225f, 0.024f, Copper }, Run{ 0.09f, 0.215f, 0.030f, Copper }, Run{ -0.02f, 0.200f, 0.020f, Steel } })
        {
            std::vector<V3> p;
            for (int k = 0; k <= 40; k++) p.push_back(Mix(foot, head, r.t) + n * r.d + V3(0, 0, Mix(h.zF + 0.02f, h.zB - 0.02f, (float)k / 40)));
            b.mat = r.mat; b.NewPiece(); b.Tube(p, false, r.r, 10);
            for (int k = 1; k < 2 * h.bays; k++) { b.mat = Steel; b.NewPiece(); LatheOn(b, Mix(foot, head, r.t) + n * r.d + V3(0, 0, h.zF + (float)k * 0.5f * h.bay + 0.21f), V3(0, 0, 1), { { r.r, 0.022f }, { r.r + 0.012f, 0.018f }, { r.r + 0.012f, -0.018f }, { r.r, -0.022f } }, 12); }
        }
        // And branches that bend across the ceiling.
        for (int k = 0; k < h.bays; k++)
        {
            const float z = h.zF + ((float)k + 0.17f) * h.bay, x1 = 0.10f + 0.2f * (float)(k & 1);
            if (!free(0.3f, z, 0.1f)) continue;
            std::vector<V3> p;
            const V3 a = Mix(foot, head, 0.86f) + n * 0.235f + V3(0, 0, z);
            for (int q = 0; q <= 8; q++) { const float t = 0.5f * kPi * (float)q / 8; p.push_back(V3(a.x - sd * 0.16f * (1 - std::cos(t)), Mix(a.y, h.apex - 0.20f, std::sin(t)), z)); }
            for (int q = 1; q <= 14; q++) p.push_back(V3(Mix(a.x - sd * 0.16f, sd * x1, (float)q / 14), h.apex - 0.20f, z));
            for (int q = 1; q <= 5; q++) { const float t = 0.5f * kPi * (float)q / 5; p.push_back(V3(sd * x1 - sd * 0.09f * std::sin(t), h.apex - 0.20f + 0.21f * (1 - std::cos(t)), z)); }
            b.mat = Copper; b.NewPiece(); b.Tube(p, false, 0.026f, 9);
        }
    }
    // The ring lamp: eight panes of white in a heavy hoop round a grille.
    auto part = [&](uint8_t mat, const std::vector<P2>& p, int sides = 72) { b.mat = mat; b.NewPiece(); b.Lathe(c, p, sides); };
    part(Gunmetal, { { 1.36f, 0.02f }, { 1.40f, -0.06f }, { 1.40f, -0.18f }, { 1.33f, -0.235f }, { 1.33f, -0.265f }, { 1.27f, -0.315f }, { 1.185f, -0.325f }, { 1.165f, -0.312f }, { 0.875f, -0.312f }, { 0.855f, -0.325f }, { 0.80f, -0.315f }, { 0.765f, -0.250f } });
    part(Chrome, { { 1.405f, -0.10f }, { 1.415f, -0.115f }, { 1.405f, -0.13f } });
    part(Grate, { { 0.765f, -0.250f }, { 0.23f, -0.235f } });
    part(Gunmetal, { { 0.23f, -0.235f }, { 0.22f, -0.285f }, { 0.16f, -0.305f }, { 0.002f, -0.310f } }, 40);
    for (int k = 0; k < 8; k++)
    {
        const float a0 = 2 * kPi * ((float)k + 0.09f) / 8, a1 = 2 * kPi * ((float)k + 0.91f) / 8;
        b.mat = Warmth; b.NewPiece();
        b.Surface(12, 3, [&](float u, float v) { const float a = Mix(a0, a1, u), r = Mix(0.905f, 1.135f, v); return c + V3(r * std::cos(a), -0.316f - 0.012f * std::sin(kPi * v), r * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, -1, 0); });
        const float am = 2 * kPi * (float)k / 8; const V3 out(std::cos(am), 0, std::sin(am)), s(-out.z, 0, out.x);
        b.mat = Steel; b.NewPiece(); b.Cushion(V3(0.165f, 0.018f, 0.030f), 0.008f, 0, 2, [&](const V3& p) { return c + out * (1.02f + p.x) + s * p.z + V3(0, p.y - 0.322f, 0); });
        b.mat = Gunmetal; b.NewPiece(); b.Cushion(V3(0.055f, 0.07f, 0.14f), 0.014f, 0, 2, [&](const V3& p) { return c + out * (1.40f + p.x) + s * p.z + V3(0, p.y - 0.10f, 0); });
        Beam(b, c + out * 0.24f + V3(0, -0.262f, 0), c + out * 0.78f + V3(0, -0.268f, 0), 0.030f, 0.030f, V3(0, 1, 0), Gunmetal);
    }
}

// What the moonbase adds to a recliner: orange piping, the emblem, throws; and each row's end cases.
inline void BuildMoonSeat(Builder& b, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back)
{
    const float w = 0.5f * (kSeatPitch - 0.23f);
    for (int e = -1; e <= 1; e += 2)
    {
        std::vector<V3> p;
        for (int k = 0; k <= 12; k++) p.push_back(back(V3((float)e * (w + 0.012f), Mix(0.05f, 0.640f, (float)k / 12), 0.050f)));
        b.mat = Piping; b.NewPiece(); b.Tube(p, false, 0.015f, 7);
        p.clear();
        for (int k = 0; k <= 10; k++) p.push_back(place(V3((float)e * (w - 0.006f), 0.462f, Mix(-0.42f, 0.14f, (float)k / 10))));
        b.NewPiece(); b.Tube(p, false, 0.008f, 6);
    }
    const V3 face = Norm(back(V3(0, 0.3f, 1)) - back(V3(0, 0.3f, 0)));
    Print(b, Decal, 1, [&](float u, float v) { return back(V3((2 * u - 1) * -0.060f, 0.435f + (2 * v - 1) * 0.060f, 0.2005f)); }, face);
    const uint32_t id = Hash(row, col, 2301);
    const int what = (row * 4 + col * 3) % 6;
    if (what == 2) Throw(b, back, -0.20f, 0.16f, 0.50f, 0.36f, Knit, id);
    // The arm at a row's end: a metal flank with a light, and here and there a throw over it.
    for (int e = -1; e <= 1; e += 2)
    {
        if ((e < 0 && col != 0) || (e > 0 && col != kSeatsPerRow - 1)) continue;
        const float sd = (float)e, x = sd * (0.5f * kSeatPitch + 0.112f);
        const V3 n = Norm(place(V3(sd, 0, 0)) - place(V3(0, 0, 0)));
        b.mat = Gunmetal; b.NewPiece(); b.Cushion(V3(0.012f, 0.205f, 0.36f), 0.008f, 0, 4, [&](const V3& p) { return place(p + V3(x, 0.275f, -0.04f)); });
        LightBar(b, place(V3(x + sd * 0.012f, 0.16f, -0.33f)), place(V3(x + sd * 0.012f, 0.40f, -0.33f)), n, 0.026f, Amber);
        if ((row + (e > 0)) % 2 == 0) continue;
        b.mat = Knit; b.NewPiece();
        const std::vector<P2> line{ { -0.135f, 0.42f }, { -0.130f, 0.585f }, { -0.090f, 0.640f }, { 0.0f, 0.652f }, { 0.090f, 0.640f }, { 0.137f, 0.585f }, { 0.150f, 0.44f }, { 0.158f, 0.24f } };
        auto at = [&](float u, float v) { const float q = Min(v * 7, 6.999f), i = std::floor(q); const P2 a = line[(size_t)i], c = line[(size_t)i + 1]; const float t = q - i, hang = Smooth(0.7f, 1.0f, v), z = Mix(-0.02f, 0.24f, u) + 0.02f * hang * std::sin(5 * u); return place(V3(0.5f * sd * kSeatPitch + sd * (Mix(a.a, c.a, t) + hang * (0.012f + 0.012f * std::sin(2 * kPi * 3.2f * u + 2 * v))), Mix(a.b, c.b, t) + 0.005f * std::sin(22 * u + 6 * v), z)); };
        b.Surface(24, 42, [&](float u, float v) { return at(u, v); }, [&](float u, float v) { return P2{ u * 0.26f, v * 0.75f }; }, [&](const V3& p) { return p - place(V3(0.5f * sd * kSeatPitch, 0.45f, 0.1f)); });
        for (int k = 0; k < 22; k++) { const V3 p = at(((float)k + 0.5f) / 22, 1.0f); if (k % 8 == 0) b.NewPiece(); Spike(b, p, p + V3(0.004f * std::sin(3.0f * (float)k), -0.055f - 0.012f * Hash01(id, k), 0.004f * std::cos(2.0f * (float)k)), 0.0032f, 0.0022f, 4); }
    }
}

// ------------------------------------------------------------------- outside
struct Crater { float x, z, r; };
inline const std::vector<Crater>& Craters()
{
    static const std::vector<Crater> all = []()
    {
        std::vector<Crater> v;
        for (int k = 0; k < 230; k++)
        {
            const float d = 11.0f * std::pow(130.0f, Hash01(k, 1, 2401)), a = 0.05f + 3.0f * Hash01(k, 2, 2401), r = d * (0.035f + 0.16f * std::pow(Hash01(k, 3, 2401), 2.4f));
            const V3 p = Afar(a, d, 0); v.push_back({ p.x, p.z, r });
        }
        return v;
    }();
    return all;
}
inline float Regolith(float x, float z, bool fine)
{
    const float r = std::sqrt(x * x + z * z);
    float y = 0.5f * (Noise3(V3(x * 0.05f, 0, z * 0.05f), 2411) - 0.5f) + (fine ? 0.10f * (Fbm3(V3(x * 0.6f, 0, z * 0.6f), 3, 2413) - 0.5f) * Smooth(400.0f, 30.0f, r) : 0.0f);
    // Hills beyond the plain, sharper as they rise.
    const float ridge = 1 - std::fabs(2 * Fbm3(V3(x * 0.0011f + 3, 0, z * 0.0011f), 5, 2415) - 1);
    y += 190.0f * Smooth(420.0f, 2600.0f, r) * Max(ridge * ridge - 0.34f, 0.0f) + 40.0f * Smooth(250.0f, 1500.0f, r) * (Fbm3(V3(x * 0.004f, 0, z * 0.004f), 4, 2417) - 0.42f)
        + 9.0f * Smooth(60.0f, 420.0f, r) * (Fbm3(V3(x * 0.021f, 0, z * 0.021f), 5, 2419) - 0.5f) + 0.55f * (Fbm3(V3(x * 0.21f, 0, z * 0.21f), 4, 2425) - 0.5f);
    for (const Crater& c : Craters())
    {
        const float dx = x - c.x, dz = z - c.z, q2 = (dx * dx + dz * dz) / (c.r * c.r);
        if (q2 > 6.0f) continue;
        const float q = std::sqrt(q2), bowl = q < 1 ? -0.21f + 0.29f * q2 * q2 : 0.0f, rim = 0.085f * std::exp(-(q - 1) * (q - 1) * (q < 1 ? 30.0f : 5.0f));
        y += c.r * ((q < 1 ? Min(bowl, 0.0f) : 0.0f) + rim);
    }
    return y;
}
inline void BuildMoonOutside(Builder& b, const Hall& h)
{
    const float y0 = h.floor - 1.15f;
    b.mat = Heaven; b.NewPiece();
    b.Surface(48, 24, [&](float u, float v) { const float a = 2 * kPi * u, e = kPi * (v - 0.5f); return V3(9000.0f * std::cos(e) * std::cos(a), 9000.0f * std::sin(e), 9000.0f * std::cos(e) * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p * -1.0f; });
    // The plain, for what the window shows: finer near by. Its shadows are marched here.
    const int nu = 420, nv = 230;
    const V3 sun = Norm(V3(-0.42f, 0.36f, -0.84f));             // (raking light: the plain is lit from beside the window)
    std::vector<V3> p((size_t)(nu + 1) * (nv + 1));
    std::vector<float> shade(p.size());
    ParallelFor(nv + 1, 4, [&](int j) { for (int i = 0; i <= nu; i++) { const float d = 5.4f * std::pow(1150.0f, (float)j / nv); const V3 q = Afar(Mix(-0.05f, 3.2f, (float)i / nu), d, 0); p[(size_t)j * (nu + 1) + i] = V3(q.x, y0 + Regolith(q.x, q.z, true), q.z); } });
    ParallelFor(nv + 1, 4, [&](int j) { for (int i = 0; i <= nu; i++)
    {
        const V3 q = p[(size_t)j * (nu + 1) + i];
        const float d = std::sqrt(q.x * q.x + q.z * q.z);
        float lit = 1, t = 0.010f * d + 0.05f;
        for (int s = 0; s < 26 && lit > 0; s++, t *= 1.30f) { const V3 o = q + sun * t; lit = Min(lit, Sat(0.5f + (o.y - y0 - Regolith(o.x, o.z, false) + 0.0035f * d) / (0.035f * t + 0.004f * d))); }
        shade[(size_t)j * (nu + 1) + i] = lit;
    } });
    b.mat = Moonscape; b.NewPiece();
    const uint32_t base = (uint32_t)b.mesh.v.size();
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++)
    {
        auto at = [&](int a, int c) { return p[(size_t)std::min(std::max(c, 0), nv) * (nu + 1) + std::min(std::max(a, 0), nu)]; };
        V3 n = Norm(Cross(at(i + 1, j) - at(i - 1, j), at(i, j + 1) - at(i, j - 1)));
        if (n.y < 0) n = n * -1.0f;
        b.Add(at(i, j), n, shade[(size_t)j * (nu + 1) + i], 0);
    }
    for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { const uint32_t a = base + (uint32_t)(j * (nu + 1) + i); b.Quad(a, a + 1, a + nu + 2, a + nu + 1); }
    // Boulders.
    for (int k = 0; k < 520; k++)
    {
        const float d = 8.0f + 140.0f * std::pow(Hash01(k, 1, 2421), 2.2f), a = 0.1f + 2.9f * Hash01(k, 2, 2421), r = 0.012f * d * (0.25f + 1.3f * std::pow(Hash01(k, 3, 2421), 4.0f)) + 0.03f;
        const V3 q = Afar(a, d, 0), c(q.x, y0 + Regolith(q.x, q.z, true) + 0.25f * r, q.z);
        b.mat = Moonscape; if (k % 8 == 0) b.NewPiece();
        const int n = r > 0.5f ? 14 : 8;
        b.Surface(n, n / 2 + 1, [&](float u, float v) { const float t = 2 * kPi * (u >= 1 ? 0.0f : u), f = kPi * v; const V3 o(std::sin(f) * std::cos(t), 0.72f * std::cos(f), std::sin(f) * std::sin(t)); return c + o * (r * (0.62f + 0.75f * Noise3(o * 2.1f + V3((float)k, 0, 0), 2423))); }, [&](float, float) { return P2{ 1, 1 }; }, [&](const V3& o) { return o - c; });
    }
}

inline void BuildMoon(Builder& b, const Hall& h)
{
    BuildMoonShell(b, h);
    BuildMoonRoof(b, h);
    BuildFloor(b, h);
    BuildSuitCase(b, h);
    // A blueprint and the mission's patch on the right wall, cases under them.
    const float pz = h.zF + 1.75f, x = h.hw - 0.012f, py = Min(0.10f, h.cornice - 1.25f);
    const V3 in(-1, 0, 0);
    auto rect = [&](float y0, float y1, float half, float d) { Beam(b, V3(x - d, y0, pz - half), V3(x - d, y0, pz + half), 0.028f, 0.03f, in, Steel); Beam(b, V3(x - d, y1, pz - half), V3(x - d, y1, pz + half), 0.028f, 0.03f, in, Steel); for (int e = -1; e <= 1; e += 2) Beam(b, V3(x - d, y0, pz + (float)e * half), V3(x - d, y1, pz + (float)e * half), 0.028f, 0.03f, in, Steel); };
    const float ph = 0.60f;
    Print(b, Decal, 3, [&](float u, float v) { return V3(x - 0.02f, py + ph * (2 * v - 1), pz + 0.48f * (2 * u - 1)); }, in, 8);
    rect(py - ph, py + ph, 0.48f, 0.02f);
    const float cy = Min(py + ph + 0.40f, h.cornice - 0.30f);
    LatheOn(b, V3(x, cy, pz), in, { { 0.265f, 0.045f }, { 0.29f, 0.040f }, { 0.295f, 0.0f } }, 48);
    Print(b, Decal, 2, [&](float u, float v) { const float a = 2 * u - 1, c = 2 * v - 1, k = Max(std::fabs(a), std::fabs(c)) / Max(std::hypot(a, c), 1e-4f); return V3(x - 0.042f, cy + 0.265f * c * k, pz + 0.265f * a * k); }, in, 14);
    b.mat = Steel;
    const float rx = h.hw - 0.46f;
    FlightCase(b, V3(rx, h.floor, h.zF + 1.02f), V3(0.40f, 0.33f, 0.30f), -0.5f * kPi, 12, 1);
    FlightCase(b, V3(rx + 0.04f, h.floor + 0.66f, h.zF + 1.05f), V3(0.30f, 0.17f, 0.25f), -0.5f * kPi + 0.12f, 0, 2);
    FlightCase(b, V3(rx - 0.02f, h.floor, h.zF + 1.95f), V3(0.36f, 0.25f, 0.28f), -0.5f * kPi - 0.06f, 12, 3);
    // By the screen on the left: the rack; then the telescope.
    const float edge = MoonScreen(h).s1 + MoonBand(h) + 0.30f, room = h.hw - 0.12f - edge;
    if (room > 0.75f)
    {
        const float half = Min(0.52f, 0.5f * room - 0.02f);
        EquipmentRack(b, V3(-edge - 0.5f * room, h.floor, h.zF + 0.03f), half, 1.66f);
        EquipmentRack(b, V3(edge + 0.5f * room, h.floor, h.zF + 0.03f), half, 1.30f);
    }
    Telescope(b, V3(-h.hw + 1.05f, h.floor, h.zF + 1.35f), V3(-1.0f, 0.42f, -0.30f));
    // At the rows' ends: cases with what the crew left on them.
    static const Blob glove = SpaceGlove(0.0052f);
    for (int side = -1; side <= 1; side += 2) for (int r = 0; r < kRows; r += 2)
    {
        const float sd = (float)side, half = 0.235f, tall = 0.245f;
        const V3 c = CrateAt(h, r, side) + V3(sd * 0.07f, 0, 0), top = c + V3(0, 2 * tall + 0.016f, 0);
        FlightCase(b, c, V3(half, tall, 0.25f), sd * -0.10f, 12, (uint32_t)(4 + r));
        if ((r == 2) == (side < 0)) { BarnLantern(b, top + V3(sd * 0.05f, 0, -0.04f), 1.25f); Mug(b, top + V3(sd * -0.13f, 0, 0.12f), side > 0 ? 2.8f : 0.3f, Suit); }
        else
        {
            Helmet(b, Facing(top + V3(sd * 0.03f, 0.176f, -0.02f), V3(-sd * 0.75f, 0.10f, 0.55f * (r ? 1.0f : 1.0f)), 0.92f));
            b.mat = Suit; b.NewPiece(); Stamp(b, glove, Facing(top + V3(sd * -0.14f, 0, 0.17f), V3(-sd * 0.8f, 0, 0.6f), 1.0f));
        }
    }
    // And at the back.
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side, y = h.t0 + 2 * h.riser, z = h.zB - 0.42f;
        if (side < 0 && z - SuitAt(h).z < 1.0f) continue;
        FlightCase(b, V3(sd * (h.hw - 0.62f), y, z), V3(0.42f, 0.30f, 0.27f), kPi, 12, 8);
        FlightCase(b, V3(sd * (h.hw - 0.60f), y + 0.60f, z + 0.02f), V3(0.31f, 0.16f, 0.22f), kPi + sd * 0.1f, 0, 9);
    }
    BuildMoonOutside(b, h);
}

inline std::vector<Glow> MoonGlows(const Hall& h)
{
    std::vector<Glow> g;
    const V3 amber = kAmber * 2.3f, ice = kIce * 1.35f;
    const float in = h.hw - kMoonSlope;
    for (int k = 0; k <= h.bays; k++) for (int e = -1; e <= 1; e += 2) for (float t : { 0.36f, 0.66f })
    {
        const float sd = (float)e, z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.13f), h.zB - 0.13f);
        const V3 n = Norm(V3(-sd * (h.apex - h.cornice), -kMoonSlope, 0));
        g.push_back({ Mix(V3(sd * h.hw, h.cornice, z), V3(sd * in, h.apex, z), t) + n * 0.25f, n, 0.020f, 0, amber });
    }
    const V3 c = RingMiddle(h);
    for (int k = 0; k < h.bays; k++) for (int e = -1; e <= 1; e += 2)
    {
        const float z = h.zF + ((float)k + 0.5f) * h.bay, x = (float)e * 0.56f * in;
        if (std::hypot(x - c.x, z - c.z) > 1.72f) g.push_back({ V3(x, h.apex - 0.15f, z), V3(0, -1, 0), 0.085f, 0.45f * h.bay, ice });
    }
    const Oct o = MoonScreen(h);
    const float band = MoonBand(h), T = o.y1 + 0.5f * band, z = h.zF + 0.16f;
    for (float x : { -0.7f, -0.48f, 0.48f, 0.7f }) g.push_back({ V3(x * o.s1, T, z), V3(0, 0, 1), 0.014f, 0, ice });
    for (float x : { -0.08f, 0.08f }) g.push_back({ V3(x * o.s1, T, z), V3(0, 0, 1), 0.010f, 0, amber });
    for (int e = -1; e <= 1; e += 2) for (float t : { 0.3f, 0.7f }) g.push_back({ V3((float)e * (o.s1 + 0.5f * band), Mix(o.y0, o.y1, t), z), V3(0, 0, 1), 0.022f, 0, amber });
    const float px = o.s1 + band + 0.22f;
    for (int e = -1; e <= 1; e += 2) for (float t : { 0.6f, 0.82f }) g.push_back({ V3((float)e * t * px, h.floor + 0.10f, h.zF + 0.47f), V3(0, 0, 1), 0.012f, 0, amber });
    const V3 s = SuitAt(h);
    g.push_back({ s + V3(0.18f, 1.86f, 0), V3(0, -1, 0), 0.050f, 0.3f, amber * 1.1f });
    g.push_back({ s + V3(-0.28f, 1.1f, 0.42f), V3(0.8f, 0, -0.6f), 0.020f, 0, amber }); g.push_back({ s + V3(-0.28f, 1.1f, -0.42f), V3(0.8f, 0, 0.6f), 0.020f, 0, amber });
    g.push_back({ s + V3(0.47f, 0.09f, 0), V3(1, 0, 0), 0.018f, 0.4f, amber });
    return g;
}

// ------------------------------------------------------------------- its textures
inline Texel BulkheadTexel(float u, float v)
{
    // Painted steel, scuffed to the metal at its edges: plates of several sizes, seams, rivets.
    const int cx = (int)(u * 2) & 1, cy = (int)(v * 2) & 1;
    const uint32_t who = Hash(cx, cy, 2501);
    float a = Frac(u * 2), c = Frac(v * 2), sx = 2, sy = 2;
    if (who % 3 == 0) { a = Frac(a * 2); sx = 4; } else if (who % 3 == 1) { c = Frac(c * 2); sy = 4; }
    const float ex = Min(a, 1 - a) / sx, ey = Min(c, 1 - c) / sy, edge = Min(ex, ey), joint = 1 - Smooth(0.0016f, 0.0036f, edge);
    const float rx = Frac(a * 8 * (2 / sx)) - 0.5f, ry = Frac(c * 8 * (2 / sy)) - 0.5f;
    const float rivet = edge > 0.007f && edge < 0.024f ? Smooth(0.0052f, 0.0038f, std::hypot(ey < ex ? rx / 16 : ex - 0.0155f, ey < ex ? ey - 0.0155f : ry / 16)) : 0.0f;
    const float grime = TileFbm(u, v, 5, 5, 6, 2503), fine = TileFbm(u, v, 48, 48, 3, 2505), scratch = Smooth(0.80f, 0.90f, TileNoise(u * 24, v * 260, 24, 260, 2507)) * Smooth(0.5f, 0.7f, grime);
    const float worn = Sat(Smooth(0.022f, 0.004f, edge) * Smooth(0.42f, 0.62f, fine * 0.5f + grime * 0.5f) + 0.6f * scratch + 0.5f * rivet);
    V3 col = V3(0.150f, 0.153f, 0.165f) * (0.55f + 0.75f * grime + 0.18f * (float)(who & 255) / 255.0f);
    col = Mix(col, V3(0.44f, 0.43f, 0.42f), 0.65f * worn) * (1 - 0.8f * joint);
    return { col, 0.44f + 0.20f * (grime - 0.5f) + 0.20f * worn - 0.2f * joint, 0.5f + 0.05f * fine - 0.5f * joint + 0.32f * rivet };
}
inline Texel DeckPlateTexel(float u, float v)
{
    // Two by two: smooth plates, and two of open grating.
    const int ix = (int)(u * 2) & 1, iy = (int)(v * 2) & 1;
    const float a = Frac(u * 2), c = Frac(v * 2), edge = Min(Min(a, 1 - a), Min(c, 1 - c)) * 0.5f, joint = 1 - Smooth(0.0016f, 0.0040f, edge);
    const float grime = TileFbm(u, v, 5, 5, 6, 2511), fine = TileFbm(u, v, 60, 60, 3, 2513), streak = TileNoise(u * 16, v * 130, 16, 130, 2515);
    V3 col = V3(0.105f, 0.108f, 0.118f) * (0.50f + 0.80f * grime + 0.15f * streak);
    float gloss = 0.80f - 0.26f * grime + 0.06f * fine, height = 0.55f + 0.03f * fine + 0.02f * streak;
    if (ix == iy && edge > 0.022f)
    {
        // Slots in staggered rows, their lips raised.
        const float row = c * 28, off = ((int)row & 1) ? 0.5f : 0.0f, col1 = a * 16 + off, x = (Frac(col1) - 0.5f) * 1.75f, y = Frac(row) - 0.5f;
        const float q = std::hypot(Max(std::fabs(x) - 0.34f, 0.0f), y), hole = Smooth(0.33f, 0.26f, q), lip = Smooth(0.46f, 0.36f, q) * (1 - hole);
        col = Mix(col, V3(0.24f, 0.24f, 0.25f), 0.5f * lip) * (1 - 0.93f * hole); gloss = Mix(gloss - 0.10f, 0.12f, hole); height += 0.22f * lip - 0.50f * hole;
    }
    const float frame = Smooth(0.0235f, 0.0215f, edge) * Smooth(0.0175f, 0.0195f, edge);
    height += 0.10f * (ix == iy ? frame : 0.0f) - 0.45f * joint; col = col * (1 - 0.75f * joint);
    return { col, gloss * (1 - 0.6f * joint), height };
}
inline Texel MeshTexel(float u, float v)
{
    // A fine round-holed sheet.
    const float row = v * 24, x = Frac(u * 20 + (((int)row & 1) ? 0.5f : 0.0f)) - 0.5f, y = (Frac(row) - 0.5f) * 0.866f, d = std::hypot(x, y), hole = Smooth(0.36f, 0.29f, d);
    return { V3(0.17f, 0.17f, 0.18f) * (0.8f + 0.4f * TileFbm(u, v, 5, 5, 4, 2521)) * (1 - 0.94f * hole), 0.55f * (1 - hole) + 0.1f, 0.6f - 0.5f * hole };
}
} // namespace lux
