#pragma once

// The Future Room (XHALLS.md): the halls' rows (room_luxury.h) in a sky lounge. A dome on
// metal ribs, its left half glass over a sea of clouds at sunset with floating cities at their
// true size and distance; a screen in nested rings of metal and light; a great ring lamp round
// a hologram; pearl-shelled recliners, blossom trees, holographic tables.
// Included at the end of room_luxury.h, after room_hell.h (its noise and small shapes).

namespace lux
{
// ------------------------------------------------------------------- the dome
static const float kDomePower = 0.80f;                      // a superellipse: shoulders fuller than a circle's
static const float kGlassTo = 0.47f;                        // the glass, from the left sill to here of the way over
static const float kLedge = 0.30f;                          // the sill's shelf
static const float kLoungeRing = 1.42f, kLoungeInner = 0.95f, kLoungeCore = 0.50f;      // the ring lamp's three lights
static const V3 kWarm(1.0f, 0.60f, 0.28f), kCyan(0.08f, 0.52f, 1.0f);
// The sill rises with the rows.
inline float SillAt(const Hall& h, float z)
{
    const float rear = h.t0 + (float)(kRows - 1) * h.riser;
    return h.floor + 0.42f + (rear - h.floor) * Smooth(h.z0 - 2.7f, h.z0 + 2.0f * h.pitch - 0.5f, z);
}
// The dome's line at z: t from 0, the left sill, over the crown to 1, the right. `in`: how far inside it.
inline V3 DomeAt(const Hall& h, float t, float z, float in = 0)
{
    const float a = kPi * t, c = std::cos(a), s = Max(std::sin(a), 0.0f), y0 = SillAt(h, z);
    return V3(-(h.hw - in) * std::copysign(std::pow(std::fabs(c), kDomePower), c), y0 + (h.apex - in - y0) * std::pow(s, kDomePower), z);
}
inline float DomeTop(const Hall& h, float x, float z)
{
    const float c = std::pow(Min(std::fabs(x) / h.hw, 1.0f), 1.0f / kDomePower), y0 = SillAt(h, z);
    return y0 + (h.apex - y0) * std::pow(std::sqrt(Max(1 - c * c, 0.0f)), kDomePower);
}
inline V3 RingMiddle(const Hall& h) { return V3(0, h.apex, Mix(h.zF, h.zB, 0.50f)); }

// ------------------------------------------------------------------- the screen's frame
// Nested rounded rectangles round the opening: f 0 at the opening, 1 at the frame's outer edge.
struct Bezel
{
    float hx, top, bottom, mx, mt, mb;
    // A margin of `m` all round, less below where the floor is near.
    Bezel(const Hall& h, float m) : hx(h.open), top(h.top), bottom(h.bottom), mx(m), mt(m), mb(Min(m, h.bottom - h.floor - 0.03f)) {}
    explicit Bezel(const Hall& h)
    {
        hx = h.open; top = h.top; bottom = h.bottom;
        float m = 0.86f;
        while (m > 0.34f && top + m > DomeTop(h, hx + m - 0.16f, h.zF) - 0.08f) m -= 0.04f;
        mx = mt = m;
        mb = Min(m, bottom - h.floor - 0.03f);
    }
    float Round(float f) const { return 0.13f + 0.42f * f; }
    static const int kArc = 9, kWide = 26, kTall = 16;
    static int Count() { return 4 * kArc + 2 * kWide + 2 * kTall; }
    P2 Point(int i, float f, float r) const
    {
        const float X = hx + f * mx, T = top + f * mt, B = bottom - f * mb;
        i = (i % Count() + Count()) % Count();
        r = Min(r, 0.45f * (T - B));
        // From the bottom's left end, counter-clockwise.
        struct Side { P2 a, b; P2 c; float from; int cuts; };
        const Side s[4] = { { { -X + r, B }, { X - r, B }, { X - r, B + r }, -0.5f * kPi, kWide }, { { X, B + r }, { X, T - r }, { X - r, T - r }, 0, kTall },
                            { { X - r, T }, { -X + r, T }, { -X + r, T - r }, 0.5f * kPi, kWide }, { { -X, T - r }, { -X, B + r }, { -X + r, B + r }, kPi, kTall } };
        for (const Side& q : s)
        {
            if (i < q.cuts) { const float t = (float)i / (float)q.cuts; return { Mix(q.a.a, q.b.a, t), Mix(q.a.b, q.b.b, t) }; }
            i -= q.cuts;
            if (i < kArc) { const float t = q.from + 0.5f * kPi * (float)i / kArc; return { q.c.a + r * std::cos(t), q.c.b + r * std::sin(t) }; }
            i -= kArc;
        }
        return { -X + r, B };
    }
    P2 At(float u, float f, float r) const
    {
        const float q = u * (float)Count(), i = std::floor(q);
        const P2 a = Point((int)i, f, r), b = Point((int)i + 1, f, r);
        return { Mix(a.a, b.a, q - i), Mix(a.b, b.b, q - i) };
    }
    float Length() const { return 4 * (hx + mx) + 2 * (top - bottom + mt + mb); }
};
static const float kNeonIn = 0.235f;                        // the frame's cyan ring, as its f

// ------------------------------------------------------------------- the layout
inline V3 GlobeStand(const Hall& h) { return V3(h.hw - 1.05f, h.floor, h.zF + 1.15f); }
inline V3 CityTable(const Hall& h) { const float x = h.hw - 1.12f; return V3(x, h.t0, 0.5f * (h.Edge(0, x) + h.Edge(1, x))); }

inline void NextLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear();
    const V3 c = RingMiddle(h);
    for (int k = 0; k < 8; k++) { const float a = 2 * kPi * ((float)k + 0.5f) / 8; h.lamps.push_back({ c + V3(kLoungeRing * std::cos(a), -0.52f, kLoungeRing * std::sin(a)), 0.40f }); }
    // (A negative power: a cyan light.)
    h.lamps.push_back({ c + V3(0, -0.80f, 0), -0.55f });
    const Bezel z(h);
    const float x = z.hx + kNeonIn * z.mx, top = z.top + kNeonIn * z.mt, mid = 0.5f * (z.top + z.bottom);
    h.lamps.push_back({ V3(-x, mid, h.zF + 0.26f), -0.34f });
    h.lamps.push_back({ V3(x, mid, h.zF + 0.26f), -0.34f });
    h.lamps.push_back({ V3(-0.5f * x, top, h.zF + 0.26f), -0.26f });
    h.lamps.push_back({ V3(0.5f * x, top, h.zF + 0.26f), -0.26f });
    for (int side = -1; side <= 1; side += 2) h.lamps.push_back({ LanternAt(h, 1, side) + V3(0, 0.10f, 0), 0.05f });
    h.lamps.push_back({ CityTable(h) + V3(0, 1.0f, 0), -0.16f });
}

// ------------------------------------------------------------------- the shell
inline void BuildRibs(Builder& b, const Hall& h)
{
    auto rib = [&](float z, float half, float deep, float t0, float t1, uint8_t mat, bool line)
    {
        const int n = std::max(6, (int)((t1 - t0) * 76));
        b.mat = mat; b.NewPiece();
        // Its cross-section: a flat face with chamfered shoulders.
        const P2 pr[6] = { { -half, -0.02f }, { -half, deep - 0.03f }, { -half + 0.02f, deep }, { half - 0.02f, deep }, { half, deep - 0.03f }, { half, -0.02f } };
        for (int q = 0; q < 5; q++)
            b.Surface(n, 1, [&](float u, float v) { return DomeAt(h, Mix(t0, t1, u), z + Mix(pr[q].a, pr[q + 1].a, v), Mix(pr[q].b, pr[q + 1].b, v)); },
                      [&](float u, float v) { return P2{ Mix(pr[q].a, pr[q + 1].a, v) + (float)q * 0.2f, u * (t1 - t0) * 11.0f }; },
                      [&](const V3& p) { return q == 0 || q == 4 ? V3(0, 0, q == 0 ? -1.0f : 1.0f) : V3(-p.x, 0.6f - p.y, 0); });
        if (!line) return;
        b.mat = Amber; b.NewPiece();
        b.Surface(n, 1, [&](float u, float v) { return DomeAt(h, Mix(t0, t1, u), z + Mix(-0.017f, 0.017f, v), deep + 0.004f); }, [&](float u, float v) { return P2{ u * 5, v }; }, [&](const V3& p) { return V3(-p.x, 0.6f - p.y, 0); });
    };
    for (int k = 0; k <= h.bays; k++)
    {
        const float z = k == 0 ? h.zF + 0.09f : (k == h.bays ? h.zB - 0.09f : h.zF + (float)k * h.bay);
        const bool end = k == 0 || k == h.bays;
        rib(z, end ? 0.10f : 0.050f, end ? 0.15f : 0.11f, 0.0f, kGlassTo, Gunmetal, end);
        rib(z, end ? 0.12f : 0.085f, 0.13f, kGlassTo - 0.004f, 1.0f, Chrome, true);
    }
    // The glass's glazing bars, and the beam between it and the solid side.
    for (float t : { 0.145f, 0.300f })
    {
        std::vector<V3> bar;
        for (int k = 0; k <= 40; k++) bar.push_back(DomeAt(h, t, Mix(h.zF, h.zB, (float)k / 40), 0.03f));
        b.mat = Gunmetal; b.NewPiece(); b.Tube(bar, false, 0.017f, 7);
    }
    b.mat = Chrome; b.NewPiece();
    const P2 beam[6] = { { -0.012f, 0.0f }, { -0.012f, 0.09f }, { -0.008f, 0.12f }, { 0.012f, 0.12f }, { 0.016f, 0.09f }, { 0.016f, 0.0f } };
    for (int q = 0; q < 5; q++)
        b.Surface(60, 1, [&](float u, float v) { return DomeAt(h, kGlassTo + Mix(beam[q].a, beam[q + 1].a, v), Mix(h.zF, h.zB, u), Mix(beam[q].b, beam[q + 1].b, v)); }, [&](float u, float v) { return P2{ v * 0.1f + q * 0.1f, u * 9.0f }; },
                  [&](const V3&) { return q == 0 ? V3(-1, 0, 0) : (q == 4 ? V3(1, 0, 0) : V3(0, -1, 0)); });
    b.mat = Neon; b.NewPiece();
    b.Surface(60, 1, [&](float u, float v) { return DomeAt(h, kGlassTo + 0.002f + Mix(-0.0025f, 0.0025f, v), Mix(h.zF + 0.2f, h.zB - 0.2f, u), 0.124f); }, [&](float u, float v) { return P2{ u * 9, v }; }, [&](const V3&) { return V3(0, -1, 0); });
}

inline void BuildLoungeShell(Builder& b, const Hall& h)
{
    // The solid half, panel by panel: each stands proud of its joints.
    const float cuts[6] = { kGlassTo, 0.575f, 0.68f, 0.785f, 0.885f, 1.0f };
    for (int k = 0; k < h.bays; k++) for (int q = 0; q < 5; q++)
    {
        const float za = h.zF + (float)k * h.bay, zb = za + h.bay;
        b.mat = Hull; b.NewPiece();
        b.Surface(20, 14, [&](float u, float v)
        {
            const float edge = Min(Min(u, 1 - u) * h.bay, Min(v, 1 - v) * 1.0f), up = 0.022f * Smooth(0.010f, 0.030f, edge);
            return DomeAt(h, Mix(cuts[q], cuts[q + 1], v), Mix(za, zb, u), up);
        }, [&](float u, float v) { return P2{ Mix(za, zb, u), Mix(cuts[q], cuts[q + 1], v) * 11.0f }; }, [&](const V3& p) { return V3(-p.x, 0.6f - p.y, 0); });
    }
    // The sills: a wall up from the floor, a shelf, a light under its lip.
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side, x0 = h.hw - kLedge;
        b.mat = Hull; b.NewPiece();
        b.Surface(110, 6, [&](float u, float v) { const float z = Mix(h.zF, h.zB, u); return V3(sd * x0, Mix(h.floor, SillAt(h, z) - 0.03f, v), z); }, [&](float u, float v) { const float z = Mix(h.zF, h.zB, u); return P2{ z, v * (SillAt(h, z) - h.floor) }; },
                  [&](const V3&) { return V3(-sd, 0, 0); });
        b.mat = Chrome; b.NewPiece();
        const P2 lip[5] = { { x0 + 0.01f, -0.05f }, { x0 - 0.035f, -0.045f }, { x0 - 0.045f, -0.020f }, { x0 - 0.025f, 0.0f }, { h.hw + 0.02f, 0.0f } };
        for (int q = 0; q < 4; q++)
            b.Surface(110, q == 3 ? 5 : 1, [&](float u, float v) { const float z = Mix(h.zF, h.zB, u); return V3(sd * Mix(lip[q].a, lip[q + 1].a, v), SillAt(h, z) + Mix(lip[q].b, lip[q + 1].b, v), z); },
                      [&](float u, float v) { return P2{ v * 0.3f, Mix(h.zF, h.zB, u) }; }, [&](const V3&) { return q == 3 ? V3(0, 1, 0) : (q == 0 ? V3(0, -1, 0) : V3(-sd, 0, 0)); });
        b.mat = Neon; b.NewPiece();
        b.Surface(110, 1, [&](float u, float v) { const float z = Mix(h.zF + 0.1f, h.zB - 0.1f, u); return V3(sd * (x0 - 0.004f), SillAt(h, z) - 0.075f - 0.014f * v, z); }, [&](float u, float v) { return P2{ u * 9, v }; }, [&](const V3&) { return V3(-sd, 0, 0); });
    }
    // The end walls, under the dome's line.
    const Bezel frame(h);
    const float ox = frame.hx + frame.mx, ot = frame.top + frame.mt, ob = frame.bottom - frame.mb;
    auto wall = [&](float xa, float xb, bool back, const std::function<float(float)>& lo, const std::function<float(float)>& hi)
    {
        const float z = back ? h.zB : h.zF, dir = back ? -1.0f : 1.0f;
        const int nx = std::max(2, (int)((xb - xa) / 0.10f));
        b.mat = Hull; b.NewPiece();
        b.Surface(nx, 30, [&](float u, float v) { const float x = Mix(xa, xb, u); return V3(x, Mix(lo(x), Max(hi(x), lo(x)), v), z); }, [&](float u, float v) { const float x = Mix(xa, xb, u); return P2{ x, Mix(lo(x), hi(x), v) }; }, [&](const V3&) { return V3(0, 0, dir); });
    };
    auto ground = [&](float) { return h.floor - 0.02f; };
    auto front = [&](float x) { return DomeTop(h, x, h.zF); };
    wall(-h.hw, -ox, false, ground, front); wall(ox, h.hw, false, ground, front);
    wall(-ox, ox, false, [&](float) { return ot; }, front);
    if (ob > h.floor + 0.005f) wall(-ox, ox, false, ground, [&](float) { return ob; });
    wall(-h.hw, h.hw, true, ground, [&](float x) { return DomeTop(h, x, h.zB); });
    // Amber uprights beside the screen's frame, and tall niches of light in the back wall.
    auto upright = [&](float x, float y0, float y1, float z, float dir, uint8_t mat, float half)
    {
        const Frame f{ V3(x, 0, z), V3(dir, 0, 0), V3(0, 0, dir) };
        b.mat = Chrome; b.NewPiece();
        Block(b, V3(x, 0.5f * (y0 + y1), z + dir * 0.02f), V3(half + 0.035f, 0.5f * (y1 - y0) + 0.05f, 0.035f), 0.016f);
        b.mat = mat; b.NewPiece(); b.Panel(f, -half, half, y0, y1, 0.057f, false, 0.12f);
    };
    for (int side = -1; side <= 1; side += 2)
    {
        const float room = h.hw - ox, x = (float)side * (ox + 0.50f * room);
        if (room > 0.55f) upright(x, SillAt(h, h.zF) + 0.05f, DomeTop(h, x, h.zF) - 0.45f, h.zF, 1, Amber, 0.016f);
        for (int k = 0; k < 2; k++) { const float xx = (float)side * (k ? 2.75f : 1.15f), r = h.t0 + 2 * h.riser; upright(xx, r + 0.25f, DomeTop(h, xx, h.zB) - 0.40f, h.zB, -1, k ? Neon : Amber, 0.016f); }
    }
}

// The opening the picture shows through.
inline void ScreenSurface(Builder& b, const Hall& h)
{
    b.mat = Screen;
    b.Surface(h.cyl.curved ? 96 : 1, 1, [&](float u, float v)
    {
        const float y = (0.5f - v) * h.H;
        if (!h.cyl.curved) return V3((u - 0.5f) * h.W, y, 0);
        const float phi = (2.0f * u - 1.0f) * h.cyl.halfWrap;
        return V3(h.cyl.radius * std::sin(phi), y, h.cyl.radius * (1.0f - std::cos(phi)));
    }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 0, 1); });
}
// A moulding round the screen: `pr` its section, (f across the frame, metres out from the wall);
// its corners' radius r0 at the opening and r1 more at the frame's outer edge.
inline void FrameRing(Builder& b, const Hall& h, const Bezel& z, uint8_t mat, const std::vector<P2>& pr, int cuts, bool inward, float r0, float r1)
{
    b.mat = mat; b.NewPiece();
    const float n = (float)(pr.size() - 1);
    b.Surface(Bezel::Count(), (int)n * cuts, [&](float u, float v)
    {
        const float q = Min(v * n, n - 1e-4f), i = std::floor(q);
        const P2 a = pr[(size_t)i], c = pr[(size_t)i + 1];
        const float f = Mix(a.a, c.a, q - i);
        const P2 at = z.At(Min(u, 0.99999f), f, r0 + r1 * f);
        return V3(at.a, at.b, h.zF + Mix(a.b, c.b, q - i));
    }, [&](float u, float v) { return P2{ u * z.Length(), v * 0.25f }; }, [&](const V3& p) { return inward ? V3(-p.x, -p.y, 0.2f) : V3(0, 0, 1); });
}

inline void BuildLoungeScreen(Builder& b, const Hall& h)
{
    const Bezel z(h);
    b.mat = Black; b.NewPiece();
    b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, -z.hx - 0.3f, z.hx + 0.3f, z.bottom - 0.25f, z.top + 0.3f, 0, false, 0.35f);
    ScreenSurface(b, h);
    // Sections of the frame: (f, out from the wall) from the opening outwards.
    auto ring = [&](uint8_t mat, const std::vector<P2>& pr, int cuts, bool inward = false) { FrameRing(b, h, z, mat, pr, cuts, inward, 0.13f, 0.42f); };
    ring(Black, { { 0.0f, -h.zF - 0.09f }, { 0.0f, 0.005f } }, 3, true);
    ring(Circuit, { { 0.0f, 0.005f }, { 0.165f, 0.040f } }, 3);
    ring(Chrome, { { 0.165f, 0.040f }, { 0.180f, 0.075f }, { 0.205f, 0.082f }, { 0.215f, 0.060f } }, 1);
    ring(Neon, { { 0.215f, 0.060f }, { 0.255f, 0.060f } }, 1);
    std::vector<P2> swell;
    for (int k = 0; k <= 9; k++) { const float t = kPi * (float)k / 9; swell.push_back({ 0.255f + 0.150f * (1 - std::cos(t)), 0.060f + 0.05f * (float)k / 9 + 0.150f * std::sin(t) }); }
    ring(Chrome, swell, 1);
    ring(Circuit, { { 0.555f, 0.110f }, { 0.665f, 0.120f } }, 2);
    ring(Amber, { { 0.665f, 0.120f }, { 0.695f, 0.122f } }, 1);
    ring(Chrome, { { 0.695f, 0.122f }, { 0.715f, 0.155f }, { 0.76f, 0.165f }, { 0.90f, 0.10f }, { 1.0f, 0.0f } }, 1);
    // The wall's corners outside the frame's.
    b.mat = Hull; b.NewPiece();
    b.Surface(Bezel::Count(), 1, [&](float u, float v) { const P2 at = z.At(Min(u, 0.99999f), 1.0f, Mix(z.Round(1.0f), 0.002f, v)); return V3(at.a, at.b, h.zF); }, [&](float u, float v) { const P2 at = z.At(Min(u, 0.99999f), 1.0f, Mix(z.Round(1.0f), 0.002f, v)); return at; },
              [&](const V3&) { return V3(0, 0, 1); });
}

// The great ring lamp under the crown.
inline void BuildRingLamp(Builder& b, const Hall& h)
{
    const V3 c = RingMiddle(h);
    auto part = [&](uint8_t mat, const std::vector<P2>& p, int sides = 96) { b.mat = mat; b.NewPiece(); b.Lathe(c, p, sides); };
    std::vector<P2> hoop{ { 1.30f, 0.03f }, { 1.62f, 0.0f } };
    for (int k = 0; k <= 9; k++) { const float t = 0.5f * kPi * (float)k / 9; hoop.push_back({ 1.62f + 0.10f * std::sin(2 * t), -0.10f - 0.26f * std::sin(t) }); }
    hoop.push_back({ 1.52f, -0.395f }); hoop.push_back({ 1.45f, -0.400f });
    part(Chrome, hoop);
    part(Amber, { { 1.45f, -0.400f }, { 1.42f, -0.412f }, { 1.39f, -0.400f } });
    part(Chrome, { { 1.39f, -0.400f }, { 1.34f, -0.395f }, { 1.30f, -0.36f }, { 1.285f, -0.27f } });
    part(Circuit, { { 1.285f, -0.27f }, { 1.03f, -0.24f } });
    part(Chrome, { { 1.03f, -0.24f }, { 1.02f, -0.33f }, { 0.985f, -0.352f } });
    part(Warmth, { { 0.985f, -0.352f }, { 0.95f, -0.365f }, { 0.915f, -0.352f } });
    part(Chrome, { { 0.915f, -0.352f }, { 0.88f, -0.33f }, { 0.87f, -0.24f }, { 0.80f, -0.225f } });
    part(Circuit, { { 0.80f, -0.225f }, { 0.60f, -0.245f } });
    part(Chrome, { { 0.60f, -0.245f }, { 0.585f, -0.30f }, { 0.53f, -0.315f } });
    part(Neon, { { 0.53f, -0.315f }, { 0.50f, -0.325f }, { 0.47f, -0.315f } });
    part(Chrome, { { 0.47f, -0.315f }, { 0.43f, -0.30f }, { 0.36f, -0.22f }, { 0.16f, -0.24f }, { 0.08f, -0.30f }, { 0.002f, -0.32f } }, 64);
    // Spokes and fittings on the dark rings.
    for (int k = 0; k < 24; k++)
    {
        const float a = 2 * kPi * (float)k / 24, ca = std::cos(a), sa = std::sin(a);
        b.mat = k % 3 == 0 ? Chrome : Gunmetal; b.NewPiece();
        const V3 out(ca, 0, sa), along(-sa, 0, ca);
        const float r = k % 3 == 0 ? 1.155f : 1.16f;
        b.Cushion(V3(k % 3 == 0 ? 0.125f : 0.055f, 0.020f, k % 3 == 0 ? 0.026f : 0.075f), 0.008f, 0, 2, [&](const V3& p) { return c + out * (r + p.x) + along * p.z + V3(0, p.y - 0.258f, 0); });
        if (k % 3 == 1) { b.mat = Neon; b.Cushion(V3(0.035f, 0.004f, 0.006f), 0.002f, 0, 1, [&](const V3& p) { return c + out * (r + p.x) + along * p.z + V3(0, p.y - 0.282f, 0); }); }
    }
    // The hologram: a turning world and its rings (drawn in light: Holo, HoloRing).
    const V3 g = c + V3(0, -0.72f, 0);
    b.mat = Holo; b.NewPiece(); b.seed = 10;
    std::vector<P2> ball;
    for (int k = 0; k <= 28; k++) { const float t = kPi * (float)k / 28; ball.push_back({ 0.27f * std::sin(t), 0.27f * std::cos(t) }); }
    b.Lathe(g, ball, 48);
    for (int k = 0; k < 3; k++)
    {
        const float tilt = 0.20f + 0.25f * (float)k, r0 = 0.40f + 0.13f * (float)k, turn = 1.9f * (float)k;
        b.mat = HoloRing; b.NewPiece();
        b.Surface(72, 1, [&](float u, float v)
        {
            const float a = 2 * kPi * u, r = r0 + (0.012f + 0.02f * (float)(k & 1)) * v, x = r * std::cos(a), zz = r * std::sin(a);
            return g + V3(x * std::cos(turn) - zz * std::sin(turn), zz * std::sin(tilt) * 0.6f, x * std::sin(turn) + zz * std::cos(turn));
        }, [&](float u, float v) { return P2{ u * 40.0f, v }; }, [&](const V3&) { return V3(0, 1, 0); });
    }
}

// ------------------------------------------------------------------- trees
inline void Flower(Builder& b, const V3& c, const V3& face, float r, float turn)
{
    const V3 s = Norm(Cross(face, std::fabs(face.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), t = Cross(face, s);
    const uint32_t base = b.Add(c - face * (0.10f * r), face, 0, 0);
    for (int k = 0; k < 10; k++)
    {
        const float a = turn + kPi * (float)k / 5, rr = k & 1 ? 0.52f * r : r;
        b.Add(c + s * (rr * std::cos(a)) + t * (rr * std::sin(a)) + face * (k & 1 ? 0.0f : 0.22f * r), Norm(face + (s * std::cos(a) + t * std::sin(a)) * 0.35f), 1, (float)(k & 1));
    }
    for (uint32_t k = 0; k < 10; k++) for (uint32_t q : { base, base + 1 + k, base + 1 + (k + 1) % 10 }) b.mesh.i.push_back(q);
}
inline void OneLeaf(Builder& b, const V3& c, const V3& along, const V3& up, float l)
{
    const V3 s = Norm(Cross(along, up)) * (0.34f * l);
    const V3 n = Norm(Cross(s, along));
    const uint32_t k = b.Add(c, n, 0, 0);
    b.Add(c + along * (0.5f * l) + s, n, 0.5f, 1); b.Add(c + along * l - n * (0.12f * l), n, 1, 0); b.Add(c + along * (0.5f * l) - s, n, 0.5f, 1);
    b.Quad(k, k + 1, k + 2, k + 3);
}

// A tree in a planter: `blossom` petals or leaves, about `count` of them.
inline void BuildTree(Builder& b, const V3& foot, float height, float spread, int count, bool blossom, uint32_t id)
{
    std::vector<V3> tips;
    b.mat = Bark; b.NewPiece();
    const std::function<void(const V3&, const V3&, float, float, int, uint32_t)> grow = [&](const V3& from, const V3& dir, float len, float r, int depth, uint32_t key)
    {
        V3 p = from, d = dir;
        const int joints = depth == 0 ? 4 : 3;
        float rr = r;
        for (int k = 0; k < joints; k++)
        {
            // Old wood: it winds.
            d = Norm(d + V3(Hash01(key, k, 1) - 0.5f, 0.30f * (Hash01(key, k, 2) - 0.35f), Hash01(key, k, 3) - 0.5f) * (depth == 0 ? 0.55f : 0.75f));
            const V3 q = p + d * (len / (float)joints);
            const float r1 = rr * (depth == 0 ? 0.86f : 0.78f);
            Spike(b, p - d * (0.25f * rr), q, rr, r1, depth < 2 ? 9 : 5, 2);
            p = q; rr = r1;
            if (depth > 0 && k > 0) tips.push_back(p);
        }
        if (depth == 3) { tips.push_back(p); return; }
        const int forks = depth == 0 ? 5 : 3;
        for (int k = 0; k < forks; k++)
        {
            const float a = 2 * kPi * ((float)k + 0.6f * Hash01(key, k, 5)) / (float)forks, lift = depth == 0 ? 0.55f : 0.30f;
            const V3 side(std::cos(a), lift + 0.35f * (Hash01(key, k, 6) - 0.5f), std::sin(a));
            grow(p, Norm(side + d * 0.55f), len * (0.60f + 0.16f * Hash01(key, k, 7)) * (depth == 0 ? spread : 1.0f), rr * 0.66f, depth + 1, Hash(key, k + 11));
        }
    };
    grow(foot, V3(0.12f, 1, 0.08f), 0.44f * height, 0.050f * height, 0, id);
    const V3 heart = foot + V3(0, 0.80f * height, 0);
    for (int k = 0; k < count; k++)
    {
        const V3& tip = tips[Hash(id, k, 21) % tips.size()];
        const V3 off(Hash01(id, k, 22) - 0.5f, Hash01(id, k, 23) - 0.42f, Hash01(id, k, 24) - 0.5f);
        const V3 c = tip + off * V3(0.20f, 0.13f, 0.20f) * height;
        const V3 out = Norm(Norm(c - heart) + Norm(off) * 0.8f + V3(0, 0.35f, 0));
        if ((k & 7) == 0) b.NewPiece();
        if (blossom && (k % 9) != 0) { b.mat = Blossom; Flower(b, c, out, (0.017f + 0.011f * Hash01(id, k, 25)) * (0.7f + 0.3f * height), 6.28f * Hash01(id, k, 26)); }
        else { b.mat = Leaf; OneLeaf(b, c, Norm(out + V3(Hash01(id, k, 27) - 0.5f, -0.2f, Hash01(id, k, 28) - 0.5f)), V3(0, 1, 0), blossom ? 0.045f : 0.052f); }
    }
}
inline void BuildPlanter(Builder& b, const V3& at, float r, float height, bool ring)
{
    b.mat = Pearl; b.NewPiece();
    b.Lathe(at, { { r * 0.90f, height }, { r, height - 0.012f }, { r * 1.02f, height - 0.05f }, { r * 0.94f, 0.45f * height }, { r * 0.76f, 0.05f }, { r * 0.74f, 0.0f } }, 40);
    b.Lathe(at, { { r * 0.86f, height - 0.05f }, { r * 0.90f, height } }, 40);
    b.mat = Bark; b.Lathe(at, { { 0.002f, height - 0.025f }, { r * 0.88f, height - 0.045f } }, 28);
    if (ring) { b.mat = Neon; b.Lathe(at, { { r * 0.795f, 0.075f }, { r * 0.775f, 0.055f } }, 40); }
    // Moss and a few low leaves.
    for (int k = 0; k < 70; k++)
    {
        const float a = 6.2832f * Hash01(k, 31), q = r * 0.84f * std::sqrt(Hash01(k, 32));
        b.mat = Leaf; if ((k & 7) == 0) b.NewPiece();
        OneLeaf(b, at + V3(q * std::cos(a), height - 0.04f, q * std::sin(a)), Norm(V3(std::cos(a + 1.3f), 1.3f, std::sin(a + 1.3f))), V3(std::cos(a), 0.2f, std::sin(a)), 0.05f + 0.04f * Hash01(k, 33));
    }
}

// ------------------------------------------------------------------- furniture
inline void BuildGlobeStand(Builder& b, const Hall& h)
{
    const V3 c = GlobeStand(h);
    auto part = [&](uint8_t mat, const std::vector<P2>& p) { b.mat = mat; b.NewPiece(); b.Lathe(c, p, 56); };
    const float r = 0.40f, top = 0.72f;
    part(Chrome, { { r * 0.55f, top }, { r * 0.94f, top - 0.004f }, { r, top - 0.03f }, { r, top - 0.10f } });
    part(Amber, { { r * 0.985f, top - 0.10f }, { r * 0.985f, top - 0.118f } });
    part(Hull, { { r * 0.97f, top - 0.118f }, { r * 0.97f, 0.14f } });
    part(Neon, { { r * 0.985f, 0.14f }, { r * 0.985f, 0.122f } });
    part(Chrome, { { r, 0.122f }, { r, 0.03f }, { r * 1.06f, 0.0f } });
    part(Neon, { { r * 0.50f, top + 0.010f }, { r * 0.55f, top + 0.006f } });
    part(Black, { { 0.002f, top + 0.004f }, { r * 0.50f, top + 0.006f } });
    for (int k = 0; k < 6; k++)
    {
        const float a = 2 * kPi * (float)k / 6;
        b.mat = Chrome; b.NewPiece();
        Block(b, c + V3(r * 0.985f * std::cos(a), 0.36f, r * 0.985f * std::sin(a)), V3(0.018f, 0.23f, 0.018f), 0.007f);
    }
    b.mat = Holo; b.NewPiece(); b.seed = 40;
    std::vector<P2> ball;
    for (int k = 0; k <= 28; k++) { const float t = kPi * (float)k / 28; ball.push_back({ 0.30f * std::sin(t), 0.30f * std::cos(t) }); }
    b.Lathe(c + V3(0, top + 0.40f, 0), ball, 48);
}

inline void BuildCityTable(Builder& b, const Hall& h)
{
    const V3 c = CityTable(h);
    auto part = [&](uint8_t mat, const std::vector<P2>& p) { b.mat = mat; b.NewPiece(); b.Lathe(c, p, 72); };
    const float r = 0.62f, top = 0.62f;
    part(Black, { { 0.002f, top - 0.012f }, { r * 0.62f, top - 0.012f } });
    part(Neon, { { r * 0.62f, top - 0.010f }, { r * 0.64f, top - 0.010f } });
    part(Circuit, { { r * 0.64f, top - 0.012f }, { r * 0.86f, top - 0.006f } });
    part(Chrome, { { r * 0.86f, top - 0.006f }, { r * 0.94f, top }, { r, top - 0.025f }, { r * 1.01f, top - 0.07f }, { r, top - 0.115f } });
    part(Amber, { { r * 0.985f, top - 0.115f }, { r * 0.985f, top - 0.137f } });
    part(Chrome, { { r, top - 0.137f }, { r * 0.97f, top - 0.30f }, { r * 0.88f, 0.10f } });
    part(Neon, { { r * 0.865f, 0.10f }, { r * 0.865f, 0.082f } });
    part(Hull, { { r * 0.85f, 0.082f }, { r * 0.84f, 0.0f } });
    // The city of light.
    for (int k = 0; k < 34; k++)
    {
        const float a = 2.4f * (float)k, q = 0.055f * std::sqrt((float)k), tall = 0.36f * std::exp(-q * q / 0.045f) * (0.45f + 0.75f * Hash01(k, 41)) + 0.03f, w = 0.018f + 0.014f * Hash01(k, 42);
        const V3 o = c + V3(q * std::cos(a), top + 0.012f, q * std::sin(a));
        b.mat = HoloCity; b.NewPiece();
        for (int s = 0; s < 4; s++)
        {
            const V3 n = s == 0 ? V3(1, 0, 0) : s == 1 ? V3(0, 0, 1) : s == 2 ? V3(-1, 0, 0) : V3(0, 0, -1), t(n.z, 0, -n.x);
            const uint32_t i = b.Add(o + n * w - t * w, n, 0, 0);
            b.Add(o + n * w + t * w, n, 2 * w, 0); b.Add(o + n * w + t * w + V3(0, tall, 0), n, 2 * w, tall); b.Add(o + n * w - t * w + V3(0, tall, 0), n, 0, tall);
            b.Quad(i, i + 1, i + 2, i + 3);
        }
        const uint32_t i = b.Add(o + V3(-w, tall, -w), V3(0, 1, 0), 0, 0);
        b.Add(o + V3(w, tall, -w), V3(0, 1, 0), 2 * w, 0); b.Add(o + V3(w, tall, w), V3(0, 1, 0), 2 * w, 2 * w); b.Add(o + V3(-w, tall, w), V3(0, 1, 0), 0, 2 * w);
        b.Quad(i, i + 1, i + 2, i + 3);
    }
    b.mat = HoloRing; b.NewPiece();
    for (float q : { 0.36f, 0.30f }) b.Surface(64, 1, [&](float u, float v) { const float a = 2 * kPi * u; return c + V3((q + 0.012f * v) * std::cos(a), top + 0.03f, (q + 0.012f * v) * std::sin(a)); }, [&](float u, float v) { return P2{ u * 40, v }; }, [&](const V3&) { return V3(0, 1, 0); });
}

// Shelves on the solid side, with holograms and lit glass on them.
inline void BuildShelves(Builder& b, const Hall& h, float z)
{
    const float x1 = h.hw + 0.02f, x0 = h.hw - 0.52f, y0 = SillAt(h, z + 0.6f), wide = 0.62f, tall = 1.42f;
    b.mat = Hull; b.NewPiece();
    Block(b, V3(0.5f * (x0 + x1), 0.5f * (y0 + h.floor), z), V3(0.5f * (x1 - x0), 0.5f * (y0 - h.floor), wide + 0.06f), 0.012f, 4);
    for (int e = -1; e <= 1; e += 2)
    {
        b.mat = Pearl; b.NewPiece(); Block(b, V3(0.5f * (x0 + x1), y0 + 0.5f * tall, z + (float)e * (wide + 0.03f)), V3(0.5f * (x1 - x0), 0.5f * tall, 0.03f), 0.012f, 4);
        b.mat = Amber; b.NewPiece(); Block(b, V3(x0 - 0.004f, y0 + 0.5f * tall, z + (float)e * (wide + 0.03f)), V3(0.006f, 0.5f * tall - 0.05f, 0.007f), 0.003f, 6);
    }
    for (int k = 0; k <= 3; k++)
    {
        const float y = y0 + tall * (float)k / 3;
        b.mat = Pearl; b.NewPiece(); Block(b, V3(0.5f * (x0 + x1), y, z), V3(0.5f * (x1 - x0), 0.018f, wide), 0.008f, 4);
        if (k == 3) break;
        b.mat = Neon; b.NewPiece(); Block(b, V3(x0 + 0.03f, y + tall / 3 - 0.024f, z), V3(0.006f, 0.005f, wide - 0.03f), 0.002f, 8);
        for (int q = 0; q < 3; q++)
        {
            const uint32_t id = Hash((uint32_t)(z * 100), k, q);
            const V3 o(x0 + 0.20f, y + 0.018f, z + 0.40f * (float)(q - 1));
            if (id % 4 == 0) { b.mat = Holo; b.NewPiece(); b.seed = 70; std::vector<P2> s; for (int i = 0; i <= 16; i++) { const float t = kPi * (float)i / 16; s.push_back({ 0.105f * std::sin(t), 0.105f * std::cos(t) }); } b.Lathe(o + V3(0, 0.19f, 0), s, 28); b.mat = Chrome; b.Lathe(o, { { 0.05f, 0.03f }, { 0.07f, 0.015f }, { 0.075f, 0.0f } }, 24); }
            else if (id % 4 == 1)
            {
                // A holographic picture on a foot.
                b.mat = HoloCity; b.NewPiece();
                const uint32_t i = b.Add(o + V3(0, 0.05f, -0.15f), V3(-1, 0, 0), 0, 0);
                b.Add(o + V3(0, 0.05f, 0.15f), V3(-1, 0, 0), 0.30f, 0); b.Add(o + V3(0.04f, 0.33f, 0.15f), V3(-1, 0, 0), 0.30f, 0.28f); b.Add(o + V3(0.04f, 0.33f, -0.15f), V3(-1, 0, 0), 0, 0.28f);
                b.Quad(i, i + 1, i + 2, i + 3);
                b.mat = Chrome; Block(b, o + V3(0.01f, 0.022f, 0), V3(0.035f, 0.022f, 0.13f), 0.008f);
            }
            else if (id % 4 == 2) { b.mat = Shade; b.NewPiece(); b.Lathe(o, { { 0.02f, 0.24f }, { 0.055f, 0.22f }, { 0.075f, 0.14f }, { 0.060f, 0.05f }, { 0.045f, 0.03f } }, 24); b.mat = Chrome; b.Lathe(o, { { 0.05f, 0.03f }, { 0.062f, 0.0f } }, 24); }
            else for (int s = 0; s < 40; s++) { const float a = 6.2832f * Hash01(id, s, 1); if (s == 0) { b.mat = Pearl; b.NewPiece(); b.Lathe(o, { { 0.07f, 0.11f }, { 0.078f, 0.10f }, { 0.055f, 0.0f } }, 24); } b.mat = Leaf; if ((s & 7) == 0) b.NewPiece(); OneLeaf(b, o + V3(0.03f * std::cos(a), 0.10f, 0.03f * std::sin(a)), Norm(V3(std::cos(a), 0.3f + 1.6f * Hash01(id, s, 2), std::sin(a))), V3(0, 1, 0), 0.10f + 0.08f * Hash01(id, s, 3)); }
        }
    }
}

// The lounge's recliner: a pearl shell with dark cushions, a web of light metal in its back
// and in the flank at a row's end, lines of amber and cyan. The sitter as in BuildSeat.
inline void BuildNextSeat(Builder& b, const Hall& h, int row, int col)
{
    const float R = kRowRadius, i = (float)(col - kSeatsPerRow / 2), an = i * kSeatPitch / R;
    const V3 c(h.cx + R * std::sin(an), h.t0 + (float)row * h.riser, h.z0 + (float)row * h.pitch - R * (1.0f - std::cos(an)));
    const float ca = std::cos(an), sa = std::sin(an);
    auto place = [&](const V3& p) { return V3(c.x + p.x * ca + p.z * sa, c.y + p.y, c.z - p.x * sa + p.z * ca); };
    const float tilt = 15.0f * kPi / 180.0f, ct = std::cos(tilt), st = std::sin(tilt);
    auto back = [&](const V3& p) { return place(V3(p.x, 0.36f + p.y * ct - p.z * st, 0.215f + p.y * st + p.z * ct)); };
    const float w = 0.5f * (kSeatPitch - 0.235f);
    b.mat = Black; b.NewPiece();
    b.Cushion(V3(w + 0.03f, 0.045f, 0.34f), 0.01f, 0, 2, [&](const V3& p) { return place(p + V3(0, 0.045f, 0.0f)); });
    b.mat = Pearl; b.NewPiece();
    b.Cushion(V3(w + 0.015f, 0.085f, 0.41f), 0.06f, 0.01f, 5, [&](const V3& p) { return place(p + V3(0, 0.175f, -0.06f)); });
    // Cushions: the seat, the leg rest that runs down from it, the back in three.
    b.mat = Leather; b.NewPiece();
    const uint8_t hide = b.seed;
    auto seam = [](float v, float at, float wide) { const float q = (v - at) / wide; return std::exp(-q * q); };
    b.Cushion(V3(w - 0.004f, 0.080f, 0.330f), 0.060f, 0.030f, 7, [&](const V3& p) { return place(p + V3(0, 0.345f - 0.05f * p.z, -0.115f)); },
              [&](const V3& p) { return p.y > 0 ? -0.014f * (seam(p.z, -0.12f, 0.016f) + seam(p.z, 0.10f, 0.016f)) : 0.0f; });
    b.Cushion(V3(w - 0.012f, 0.050f, 0.150f), 0.045f, 0.020f, 6, [&](const V3& p) { return place(V3(p.x, 0.290f + p.y + 0.55f * (p.z - 0.10f), -0.545f + p.z)); });
    b.Cushion(V3(w - 0.010f, 0.245f, 0.070f), 0.055f, 0.024f, 8, [&](const V3& p) { return back(p + V3(0, 0.255f, 0.0f)); },
              [&](const V3& p) { return p.z < 0 ? -0.016f * (seam(p.y, -0.07f, 0.014f) + seam(p.y, 0.10f, 0.014f)) - 0.006f * seam(std::fabs(p.x), 0.21f, 0.012f) : 0.0f; });
    b.Cushion(V3(w - 0.030f, 0.105f, 0.076f), 0.066f, 0.024f, 6, [&](const V3& p) { return back(p + V3(0, 0.595f, -0.006f)); }, [&](const V3& p) { return p.z < 0 ? -0.012f * std::exp(-p.x * p.x / 0.02f) : 0.0f; });
    // The back's shell: a dished pearl frame, taper to its foot, with the web let into it.
    b.mat = Pearl; b.NewPiece();
    auto shape = [&](float x, float y) { return x * (0.90f + 0.10f * Smooth(-0.1f, 0.5f, y)); };
    b.Cushion(V3(w + 0.035f, 0.375f, 0.062f), 0.055f, 0.014f, 7, [&](const V3& p) { const float y = p.y + 0.300f; return back(V3(shape(p.x, y), y, p.z + 0.105f - 0.030f * (p.x * p.x) / (w * w))); });
    auto rear = [&](float x, float y, float d) { const float q = x / w; return back(V3(shape(x, y), y, 0.105f + 0.062f - 0.030f * q * q + 0.014f * std::sqrt(Sat(1 - q * q)) + d)); };
    b.mat = Web; b.NewPiece();
    b.Surface(12, 14, [&](float u, float v) { return rear(Mix(-w + 0.075f, w - 0.075f, u), Mix(-0.005f, 0.560f, v), 0.004f); }, [&](float u, float v) { return P2{ u * 0.56f, v * 0.565f }; }, [&](const V3& p) { return p - back(V3(0, 0.3f, 0)); });
    std::vector<V3> rim;
    for (int k = 0; k < 4; k++)
    {
        const float x = w - 0.075f, ya = -0.005f, yb = 0.560f;
        const P2 q[5] = { { -x, ya }, { x, ya }, { x, yb }, { -x, yb }, { -x, ya } };
        for (int s = 0; s < 8; s++) rim.push_back(rear(Mix(q[k].a, q[k + 1].a, (float)s / 8), Mix(q[k].b, q[k + 1].b, (float)s / 8), 0.005f));
    }
    b.mat = Gunmetal; b.Tube(rim, true, 0.0065f, 6);
    auto line = [&](uint8_t mat, float x0, float y0, float x1, float y1, float r) { std::vector<V3> p; for (int k = 0; k <= 8; k++) p.push_back(rear(Mix(x0, x1, (float)k / 8), Mix(y0, y1, (float)k / 8), 0.008f)); b.mat = mat; b.NewPiece(); b.Tube(p, false, r, 6); };
    line(Amber, -w + 0.12f, 0.030f, w - 0.12f, 0.030f, 0.0085f);
    for (int e = -1; e <= 1; e += 2) line(Amber, (float)e * (w - 0.022f), 0.09f, (float)e * (w - 0.040f), 0.40f, 0.0075f);
    // The arms' pods: high at the elbow, swept down to a rounded nose.
    auto pod = [&](const V3& p, float ax)
    {
        const float q = Smooth(-0.02f, -0.50f, p.z), tail = Smooth(0.20f, 0.46f, p.z);
        return place(V3(ax + p.x * (1 - 0.25f * q), 0.045f + (p.y + 0.27f) * (1 - 0.60f * q * q - 0.22f * tail), p.z - 0.075f));
    };
    for (int side = -1; side <= 1; side += 2)
    {
        if (side > 0 && col != kSeatsPerRow - 1) continue;
        const float ax = (float)side * 0.5f * kSeatPitch;
        const bool end = side > 0 || col == 0;
        b.mat = Pearl; b.NewPiece();
        b.Cushion(V3(0.106f, 0.27f, 0.50f), 0.052f, 0, 8, [&](const V3& p) { return pod(p, ax); });
        b.mat = Leather; b.NewPiece(); b.seed = hide;
        b.Cushion(V3(0.088f, 0.026f, 0.215f), 0.024f, 0.008f, 6, [&](const V3& p) { return place(p + V3(ax, 0.592f, 0.075f)); });
        // The touch pad ahead of it, and the ring for a glass.
        b.mat = Pad; b.NewPiece();
        b.Surface(4, 6, [&](float u, float v) { V3 p((u - 0.5f) * 0.135f, 0.273f, Mix(-0.115f, -0.255f, v)); return pod(p, ax); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 1, 0); });
        if (end)
        {
            const float out = (float)side;
            // The flank: the web in a line of cyan, amber along the top.
            std::vector<V3> loop;
            std::vector<P2> flat;
            const float za = -0.41f, zb = 0.36f, ya = -0.185f, yb = 0.165f, r = 0.09f;
            const P2 corner[4] = { { za + r, ya + r }, { zb - r, ya + r }, { zb - r, yb - r }, { za + r, yb - r } };
            const float from[4] = { kPi, 1.5f * kPi, 0, 0.5f * kPi };
            for (int k = 0; k < 4; k++) for (int s = 0; s <= 8; s++) { const float t = from[k] + 0.5f * kPi * (float)s / 8; flat.push_back({ corner[k].a + r * std::cos(t), corner[k].b + r * std::sin(t) }); }
            auto flank = [&](const P2& p, float d) { const V3 q = pod(V3(out * 0.106f, p.b, p.a), ax); return q + V3(ca, 0, -sa) * (out * d); };
            for (size_t k = 0; k < flat.size(); k++) { const P2 a = flat[k], e = flat[(k + 1) % flat.size()]; for (int s = 0; s < 3; s++) loop.push_back(flank({ Mix(a.a, e.a, s / 3.0f), Mix(a.b, e.b, s / 3.0f) }, 0.002f)); }
            b.mat = Neon; b.NewPiece(); b.Tube(loop, true, 0.0065f, 6);
            b.mat = Web; b.NewPiece();
            b.Surface(16, 9, [&](float u, float v)
            {
                const float z = Mix(za, zb, u), e = Min(z - za, zb - z), cut = e < r ? r - std::sqrt(Max(r * r - (r - e) * (r - e), 0.0f)) : 0.0f;
                return flank({ z, Mix(ya + cut, yb - cut, v) }, 0.0025f);
            }, [&](float u, float v) { return P2{ u * 0.77f, v * 0.35f }; }, [&](const V3&) { return V3(out * ca, 0, -out * sa); });
            std::vector<V3> top;
            for (int k = 0; k <= 14; k++) top.push_back(flank({ Mix(-0.40f, 0.30f, (float)k / 14), 0.212f }, 0.002f));
            b.mat = Amber; b.NewPiece(); b.Tube(top, false, 0.0065f, 6);
            const V3 at = LanternAt(h, row, side) - V3(0, 0.014f, 0);
            if (row == 1 || (row == 0 && side < 0))
            {
                // A lamp of warm glass.
                b.mat = Chrome; b.NewPiece(); b.Lathe(at, { { 0.050f, 0.028f }, { 0.062f, 0.014f }, { 0.066f, 0.0f } }, 24);
                b.mat = Shade; b.NewPiece(); b.Lathe(at, { { 0.036f, 0.185f }, { 0.043f, 0.175f }, { 0.047f, 0.10f }, { 0.043f, 0.028f } }, 24);
                b.mat = Gunmetal; b.Lathe(at, { { 0.002f, 0.180f }, { 0.036f, 0.185f } }, 20);
            }
            else if (row == 0)
            {
                // Popcorn.
                b.mat = Pearl; b.NewPiece();
                b.Lathe(at, { { 0.088f, 0.100f }, { 0.094f, 0.103f }, { 0.098f, 0.098f }, { 0.082f, 0.040f }, { 0.050f, 0.008f }, { 0.046f, 0.0f } }, 32);
                b.Lathe(at, { { 0.060f, 0.04f }, { 0.088f, 0.100f } }, 32);
                for (int k = 0; k < 90; k++)
                {
                    const float a = 2.4f * (float)k, q = 0.082f * std::sqrt((float)k / 90.0f), rr = 0.011f + 0.005f * Hash01(k, 51);
                    const V3 o = at + V3(q * std::cos(a), 0.100f + 0.038f * (1 - q * q / 0.0068f) + 0.008f * Hash01(k, 52), q * std::sin(a));
                    b.mat = Popcorn; if (k % 6 == 0) b.NewPiece();
                    b.Surface(6, 4, [&](float u, float v) { const float t = 2 * kPi * u, f = kPi * v, d = rr * (1 + 0.45f * (Hash01(k, (uint32_t)(u * 5.99f) % 6, (uint32_t)(v * 4 + 0.5f)) - 0.4f)); return o + V3(d * std::sin(f) * std::cos(t), d * std::cos(f), d * std::sin(f) * std::sin(t)); },
                              [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p - o; });
                }
            }
        }
    }
    // The light under it, on the floor.
    b.mat = Neon; b.NewPiece();
    std::vector<V3> under;
    for (int k = 0; k <= 10; k++) under.push_back(place(V3(Mix(-w, w, (float)k / 10), 0.012f, 0.352f)));
    b.Tube(under, false, 0.007f, 6);
}

// Lines of light let into the floor, and the arcs before the screen.
inline void BuildLoungeLines(Builder& b, const Hall& h)
{
    b.mat = Neon; b.NewPiece();
    const float sill = h.hw - kLedge;
    for (int k = 0; k < kRows; k++)
    {
        const float y = h.t0 + (float)k * h.riser + 0.0025f;
        b.Surface(84, 1, [&](float u, float v) { const float x = Mix(-sill, sill, u); return V3(x, y, h.Edge(k, x) + kInlay + 0.011f * (2 * v - 1)); }, [&](float u, float v) { return P2{ u * 9, v }; }, [&](const V3&) { return V3(0, 1, 0); });
        for (int side = -1; side <= 1; side += 2)
        {
            const float x = (float)side * (AisleAt(h) + 0.03f), za = h.Edge(k, x) + kInlay, zb = k + 1 < kRows ? h.Edge(k + 1, x) : h.zB;
            b.Surface(1, 16, [&](float u, float v) { return V3(x + 0.008f * (2 * u - 1), y, Mix(za, zb, v)); }, [&](float u, float v) { return P2{ v * 2, u }; }, [&](const V3&) { return V3(0, 1, 0); });
        }
    }
    for (int k = 0; k < 2; k++)
    {
        const float z0 = h.zF + (k ? 1.30f : 0.80f), y = h.floor + 0.0025f;
        b.mat = k ? Neon : Amber; b.NewPiece();
        b.Surface(72, 1, [&](float u, float v) { const float x = Mix(-sill, sill, u) * (k ? 1.0f : 0.80f); return V3(x, y, z0 - 0.055f * x * x + 0.012f * (2 * v - 1)); }, [&](float u, float v) { return P2{ u * 9, v }; }, [&](const V3&) { return V3(0, 1, 0); });
    }
}

// ------------------------------------------------------------------- outside
inline bool Outdoors(int mat) { return (mat >= Heaven && mat <= Craft) || (mat >= Meadow && mat <= Grass) || mat == Moonscape; }
inline bool InLight(int mat) { return (mat >= Pane && mat <= HoloCity) || mat == HoloRing || mat == Shaft; }            // drawn as added light: no part of the solid mesh
inline V3 Afar(float az, float d, float y) { return V3(-d * std::sin(az), y, -d * std::cos(az)); }

inline void Tower(Builder& b, const V3& foot, float r, float tall, int kind, uint32_t id)
{
    b.mat = City; b.NewPiece();
    auto prism = [&](const std::vector<P2>& p, int sides, float turn)
    {
        // Flat sides, so that they catch the sun one by one. u: metres round it, v: metres up.
        for (size_t q = 0; q + 1 < p.size(); q++) for (int s = 0; s < sides; s++)
        {
            const float a0 = turn + 2 * kPi * (float)s / sides, a1 = turn + 2 * kPi * (float)(s + 1) / sides, am = 0.5f * (a0 + a1), slope = (p[q].a - p[q + 1].a) / Max(std::fabs(p[q].b - p[q + 1].b), 0.01f);
            const V3 n = Norm(V3(std::cos(am), -slope, std::sin(am)));
            auto at = [&](float a, const P2& k) { return foot + V3(k.a * std::cos(a), k.b, k.a * std::sin(a)); };
            const float wide = 2 * r * std::sin(kPi / sides);
            const uint32_t i = b.Add(at(a0, p[q]), n, (float)s * wide, p[q].b);
            b.Add(at(a1, p[q]), n, (float)(s + 1) * wide, p[q].b); b.Add(at(a1, p[q + 1]), n, (float)(s + 1) * wide, p[q + 1].b); b.Add(at(a0, p[q + 1]), n, (float)s * wide, p[q + 1].b);
            b.Quad(i, i + 1, i + 2, i + 3);
        }
    };
    const float turn = 6.28f * Hash01(id, 1);
    if (kind == 0) prism({ { 0.05f * r, tall * 1.32f }, { 0.10f * r, tall * 1.02f }, { 0.55f * r, tall * 0.90f }, { 0.72f * r, tall * 0.62f }, { 0.92f * r, tall * 0.60f }, { r, 0.0f } }, 8, turn);
    else if (kind == 1) prism({ { 0.02f * r, tall * 1.18f }, { 0.34f * r, tall * 0.82f }, { 0.80f * r, tall * 0.42f }, { r, 0.0f } }, 6, turn);
    else if (kind == 2) prism({ { 0.0f, tall }, { 0.82f * r, tall * 0.985f }, { 0.86f * r, tall * 0.80f }, { r, tall * 0.79f }, { r, 0.0f } }, 4, turn);
    else prism({ { 0.03f * r, tall * 1.25f }, { 0.05f * r, tall * 0.97f }, { 0.62f * r, tall * 0.93f }, { 1.25f * r, tall * 0.86f }, { 1.25f * r, tall * 0.83f }, { 0.55f * r, tall * 0.77f }, { 0.62f * r, 0.0f } }, 10, turn);
}

inline void Island(Builder& b, const V3& c, float R, float depth, float tall, int towers, bool saucer, uint32_t id, bool spires = false)
{
    // The hanging rock.
    b.mat = Isle; b.NewPiece();
    b.Surface(64, 26, [&](float u, float v)
    {
        const float a = 2 * kPi * u, ca = std::cos(a), sa = std::sin(a);
        const V3 dir(ca * 1.6f, v * 2.2f, sa * 1.6f);
        const float crag = Crag(dir * 1.7f + V3((float)(id % 17), 0, 0), 700 + id % 9), fine = Crag(dir * 5.0f, 720);
        const float r = R * std::pow(1 - v, 0.78f) * (0.86f + 0.30f * crag + 0.08f * fine) + 0.004f * R;
        return c + V3(r * ca, -depth * std::pow(v, 1.15f) * (0.80f + 0.45f * crag), r * sa);
    }, [&](float u, float v) { return P2{ u * 6.28f * R, v * depth }; }, [&](const V3& p) { return V3(p.x - c.x, -0.25f * R, p.z - c.z); });
    b.Surface(48, 8, [&](float u, float v)
    {
        const float a = 2 * kPi * u, crag = Crag(V3(std::cos(a) * 1.6f, 0, std::sin(a) * 1.6f) * 1.7f + V3((float)(id % 17), 0, 0), 700 + id % 9);
        const float r = R * v * (0.88f + 0.30f * crag);
        return c + V3(r * std::cos(a), 0.05f * R * (1 - v * v) + 0.03f * R * Noise3(V3(r * std::cos(a), 0, r * std::sin(a)) * (6.0f / R), 731), r * std::sin(a));
    }, [&](float u, float v) { return P2{ u, v * R }; }, [&](const V3&) { return V3(0, 1, 0); });
    if (saucer)
    {
        b.mat = City; b.NewPiece();
        b.Lathe(c, { { 0.30f * R, 0.20f * R }, { 0.62f * R, 0.15f * R }, { 1.12f * R, 0.075f * R }, { 1.20f * R, 0.055f * R }, { 1.20f * R, 0.030f * R }, { 1.10f * R, 0.010f * R }, { 0.80f * R, -0.05f * R } }, 72);
        b.Lathe(c, { { 0.20f * R, 0.30f * R }, { 0.50f * R, 0.27f * R }, { 0.56f * R, 0.25f * R }, { 0.56f * R, 0.225f * R }, { 0.44f * R, 0.17f * R } }, 56);
    }
    const float ground = saucer ? 0.12f * R : 0.04f * R;
    for (int k = 0; k < towers; k++)
    {
        const float a = 2.39996f * (float)k + Hash01(id, k, 3), q = R * 0.80f * std::sqrt(((float)k + 0.3f) / (float)towers), fall = std::exp(-3.0f * q * q / (R * R));
        const float hgt = tall * (k == 0 ? 1.0f : (0.14f + 0.72f * fall * (0.35f + 0.65f * Hash01(id, k, 4))));
        Tower(b, c + V3(q * std::cos(a), ground * (1 - 0.6f * q / R), q * std::sin(a)), (k == 0 ? 0.075f : 0.030f + 0.032f * Hash01(id, k, 5)) * R, hgt, k == 0 ? 0 : (int)(Hash(id, k, 6) % (spires ? 2 : 4)), Hash(id, k, 7));
    }
}

inline void Ship(Builder& b, const V3& at, const V3& heading, float l, uint8_t id)
{
    const V3 f = Norm(heading), s = Norm(Cross(f, V3(0, 1, 0))), u = Cross(s, f);
    auto P = [&](float a, float y, float z) { return at + f * (a * l) + u * (y * l) + s * (z * l); };
    b.mat = Craft; b.NewPiece(); b.seed = id;
    b.Surface(20, 14, [&](float p, float q)
    {
        const float a = Mix(-0.5f, 0.5f, p), t = 2 * kPi * q, r = 0.085f * std::pow(Sat(1 - std::pow(std::fabs(a * 2 + 0.25f) / 1.25f, 2.2f)), 0.6f) + 0.002f;
        return P(a, r * 0.62f * std::sin(t), r * 1.25f * std::cos(t));
    }, [&](float p, float q) { return P2{ p * l, q * l * 0.3f }; }, [&](const V3& p) { return p - at - f * Dot(p - at, f); });
    for (int e = -1; e <= 1; e += 2)
        b.Surface(6, 4, [&](float p, float q) { return P(Mix(0.10f, -0.40f, p) - 0.18f * q, 0.012f - 0.05f * q, (float)e * Mix(0.06f, 0.34f, q)); }, [&](float p, float q) { return P2{ p * l * 0.3f, q * l * 0.3f }; }, [&](const V3&) { return V3(0, 1, 0); });
}

inline void BuildOutside(Builder& b, const Hall& h)
{
    // The sky: its colours are the shader's, by direction.
    b.mat = Heaven; b.NewPiece();
    b.Surface(48, 24, [&](float u, float v) { const float a = 2 * kPi * u, e = kPi * (v - 0.5f); return V3(6000.0f * std::cos(e) * std::cos(a), 6000.0f * std::sin(e), 6000.0f * std::cos(e) * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p * -1.0f; });
    struct Place { float az, d, y, R, depth, tall; int towers; bool saucer; };
    const Place all[] = {
        { 1.13f, 760, 30, 150, 150, 270, 64, true }, { 0.905f, 1250, 70, 170, 210, 250, 58, true }, { 1.02f, 900, -62, 105, 90, 44, 16, false }, { 0.725f, 2100, 60, 130, 130, 200, 34, true },
        { 1.62f, 980, 95, 170, 190, 280, 60, true }, { 2.05f, 1500, 40, 190, 170, 260, 50, true }, { 1.36f, 1900, 10, 140, 150, 210, 34, true }, { 0.83f, 3000, 75, 90, 110, 120, 18, true },
        { 0.965f, 3400, -20, 120, 100, 160, 22, false }, { 1.83f, 2600, 120, 150, 150, 210, 26, true }, { 0.66f, 1500, 0, 90, 80, 150, 24, true } };
    uint32_t id = 3;
    for (const Place& p : all) { Island(b, Afar(p.az, p.d, p.y), p.R, p.depth, p.tall, p.towers, p.saucer, id); id += 5; }
    // The falls from the green island, into the clouds.
    b.mat = Falls; b.NewPiece();
    const V3 c = Afar(1.02f, 900, -62);
    const V3 to = Norm(V3(-c.x, 0, -c.z)), across(to.z, 0, -to.x);
    for (int k = 0; k < 2; k++)
        b.Surface(10, 16, [&](float u, float v) { const float s = (2 * u - 1) * (k ? 9.0f : 24.0f) * (1 + 0.25f * v) + (k ? 52.0f : -8.0f); return c + to * (101.0f + 16.0f * std::sqrt(v) - 0.0022f * s * s) + across * s + V3(0, 2.0f - 190.0f * v * v - 25.0f * v, 0); },
                  [&](float u, float v) { return P2{ (2 * u - 1) * (k ? 9.0f : 24.0f), v * 200.0f }; }, [&](const V3&) { return to; });
    // The skyway: from past the big city, sweeping between the islands and down.
    const V3 way[] = { Afar(1.75f, 620, 6), Afar(1.45f, 560, 4), Afar(1.20f, 590, 1), Afar(1.00f, 640, -14), Afar(0.88f, 760, -34), Afar(0.85f, 930, -70), Afar(0.90f, 1080, -120) };
    const int n = (int)(sizeof(way) / sizeof(way[0]));
    std::vector<V3> road;
    for (int k = 0; k + 1 < n; k++) for (int s = 0; s < 18; s++)
    {
        const float t = (float)s / 18;
        const V3 p0 = way[std::max(k - 1, 0)], p1 = way[k], p2 = way[k + 1], p3 = way[std::min(k + 2, n - 1)];
        road.push_back((p1 * 2.0f + (p2 - p0) * t + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * (t * t) + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * (t * t * t)) * 0.5f);
    }
    auto ribbon = [&](float da, float db, float ya, float yb, uint8_t mat, uint8_t seed)
    {
        b.mat = mat; b.NewPiece(); b.seed = seed;
        const uint32_t base = (uint32_t)b.mesh.v.size();
        float run = 0;
        for (size_t k = 0; k < road.size(); k++)
        {
            const V3 dir = Norm(road[std::min(k + 1, road.size() - 1)] - road[k ? k - 1 : 0]), side = Norm(Cross(dir, V3(0, 1, 0)));
            if (k) run += Len(road[k] - road[k - 1]);
            const V3 a = road[k] + side * da + V3(0, ya, 0), c1 = road[k] + side * db + V3(0, yb, 0);
            V3 nn = Norm(Cross(c1 - a, dir));
            if (nn.y * (ya + yb > -1.0f ? 1.0f : -1.0f) < 0) nn = nn * -1.0f;
            b.Add(a, nn, run, 0); b.Add(c1, nn, run, 1);
        }
        for (uint32_t k = 0; k + 1 < road.size(); k++) b.Quad(base + 2 * k, base + 2 * k + 1, base + 2 * k + 3, base + 2 * k + 2);
    };
    ribbon(-11, 11, 0, 0, Craft, 0); ribbon(-11, -13, 0, 2.6f, Craft, 0); ribbon(11, 13, 0, 2.6f, Craft, 0); ribbon(-13, 0, 2.6f, -7, Craft, 0); ribbon(13, 0, 2.6f, -7, Craft, 0);
    for (size_t k = 24; k < road.size(); k += 13)
    {
        b.mat = Craft; b.NewPiece(); b.seed = 0;
        b.Lathe(road[k] + V3(0, -8, 0), { { 3.0f, 0.0f }, { 4.0f, -30.0f }, { 7.0f, -220.0f } }, 12);
    }
    const V3 left(-0.8f, 0.02f, -0.6f), right(0.75f, 0.0f, 0.66f);
    Ship(b, Afar(0.955f, 420, 62), right, 34, 40); Ship(b, Afar(0.800f, 520, 40), left, 36, 90); Ship(b, Afar(1.28f, 380, 70), left, 26, 150); Ship(b, Afar(1.55f, 460, 30), right, 38, 200); Ship(b, Afar(0.87f, 900, 4), right, 40, 230);
    // The glass itself: only what it reflects is drawn.
    b.mat = Pane; b.NewPiece();
    b.Surface(60, 26, [&](float u, float v) { return DomeAt(h, Mix(0.0f, kGlassTo, v), Mix(h.zF, h.zB, u)); }, [&](float u, float v) { return P2{ Mix(h.zF, h.zB, u), v * 5.2f }; }, [&](const V3& p) { return V3(-p.x, 0.6f - p.y, 0); });
}

inline void BuildNext(Builder& b, const Hall& h)
{
    BuildLoungeShell(b, h);
    BuildRibs(b, h);
    BuildLoungeScreen(b, h);
    BuildFloor(b, h);
    BuildLoungeLines(b, h);
    BuildRingLamp(b, h);
    BuildGlobeStand(b, h);
    BuildCityTable(b, h);
    for (int k = 2; k < h.bays; k++) BuildShelves(b, h, h.zF + ((float)k + 0.5f) * h.bay);
    // The trees: by the window beside the screen, half way, and a great old one at the back.
    const V3 one(-h.hw + 0.95f, h.floor, h.zF + 0.95f);
    BuildPlanter(b, one, 0.34f, 0.46f, true);
    BuildTree(b, one + V3(0, 0.42f, 0), 1.02f, 0.92f, 1700, true, 301);
    const float z2 = h.z0 - 0.15f, x2 = -h.hw + 0.62f;
    const V3 two(x2, h.FloorAt(x2, z2), z2);
    BuildPlanter(b, two, 0.27f, 0.62f, true);
    BuildTree(b, two + V3(0, 0.58f, 0), 0.92f, 0.86f, 1500, true, 302);
    const V3 old(-h.hw + 0.98f, h.t0 + 2 * h.riser, h.zB - 0.95f);
    BuildPlanter(b, old, 0.42f, 0.50f, true);
    BuildTree(b, old + V3(0, 0.46f, 0), 1.75f, 1.0f, 3300, true, 303);
    const V3 green(h.hw - 0.95f, h.t0 + 2 * h.riser, h.zB - 0.85f);
    BuildPlanter(b, green, 0.34f, 0.46f, true);
    BuildTree(b, green + V3(0, 0.42f, 0), 1.10f, 0.95f, 2300, false, 304);
    BuildOutside(b, h);
}

// The room's lines of light as patches, for the bake.
inline std::vector<Glow> NextGlows(const Hall& h)
{
    std::vector<Glow> g;
    const Bezel z(h);
    const int around = 30;
    for (int k = 0; k < around; k++)
    {
        const P2 p = z.At(((float)k + 0.5f) / around, kNeonIn, z.Round(kNeonIn)), q = z.At(((float)k + 0.5f) / around, 0.68f, z.Round(0.68f));
        g.push_back({ V3(p.a, p.b, h.zF + 0.13f), V3(0, 0, 1), 0.030f, 0, kCyan * 0.95f });
        if (k % 2 == 0) g.push_back({ V3(q.a, q.b, h.zF + 0.20f), V3(0, 0, 1), 0.025f, 0, kWarm * 0.75f });
    }
    for (int k = 0; k <= h.bays; k++)
        for (float t : { 0.56f, 0.66f, 0.76f, 0.86f, 0.95f })
        {
            const float zz = k == 0 ? h.zF + 0.09f : (k == h.bays ? h.zB - 0.09f : h.zF + (float)k * h.bay);
            const V3 p = DomeAt(h, t, zz, 0.19f), in = Norm(V3(-p.x, 0.6f - p.y, 0));
            g.push_back({ p, in, 0.030f, 0, kWarm * 0.85f });
        }
    for (int side = -1; side <= 1; side += 2)
        for (int k = 0; k < 9; k++)
        {
            const float zz = Mix(h.zF, h.zB, ((float)k + 0.5f) / 9);
            g.push_back({ V3((float)side * (h.hw - kLedge - 0.05f), SillAt(h, zz) - 0.085f, zz), V3((float)-side, 0, 0), 0.022f, 0.5f, kCyan * 0.70f });
        }
    const V3 t = CityTable(h) + V3(0, 0.75f, 0), s = GlobeStand(h) + V3(0, 1.12f, 0), r = RingMiddle(h);
    g.push_back({ t, V3(0, 0, 0), 0.05f, 0, kCyan * 0.55f });
    g.push_back({ s, V3(0, 0, 0), 0.05f, 0, kCyan * 0.60f });
    // The ring lamp also lights its own dark plate and the crown round it.
    for (int k = 0; k < 6; k++) { const float a = kPi * (float)k / 3; g.push_back({ r + V3(0.95f * std::cos(a), -0.44f, 0.95f * std::sin(a)), V3(0, 0, 0), 0.03f, 0, V3(1.0f, 0.72f, 0.45f) * 0.55f }); }
    return g;
}

// ------------------------------------------------------------------- its textures
inline Texel HullTexel(float u, float v)
{
    // Brushed plates of four sizes, with fine joints and a few vents.
    const float brushed = TileNoise(u * 7, v * 420, 7, 420, 901) * 0.6f + TileNoise(u * 21, v * 210, 21, 210, 902) * 0.4f;
    const int cx = (int)(u * 2) & 1, cy = (int)(v * 2) & 1;
    float a = Frac(u * 2), b = Frac(v * 2), sx = 2, sy = 2;
    const uint32_t who = Hash(cx, cy, 903);
    if (who % 3 == 0) { a = Frac(a * 2); sx = 4; } else if (who % 3 == 1) { b = Frac(b * 3); sy = 6; }
    const float edge = Min(Min(a, 1 - a) / sx, Min(b, 1 - b) / sy), joint = 1 - Smooth(0.0020f, 0.0042f, edge);
    float vent = 0;
    if (who % 5 == 2 && a > 0.60f && a < 0.86f && b > 0.2f && b < 0.8f) vent = Smooth(0.25f, 0.40f, std::fabs(Frac(b * 12) - 0.5f)) * 0.8f;
    const float tone = 0.80f + 0.25f * (float)(who & 255) / 255.0f, grime = TileFbm(u, v, 4, 4, 5, 905);
    return { V3(0.205f, 0.200f, 0.235f) * (tone * (0.80f + 0.24f * brushed + 0.16f * grime) * (1 - 0.75f * joint) * (1 - 0.6f * vent)), 0.56f + 0.16f * (brushed - 0.5f) - 0.12f * grime - 0.2f * joint, 0.5f + 0.04f * brushed - 0.45f * joint - 0.35f * vent };
}
inline Texel DeckTexel(float u, float v)
{
    // Dark polished composite, in large slabs.
    const float a = Frac(u * 2), b = Frac(v * 2), edge = Min(Min(a, 1 - a), Min(b, 1 - b)) * 0.5f, joint = 1 - Smooth(0.0012f, 0.0028f, edge);
    const uint32_t who = Hash((int)(u * 2) & 1, (int)(v * 2) & 1, 911);
    const float cloud = TileFbm(u, v, 5, 5, 6, 912), grit = TileNoise(u * 380, v * 380, 380, 380, 913);
    return { V3(0.052f, 0.052f, 0.070f) * ((0.82f + 0.3f * (float)(who & 255) / 255.0f) * (0.62f + 0.55f * cloud + 0.25f * grit) * (1 - 0.7f * joint)), 0.80f - 0.22f * cloud + 0.05f * grit - 0.4f * joint, 0.5f + 0.05f * cloud + 0.03f * grit - 0.35f * joint };
}
inline Texel WebTexel(float u, float v)
{
    uint32_t who = 0;
    const float d = TileCells(u, v, 9, 921, 0.80f, who), strand = 1 - Smooth(0.10f, 0.20f, d);
    return { Mix(V3(0.012f, 0.012f, 0.016f), V3(0.20f, 0.19f, 0.21f), strand), 0.35f + 0.35f * strand, Smooth(0.26f, 0.06f, d) };
}
inline Texel CloudTexel(float u, float v)
{
    // Cumulus: billows on billows, each bent by the noise under it. Red: the height; green: fine wisps; blue: slow drifts.
    auto puff = [&](float x, float y, int n, uint32_t seed)
    {
        // A smooth union of round tops, so that they melt into one another.
        x *= (float)n; y *= (float)n;
        const int ix = (int)std::floor(x), iy = (int)std::floor(y);
        float sum = 0;
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++)
        {
            const int cx = ((ix + i) % n + n) % n, cy = ((iy + j) % n + n) % n;
            const float dx = (float)(ix + i) + Hash01(cx, cy, seed) - x, dy = (float)(iy + j) + Hash01(cx, cy, seed + 1) - y;
            sum += std::exp(5.0f * (0.55f + 0.45f * Hash01(cx, cy, seed + 2)) * (1 - (dx * dx + dy * dy) * 1.3f));
        }
        return Sat(std::log(sum) / 5.6f);
    };
    const float wx = u + 0.055f * (TileFbm(u, v, 5, 5, 5, 943) - 0.5f), wy = v + 0.055f * (TileFbm(u, v, 5, 5, 5, 945) - 0.5f);
    const float big = puff(wx, wy, 4, 931), mid = puff(wx, wy, 9, 934), low = puff(wx, wy, 19, 937), tiny = puff(wx, wy, 41, 940), slow = TileFbm(u, v, 3, 3, 4, 939), fluff = TileFbm(wx, wy, 24, 24, 5, 947);
    const float height = Sat(1.35f * (0.50f * big + 0.27f * mid + 0.15f * low + 0.08f * tiny - 0.42f) + 0.07f * (fluff - 0.5f) + 0.55f * (slow - 0.5f) + 0.25f);
    return { V3(height, TileFbm(u, v, 9, 4, 6, 941), slow), 0.0f, height };
}
} // namespace lux
