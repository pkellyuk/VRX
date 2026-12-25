#pragma once

// The neon cinema (XHALLS.md): the halls' rows (room_luxury.h) in a black room drawn in red and
// green neon. Dark planks, a stepped ceiling with a line of light round each step, a sign and
// paper lanterns, bamboo lit from its planters, tower speakers with glowing rings, and a wide
// chamfered window on clouds by starlight (room_vista.h). Included at the end of room_luxury.h,
// after room_dungeon.h.

namespace lux
{
static const V3 kRed(1.0f, 0.022f, 0.065f), kGreen(0.035f, 1.0f, 0.20f), kPaper(1.0f, 0.56f, 0.22f);

// ------------------------------------------------------------------- the layout
inline Oct NeonWindow(const Hall& h)            // on the right wall, whose s runs along z
{
    const float z0 = h.zF + 1.22f, z1 = Mix(h.zF, h.zB, 0.72f), y1 = h.cornice - 0.42f, y0 = Min(h.FloorAt(h.hw, z1) + 0.52f, y1 - 1.25f);
    return { z0, z1, y0, y1, 0.30f * (y1 - y0) };
}
// The ceiling's two steps, on x and z: `step` 0 the outer one.
inline Oct NeonTray(const Hall& h, int step)
{
    const float m = step ? 1.42f : 0.88f;
    return { -h.hw + m, h.hw - m, h.zF + m - 0.08f, h.zB - m + 0.08f, step ? 0.52f : 0.68f };
}
static const float kTrayStep = 0.15f;
struct SignAt { float z0, z1, z, y; };          // the panel on the left wall, and the middle of what is written on it
inline SignAt NeonSign(const Hall& h) { const float a = h.zF + 0.24f, b = h.zF + 1.56f; return { a, b, 0.5f * (a + b), Mix(h.floor, h.cornice, 0.60f) }; }
inline float NeonStage(const Hall& h) { return Max(Min(h.bottom - h.floor - 0.34f, 0.22f), 0.07f); }
inline V3 TowerAt(const Hall& h, int side) { return V3((float)side * Min(h.open + 0.58f, h.hw - 0.40f), h.floor + NeonStage(h), h.zF + 0.36f); }

struct PaperLamp { V3 p, n; };                  // its middle on the wall, and the wall's normal
inline std::vector<PaperLamp> PaperLamps(const Hall& h)
{
    std::vector<PaperLamp> v;
    auto on = [&](float x, float z, const V3& n) { v.push_back({ V3(x, Min(h.FloorAt(x, z) + 1.78f, h.cornice - 0.62f), z), n }); };
    const float from = NeonSign(h).z1 + 0.42f;
    for (int k = 0; k < 4; k++) on(-h.hw, Mix(from, h.zB - 0.75f, (float)k / 3), V3(1, 0, 0));
    v.push_back({ V3(h.hw, v[0].p.y, h.zF + 0.62f), V3(-1, 0, 0) });
    on(h.hw, 0.5f * (NeonWindow(h).s1 + 0.33f + h.zB), V3(-1, 0, 0));
    for (int e = -1; e <= 1; e += 2) on((float)e * 1.75f, h.zB - 0.01f, V3(0, 0, -1));
    return v;
}
inline void NeonLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear();
    h.cornice = h.apex - 2 * kTrayStep;         // the walls go up to the ceiling
    for (const PaperLamp& l : PaperLamps(h)) h.lamps.push_back({ l.p + l.n * 0.11f, 0.055f });
}

// ------------------------------------------------------------------- lines of light
// A tube of neon on a surface that faces n; `wa` and `wb`: how far the surface goes on either side.
struct Run { std::vector<V3> p; bool closed; V3 n; uint8_t mat; float r = 0.011f, wa = 0.20f, wb = 0.20f; int paint = -1; };      // paint: a salon's (room_salon.h)

inline std::vector<Run> NeonRuns(const Hall& h)
{
    std::vector<Run> all;
    const float C = h.cornice;
    auto wall = [&](float x, const std::vector<P2>& q, uint8_t mat, bool closed = false, float wa = 0.20f, float wb = 0.20f)
    {
        Run r; r.closed = closed; r.n = V3(x < 0 ? 1.0f : -1.0f, 0, 0); r.mat = mat; r.wa = wa; r.wb = wb;
        for (const P2& p : q) r.p.push_back(V3(x, p.b, p.a));
        all.push_back(r);
    };
    // The ceiling's steps: green outside, red within.
    for (int step = 0; step < 2; step++)
    {
        Run r; r.closed = true; r.n = V3(0, -1, 0); r.mat = step ? NeonRed : NeonGreen; r.r = 0.0135f;
        for (const P2& p : NeonTray(h, step).Grown(0.045f).Path()) r.p.push_back(V3(p.a, C + kTrayStep * (float)step, p.b));
        r.wa = 0.045f; r.wb = 0.26f;            // (the path runs with the opening on its left)
        all.push_back(r);
    }
    // The sign's panel, outlined; green behind it, up the wall and along under the ceiling.
    const SignAt s = NeonSign(h);
    const float face = -h.hw + 0.09f, top = C - 0.13f, low = h.floor + NeonStage(h) + 0.10f;
    wall(face, { { s.z0 + 0.10f, low }, { s.z0 + 0.10f, top - 0.26f }, { s.z0 + 0.36f, top }, { s.z1 - 0.36f, top }, { s.z1 - 0.10f, top - 0.26f }, { s.z1 - 0.10f, h.floor + 0.45f }, { s.z1 - 0.28f, h.floor + 0.27f } }, NeonRed, false, 0.10f, 0.10f);
    const float zg = s.z1 + 0.13f;
    wall(-h.hw, { { zg, h.floor + 0.10f }, { zg, top - 0.30f }, { zg + 0.30f, top }, { h.zB - 0.06f, top } }, NeonGreen, false, 0.13f, 0.13f);
    const Oct w = NeonWindow(h);
    wall(h.hw, { { h.zF + 0.30f, h.floor + NeonStage(h) + 0.10f }, { h.zF + 0.30f, top - 0.30f }, { h.zF + 0.60f, top }, { h.zB - 0.06f, top } }, NeonGreen, false, 0.13f, 0.13f);
    // The window's frame.
    { std::vector<P2> p; for (const P2& q : w.Grown(0.150f).Path()) p.push_back(q); wall(h.hw - 0.085f, p, NeonGreen, true, 0.13f, 0.10f); all.back().r = 0.0135f; }
    // Along the skirting, terrace by terrace.
    for (int side = -1; side <= 1; side += 2) for (int k = -1; k < kRows; k++)
    {
        const float x = (float)side * h.hw, y = (k < 0 ? h.floor : h.t0 + (float)k * h.riser) + 0.115f;
        const float a = k < 0 ? (side < 0 ? s.z1 + 0.24f : h.zF + 0.72f) : h.Edge(k, x) + 0.05f, e = k + 1 < kRows ? h.Edge(k + 1, x) - 0.42f : h.zB - 0.06f;
        if (e - a > 0.25f) wall(x, { { a, y }, { e, y } }, NeonRed, false, 0.11f, 0.20f);
    }
    // The back wall's gate, and a line round it.
    {
        const float y = h.t0 + 2 * h.riser + Min(1.62f, 0.5f * (C - h.t0 - 2 * h.riser) + 0.1f), z = h.zB - 0.055f;
        auto back = [&](const std::vector<P2>& q, uint8_t mat, bool closed, float wide) { Run r; r.closed = closed; r.n = V3(0, 0, -1); r.mat = mat; r.wa = r.wb = wide; for (const P2& p : q) r.p.push_back(V3(p.a, y + p.b, z)); all.push_back(r); };
        std::vector<P2> lintel;
        for (int k = 0; k <= 16; k++) { const float t = 2 * (float)k / 16 - 1; lintel.push_back({ 0.66f * t, 0.40f + 0.09f * t * t }); }
        back(lintel, NeonRed, false, 0.14f); all.back().r = 0.016f;
        back({ { -0.50f, 0.20f }, { 0.50f, 0.20f } }, NeonRed, false, 0.12f);
        for (float e : { -1.0f, 1.0f }) back({ { e * 0.33f, 0.40f }, { e * 0.39f, -0.55f } }, NeonRed, false, 0.12f);
        back({ { 0, 0.40f }, { 0, 0.20f } }, NeonRed, false, 0.08f);
        back(Oct{ -1.06f, 1.06f, -0.74f, 0.70f, 0.24f }.Path(), NeonGreen, true, 0.10f);
    }
    // The stage's edge, and the floor before it.
    {
        const float x = h.hw - 0.02f, y = h.floor + NeonStage(h), z = h.zF + 0.70f;
        Run r; r.closed = false; r.n = V3(0, 0, 1); r.mat = NeonGreen; r.wa = 0.03f; r.wb = 0.10f; r.p = { V3(-x, y - 0.028f, z), V3(x, y - 0.028f, z) }; all.push_back(r);
        r.n = V3(0, 1, 0); r.mat = NeonRed; r.wa = 0.03f; r.wb = 0.22f; r.p = { V3(x, h.floor, z + 0.03f), V3(-x, h.floor, z + 0.03f) }; all.push_back(r);
    }
    return all;
}
inline void Strip(Builder& b, const Run& run)
{
    // Cut for the halo and the bake.
    std::vector<V3> p;
    const size_t n = run.p.size(), sides = run.closed ? n : n - 1;
    for (size_t k = 0; k < sides; k++)
    {
        const V3 a = run.p[k], e = run.p[(k + 1) % n];
        const int cuts = std::max(1, (int)(Len(e - a) / 0.16f));
        for (int q = 0; q < cuts; q++) p.push_back(Mix(a, e, (float)q / cuts));
    }
    if (!run.closed) p.push_back(run.p.back());
    std::vector<V3> tube;
    for (const V3& q : p) tube.push_back(q + run.n * (run.r * 1.05f));
    b.mat = run.mat; b.NewPiece(); if (run.paint >= 0) { b.mat = Painted; b.seed = (uint8_t)run.paint; } b.Tube(tube, run.closed, run.r, 8);
    // Its light on the surface it lies on: finer than the bake can hold (Halo).
    b.mat = Halo; b.NewPiece(); b.seed = run.mat == NeonGreen || run.mat == SakuraViolet ? 1 : (run.mat == SakuraCove ? 2 : 0); if (run.paint >= 0) b.seed = (uint8_t)run.paint;
    const int m = (int)p.size(), rings = run.closed ? m + 1 : m;
    const uint32_t base = (uint32_t)b.mesh.v.size();
    float s = 0;
    for (int k = 0; k < rings; k++)
    {
        const V3 c = p[k % m], a = p[run.closed ? (k + m - 1) % m : std::max(k - 1, 0)], e = p[run.closed ? (k + 1) % m : std::min(k + 1, m - 1)];
        const V3 da = Len(c - a) > 1e-6f ? Norm(c - a) : Norm(e - c), de = Len(e - c) > 1e-6f ? Norm(e - c) : da;
        const V3 sa = Cross(run.n, da), side = Norm(sa + Cross(run.n, de)), off = side * (1.0f / Max(Dot(side, sa), 0.4f));
        if (k) s += Len(c - p[k - 1]);
        const V3 o = c + run.n * 0.0035f;
        b.Add(o + off * run.wa, run.n, run.wa, s); b.Add(o, run.n, 0, s); b.Add(o - off * run.wb, run.n, -run.wb, s);
    }
    for (int k = 0; k + 1 < rings; k++) for (uint32_t q = 0; q < 2; q++) { const uint32_t a = base + 3 * (uint32_t)k + q; b.Quad(a, a + 1, a + 4, a + 3); }
}

// What the sign says: "cinema", down the wall. Strokes on a square, (0, 0) its lower left.
inline const std::vector<std::vector<P2>>& SignStrokes(int letter)
{
    static const std::vector<std::vector<P2>> all[3] = {
        { { { 0.16f, 0.88f }, { 0.36f, 0.76f } }, { { 0.08f, 0.60f }, { 0.28f, 0.48f } }, { { 0.14f, 0.08f }, { 0.38f, 0.15f }, { 0.60f, 0.30f }, { 0.77f, 0.51f }, { 0.89f, 0.78f } } },
        { { { 0.42f, 0.98f }, { 0.57f, 0.87f } }, { { 0.16f, 0.73f }, { 0.80f, 0.73f }, { 0.66f, 0.54f }, { 0.42f, 0.36f }, { 0.08f, 0.21f } }, { { 0.51f, 0.40f }, { 0.51f, 0.00f } }, { { 0.63f, 0.41f }, { 0.89f, 0.23f } } },
        { { { 0.08f, 0.80f }, { 0.90f, 0.80f }, { 0.78f, 0.58f }, { 0.52f, 0.34f } }, { { 0.30f, 0.52f }, { 0.50f, 0.34f }, { 0.67f, 0.11f } } } };
    return all[letter];
}
inline void BuildSign(Builder& b, const Hall& h)
{
    const SignAt s = NeonSign(h);
    const Frame f{ V3(-h.hw + 0.09f, 0, 0), V3(0, 0, -1), V3(1, 0, 0) };
    const float tall = Min(0.70f, 0.34f * (h.cornice - h.floor)), wide = 0.27f, d = 0.045f, cell = 2 * (tall - 0.09f) / 3;
    b.mat = Case; b.NewPiece(); b.Cushion(V3(wide + 0.035f, tall + 0.035f, 0.020f), 0.016f, 0, 4, [&](const V3& p) { return f.At(-s.z + p.x, s.y + p.y, 0.022f + p.z); });
    auto line = [&](const std::vector<P2>& q, bool closed, float r, float halo)
    {
        Run run; run.closed = closed; run.n = f.n; run.mat = NeonRed; run.r = r; run.wa = run.wb = halo;
        for (const P2& p : q) run.p.push_back(f.At(-s.z + p.a, s.y + p.b, d));
        Strip(b, run);
        // The glass stands off the board on little posts.
        b.mat = Steel; b.NewPiece(); if (!closed) for (const V3& p : { run.p.front(), run.p.back() }) Spike(b, p - f.n * 0.004f, p + f.n * r, 0.006f, 0.006f, 6);
    };
    std::vector<P2> frame;
    const float r = 0.085f;
    for (int k = 0; k < 4; k++) for (int q = 0; q <= 6; q++)
    {
        const float a = 0.5f * kPi * ((float)k + (float)q / 6), cx = (k == 0 || k == 3 ? 1.0f : -1.0f) * (wide - r), cy = (k < 2 ? 1.0f : -1.0f) * (tall - r);
        frame.push_back({ cx + r * std::cos(a), cy + r * std::sin(a) });
    }
    line(frame, true, 0.0125f, 0.05f);
    for (int k = 0; k < 3; k++) for (const std::vector<P2>& stroke : SignStrokes(k))
    {
        std::vector<P2> q;
        const float size = 0.80f * cell;
        for (const P2& p : stroke) q.push_back({ (p.a - 0.49f) * Min(size, 0.40f), tall - 0.09f - ((float)k + 0.5f) * cell + (p.b - 0.48f) * size });
        line(q, false, 0.0115f, 0.045f);
    }
}

// ------------------------------------------------------------------- what stands and hangs in it
inline void BuildPaperLamp(Builder& b, const PaperLamp& l)
{
    const Frame f{ l.p, V3(-l.n.z, 0, l.n.x), l.n };
    const float w = 0.105f, t = 0.36f, d0 = 0.035f, d1 = 0.185f;
    b.mat = Case; b.NewPiece(); b.Box(f, -w - 0.045f, w + 0.045f, -t - 0.10f, t + 0.10f, 0, 0.022f);
    b.mat = Paper; b.NewPiece();
    // (Its texture runs 0 to 1 up it, for the lamp inside.)
    const P2 q[4] = { { -w, d0 }, { -w, d1 }, { w, d1 }, { w, d0 } };
    for (int k = 0; k < 3; k++) b.Surface(4, 10, [&](float u, float v) { return f.At(Mix(q[k].a, q[k + 1].a, u), Mix(-t, t, v), Mix(q[k].b, q[k + 1].b, u)); }, [&](float u, float v) { return P2{ (float)k + u, v }; }, [&](const V3&) { return k == 0 ? f.s * -1.0f : k == 1 ? f.n : f.s; });
    for (int e = -1; e <= 1; e += 2)
    {
        const float y = (float)e * (t + 0.012f);
        b.mat = Case; b.NewPiece(); b.Box(f, -w - 0.018f, w + 0.018f, y - 0.018f, y + 0.018f, 0, d1 + 0.018f);
        for (float d : { d0, d1 }) Beam(b, f.At((float)e * w, -t, d), f.At((float)e * w, t, d), 0.016f, 0.016f, f.n, Case);
    }
    for (float y : { -0.5f * t, 0.0f, 0.5f * t })
    {
        Beam(b, f.At(-w, y, d1), f.At(w, y, d1), 0.008f, 0.008f, f.n, Case);
        for (float e : { -1.0f, 1.0f }) Beam(b, f.At(e * w, y, d0), f.At(e * w, y, d1), 0.008f, 0.008f, V3(0, 1, 0), Case);
    }
}
inline void BuildTower(Builder& b, const V3& at, float tall, uint8_t high = NeonRed, uint8_t low = NeonGreen)
{
    const V3 half(0.155f, 0.5f * tall, 0.165f), c = at + V3(0, 0.03f + half.y, 0);
    b.mat = Case; b.NewPiece(); b.Cushion(half, 0.014f, 0, 5, [&](const V3& p) { return c + p; });
    b.NewPiece(); Block(b, at + V3(0, 0.015f, 0), V3(0.185f, 0.015f, 0.195f), 0.006f);
    const V3 out(0, 0, 1);
    struct Cone { float y, r; uint8_t mat; };
    for (const Cone& q : { Cone{ 0.83f, 0.056f, high }, Cone{ 0.60f, 0.092f, high }, Cone{ 0.35f, 0.074f, low } })
    {
        const V3 o(c.x, at.y + 0.03f + q.y * tall, c.z + half.z);
        Run ring; ring.closed = true; ring.n = out; ring.mat = q.mat; ring.r = 0.0085f; ring.wa = 0.05f; ring.wb = 0.06f;
        for (int k = 0; k < 40; k++) { const float a = 2 * kPi * (float)k / 40; ring.p.push_back(o + V3(q.r * std::cos(a), q.r * std::sin(a), 0)); }
        Strip(b, ring);
        const float r = q.r - 0.014f;
        b.mat = Steel; b.NewPiece(); LatheOn(b, o, out, { { r - 0.010f, 0.006f }, { r, 0.006f }, { r + 0.004f, 0.0f } }, 36);
        b.mat = Black; b.NewPiece(); LatheOn(b, o, out, { { 0.30f * r, 0.0015f }, { 0.80f * r, 0.004f }, { r - 0.010f, 0.006f } }, 36);
        b.mat = Case; b.NewPiece(); LatheOn(b, o, out, { { 0.001f, 0.016f }, { 0.18f * r, 0.013f }, { 0.30f * r, 0.0015f } }, 24);
    }
    Print(b, Grate, 1, [&](float u, float v) { return V3(c.x + 0.115f * (2 * u - 1), at.y + 0.05f + 0.13f * tall * v, c.z + half.z + 0.002f); }, out);
}
inline void BladeLeaf(Builder& b, const V3& c, const V3& along, float l, float droop)
{
    // A long thin leaf, folded along its rib, bending over.
    const V3 s = Norm(Cross(along, V3(0, 1, 0.02f))), up = Norm(Cross(s, along));
    const float wide[5] = { 0.10f, 0.80f, 1.0f, 0.60f, 0.0f };
    const uint32_t base = (uint32_t)b.mesh.v.size();
    for (int k = 0; k < 5; k++)
    {
        const float t = (float)k / 4, w = 0.066f * l * wide[k];
        const V3 p = c + along * (l * t) - V3(0, droop * l * t * t, 0), n = Norm(up + along * (2 * droop * t * 0.5f));
        b.Add(p + s * w + n * (0.25f * w), Norm(n - s * 0.3f), t, 1); b.Add(p, n, t, 0); b.Add(p - s * w + n * (0.25f * w), Norm(n + s * 0.3f), t, 1);
    }
    for (uint32_t k = 0; k < 4; k++) for (uint32_t q = 0; q < 2; q++) { const uint32_t a = base + 3 * k + q; b.Quad(a, a + 1, a + 4, a + 3); }
}
inline void BuildBamboo(Builder& b, const V3& at, float r, float top, int culms, uint32_t id)
{
    const float rim = 0.50f;
    b.mat = Case; b.NewPiece();
    b.Lathe(at, { { r * 0.88f, rim - 0.02f }, { r * 0.90f, rim }, { r * 0.99f, rim }, { r, rim - 0.012f }, { r * 1.0f, 0.075f }, { r * 0.95f, 0.055f }, { r * 0.95f, 0.0f } }, 56);
    b.Lathe(at, { { r * 0.89f, rim - 0.09f }, { r * 0.90f, rim } }, 56);
    b.mat = Bark; b.NewPiece(); b.Lathe(at, { { 0.002f, rim - 0.050f }, { r * 0.90f, rim - 0.065f } }, 36);
    Run ring; ring.closed = true; ring.n = V3(0, 1, 0); ring.mat = NeonRed; ring.r = 0.012f; ring.wa = 0.02f; ring.wb = 0.24f;
    for (int k = 0; k < 48; k++) { const float a = -2 * kPi * (float)k / 48; ring.p.push_back(at + V3((r + 0.012f) * std::cos(a), 0, (r + 0.012f) * std::sin(a))); }
    Strip(b, ring);
    for (int k = 0; k < 3; k++) { const float a = 2.1f * (float)k + 0.4f; b.mat = NeonGreen; b.NewPiece(); b.Lathe(at + V3(0.52f * r * std::cos(a), rim - 0.05f, 0.52f * r * std::sin(a)), { { 0.001f, 0.020f }, { 0.024f, 0.018f }, { 0.028f, 0.0f } }, 16); }
    for (int k = 0; k < culms; k++)
    {
        const float a = 2.4f * (float)k + 0.5f * Hash01(id, k, 1), q = r * 0.70f * std::sqrt(((float)k + 0.4f) / (float)culms), thick = 0.0145f + 0.0125f * Hash01(id, k, 2);
        const V3 foot = at + V3(q * std::cos(a), rim - 0.07f, q * std::sin(a));
        const float tall = Max((top - foot.y) * (0.72f + 0.28f * Hash01(id, k, 3)), 0.4f), lean = 0.045f + 0.05f * Hash01(id, k, 4), joint = 0.17f + 0.11f * Hash01(id, k, 5);
        const V3 way(std::cos(a + 0.6f) * lean, 0, std::sin(a + 0.6f) * lean);
        auto mid = [&](float y) { const float t = y / tall; return foot + V3(0, y, 0) + way * (tall * t * (0.35f + 0.65f * t)); };
        // Its joints: a groove under a ring.
        std::vector<P2> pr;
        for (float y = 0; y < tall; y += joint) for (const P2& e : { P2{ 0.88f, 0.0f }, P2{ 1.17f, 0.006f }, P2{ 1.15f, 0.013f }, P2{ 0.99f, 0.026f }, P2{ 0.97f, 0.5f * joint } }) if (y + e.b < tall) pr.push_back({ e.a * thick * (1 - 0.45f * (y + e.b) / tall), y + e.b });
        const int n = (int)pr.size() - 1;
        b.mat = Bamboo; b.NewPiece();
        b.Surface(10, n, [&](float u, float v) { const float s = Min(v * (float)n, (float)n - 1e-4f), i = std::floor(s); const P2 c = pr[(size_t)i], e = pr[(size_t)i + 1]; const float y = Mix(c.b, e.b, s - i), rr = Mix(c.a, e.a, s - i), t = 2 * kPi * u; return mid(y) + V3(rr * std::cos(t), 0, rr * std::sin(t)); },
                  [&](float u, float v) { const float s = Min(v * (float)n, (float)n - 1e-4f), i = std::floor(s); return P2{ u, Mix(pr[(size_t)i].b, pr[(size_t)i + 1].b, s - i) }; }, [&](const V3& p) { const V3 c = mid(p.y - foot.y); return p - c; });
        // Twigs and leaves from the upper joints.
        int node = 0;
        for (float y = joint; y < tall - 0.04f; y += joint, node++)
        {
            const float t = y / tall;
            if (t < 0.20f + 0.18f * Hash01(id, k, 6)) continue;
            for (int s = 0; s < (t > 0.5f ? 2 : 1); s++)
            {
                const uint32_t who = Hash(id * 64 + (uint32_t)k, (uint32_t)node, (uint32_t)s);
                const float an = 6.2832f * Hash01(who, 1), reach = 0.10f + 0.16f * Hash01(who, 2);
                const V3 d = Norm(V3(std::cos(an), 0.75f + 0.5f * Hash01(who, 3), std::sin(an))), from = mid(y), to = from + d * reach;
                b.mat = Bamboo; b.NewPiece(); Spike(b, from, to, 0.0030f, 0.0016f, 5);
                b.mat = BambooLeaf; b.NewPiece();
                const int leaves = 5 + (int)(4 * Hash01(who, 4));
                for (int m = 0; m < leaves; m++)
                {
                    const float ta = an + 2.6f * (Hash01(who, m, 5) - 0.5f), up = 0.50f * (Hash01(who, m, 6) - 0.55f);
                    BladeLeaf(b, Mix(from, to, 0.55f + 0.45f * (float)(m + 1) / (float)leaves), Norm(V3(std::cos(ta), up, std::sin(ta))), 0.13f + 0.11f * Hash01(who, m, 7), 0.25f + 0.45f * Hash01(who, m, 8));
                }
            }
        }
    }
}

// ------------------------------------------------------------------- the shell
inline void BuildNeonCeiling(Builder& b, const Hall& h)
{
    const float cz = 0.5f * (h.zF + h.zB), C = h.cornice;
    const Oct A = NeonTray(h, 0), B = NeonTray(h, 1);
    auto reach = [&](const Oct& o, float c, float s) { const float X = o.s1, Z = 0.5f * (o.y1 - o.y0); c = std::fabs(c); s = std::fabs(s); return Min(Min(X / Max(c, 1e-5f), Z / Max(s, 1e-5f)), (X + Z - o.c) / (c + s)); };
    // Directions from its middle: through points all along the outer step, and every corner.
    std::vector<float> an;
    auto add = [&](const std::vector<P2>& p, float cell) { for (size_t k = 0; k < p.size(); k++) { const P2 a = p[k], e = p[(k + 1) % p.size()]; const int n = std::max(1, (int)(std::hypot(e.a - a.a, e.b - a.b) / cell)); for (int q = 0; q < n; q++) an.push_back(std::atan2(Mix(a.b, e.b, (float)q / n) - cz, Mix(a.a, e.a, (float)q / n))); } };
    add(A.Path(), 0.14f); add(B.Path(), 9.0f); add({ { -h.hw, h.zF }, { h.hw, h.zF }, { h.hw, h.zB }, { -h.hw, h.zB } }, 99.0f);
    std::sort(an.begin(), an.end());
    an.erase(std::unique(an.begin(), an.end(), [](float x, float y) { return std::fabs(x - y) < 1e-4f; }), an.end());
    const Oct room{ -h.hw, h.hw, h.zF, h.zB, 0 };
    auto flat = [&](const Oct* in, const Oct& out, float y, int rings)
    {
        b.mat = Case; b.NewPiece();
        const uint32_t base = (uint32_t)b.mesh.v.size(); const int n = (int)an.size();
        for (int j = 0; j <= rings; j++) for (int i = 0; i <= n; i++)
        {
            const float c = std::cos(an[(size_t)(i % n)]), s = std::sin(an[(size_t)(i % n)]), r = Mix(in ? reach(*in, c, s) : 0.0f, reach(out, c, s), (float)j / rings);
            b.Add(V3(r * c, y, cz + r * s), V3(0, -1, 0), r * c, r * s);
        }
        for (int j = 0; j < rings; j++) for (int i = 0; i < n; i++) { const uint32_t a = base + (uint32_t)(j * (n + 1) + i); b.Quad(a, a + 1, a + (uint32_t)n + 2, a + (uint32_t)n + 1); }
    };
    flat(&A, room, C, 7); flat(&B, A, C + kTrayStep, 5); flat(nullptr, B, C + 2 * kTrayStep, 20);
    for (int step = 0; step < 2; step++)
    {
        const std::vector<P2> p = (step ? B : A).Path();
        for (size_t k = 0; k < p.size(); k++)
        {
            const P2 a = p[k], e = p[(k + 1) % p.size()]; const float l = std::hypot(e.a - a.a, e.b - a.b);
            b.mat = Case; b.NewPiece();
            b.Surface(std::max(1, (int)(l / 0.14f)), 2, [&](float u, float v) { return V3(Mix(a.a, e.a, u), C + kTrayStep * ((float)step + v), Mix(a.b, e.b, u)); }, [&](float u, float v) { return P2{ u * l, v * kTrayStep }; }, [&](const V3& q) { return V3(-q.x, 0, cz - q.z); });
        }
    }
    // In the border: grilles, and little square lamps between them.
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < h.bays; k++)
    {
        const float x = (float)side * (h.hw - 0.40f), z = h.zF + ((float)k + 0.5f) * h.bay;
        b.mat = Case; b.NewPiece(); Block(b, V3(x, C - 0.006f, z), V3(0.125f, 0.012f, 0.40f), 0.006f, 4);
        b.mat = Black; b.NewPiece(); b.Surface(2, 6, [&](float u, float v) { return V3(x + 0.10f * (2 * u - 1), C - 0.0185f, z + 0.37f * (2 * v - 1)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, -1, 0); });
        for (int q = -4; q <= 4; q++) Beam(b, V3(x + 0.022f * (float)q, C - 0.022f, z - 0.37f), V3(x + 0.022f * (float)q, C - 0.022f, z + 0.37f), 0.006f, 0.012f, V3(0.4f, 1, 0), Case);
        if (k + 1 == h.bays) continue;
        const float zz = h.zF + (float)(k + 1) * h.bay;
        b.mat = Case; b.NewPiece(); Block(b, V3(x, C - 0.008f, zz), V3(0.075f, 0.014f, 0.075f), 0.008f, 2);
        b.mat = NeonRed; b.NewPiece(); Block(b, V3(x, C - 0.020f, zz), V3(0.042f, 0.007f, 0.042f), 0.005f, 2);
    }
}
// The screen in its black wall, and the stage under it.
inline void NeonScreen(Builder& b, const Hall& h)
{
    const Frame front{ V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) };
    const float C = h.cornice + 0.005f;
    b.mat = Black; b.NewPiece();
    b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, -h.open - 0.4f, h.open + 0.4f, h.bottom - 0.4f, h.top + 0.4f, 0, false, 0.35f);
    ScreenSurface(b, h);
    const std::vector<P2> open{ { -h.open, h.bottom }, { h.open, h.bottom }, { h.open, h.top }, { -h.open, h.top } };
    b.mat = Black; b.NewPiece();                // (matt: nothing is mirrored beside the picture)
    b.Panel(front, -h.hw, -h.open, h.floor - 0.03f, C, 0, false, 0.12f); b.Panel(front, h.open, h.hw, h.floor - 0.03f, C, 0, false, 0.12f);
    b.Panel(front, -h.open, h.open, h.floor - 0.03f, h.bottom, 0, true, 0.12f); b.Panel(front, -h.open, h.open, h.top, C, 0, true, 0.12f);
    const float k = Min(1.0f, Min(h.bottom - h.floor - 0.03f, h.cornice - h.top - 0.03f) / 0.30f);
    b.mat = Black; b.NewPiece(); b.Sweep(front, open, true, Outwards({ { 0.0f, -h.zF - 0.09f }, { 0.0f, 0.004f }, { 0.20f * k, 0.012f } }), 0.2f);
    b.mat = Case; b.NewPiece(); b.Sweep(front, open, true, Outwards({ { 0.19f * k, 0.0f }, { 0.19f * k, 0.060f }, { 0.21f * k, 0.080f }, { 0.28f * k, 0.080f }, { 0.30f * k, 0.060f }, { 0.30f * k, -0.01f } }), 0.14f);
    // The stage under it.
    b.mat = Case; b.NewPiece(); b.Box(front, -h.hw + 0.005f, h.hw - 0.005f, h.floor - 0.01f, h.floor + NeonStage(h), 0, 0.70f, 0.11f);
}
inline void BuildNeonShell(Builder& b, const Hall& h)
{
    const Oct win = NeonWindow(h);
    const SignAt sg = NeonSign(h);
    const float C = h.cornice + 0.005f;
    const Frame left{ V3(-h.hw, 0, 0), V3(0, 0, -1), V3(1, 0, 0) }, right{ V3(h.hw, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) }, back{ V3(0, 0, h.zB), V3(-1, 0, 0), V3(0, 0, -1) };
    auto sheet = [&](const Frame& f, float s0, float s1, const std::function<float(float)>& lo, const std::function<float(float)>& hi)
    {
        if (s1 - s0 < 1e-3f) return;
        b.mat = Slat; b.NewPiece(); b.seed = 0;
        b.Surface(std::max(2, (int)((s1 - s0) / 0.10f)), 26, [&](float u, float v) { const float s = Mix(s0, s1, u); return f.At(s, Mix(lo(s), Max(hi(s), lo(s)), v), 0); }, [&](float u, float v) { const float s = Mix(s0, s1, u); return P2{ s, Mix(lo(s), hi(s), v) }; }, [&](const V3&) { return f.n; });
    };
    auto ground = [&](float) { return h.floor - 0.03f; };
    auto eave = [&](float) { return C; };
    sheet(left, -h.zB, -h.zF, ground, eave); sheet(back, -h.hw, h.hw, ground, eave);
    sheet(right, h.zF, win.s0, ground, eave); sheet(right, win.s1, h.zB, ground, eave);
    for (int k = 0; k < 3; k++)
    {
        const float a = k == 0 ? win.s0 + 1e-4f : k == 1 ? win.s0 + win.c : win.s1 - win.c, e = k == 0 ? win.s0 + win.c : k == 1 ? win.s1 - win.c : win.s1 - 1e-4f;
        sheet(right, a, e, ground, [&](float s) { return win.Lo(s); }); sheet(right, a, e, [&](float s) { return win.Hi(s); }, eave);
    }
    // Uprights and raised boards on the walls, clear of the lines.
    auto board = [&](const Frame& f, float s0, float s1, float y0, float y1) { b.mat = Slat; b.NewPiece(); b.seed = 0; b.Box(f, s0, s1, y0, y1, 0, 0.032f, 0.10f); b.mat = Case; for (float s : { s0, s1 }) Beam(b, f.At(s, y0, 0.030f), f.At(s, y1, 0.030f), 0.016f, 0.024f, f.n, Case); for (float y : { y0, y1 }) Beam(b, f.At(s0, y, 0.030f), f.At(s1, y, 0.030f), 0.016f, 0.024f, V3(0, 1, 0), Case); };
    const std::vector<PaperLamp> lamps = PaperLamps(h);
    const float up = h.cornice - 0.34f;
    for (int k = 0; k + 1 < 4; k++) { const float a = lamps[k].p.z + 0.24f, e = lamps[k + 1].p.z - 0.24f; if (e - a > 0.3f) board(left, -e, -a, Max(h.FloorAt(-h.hw, a), h.FloorAt(-h.hw, e)) + 0.36f, up); }
    for (int e = -1; e <= 1; e += 2) { const float x = (float)e, y = h.t0 + 2 * h.riser + 0.36f; board(back, Min(x * 2.02f, x * (h.hw - 0.12f)), Max(x * 2.02f, x * (h.hw - 0.12f)), y, up); }
    { b.mat = Case; b.NewPiece(); const float y = h.t0 + 2 * h.riser + Min(1.62f, 0.5f * (h.cornice - h.t0 - 2 * h.riser) + 0.1f); b.Box(back, -1.24f, 1.24f, y - 0.90f, y + 0.86f, 0, 0.055f, 0.10f); }
    // The sign's panel.
    b.mat = Case; b.NewPiece(); b.Box(left, -sg.z1, -sg.z0, h.floor, C, 0, 0.09f, 0.10f);

    // The window: a deep reveal, a broad black frame for the neon, bars.
    b.mat = Case; b.NewPiece();
    b.Sweep(right, win.Path(), true, Outwards({ { 0.0f, -0.34f }, { 0.0f, 0.050f }, { 0.030f, 0.085f }, { 0.270f, 0.085f }, { 0.300f, 0.055f }, { 0.300f, 0.0f } }), 0.12f);
    auto bar = [&](const P2& p, const P2& q, float w) { Beam(b, right.At(p.a, p.b, -0.20f), right.At(q.a, q.b, -0.20f), w, 0.11f, right.n, Case); };
    const float ym = Mix(win.y0, win.y1, 0.62f), in = 0.01f;
    bar({ win.s0 - in, ym }, { win.s1 + in, ym }, 0.065f);
    const int panes = std::max(2, (int)std::lround((win.s1 - win.s0) / 1.45f));
    for (int k = 1; k < panes; k++) { const float s = Mix(win.s0, win.s1, (float)k / panes); bar({ s, win.Lo(s) - in }, { s, win.Hi(s) + in }, 0.075f); }
    b.mat = Pane; b.NewPiece();
    b.Panel(Frame{ V3(h.hw, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) }, win.s0, win.s1, win.y0, win.y1, -0.23f, false, 0.5f);

    NeonScreen(b, h);
}

// What the neon cinema adds to a recliner: red piping round its back and arms, green bars.
inline void BuildNeonSeat(Builder& b, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back)
{
    const float w = 0.5f * (kSeatPitch - 0.23f);
    auto tube = [&](const std::vector<V3>& p, bool closed, uint8_t mat, float r) { b.mat = mat; b.NewPiece(); b.Tube(p, closed, r, 7); };
    std::vector<V3> p;
    const float px = w + 0.026f, y1 = 0.687f, r = 0.055f;
    // (The shell swells between its corners.)
    auto on = [&](float x, float y) { const float a = x / px, c = (y - 0.33f) / 0.36f, s = 0.019f; return back(V3(x + a * s * std::sqrt(Sat(1 - c * c)) * Smooth(0.7f, 1.0f, std::fabs(a)), y + s * std::sqrt(Sat(1 - a * a)) * Smooth(0.7f, 1.0f, c), 0.150f)); };
    for (int k = 0; k <= 10; k++) p.push_back(on(px, Mix(0.03f, y1 - r, (float)k / 10)));
    for (int k = 1; k <= 7; k++) { const float t = 0.5f * kPi * (float)k / 7; p.push_back(on(px - r + r * std::cos(t), y1 - r + r * std::sin(t))); }
    for (int k = 1; k <= 14; k++) p.push_back(on(Mix(px - r, -px + r, (float)k / 14), y1));
    for (int k = 1; k <= 7; k++) { const float t = 0.5f * kPi * (1 + (float)k / 7); p.push_back(on(-px + r + r * std::cos(t), y1 - r + r * std::sin(t))); }
    for (int k = 1; k <= 10; k++) p.push_back(on(-px, Mix(y1 - r, 0.03f, (float)k / 10)));
    tube(p, false, NeonRed, 0.0092f);
    // Their glow on the leather: the distance to a line across the shell's back, and across the skirt.
    auto wash = [&](bool shell, uint8_t which, int nu, int nv)
    {
        const float hx = shell ? w + 0.012f : w + 0.010f, ya = shell ? 0.02f : 0.075f, yb = shell ? 0.672f : 0.375f, my = shell ? 0.33f : 0.225f, hy = shell ? 0.36f : 0.185f;
        b.mat = Halo; b.NewPiece(); b.seed = which;
        b.Surface(nu, nv, [&](float u, float v)
        {
            const float x = Mix(-hx, hx, u), y = Mix(ya, yb, v), a = x / (w + 0.03f), c = (y - my) / hy, s = std::sqrt(Sat((1 - a * a) * (1 - c * c)));
            const float in = Max(Max(std::fabs(x) - (hx - 0.022f), y - (yb - 0.022f)), 0.0f);
            return shell ? back(V3(x, y, 0.1795f + 0.022f * s - 9.0f * in * in)) : place(V3(x, y, 0.3545f + 0.010f * s - 9.0f * in * in));
        }, [&](float u, float v)
        {
            const float x = Mix(-hx, hx, u), y = Mix(ya, yb, v), bar = shell ? 0.565f : 0.305f, half = shell ? 0.21f : 0.25f;
            return P2{ which ? std::hypot(Max(std::fabs(x) - half, 0.0f), y - bar) : Min(px - std::fabs(x), y1 + 0.012f - y), 0 };
        }, [&](const V3&) { return back(V3(0, 0, 1)) - back(V3(0, 0, 0)); });
    };
    wash(true, 0, 18, 18); wash(true, 1, 14, 18); wash(false, 1, 14, 12);
    p.clear();
    for (int k = 0; k <= 12; k++) { const float x = Mix(-0.21f, 0.21f, (float)k / 12), a = x / (w + 0.03f), c = 0.235f / 0.36f; p.push_back(back(V3(x, 0.565f, 0.1765f + 0.022f * std::sqrt((1 - a * a) * (1 - c * c))))); }
    tube(p, false, NeonGreen, 0.0078f);
    p.clear();
    for (int k = 0; k <= 12; k++) { const float x = Mix(-0.25f, 0.25f, (float)k / 12), a = x / (w + 0.028f); p.push_back(place(V3(x, 0.305f, 0.3515f + 0.010f * std::sqrt((1 - a * a) * 0.81f)))); }
    tube(p, false, NeonGreen, 0.0078f);
    for (int side = -1; side <= 1; side += 2)
    {
        if (side > 0 && col != kSeatsPerRow - 1) continue;
        const float ax = (float)side * 0.5f * kSeatPitch;
        p.clear();
        const float X = 0.099f, Z = 0.405f, rr = 0.035f;
        for (int k = 0; k < 4; k++)
        {
            for (int q = 0; q <= 5; q++) { const float a = 0.5f * kPi * ((float)k + (float)q / 5), cx = (k == 0 || k == 3 ? 1.0f : -1.0f) * (X - rr), cz = (k < 2 ? 1.0f : -1.0f) * (Z - rr); p.push_back(place(V3(ax + cx + rr * std::cos(a), 0.6165f, -0.040f + cz + rr * std::sin(a)))); }
            // (The long sides are cut to follow the pad.)
            if (k % 2) for (int q = 1; q < 6; q++) p.push_back(place(V3(ax + (k == 1 ? -X : X), 0.6165f, -0.040f + (k == 1 ? 1.0f : -1.0f) * Mix(Z - rr, -(Z - rr), (float)q / 6))));
        }
        tube(p, true, NeonRed, 0.0065f);
        for (float z : { 0.3835f, -0.4535f }) { p.clear(); for (int k = 0; k <= 6; k++) p.push_back(place(V3(ax, Mix(0.12f, 0.48f, (float)k / 6), z))); tube(p, false, NeonGreen, 0.0070f); }
    }
}

// Where the bamboo stands: on the first terrace, clear of the sign from every seat, and in the back's corners.
inline std::array<V3, 3> Planters(const Hall& h)
{
    const float x = h.hw - 0.42f, rear = h.t0 + 2 * h.riser;
    return { V3(-x, h.t0, h.Edge(0, x) + 0.40f), V3(-x, rear, h.zB - 0.44f), V3(x, rear, h.zB - 0.44f) };
}
inline void BuildNeon(Builder& b, const Hall& h)
{
    BuildNeonShell(b, h);
    BuildNeonCeiling(b, h);
    BuildFloor(b, h);
    for (const Run& r : NeonRuns(h)) Strip(b, r);
    BuildSign(b, h);
    for (const PaperLamp& l : PaperLamps(h)) BuildPaperLamp(b, l);
    for (int side = -1; side <= 1; side += 2) BuildTower(b, TowerAt(h, side), Min(1.32f, h.cornice - h.floor - 0.6f));
    for (uint32_t k = 0; k < 3; k++) BuildBamboo(b, Planters(h)[k], 0.27f, h.cornice - 0.06f, 9, 501 + k);
    b.mat = Heaven; b.NewPiece();
    b.Surface(48, 24, [&](float u, float v) { const float a = 2 * kPi * u, e = kPi * (v - 0.5f); return V3(6000.0f * std::cos(e) * std::cos(a), 6000.0f * std::sin(e), 6000.0f * std::cos(e) * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p * -1.0f; });
}

// The lines as patches of light, for the bake.
inline std::vector<Glow> NeonGlows(const Hall& h)
{
    std::vector<Glow> g;
    auto hue = [](uint8_t mat) { return mat == NeonGreen ? kGreen * 1.7f : kRed * 3.6f; };
    for (const Run& r : NeonRuns(h))
    {
        const size_t n = r.p.size();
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
    const SignAt s = NeonSign(h);
    for (float y : { -0.45f, 0.0f, 0.45f }) g.push_back({ V3(-h.hw + 0.22f, s.y + y, s.z), V3(1, 0, 0), 0.050f, 0.35f, kRed * 2.3f });
    for (const PaperLamp& l : PaperLamps(h)) for (float y : { -0.2f, 0.2f }) g.push_back({ l.p + l.n * 0.21f + V3(0, y, 0), V3(0, 0, 0), 0.020f, 0, kPaper * 0.75f });
    for (int side = -1; side <= 1; side += 2)
    {
        const V3 t = TowerAt(h, side); const float tall = Min(1.32f, h.cornice - h.floor - 0.6f);
        g.push_back({ t + V3(0, 0.63f * tall, 0.22f), V3(0, 0, 1), 0.013f, 0, kRed * 2.3f }); g.push_back({ t + V3(0, 0.37f * tall, 0.22f), V3(0, 0, 1), 0.008f, 0, kGreen * 1.25f });
    }
    // The planters: red round the foot, green up through the leaves.
    for (const V3& p : Planters(h))
    {
        g.push_back({ p + V3(0, 0.56f, 0), V3(0, 1, 0), 0.034f, 0.2f, kGreen * 2.0f });
        const V3 in = Norm(V3(-p.x, 0, 0.5f * (h.zF + h.zB) - p.z)); g.push_back({ p + in * 0.36f + V3(0, 0.05f, 0), V3(0, 0, 0), 0.010f, 0, kRed * 2.0f });
    }
    // The seats' piping and bars.
    for (int row = 0; row < kRows; row++) for (int col = 0; col < kSeatsPerRow; col++)
    {
        const float an = (float)(col - kSeatsPerRow / 2) * kSeatPitch / kRowRadius, ca = std::cos(an), sa = std::sin(an);
        const V3 c(h.cx + kRowRadius * sa, h.t0 + (float)row * h.riser, h.z0 + (float)row * h.pitch - kRowRadius * (1 - ca)), n(sa, 0, ca);
        g.push_back({ c + n * 0.60f + V3(0, 1.00f, 0), n, 0.020f, 0, kRed * 3.4f });
        g.push_back({ c + n * 0.47f + V3(0, 0.33f, 0), n, 0.010f, 0, kGreen * 1.25f });
    }
    return g;
}

// ------------------------------------------------------------------- its textures
inline Texel SlatTexel(float u, float v)
{
    // Upright boards of smoked oak, a shadow gap between them; ten to the tile.
    const float x = u * 10, i = std::floor(x), a = x - i, gap = 1 - Smooth(0.030f, 0.065f, Min(a, 1 - a));
    const uint32_t who = Hash((uint32_t)((int)i % 10), 5, 3101);
    const float shift = Hash01(who, 1), bend = TileFbm(u, v, 10, 2, 4, 3103) - 0.5f;
    const float ring = 0.5f + 0.5f * std::cos(2 * kPi * (a * 5.0f + 5.5f * bend + shift)), fibre = TileFbm(u, v, 220, 5, 3, 3105), pore = Smooth(0.74f, 0.90f, TileNoise(u * 380, v * 12, 380, 12, 3107));
    const float tone = (0.72f + 0.50f * Hash01(who, 2)) * (0.62f + 0.42f * fibre + 0.24f * ring) * (1 - 0.45f * pore);
    return { V3(0.066f, 0.050f, 0.046f) * (tone * (1 - 0.92f * gap)), 0.52f + 0.10f * (fibre - 0.5f) - 0.18f * pore - 0.35f * gap, 0.62f + 0.10f * fibre - 0.10f * pore - 0.62f * gap };
}
inline Texel EbonyTexel(float u, float v)
{
    // The floor: black-brown boards, oiled and polished, laid along the hall with staggered ends.
    const float x = u * 9, i = std::floor(x), a = x - i;
    const uint32_t row = (uint32_t)((int)i % 9);
    const float y = Frac(v + Hash01(row, 7, 3111)), b = Frac(y * 2), half = std::floor(y * 2);
    const float seam = 1 - Smooth(0.0010f, 0.0026f, Min(Min(a, 1 - a) / 9, Min(b, 1 - b) / 2));
    const uint32_t who = Hash(row, (uint32_t)half, 3113);
    const float bend = TileFbm(u, v, 9, 3, 4, 3115) - 0.5f, ring = 0.5f + 0.5f * std::cos(2 * kPi * (a * 3.5f + 4.0f * bend + Hash01(who, 1))), fibre = TileFbm(u, v, 200, 6, 3, 3117), wear = TileFbm(u, v, 4, 4, 5, 3119);
    const float tone = (0.70f + 0.55f * Hash01(who, 2)) * (0.55f + 0.45f * fibre + 0.30f * ring);
    return { V3(0.052f, 0.037f, 0.032f) * (tone * (1 - 0.85f * seam)), 0.82f - 0.16f * wear + 0.06f * (fibre - 0.5f) - 0.35f * seam, 0.55f + 0.05f * fibre + 0.10f * (Hash01(who, 3) - 0.5f) - 0.4f * seam };
}
} // namespace lux
