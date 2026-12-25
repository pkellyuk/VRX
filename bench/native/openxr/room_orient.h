#pragma once

// The Chinese New Year and the samurai cinemas (XHALLS.md): salons (room_salon.h) of dark timber
// and red. The first has gold lattices lit from behind, lanterns of silk, dragons round its
// columns, a lion's head and a round window on a pagoda at dusk; the other paper screens, a suit
// of armour, swords, a red maple and bamboo before a red sun.

namespace lux
{
// ------------------------------------------------------------------- what the two share
// Beams over a tray: a grid of `nx` by `nz` cells, each a pane of lit paper.
inline void PaperCeiling(Builder& b, const Tray& t, float y, int paper, int wood, int nx, int nz, int plain)
{
    // Lit at the sides; the middle of it is lacquer.
    for (int i = 0; i < nx; i++) LevelPane(b, i == 0 || i == nx - 1 ? paper : plain, Mix(-t.x, t.x, (float)i / nx) + 0.02f, Mix(-t.x, t.x, (float)(i + 1) / nx) - 0.02f, t.z0 + 0.02f, t.z1 - 0.02f, y, 0.16f);
    const V3 up(0, 1, 0);
    for (int i = 0; i <= nx; i++) { const float x = Mix(-t.x, t.x, (float)i / nx); Bar(b, wood, V3(x, y - 0.030f, t.z0), V3(x, y - 0.030f, t.z1), 0.070f, 0.075f, up); }
    for (int j = 0; j <= nz; j++) { const float z = Mix(t.z0, t.z1, (float)j / nz); Bar(b, wood, V3(-t.x, y - 0.033f, z), V3(t.x, y - 0.033f, z), 0.070f, 0.075f, up); }
    for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++)
    {
        const float x0 = Mix(-t.x, t.x, (float)i / nx) + 0.035f, x1 = Mix(-t.x, t.x, (float)(i + 1) / nx) - 0.035f, z0 = Mix(t.z0, t.z1, (float)j / nz) + 0.035f, z1 = Mix(t.z0, t.z1, (float)(j + 1) / nz) - 0.035f, w = y - 0.008f;
        auto bar = [&](float a0, float c0, float a1, float c1) { Bar(b, wood, V3(Mix(x0, x1, a0), w, Mix(z0, z1, c0)), V3(Mix(x0, x1, a1), w, Mix(z0, z1, c1)), 0.016f, 0.018f, up); };
        for (int k = 1; k < 4; k++) { bar((float)k / 4, 0, (float)k / 4, 1); if (k < 3) bar(0, (float)k / 3, 1, (float)k / 3); }
    }
}
// Silk on ribs round a flame: a ball or a drum, capped, with a tassel. `print` is a paint, or -1.
inline void SilkLantern(Builder& b, const V3& c, float R, float H, float full, int silk, int trim, int tassel, float ceiling, int glyph, int print, int faces)
{
    auto wide = [&](float v) { const float t = 2 * v - 1; return R * ((1 - full) + full * std::sqrt(Max(1 - 0.93f * t * t, 0.0f))); };
    const int ribs = 16;
    Dab(b, silk); b.Surface(ribs * 5, 24, [&](float u, float v) { const float a = 2 * kPi * u, r = wide(v) * (1 - 0.016f * std::fabs(std::sin(0.5f * a * ribs))); return c + V3(r * std::cos(a), H * (2 * v - 1), r * std::sin(a)); }, [&](float u, float v) { return P2{ 4 * u, v }; }, [&](const V3& p) { return V3(p.x - c.x, 0.3f * (p.y - c.y), p.z - c.z); });
    for (int k = 0; k < ribs; k++) { std::vector<V3> p; const float a = 2 * kPi * (float)k / ribs; for (int q = 0; q <= 16; q++) { const float v = (float)q / 16, r = wide(v) + 0.0012f; p.push_back(c + V3(r * std::cos(a), H * (2 * v - 1), r * std::sin(a))); } Rod(b, trim, p, 0.0022f + 0.002f * R, 5); }
    const float r0 = wide(0.0f);
    Dab(b, trim); b.Lathe(c, { { 0.02f * R, H + 0.16f * R }, { 0.30f * r0, H + 0.15f * R }, { 0.80f * r0, H + 0.11f * R }, { 1.07f * r0, H + 0.075f * R }, { 1.10f * r0, H + 0.02f * R }, { 1.02f * r0, H - 0.01f } }, 36); b.Lathe(c, { { 1.02f * r0, -H + 0.01f }, { 1.10f * r0, -H - 0.02f * R }, { 1.07f * r0, -H - 0.075f * R }, { 0.72f * r0, -H - 0.12f * R }, { 0.10f * R, -H - 0.14f * R }, { 0.02f, -H - 0.20f * R } }, 36);
    Spike(b, c + V3(0, H + 0.15f * R, 0), V3(c.x, ceiling, c.z), 0.0045f, 0.0045f, 6);
    // A knot, a bead, and the threads.
    const float y = -H - 0.18f * R, l = 0.62f * R + 0.10f; Dab(b, trim); b.Lathe(c, { { 0.004f, y }, { 0.022f, y - 0.022f }, { 0.004f, y - 0.044f } }, 14); Dab(b, tassel); b.Lathe(c, { { 0.004f, y - 0.040f }, { 0.018f, y - 0.054f }, { 0.019f, y - 0.070f }, { 0.012f, y - 0.080f }, { 0.021f, y - 0.10f }, { 0.027f, y - 0.10f - l }, { 0.002f, y - 0.102f - l } }, 18);
    for (int k = 0; k < 18; k++) { const float a = 2 * kPi * (float)k / 18; Spike(b, c + V3(0.021f * std::cos(a), y - 0.09f, 0.021f * std::sin(a)), c + V3(0.031f * std::cos(a + 0.1f), y - 0.10f - l * (0.97f + 0.06f * Hash01(k, 8001)), 0.031f * std::sin(a + 0.1f)), 0.0030f, 0.0024f, 4); }
    for (int k = 0; k < 56; k++) { const float a = 2 * kPi * (float)k / 56; Spike(b, c + V3(0.90f * r0 * std::cos(a), -H - 0.06f * R, 0.90f * r0 * std::sin(a)), c + V3(0.92f * r0 * std::cos(a), -H - 0.42f * R * (0.96f + 0.08f * Hash01(k, 8003)), 0.92f * r0 * std::sin(a)), 0.0036f, 0.0030f, 4); if (k == 0) Dab(b, trim); }
    if (print < 0) return;
    for (int k = 0; k < faces; k++)
    {
        const float a0 = 2 * kPi * (float)k / faces - 0.5f * kPi; const V3 face(std::cos(a0), 0, std::sin(a0));
        const Laid on = [&](float x, float yy, float d) { const float v = Min(Max(0.5f + 0.5f * yy / H, 0.0f), 1.0f), r = wide(v) + 0.003f + d, a = a0 - x / R; return c + V3(r * std::cos(a), yy, r * std::sin(a)); };
        Brushed(b, print, on, face, glyph, 0, 0, 1.12f * Min(H, R), 0.0012f, 1.25f);
        std::vector<P2> ring; for (int q = 0; q <= 48; q++) { const float t = 2 * kPi * (float)q / 48; ring.push_back({ 0.76f * Min(H, R) * std::cos(t), 0.76f * Min(H, R) * std::sin(t) }); } Drawn(b, print, on, face, ring, [&](float) { return 0.018f * R; }, 0.001f);
    }
}
// One cell of fretwork: squares within squares, and a lozenge.
inline void Fret(Builder& b, int paint, const std::function<V3(float, float)>& at, const V3& n, float t)
{
    auto bar = [&](float a, float c, float e, float g, float k = 1) { Bar(b, paint, at(a, c), at(e, g), k * t, k * t, n); };
    bar(0, 0, 1, 0, 1.4f); bar(0, 1, 1, 1, 1.4f); bar(0, 0, 0, 1, 1.2f); bar(1, 0, 1, 1, 1.2f);
    bar(0.22f, 0.22f, 0.78f, 0.22f); bar(0.78f, 0.22f, 0.78f, 0.78f); bar(0.78f, 0.78f, 0.22f, 0.78f); bar(0.22f, 0.78f, 0.22f, 0.22f); bar(0.5f, 0, 0.5f, 0.22f); bar(0.5f, 0.78f, 0.5f, 1); bar(0, 0.5f, 0.22f, 0.5f); bar(0.78f, 0.5f, 1, 0.5f);
    bar(0.5f, 0.33f, 0.67f, 0.5f); bar(0.67f, 0.5f, 0.5f, 0.67f); bar(0.5f, 0.67f, 0.33f, 0.5f); bar(0.33f, 0.5f, 0.5f, 0.33f);
}
// A lantern of paper in a timber frame, standing.
inline void PaperStand(Builder& b, const V3& at, int paper, float w = 0.115f, float y1 = 0.66f)
{
    const float y0 = 0.11f;
    Dab(b, pWood); Block(b, at + V3(0, 0.050f, 0), V3(w + 0.030f, 0.050f, w + 0.030f), 0.010f); Block(b, at + V3(0, y1 + 0.022f, 0), V3(w + 0.026f, 0.022f, w + 0.026f), 0.008f);
    for (int k = 0; k < 4; k++)
    {
        const float a = 0.5f * kPi * (float)k; const V3 n(std::sin(a), 0, std::cos(a)), s(std::cos(a), 0, -std::sin(a)); const Frame q{ at, s, n };
        Dab(b, paper); b.Surface(6, 14, [&](float u, float v) { return q.At(Mix(-w, w, u), Mix(y0, y1, v), w - 0.004f); }, [&](float u, float v) { return P2{ (float)k + u, v }; }, [&](const V3&) { return n; });
        Bar(b, pWood, q.At(-w, y0 - 0.02f, w), q.At(-w, y1 + 0.01f, w), 0.020f, 0.020f, n); for (float y : { y0 + 0.02f, Mix(y0, y1, 0.34f), Mix(y0, y1, 0.80f), y1 - 0.02f }) Bar(b, pWood, q.At(-w, y, w), q.At(w, y, w), 0.011f, 0.011f, n); Bar(b, pWood, q.At(0, y0, w), q.At(0, Mix(y0, y1, 0.80f), w), 0.009f, 0.010f, n);
    }
}
// A round window: its opening is a disc of the room's picture in a deep ring.
struct Round { float z, y, r; };
inline void MoonDoor(Builder& b, const Frame& f, const Round& w, int ring, int inner)
{
    b.mat = Art; b.NewPiece(); b.seed = 4;
    b.Surface(64, 12, [&](float u, float v) { const float a = 2 * kPi * u; return f.At(w.z + w.r * v * std::cos(a), w.y + w.r * v * std::sin(a), 0.006f); }, [&](float u, float v) { const float a = 2 * kPi * u, sd = f.s.z * f.n.x > 0 ? -1.0f : 1.0f; return P2{ 0.5f + 0.497f * v * std::cos(a) * sd, 0.5f - 0.497f * v * std::sin(a) }; }, [&](const V3&) { return f.n; });
    std::vector<P2> c; for (int k = 0; k < 96; k++) { const float a = 2 * kPi * (float)k / 96; c.push_back({ w.z + w.r * std::cos(a), w.y + w.r * std::sin(a) }); }
    Dab(b, ring); b.Sweep(f, c, true, Outwards({ { -0.004f, 0.0f }, { -0.004f, 0.095f }, { 0.012f, 0.115f }, { 0.095f, 0.115f }, { 0.115f, 0.095f }, { 0.125f, 0.0f } }), 0.09f); Dab(b, inner); b.Sweep(f, c, true, Outwards({ { 0.030f, 0.112f }, { 0.034f, 0.124f }, { 0.050f, 0.124f }, { 0.054f, 0.112f } }), 0.09f);
}
inline void LacquerTable(Builder& b, const Frame& f, float s0, float s1, float y0, float y1, float d)
{
    Dab(b, pWood); Block(b, f.At(0.5f * (s0 + s1), y1 - 0.018f, 0.5f * d), V3(0.5f * d + 0.02f, 0.018f, 0.5f * (s1 - s0) + 0.03f), 0.008f, 4);
    const V3 h(std::fabs(f.n.x) * 0.5f * d, 0, 0); (void)h; Boxed(b, pWood, f, s0, s1, y0 + 0.10f, y1 - 0.036f, 0, d - 0.01f);
    for (float s : { s0 + 0.04f, s1 - 0.04f }) Bar(b, pWood, f.At(s, y0, d - 0.05f), f.At(s, y0 + 0.12f, d - 0.05f), 0.055f, 0.055f);
    const int n = std::max(2, (int)((s1 - s0) / 0.45f)); const Frame g{ f.o + f.n * (d - 0.01f), f.s, f.n }; for (int k = 0; k < n; k++) { const float a = Mix(s0, s1, (float)k / n) + 0.02f, e = Mix(s0, s1, (float)(k + 1) / n) - 0.02f, m = 0.5f * (a + e), y = 0.5f * (y0 + y1) + 0.03f; Moulded(b, pTrim, g, a, e, y0 + 0.14f, y1 - 0.07f, 0.010f, 0.009f); Dab(b, pTrim); LatheOn(b, g.At(m, y, 0.0f), g.n, { { 0.001f, 0.012f }, { 0.036f, 0.010f }, { 0.044f, 0.004f }, { 0.045f, 0.0f } }, 28); std::vector<V3> r; for (int q = 0; q < 20; q++) { const float t = 2 * kPi * (float)q / 20; r.push_back(g.At(m + 0.020f * std::cos(t), y - 0.022f + 0.020f * std::sin(t), 0.017f)); } Rod(b, pTrim, r, 0.003f, 6, true); }
}

// ------------------------------------------------------------------- the New Year cinema
enum LunarPaint { nPaper = pFirst, nCream, nGold, nGlyphRed, nGlyphGold, nJade, nBlue, nPetal, nBark, nRedLacquer, nWhite, nTassel, nFur, nMoonLight, nFruit, nSilk };
inline Look LunarLook()
{
    std::vector<Paint> p((size_t)nSilk + 1); const V3 gold(.86f, .52f, .165f);
    p[pBlack] = Matt(V3(.006f, .006f, .006f), 0.4f); p[pCarpet] = Made(Fabric, V3(1, 1, 1), 0.06f, 0.45f, 0, 1.9f); p[pSeat] = Made(Fabric, V3(.072f, .0040f, .0085f), 0.34f, 0.95f); p[pNosing] = LightOf(V3(1.05f, .43f, .085f)); p[pStep] = LightOf(V3(1.0f, .42f, .085f));
    p[pCase] = Made(Grained, V3(.040f, .0110f, .0070f), 0.72f); p[pWall] = Made(Grained, V3(.034f, .0120f, .0080f), 0.66f); p[pCeiling] = Made(Grained, V3(.040f, .0115f, .0072f), 0.72f); p[pMetal] = MetalOf(gold, 0.72f); p[pDark] = MetalOf(V3(.10f, .07f, .045f), 0.5f);
    p[pWaxen] = Made(Waxen, V3(.40f, .02f, .015f)); p[pWaxen].emit = V3(1.2f, .16f, .04f); p[pFlame] = LightOf(V3(8, 3.4f, .8f), Flaming); p[pLampA] = LightOf(V3(2.3f, .115f, .038f), PaperLit, V3(.3f, .02f, .015f)); p[pLampB] = LightOf(V3(2.6f, 1.5f, .66f)); p[pLine] = LightOf(V3(3.0f, 1.20f, .22f)); p[pLine2] = LightOf(V3(2.6f, .15f, .040f));
    p[pCloth] = Made(Fabric, V3(.130f, .0070f, .0080f), 0.30f, 0.9f); p[pCloth2] = p[pCloth]; p[pStone] = Made(Carven, V3(.14f, .12f, .10f), 0.5f); p[pWood] = Made(Grained, V3(.046f, .0130f, .0080f), 0.76f); p[pTrim] = MetalOf(gold, 0.74f); p[pEmblem] = MetalOf(gold * 0.95f, 0.66f, Woven); p[pEmblem].c = V3(.34f, .175f, .040f);
    p[nPaper] = LightOf(V3(1.30f, .52f, .105f), Glowing, V3(.3f, .24f, .15f)); p[nCream] = LightOf(V3(2.1f, 1.20f, .42f), PaperLit, V3(.4f, .33f, .24f)); p[nGold] = MetalOf(V3(.92f, .56f, .175f), 0.70f); p[nGlyphRed] = Matt(V3(.26f, .010f, .008f), 0.3f); p[nGlyphGold] = LightOf(V3(1.5f, .80f, .20f), Glowing, V3(.4f, .24f, .06f)); p[nJade] = Matt(V3(.045f, .16f, .085f), 0.85f);
    p[nBlue] = Matt(V3(.022f, .050f, .175f), 0.90f); p[nPetal] = Matt(V3(.66f, .150f, .270f), 0.35f, 0.3f); p[nBark] = Made(Carven, V3(.075f, .042f, .028f), 0.3f); p[nRedLacquer] = Matt(V3(.175f, .0085f, .0075f), 0.84f); p[nWhite] = Matt(V3(.60f, .57f, .52f), 0.80f); p[nTassel] = Made(Fabric, V3(.240f, .0095f, .0085f), 0.3f, 0.6f); p[nFur] = Made(Fabric, V3(.66f, .58f, .46f), 0.2f, 0.7f); p[nMoonLight] = LightOf(V3(1.6f, .84f, .27f)); p[nSilk] = Made(Damasked, V3(.086f, .0052f, .0068f), 0.2f, 0.5f); p[nSilk].metal = V3(.150f, .034f, .012f); p[nFruit] = Matt(V3(.52f, .145f, .014f), 0.62f);
    Look l = Basic(p); l.is[Bark] = nBark; l.is[SakuraPetal] = nPetal;
    l.wall = V3(.050f, .014f, .008f); l.up = V3(.110f, .052f, .016f); l.down = V3(.030f, .004f, .003f); l.cove = V3(1.6f, .72f, .17f); l.left = V3(.11f, .030f, .010f); l.right = V3(.15f, .060f, .020f); l.ring = V3(1.3f, .74f, .30f);
    l.air = V3(.050f, .015f, .008f); l.toe = 0.016f; l.gain = 1.12f; l.line = V3(1.0f, .45f, .11f); l.edge = V3(.030f, .0125f, .0028f);
    return l;
}
inline Tray LunarTray(const Hall& h) { return { h.hw - 0.95f, h.zF + 0.95f, h.zB - 0.95f, 0.26f }; }
inline V3 LunarLamp(const Hall& h) { const Tray t = LunarTray(h); return V3(0, h.cornice - 0.10f, Mix(t.z0, t.z1, 0.50f)); }
inline std::vector<V3> LunarLanterns(const Hall& h)
{
    std::vector<V3> v; const float y = h.cornice - 0.62f, x = h.hw - 0.62f;
    for (int e = -1; e <= 1; e += 2) { v.push_back(V3((float)e * x, y - 0.05f, h.zF + 0.85f)); v.push_back(V3((float)e * x, y + 0.05f, h.zF + 2.05f * h.bay)); v.push_back(V3((float)e * (x - 0.1f), y + 0.08f, h.zB - 0.75f)); }
    return v;
}
inline Round LunarWindow(const Hall& h) { const float z = h.zF + 1.50f * h.bay, r = Min(0.92f, 0.5f * h.bay - 0.20f); const float lo = h.FloorAt(h.hw, z + r) + 0.92f; return { z, Max(lo + r, h.cornice - 0.36f - r), r }; }
inline void LunarLayout(Hall& h)
{
    SalonLayout(h, 0.26f); h.lamps.push_back({ LunarLamp(h), 1.0f });
    const std::vector<V3> l = LunarLanterns(h); for (const V3& p : l) h.lamps.push_back({ p, 0.34f });
}
inline std::vector<Run> LunarRuns(const Hall& h)
{
    const Tray t = LunarTray(h); std::vector<Run> r; r.push_back(LineOf(pLine, TrayPath(t, h.cornice, 0.055f), true, V3(0, -1, 0), 0.012f, 0.04f, 0.28f));
    for (int e = -1; e <= 1; e += 2) { const Frame f = SideWall(h, e); r.push_back(LineOf(pLine2, { f.At(h.zF + 0.10f, h.cornice - 0.13f, 0), f.At(h.zB - 0.06f, h.cornice - 0.13f, 0) }, false, f.n, 0.010f, 0.06f, 0.20f)); }
    return r;
}
// A dragon wound round a column of radius r from its foot up: scales, a crest, four legs, a head.
inline void CoiledDragon(Builder& b, const V3& foot, float r, float tall, float side)
{
    const float turns = 1.85f; Dab(b, nGold);
    auto mid = [&](float t) { const float a = side * (2 * kPi * turns * t + 0.6f), out = r + 0.066f + 0.014f * std::sin(9 * t * kPi); return foot + V3(out * std::cos(a), tall * (0.03f + 0.78f * t + 0.022f * std::sin(6 * kPi * t)), out * std::sin(a)); };
    auto thick = [](float t) { return 0.076f * std::pow(Smooth(-0.02f, 0.30f, t), 0.8f) * (1 - 0.22f * Smooth(0.75f, 1.0f, t)) + 0.004f; };
    const int n = 230, m = 18;
    b.Surface(n, m, [&](float u, float v)
    {
        const V3 c = mid(u), d = Norm(mid(u + 0.002f) - mid(u - 0.002f)), out = Norm(V3(c.x - foot.x, 0, c.z - foot.z)), up = Cross(d, out); const float a = 2 * kPi * v, row = u * 92, q = Frac(row), sc = 0.10f * std::pow(1 - q, 0.7f) * (0.6f + 0.4f * std::cos(8 * a + kPi * (float)((int)row & 1)));
        const float rr = thick(u) * (1 + sc); return c + out * (rr * std::cos(a)) + up * (rr * std::sin(a));
    }, [&](float u, float v) { return P2{ u * 4, v * 0.3f }; }, [&](const V3& p) { return V3(p.x - foot.x, 0, p.z - foot.z); });
    for (int k = 3; k < 74; k++) { const float t = (float)k / 76; const V3 c = mid(t), d = Norm(mid(t + 0.003f) - mid(t - 0.003f)), out = Norm(V3(c.x - foot.x, 0, c.z - foot.z)), up = Norm(Cross(d, out)); const V3 crest = Norm(out + up * (up.y > 0 ? 0.55f : -0.55f)); const float l = thick(t); Spike(b, c + crest * (0.92f * l), c + crest * (1.75f * l) - d * (0.5f * l), 0.32f * l, 0.03f * l, 5); }
    for (int k = 0; k < 4; k++)
    {
        const float t = 0.30f + 0.17f * (float)k; const V3 c = mid(t), d = Norm(mid(t + 0.003f) - mid(t - 0.003f)), out = Norm(V3(c.x - foot.x, 0, c.z - foot.z)); const float s = k % 2 ? 1.0f : -1.0f; const V3 kn = c + out * 0.045f + V3(0, 0.080f * s, 0) + d * 0.03f, pw = kn + d * 0.085f + V3(0, 0.030f * s, 0) - out * 0.02f;
        Spike(b, c, kn, 0.036f, 0.024f, 10); Spike(b, kn, pw, 0.024f, 0.015f, 10); for (int q = -1; q <= 2; q++) { const V3 w = Norm(d * 0.8f + V3(0, 0.55f * (float)q, 0) + out * 0.15f); Spike(b, pw, pw + w * 0.040f, 0.011f, 0.007f, 6); Spike(b, pw + w * 0.040f, pw + w * 0.064f - out * 0.012f, 0.007f, 0.001f, 6); }
        for (int q = 0; q < 3; q++) Spike(b, kn, kn - d * (0.05f + 0.015f * (float)q) + V3(0, s * (0.03f * (float)q), 0) + out * 0.01f, 0.010f, 0.001f, 5);
    }
    // The head, out from the column towards the room.
    static const Blob head = Net(V3(-0.24f, -0.24f, -0.30f), V3(0.24f, 0.30f, 0.42f), 0.0088f, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z); float d = Join(Egg(p, V3(0, 0.035f, 0), V3(0.088f, 0.075f, 0.105f)), Limb(p, V3(0, 0.020f, 0.08f), V3(0, 0.0f, 0.27f), 0.062f, 0.046f), 0.03f);
        d = Join(d, Egg(p, V3(0.030f, 0.030f, 0.300f), V3(0.028f, 0.026f, 0.026f)), 0.015f); d = Join(d, Egg(p, V3(0.060f, 0.080f, 0.085f), V3(0.034f, 0.032f, 0.042f)), 0.010f); d = Join(d, Egg(p, V3(0.074f, 0.082f, 0.105f), V3(0.018f, 0.018f, 0.018f)), 0.002f);
        d = Join(d, Limb(p, V3(0.062f, -0.055f, 0.01f), V3(0.022f, -0.105f, 0.215f), 0.034f, 0.024f), 0.02f); d = Join(d, Limb(p, V3(0, -0.075f, 0.05f), V3(0, -0.105f, 0.205f), 0.040f, 0.022f), 0.02f); d = Join(d, Limb(p, V3(0, -0.055f, 0.08f), V3(0, -0.065f, 0.245f), 0.022f, 0.012f), 0.006f);
        for (int k = 0; k < 5; k++) { const float z = 0.13f + 0.034f * (float)k; d = Min(d, Limb(p, V3(0.038f, -0.030f, z), V3(0.036f, k == 4 ? -0.085f : -0.055f, z + 0.004f), 0.0095f, 0.002f)); d = Min(d, Limb(p, V3(0.030f, -0.085f, z - 0.01f), V3(0.031f, -0.058f, z - 0.008f), 0.0080f, 0.002f)); }
        d = Join(d, Join(Limb(p, V3(0.050f, 0.095f, -0.02f), V3(0.085f, 0.190f, -0.13f), 0.018f, 0.013f), Min(Limb(p, V3(0.085f, 0.190f, -0.13f), V3(0.075f, 0.270f, -0.19f), 0.013f, 0.003f), Limb(p, V3(0.078f, 0.165f, -0.10f), V3(0.135f, 0.215f, -0.10f), 0.012f, 0.003f)), 0.008f), 0.01f);
        for (int k = 0; k < 7; k++) { const float t = (float)k / 6; d = Join(d, Limb(p, V3(0.085f, 0.070f - 0.140f * t, -0.03f), V3(0.170f - 0.03f * t, 0.115f - 0.26f * t, -0.17f - 0.04f * std::sin(5 * t)), 0.024f, 0.003f), 0.012f); }
        d = Join(d, Limb(p, V3(0.055f, 0.0f, 0.275f), V3(0.150f, 0.045f, 0.33f), 0.0095f, 0.0055f), 0.006f); d = Join(d, Limb(p, V3(0.150f, 0.045f, 0.33f), V3(0.200f, -0.045f, 0.26f), 0.0055f, 0.0020f), 0.004f);
        for (int k = 0; k < 3; k++) d = Join(d, Limb(p, V3(0.012f * (float)k, -0.120f, 0.16f), V3(0.020f * (float)k, -0.205f, 0.20f), 0.014f, 0.002f), 0.01f);
        return d;
    });
    const V3 e = mid(1.0f), h0 = e + V3(-side * 0.12f, 0.085f, 0.10f); Spike(b, e, h0, 0.062f, 0.070f, 16, 3); Set(b, nGold, head, Facing(h0, Norm(V3(-side * 0.80f, -0.10f, 0.85f)), 1.62f));
}
// The lion's head of the dance: a wide open mouth, a mirror on the brow, great eyes, white fur.
inline void LionHead(Builder& b, const Placed& at)
{
    auto side = [](const V3& q) { return V3(std::fabs(q.x), q.y, q.z); };
    auto lion = [side](const V3& q)
    {
        const V3 p = side(q); float d = Egg(p, V3(0, 0.10f, -0.02f), V3(0.36f, 0.30f, 0.30f)); d = Join(d, Limb(p, V3(0, 0.02f, 0.26f), V3(0.17f, 0.01f, 0.22f), 0.085f, 0.075f), 0.05f); d = Join(d, Egg(p, V3(0.050f, 0.085f, 0.345f), V3(0.052f, 0.042f, 0.040f)), 0.015f); d = Join(d, Egg(p, V3(0.150f, 0.215f, 0.200f), V3(0.105f, 0.100f, 0.090f)), 0.03f);
        return Carve(d, Egg(p, V3(0, -0.13f, 0.30f), V3(0.225f, 0.130f, 0.30f)), 0.02f);
    };
    static const Blob shell = Net(V3(-0.45f, -0.30f, -0.40f), V3(0.45f, 0.46f, 0.45f), 0.0135f, lion);
    static const Blob jaw = Net(V3(-0.36f, -0.42f, -0.20f), V3(0.36f, -0.10f, 0.42f), 0.012f, [side](const V3& q) { const V3 p = side(q); return Carve(Egg(p, V3(0, -0.26f, 0.09f), V3(0.265f, 0.095f, 0.275f)), Egg(p, V3(0, -0.170f, 0.11f), V3(0.215f, 0.105f, 0.225f)), 0.012f); });
    static const Blob tongue = Net(V3(-0.16f, -0.36f, -0.1f), V3(0.16f, -0.10f, 0.44f), 0.010f, [side](const V3& q) { const V3 p = side(q); return Join(Egg(p, V3(0.030f, -0.215f, 0.17f), V3(0.075f, 0.026f, 0.200f)), Egg(p, V3(0.020f, -0.225f, 0.33f), V3(0.060f, 0.030f, 0.060f)), 0.03f); });
    static const Blob horn = Net(V3(-0.1f, -0.05f, -0.2f), V3(0.1f, 0.25f, 0.2f), 0.010f, [](const V3& p) { return Join(Limb(p, V3(0, 0, 0), V3(0, 0.11f, -0.02f), 0.050f, 0.032f), Limb(p, V3(0, 0.11f, -0.02f), V3(0, 0.17f, 0.04f), 0.032f, 0.010f), 0.02f) + 0.003f * std::sin(p.y * 170); });
    // Fur in locks: along the brows, down the cheeks, under the jaw, round the ears.
    static const Blob fur = Net(V3(-0.60f, -0.50f, -0.36f), V3(0.60f, 0.62f, 0.50f), 0.0125f, [side](const V3& q)
    {
        const V3 p = side(q); float d = Join(Limb(p, V3(0.030f, 0.335f, 0.245f), V3(0.180f, 0.365f, 0.215f), 0.044f, 0.056f), Limb(p, V3(0.180f, 0.365f, 0.215f), V3(0.330f, 0.270f, 0.120f), 0.056f, 0.044f), 0.03f);
        d = Min(d, Join(Limb(p, V3(0.330f, 0.200f, 0.04f), V3(0.390f, 0.000f, 0.06f), 0.060f, 0.078f), Limb(p, V3(0.390f, 0.000f, 0.06f), V3(0.300f, -0.240f, 0.12f), 0.078f, 0.064f), 0.04f)); d = Min(d, Limb(p, V3(0.300f, -0.250f, 0.12f), V3(0.0f, -0.315f, 0.335f), 0.055f, 0.050f)); d = Min(d, Limb(p, V3(0.0f, -0.055f, 0.335f), V3(0.235f, -0.065f, 0.235f), 0.026f, 0.030f)); d = Min(d, Limb(p, V3(0.340f, 0.330f, -0.06f), V3(0.455f, 0.470f, -0.08f), 0.060f, 0.034f)); d = Min(d, Limb(p, V3(0, 0.40f, -0.05f), V3(0.10f, 0.36f, -0.20f), 0.055f, 0.07f));
        const float lock = Fbm3(V3(q.x * 26, q.y * 13 + 4 * q.x, q.z * 26), 4, 8011) - 0.5f; return d + 0.060f * lock;
    });
    Set(b, nTassel, shell, at); Set(b, nTassel, jaw, at); Set(b, nPetal, tongue, at); Set(b, nGold, horn, Placed{ at.P(V3(0, 0.375f, 0.10f)), at.x, at.y, at.z }); Set(b, nFur, fur, at);
    const float k = Len(at.x); const V3 f = at.N(V3(0, 0, 1)); const Laid on = Cling(lion, at, 0, 0, 1, 0.6f);
    // Teeth, and the dark of the throat.
    Dab(b, nWhite); for (int q = -5; q <= 5; q++) { const float t = 0.19f * (float)q, z = 0.335f * std::cos(1.05f * t); Block(b, at.P(V3(0.215f * std::sin(1.25f * t), -0.082f, z - 0.02f)), V3(0.0135f, 0.022f, 0.0135f) * k, 0.005f, 3); }
    for (int e = -1; e <= 1; e += 2)
    {
        const float s = (float)e; const V3 c = at.P(V3(s * 0.158f, 0.222f, 0.285f)), n = at.N(V3(s * 0.30f, 0.06f, 1)); auto disc = [&](int paint, float r, float d, float up) { Dab(b, paint); LatheOn(b, c + n * (d * k), n, { { 0.0f, up * k }, { 0.45f * r * k, 0.88f * up * k }, { 0.78f * r * k, 0.55f * up * k }, { r * k, 0.0f } }, 32); };
        disc(nGold, 0.092f, -0.010f, 0.022f); disc(nWhite, 0.078f, 0.004f, 0.034f); disc(nJade, 0.052f, 0.022f, 0.022f); disc(pBlack, 0.034f, 0.032f, 0.017f); disc(nWhite, 0.009f, 0.044f, 0.008f);
        for (int q = 0; q < 9; q++) { const float a = 0.35f + 0.30f * (float)q; Dab(b, pBlack); const V3 u = at.N(V3(s * std::cos(a), std::sin(a), 0)); Spike(b, c + u * (0.080f * k), c + u * (0.118f * k) + n * (0.045f * k), 0.0050f * k, 0.0012f * k, 5); }
        for (int q = 0; q < 2; q++) { std::vector<P2> p; const float r = 0.030f + 0.016f * (float)q; for (int j = 0; j <= 24; j++) { const float a = 5.2f * (float)j / 24; p.push_back({ s * (0.262f - 0.055f * (float)q + r * std::cos(a) * (1 - 0.13f * a)), 0.055f - 0.022f * (float)q + r * std::sin(a) * (1 - 0.13f * a) }); } Drawn(b, q ? nJade : nGold, on, f, p, [](float) { return 0.0075f; }, 0.010f); }
    }
    Dab(b, pTrim); LatheOn(b, at.P(V3(0, 0.300f, 0.262f)), at.N(V3(0, 0.45f, 0.9f)), { { 0.0f, 0.02f * k }, { 0.042f * k, 0.018f * k }, { 0.052f * k, 0.028f * k }, { 0.060f * k, 0.0f } }, 28);
    // The beard: red threads from the lower lip.
    Dab(b, nTassel); for (int q = 0; q < 64; q++) { const float x = 0.16f * (2 * Hash01(q, 8013) - 1), z = 0.355f - 0.9f * x * x + 0.012f * Hash01(q, 8015); Spike(b, at.P(V3(x, -0.300f, z)), at.P(V3(1.12f * x, -0.300f - 0.21f * (0.8f + 0.3f * Hash01(q, 8017)), z + 0.045f)), 0.0052f * k, 0.0034f * k, 4); }
}
inline void GoldIngot(Builder& b, const V3& c, float k, float turn)
{
    const float cs = std::cos(turn), sn = std::sin(turn); auto put = [&](const V3& p) { return c + V3(p.x * cs + p.z * sn, p.y, -p.x * sn + p.z * cs) * k; };
    Dab(b, nGold); b.Surface(40, 14, [&](float u, float v) { const float a = 2 * kPi * u, r = v < 0.62f ? 0.30f + 0.70f * std::pow(v / 0.62f, 0.8f) : 1 - 0.40f * (v - 0.62f) / 0.38f, up = v < 0.62f ? std::pow(v / 0.62f, 1.4f) : 1 - 0.30f * (v - 0.62f) / 0.38f, x = std::cos(a); return put(V3(r * x, up * (0.34f + 0.42f * x * x), 0.50f * r * std::sin(a))); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { const V3 q = p - c; return V3(q.x, 0.4f * k, q.z); });
    b.Surface(24, 8, [&](float u, float v) { const float a = 2 * kPi * u, q = 0.5f * kPi * v; return put(V3(0.52f * std::sin(q) * std::cos(a), 0.20f + 0.40f * std::cos(q), 0.27f * std::sin(q) * std::sin(a))); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 1, 0); });
}
inline void PorcelainVase(Builder& b, const V3& at, float k)
{
    const std::vector<P2> p{ { 0.050f, 0.56f }, { 0.066f, 0.55f }, { 0.060f, 0.535f }, { 0.040f, 0.50f }, { 0.036f, 0.44f }, { 0.052f, 0.39f }, { 0.100f, 0.33f }, { 0.118f, 0.26f }, { 0.108f, 0.18f }, { 0.076f, 0.09f }, { 0.062f, 0.035f }, { 0.072f, 0.008f }, { 0.070f, 0.0f } }; std::vector<P2> q; for (const P2& e : p) q.push_back({ e.a * k, e.b * k }); Dab(b, nWhite); b.Lathe(at, q, 48);
    auto R = [&](float y) { for (size_t j = 0; j + 1 < p.size(); j++) if (y <= p[j].b && y >= p[j + 1].b) return Mix(p[j].a, p[j + 1].a, (p[j].b - y) / Max(p[j].b - p[j + 1].b, 1e-4f)); return 0.05f; };
    for (float y : { 0.525f, 0.40f, 0.105f, 0.03f }) { std::vector<V3> r; for (int s = 0; s < 40; s++) { const float a = 2 * kPi * (float)s / 40; r.push_back(at + V3(std::cos(a) * R(y), y, std::sin(a) * R(y)) * k); } Rod(b, nBlue, r, 0.0036f * k, 6, true); }
    for (int s = 0; s < 5; s++) { const float a0 = 2 * kPi * (float)s / 5; const V3 face(std::cos(a0), 0, std::sin(a0)); const Laid on = [&](float x, float y, float d) { const float yy = 0.245f + y, r = R(yy) + 0.0006f + d, a = a0 - x / 0.11f; return at + V3(r * std::cos(a), yy, r * std::sin(a)) * k; };
        for (int t = 0; t < 5; t++) { const float a = 2 * kPi * (float)t / 5; std::vector<P2> o; for (int j = 0; j < 12; j++) { const float w = 2 * kPi * (float)j / 12; const float lx = 0.021f + 0.015f * std::cos(w), ly = 0.0095f * std::sin(w); o.push_back({ lx * std::cos(a) - ly * std::sin(a), lx * std::sin(a) + ly * std::cos(a) }); } Badge(b, nBlue, on, face, o, { 0.021f * std::cos(a), 0.021f * std::sin(a) }, 0.0006f, 1, 0.1f); }
        std::vector<P2> v; for (int j = 0; j <= 16; j++) { const float t = (float)j / 16; v.push_back({ -0.075f + 0.15f * t, 0.052f * std::sin(6.28f * t) + 0.01f }); } Drawn(b, nBlue, on, face, v, [](float) { return 0.0026f; }, 0.0005f); }
}
inline void ChineseKnot(Builder& b, const Frame& f, float s, float y, float k, float d = 0.03f)
{
    // A lattice of cord on its corner, with loops, and a tassel under it.
    const int n = 4; const float q = 0.30f * k; auto at = [&](float x, float yy, float z) { return f.At(s + (x - yy) * 0.7071f, y + (x + yy) * 0.7071f, d + z); };
    for (int i = 0; i <= n; i++) for (int w = 0; w < 2; w++) { const float c = Mix(-q, q, (float)i / n); std::vector<V3> p; for (int j = 0; j <= 24; j++) { const float t = Mix(-q, q, (float)j / 24), z = 0.007f * k * std::cos(kPi * ((t + q) / (2 * q) * n + (float)i + (float)w)); p.push_back(w ? at(t, c, z) : at(c, t, z)); } Rod(b, nTassel, p, 0.021f * k, 7); }
    for (int e = 0; e < 4; e++) for (int j = 0; j < 2; j++) { const float a = 0.5f * kPi * (float)e, m = ((float)j - 0.5f) * q; std::vector<V3> p; for (int t = 0; t < 20; t++) { const float w = 2 * kPi * (float)t / 20, x = q + 0.075f * k + 0.075f * k * std::cos(w), yy = m + 0.045f * k * std::sin(w); p.push_back(at(x * std::cos(a) - yy * std::sin(a), x * std::sin(a) + yy * std::cos(a), 0)); } Rod(b, nTassel, p, 0.017f * k, 6, true); }
    Rod(b, nTassel, { at(q, q, 0), f.At(s, y + 0.75f * k, d) }, 0.012f * k, 6); Dab(b, nJade); LatheOn(b, f.At(s, y - 0.56f * k, d), f.n, { { 0.022f * k, 0.012f * k }, { 0.060f * k, 0.012f * k }, { 0.068f * k, 0.0f } }, 24); Rod(b, nTassel, { at(-q, -q, 0), f.At(s, y - 0.66f * k, d) }, 0.012f * k, 6);
    Dab(b, nTassel); for (int j = 0; j < 14; j++) Spike(b, f.At(s + 0.0030f * k * (float)(j - 7), y - 0.63f * k, d), f.At(s + 0.0070f * k * (float)(j - 7), y - (1.12f + 0.04f * Hash01(j, 8021)) * k, d), 0.0060f * k, 0.0050f * k, 4); Dab(b, pTrim); b.Lathe(f.At(s, y - 0.66f * k, d), { { 0.012f * k, 0.03f * k }, { 0.030f * k, 0.0f }, { 0.012f * k, -0.03f * k } }, 14);
}
// A gold dragon in thread: its body one winding stroke with scales, a pearl, clouds.
inline void SewnDragon(Builder& b, int paint, const Laid& at, const V3& n, float thick)
{
    std::vector<P2> body; for (int k = 0; k <= 40; k++) { static const std::vector<V3> way = Through({ V3(-1.02f, -0.50f, 0), V3(-0.86f, -0.76f, 0), V3(-0.40f, -0.80f, 0), V3(0.10f, -0.66f, 0), V3(0.34f, -0.36f, 0), V3(0.18f, -0.06f, 0), V3(-0.18f, 0.10f, 0), V3(-0.34f, 0.38f, 0), V3(-0.12f, 0.68f, 0), V3(0.26f, 0.72f, 0) }, 0.02f); const V3 p = way[(size_t)((float)(way.size() - 1) * (float)k / 40)]; body.push_back({ p.x, p.y }); }
    Drawn(b, paint, at, n, body, [](float u) { return 0.016f + 0.082f * std::pow(Smooth(0.0f, 0.55f, u), 0.9f) * (1 - 0.25f * Smooth(0.8f, 1.0f, u)); }, thick, 0.05f);
    for (int k = 4; k < 39; k++) { const P2 p = body[(size_t)k], q = body[(size_t)k + 1]; const float dx = q.a - p.a, dy = q.b - p.b, l = std::hypot(dx, dy) + 1e-5f, w = 0.016f + 0.082f * Smooth(0.0f, 0.55f, (float)k / 40), ox = dy / l, oy = -dx / l; Badge(b, paint, at, n, { { p.a + ox * w * 0.8f, p.b + oy * w * 0.8f }, { p.a + ox * (w + 0.075f) - dx * 0.4f, p.b + oy * (w + 0.075f) - dy * 0.4f }, { q.a + ox * w * 0.8f, q.b + oy * w * 0.8f } }, { 0.5f * (p.a + q.a) + ox * w, 0.5f * (p.b + q.b) + oy * w }, thick * 0.7f, 1, 0.3f); }
    // The head in the middle: brow, jaws, horns, a mane.
    const P2 c = body.back(); auto mark = [&](std::vector<P2> o, float t) { P2 m{ 0, 0 }; for (P2& q : o) { q.a += c.a; q.b += c.b; m.a += q.a / (float)o.size(); m.b += q.b / (float)o.size(); } Badge(b, paint, at, n, o, m, t, 2, 0.3f); };
    mark({ { -0.13f, -0.08f }, { 0.02f, -0.10f }, { 0.20f, -0.03f }, { 0.27f, 0.02f }, { 0.25f, 0.075f }, { 0.12f, 0.085f }, { 0.04f, 0.13f }, { -0.09f, 0.11f }, { -0.15f, 0.02f } }, thick * 1.5f); mark({ { -0.05f, -0.10f }, { 0.08f, -0.155f }, { 0.20f, -0.125f }, { 0.16f, -0.085f }, { 0.02f, -0.075f } }, thick * 1.2f);
    for (int k = 0; k < 6; k++) { const float a = 1.75f + 0.36f * (float)k, l = 0.20f + 0.05f * (float)(k % 2); Drawn(b, paint, at, n, { { c.a - 0.06f, c.b + 0.03f }, { c.a - 0.06f + 0.6f * l * std::cos(a), c.b + 0.03f + 0.6f * l * std::sin(a) }, { c.a - 0.06f + l * std::cos(a + 0.25f), c.b + 0.03f + l * std::sin(a + 0.25f) } }, [](float u) { return 0.026f * (1.1f - u); }, thick); }
    Drawn(b, paint, at, n, { { c.a + 0.22f, c.b + 0.05f }, { c.a + 0.36f, c.b + 0.13f }, { c.a + 0.40f, c.b + 0.26f } }, [](float) { return 0.011f; }, thick);
    // Legs with claws, and clouds.
    for (int k = 0; k < 4; k++) { const P2 p = body[(size_t)(11 + 7 * k)]; const float a = k == 0 ? -0.9f : k == 1 ? 0.25f : k == 2 ? 3.5f : 2.9f; const P2 w{ p.a + 0.25f * std::cos(a), p.b + 0.25f * std::sin(a) }; Drawn(b, paint, at, n, { p, w }, [](float u) { return 0.040f - 0.018f * u; }, thick); for (int q = -1; q <= 1; q++) { const float e = a + 0.6f * (float)q; Drawn(b, paint, at, n, { w, { w.a + 0.085f * std::cos(e), w.b + 0.085f * std::sin(e) } }, [](float u) { return 0.017f * (1.1f - u); }, thick); } }
    for (const P2& q : { P2{ -1.18f, -0.86f }, P2{ 0.86f, -0.72f }, P2{ -0.98f, 0.40f } }) for (int e = 0; e < 2; e++) { std::vector<P2> o; for (int k = 0; k <= 18; k++) { const float t = 5.0f * (float)k / 18, r = 0.115f * (1 - 0.15f * t); o.push_back({ q.a + (e ? 0.16f : 0.0f) + r * std::cos(e ? kPi - t : t), q.b + (e ? 0.02f : 0.0f) + r * std::sin(e ? kPi - t : t) }); } Drawn(b, paint, at, n, o, [](float) { return 0.017f; }, thick * 0.8f); }
}
inline void BuildLunar(Builder& b, const Hall& h)
{
    SalonShell(b, h, pCeiling); BuildFloor(b, h);
    const Tray t = LunarTray(h); const float C = h.cornice; const V3 mid(0, 0, 0.5f * (t.z0 + t.z1));
    for (const Run& r : LunarRuns(h)) Strip(b, r);
    // A border of gold fretwork lit from behind, round a field of red lacquer in coffers.
    {
        const float y = C + t.deep - 0.006f, W = 0.46f; LevelPane(b, nPaper, -t.x + 0.02f, t.x - 0.02f, t.z0 + 0.02f, t.z1 - 0.02f, y, 0.16f); LevelPane(b, nRedLacquer, -t.x + W, t.x - W, t.z0 + W, t.z1 - W, y - 0.012f, 0.16f);
        auto strip = [&](const V3& o, const V3& s, float len, const V3& w) { const int n = std::max(3, (int)std::lround(len / 0.46f)); for (int k = 0; k < n; k++) Fret(b, pTrim, [&](float u, float v) { return o + s * (len * ((float)k + u) / n) + w * (0.03f + (W - 0.06f) * v) + V3(0, -0.012f, 0); }, V3(0, -1, 0), 0.015f); };
        strip(V3(-t.x, y, t.z0), V3(0, 0, 1), t.z1 - t.z0, V3(1, 0, 0)); strip(V3(t.x, y, t.z0), V3(0, 0, 1), t.z1 - t.z0, V3(-1, 0, 0)); strip(V3(-t.x + W, y, t.z0), V3(1, 0, 0), 2 * (t.x - W), V3(0, 0, 1)); strip(V3(-t.x + W, y, t.z1), V3(1, 0, 0), 2 * (t.x - W), V3(0, 0, -1));
        const std::vector<V3> in = TrayPath(Tray{ t.x - W, t.z0 + W, t.z1 - W, 0 }, y - 0.026f, 0); for (size_t k = 0; k < 4; k++) Bar(b, pTrim, in[k], in[(k + 1) % 4], 0.045f, 0.045f);
        for (int k = 1; k < 5; k++) { const float z = Mix(t.z0 + W, t.z1 - W, (float)k / 5); Bar(b, pWood, V3(-t.x + W, y - 0.045f, z), V3(t.x - W, y - 0.045f, z), 0.075f, 0.070f); } for (int k = 1; k < 4; k++) { const float x = Mix(-t.x + W, t.x - W, (float)k / 4); Bar(b, pWood, V3(x, y - 0.042f, t.z0 + W), V3(x, y - 0.042f, t.z1 - W), 0.075f, 0.070f); }
    }
    // The round lattice in the middle, lower, and the great lantern under it.
    const float R = Min(1.22f, 0.40f * t.x + 0.10f), yr = C + 0.06f; Dab(b, nPaper); b.Surface(72, 6, [&](float u, float v) { const float a = 2 * kPi * u; return V3(R * v * std::cos(a), yr + 0.03f, mid.z + R * v * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, -1, 0); });
    Dab(b, pTrim); b.Lathe(V3(0, yr, mid.z), { { R + 0.10f, 0.13f }, { R + 0.10f, 0.0f }, { R + 0.085f, -0.03f }, { R + 0.02f, -0.03f }, { R, -0.01f }, { R, 0.035f } }, 96);
    for (float q : { 0.36f, 0.68f }) { std::vector<V3> c; for (int k = 0; k < 72; k++) { const float a = 2 * kPi * (float)k / 72; c.push_back(V3(q * R * std::cos(a), yr + 0.012f, mid.z + q * R * std::sin(a))); } Rod(b, pTrim, c, 0.013f, 8, true); }
    for (int k = 0; k < 16; k++) { const float a = 2 * kPi * (float)k / 16, e = a + kPi / 16; auto at = [&](float r, float w) { return V3(r * R * std::cos(w), yr + 0.012f, mid.z + r * R * std::sin(w)); }; Bar(b, pTrim, at(0.36f, a), at(0.99f, a), 0.020f, 0.020f); Bar(b, pTrim, at(0.68f, a), at(0.84f, e), 0.013f, 0.014f); Bar(b, pTrim, at(0.68f, a + kPi / 8), at(0.84f, e), 0.013f, 0.014f); Bar(b, pTrim, at(0.84f, e), at(0.99f, e), 0.013f, 0.014f); if (k % 2) Bar(b, pTrim, at(0.36f, a), at(0.52f, a + kPi / 8), 0.013f, 0.014f), Bar(b, pTrim, at(0.36f, a + kPi / 4), at(0.52f, a + kPi / 8), 0.013f, 0.014f); }
    SilkLantern(b, LunarLamp(h) + V3(0, -0.10f, 0), 0.36f, 0.27f, 0.42f, nCream, pTrim, nTassel, yr, 0, nGlyphRed, 4);
    for (const V3& p : LunarLanterns(h)) SilkLantern(b, p, 0.200f, 0.165f, 0.58f, pLampA, pTrim, nTassel, C, 0, nGlyphGold, 3);
    // Walls: red damask between lacquered posts, a dado of lattices, gold rails.
    const Round w = LunarWindow(h);
    for (int side = -1; side <= 1; side += 2)
    {
        const Frame f = SideWall(h, side); const float sd = (float)side;
        Boxed(b, pWood, f, h.zF, h.zB, C - 0.10f, C, 0, 0.060f); Boxed(b, pTrim, f, h.zF, h.zB, C - 0.112f, C - 0.096f, 0, 0.066f);
        for (int k = 1; k <= h.bays; k++)
        {
            const float z = Min(h.zF + (float)k * h.bay, h.zB - 0.14f), y0 = h.FloorAt(sd * h.hw, z - 0.14f); const V3 c(sd * (h.hw - 0.02f), y0, z);
            Dab(b, pWood); Spike(b, c, V3(c.x, C - 0.10f, z), 0.115f, 0.110f, 28, 12); Dab(b, pTrim); for (float y : { 0.0f, C - 0.10f - y0 - 0.16f }) b.Lathe(c + V3(0, y, 0), { { 0.118f, 0.16f }, { 0.130f, 0.15f }, { 0.132f, 0.03f }, { 0.150f, 0.02f }, { 0.150f, 0.0f } }, 28);
        }
        for (int k = 0; k < h.bays; k++)
        {
            const float a = h.zF + (float)k * h.bay + 0.15f, e = h.zF + (float)(k + 1) * h.bay - 0.15f, y0 = h.FloorAt(sd * h.hw, e + 0.1f) + 0.06f, y1 = y0 + 0.60f;
            Boxed(b, pWood, f, a, e, y1, y1 + 0.055f, 0, 0.055f); Boxed(b, pTrim, f, a, e, y1 + 0.055f, y1 + 0.066f, 0, 0.050f);
            const int n = 3; for (int q = 0; q < n; q++) { const float s0 = Mix(a, e, (float)q / n) + 0.02f, s1 = Mix(a, e, (float)(q + 1) / n) - 0.02f, m = 0.5f * (s0 + s1), ym = 0.5f * (y0 + y1), sx = 0.5f * (s1 - s0), sy = 0.5f * (y1 - y0) - 0.01f; Flat(b, pWood, f, s0, s1, y0, y1, 0.008f, 0.16f); Moulded(b, pWood, f, s0, s1, y0, y1 - 0.004f, 0.034f, 0.030f); auto bar = [&](float x0, float yy0, float x1, float yy1) { Bar(b, pTrim, f.At(m + sx * x0, ym + sy * yy0, 0.016f), f.At(m + sx * x1, ym + sy * yy1, 0.016f), 0.010f, 0.012f, f.n); }; for (float c : { -0.45f, 0.45f }) { bar(c, -0.88f, c, 0.88f); bar(-0.88f, c, 0.88f, c); } bar(0, 0.45f, 0.45f, 0); bar(0.45f, 0, 0, -0.45f); bar(0, -0.45f, -0.45f, 0); bar(-0.45f, 0, 0, 0.45f); }
            const bool window = side > 0 && w.z > a && w.z < e; if (window) continue;
            const float p0 = y1 + 0.14f, p1 = C - 0.56f, q1 = C - 0.20f, m = 0.5f * (a + e), half = 0.30f * (e - a); Flat(b, nPaper, f, m - half, m + half, p1 + 0.10f, q1, 0.010f, 0.18f); Moulded(b, pTrim, f, m - half, m + half, p1 + 0.10f, q1, 0.022f, 0.030f); const int fn = std::max(2, (int)std::lround(2 * half / (q1 - p1 - 0.10f))); for (int q = 0; q < fn; q++) Fret(b, pTrim, [&](float u, float v) { return f.At(m - half + 2 * half * ((float)q + u) / fn, Mix(p1 + 0.10f, q1, v), 0.024f); }, f.n, 0.0125f);
            Moulded(b, pTrim, f, a + 0.05f, e - 0.05f, p0, p1, 0.018f, 0.018f); if (side < 0 && k == 1) continue; Flat(b, nSilk, f, a + 0.16f, e - 0.16f, p0 + 0.11f, p1 - 0.11f, 0.010f, 0.18f); Moulded(b, pTrim, f, a + 0.16f, e - 0.16f, p0 + 0.11f, p1 - 0.11f, 0.010f, 0.014f);
        }
    }
    // Right: the round window with its lattice, a pagoda in dusk behind; a table of gifts below it.
    const Frame Rw = RightWall(h);
    {
        MoonDoor(b, Rw, w, pWood, pTrim); auto bar = [&](float x0, float y0, float x1, float y1) { Bar(b, pWood, Rw.At(w.z + w.r * x0, w.y + w.r * y0, 0.055f), Rw.At(w.z + w.r * x1, w.y + w.r * y1, 0.055f), 0.020f, 0.022f, Rw.n); }; auto chord = [](float q) { return std::sqrt(Max(1 - q * q, 0.0f)); };
        for (float q : { -0.74f, 0.74f }) { bar(q, -chord(q), q, chord(q)); bar(-chord(q), q, chord(q), q); } for (int a = -1; a <= 1; a += 2) for (int c = -1; c <= 1; c += 2) { const float p = (float)a, q = (float)c; bar(p * 0.74f, q * 0.34f, p * chord(0.34f), q * 0.34f); bar(q * 0.34f, p * 0.74f, q * 0.34f, p * chord(0.34f)); bar(p * 0.54f, q * 0.74f, p * 0.74f, q * 0.54f); }
        const float y0 = h.FloorAt(h.hw - 0.3f, w.z + w.r), y1 = Min(w.y - w.r - 0.16f, y0 + 0.80f), s0 = w.z - 0.85f, s1 = w.z + 0.85f; LacquerTable(b, Rw, s0, s1, y0, y1, 0.36f);
        PorcelainVase(b, Rw.At(s0 + 0.18f, y1, 0.18f), 0.80f); const V3 v = Rw.At(s0 + 0.18f, y1 + 0.43f, 0.18f); for (int k = 0; k < 4; k++) { const float a = -0.9f + 0.62f * (float)k; CherryBranch(b, { v, v + V3(-0.03f - 0.03f * (float)(k % 2), 0.24f, 0.10f * a), v + V3(-0.08f, 0.45f + 0.05f * (float)k, 0.30f * a), v + V3(-0.12f + 0.05f * (float)k, 0.62f + 0.08f * (float)(k % 2), 0.46f * a) }, 0.0085f, 0.003f, Norm(V3(-1, 0.2f, 0)), 8031 + k, 0.060f, 0.022f); }
        for (int k = 0; k < 6; k++) GoldIngot(b, Rw.At(w.z + 0.05f + 0.105f * (float)(k < 3 ? k : k < 5 ? k - 3 : 1) + (k >= 3 && k < 5 ? 0.05f : 0.0f), y1 + (k < 3 ? 0.0f : k < 5 ? 0.036f : 0.072f), 0.18f), 0.055f, 1.57f + 0.2f * (float)(k % 2)); Dab(b, pTrim); b.Lathe(Rw.At(w.z + 0.60f, y1, 0.18f), { { 0.13f, 0.055f }, { 0.135f, 0.05f }, { 0.08f, 0.018f }, { 0.055f, 0.0f } }, 32); for (int k = 0; k < 8; k++) { const float a = 2 * kPi * (float)k / 5; const V3 c = Rw.At(w.z + 0.60f, y1 + (k < 5 ? 0.062f : 0.115f), 0.18f) + V3(std::cos(a), 0, std::sin(a)) * (k < 5 ? 0.062f : 0.030f); As(b, nFruit, [&]() { b.Cushion(V3(0.036f, 0.034f, 0.036f), 0.034f, 0, 4, [&](const V3& p) { return c + p; }); }); }
        for (float s : { s0 + 0.44f, w.z + 0.40f }) { const V3 c = Rw.At(s, y1, 0.20f); Dab(b, pTrim); b.Lathe(c, { { 0.010f, 0.09f }, { 0.030f, 0.10f }, { 0.028f, 0.085f }, { 0.010f, 0.06f }, { 0.012f, 0.02f }, { 0.040f, 0.0f } }, 18); WaxCandle(b, c + V3(0, 0.09f, 0), 0.016f, 0.15f); }
    }
    // Left: scrolls with the season's words, a knot, the lion on its stand.
    const Frame L{ V3(-h.hw, 0, 0), V3(0, 0, -1), V3(1, 0, 0) };
    {
        const float z = h.zF + 1.5f * h.bay, y0 = h.FloorAt(-h.hw, z + 0.5f * h.bay) + 0.86f, y1 = C - 0.24f, H = y1 - y0, W = Min(0.29f, H / 7.0f + 0.03f), s = -z; const Laid at = [&](float x, float y, float d) { return L.At(s + x, y0 + y, 0.026f + 0.008f * std::sin(3 * y + 6 * x) + d); };
        Dab(b, nRedLacquer); b.Surface(8, 24, [&](float u, float v) { return at((2 * u - 1) * W, v * H, 0); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return L.n; });
        for (float e : { -1.0f, 1.0f }) Rod(b, pTrim, { at(e * (W - 0.018f), 0.03f, 0.002f), at(e * (W - 0.018f), 0.5f * H, 0.002f), at(e * (W - 0.018f), H - 0.03f, 0.002f) }, 0.004f, 5); for (float y : { 0.0f, H }) { Rod(b, pWood, { at(-W - 0.05f, y, 0), at(W + 0.05f, y, 0) }, 0.019f, 14); for (float e : { -1.0f, 1.0f }) { Dab(b, pTrim); Spike(b, at(e * (W + 0.04f), y, 0), at(e * (W + 0.085f), y, 0), 0.024f, 0.018f, 14); } }
        const float q = Min(1.55f * W, 0.21f * H); const int word[4] = { 1, 2, 3, 4 }; for (int k = 0; k < 4; k++) Brushed(b, nGold, at, L.n, word[k], 0, H * (0.845f - 0.23f * (float)k), q, 0.004f, 1.45f); for (float e : { 0.035f, 0.055f }) { const float X = W - 0.018f - e; Rod(b, pTrim, { at(-X, e, 0.003f), at(X, e, 0.003f), at(X, 0.5f * H, 0.003f), at(X, H - e, 0.003f), at(-X, H - e, 0.003f), at(-X, 0.5f * H, 0.003f) }, 0.0026f, 5, true); }
        for (int e = -1; e <= 1; e += 2) ChineseKnot(b, L, s + (float)e * 0.72f, Mix(y0, y1, 0.62f), Min(0.62f, 0.36f * H));
    }
    {
        const float z = h.zF + 2.42f * h.bay, x = -h.hw + 0.40f, y0 = h.FloorAt(x, z); Dab(b, pWood); Block(b, V3(x, y0 + 0.04f, z), V3(0.28f, 0.04f, 0.32f), 0.012f, 3); Block(b, V3(x, y0 + 0.36f, z), V3(0.23f, 0.30f, 0.27f), 0.010f, 3); Block(b, V3(x, y0 + 0.68f, z), V3(0.28f, 0.03f, 0.32f), 0.012f, 3); const Frame g{ V3(x + 0.231f, 0, 0), V3(0, 0, -1), V3(1, 0, 0) }; Moulded(b, pTrim, g, -z - 0.21f, -z + 0.21f, y0 + 0.12f, y0 + 0.60f, 0.014f, 0.010f); Brushed(b, pTrim, [&](float a, float c, float d) { return g.At(-z + a, y0 + 0.36f + c, d); }, g.n, 0, 0, 0, 0.28f, 0.006f);
        LionHead(b, Facing(V3(x, y0 + 0.71f + 0.335f, z), Norm(V3(1, 0, -0.35f)), 0.92f));
    }
    // The back wall: a gold lattice lit from behind, and two knots.
    {
        const Frame f = RearWall(h); const float y0 = LastRow(h) + 0.10f, y1 = C - 0.12f, X = Min(2.9f, h.hw - 0.7f); Flat(b, nPaper, f, -X, X, y0 + 0.72f, y1 - 0.06f, 0.010f, 0.18f); Moulded(b, pTrim, f, -X - 0.05f, X + 0.05f, y0 + 0.67f, y1, 0.06f, 0.055f); const int nx = 9, ny = 3;
        for (int i = 0; i < nx; i++) for (int j = 0; j < ny; j++) { const float s0 = Mix(-X, X, (float)i / nx), s1 = Mix(-X, X, (float)(i + 1) / nx), q0 = Mix(y0 + 0.72f, y1 - 0.06f, (float)j / ny), q1 = Mix(y0 + 0.72f, y1 - 0.06f, (float)(j + 1) / ny); auto bar = [&](float a0, float c0, float a1, float c1, float t2 = 0.018f) { Bar(b, pTrim, f.At(Mix(s0, s1, a0), Mix(q0, q1, c0), 0.026f), f.At(Mix(s0, s1, a1), Mix(q0, q1, c1), 0.026f), t2, 0.022f, f.n); }; bar(0, 0, 1, 0, 0.026f); bar(0, 0, 0, 1, 0.026f); bar(0.5f, 0.0f, 0.5f, 0.2f); bar(0.5f, 0.8f, 0.5f, 1.0f); bar(0, 0.5f, 0.2f, 0.5f); bar(0.8f, 0.5f, 1, 0.5f); bar(0.2f, 0.2f, 0.8f, 0.2f); bar(0.8f, 0.2f, 0.8f, 0.8f); bar(0.8f, 0.8f, 0.2f, 0.8f); bar(0.2f, 0.8f, 0.2f, 0.2f); bar(0.5f, 0.32f, 0.68f, 0.5f); bar(0.68f, 0.5f, 0.5f, 0.68f); bar(0.5f, 0.68f, 0.32f, 0.5f); bar(0.32f, 0.5f, 0.5f, 0.32f); }
        Boxed(b, pWood, f, -h.hw, h.hw, C - 0.10f, C, 0, 0.060f); for (int k = 0; k < 6; k++) { const float a = Mix(-X, X, (float)k / 6) + 0.03f, e = Mix(-X, X, (float)(k + 1) / 6) - 0.03f; Moulded(b, pWood, f, a, e, y0, y0 + 0.60f, 0.045f, 0.030f); Moulded(b, pTrim, f, a + 0.05f, e - 0.05f, y0 + 0.05f, y0 + 0.55f, 0.010f, 0.012f); }
    }
    // The front: columns with dragons, curtains between them and the screen, lotus-red valance.
    {
        const Frame f = FrontWall(h); const float in = h.open + 0.38f, x = Min(h.hw - 0.62f, in + 1.15f), y0 = h.floor + NeonStage(h), top = C - 0.10f;
        for (int e = -1; e <= 1; e += 2)
        {
            const float sd = (float)e; if (x - 0.25f - in > 0.25f) { const float a = sd * in, c = sd * (x - 0.10f); Drape(b, pCloth, f, Min(a, c), Max(a, c), y0 + 0.01f, top, 0.02f, 0.58f, sd * (x - 0.25f), 0.045f); }
            const V3 foot(sd * x, y0, h.zF + 0.42f); Dab(b, nRedLacquer); Spike(b, foot, V3(foot.x, top, foot.z), 0.150f, 0.145f, 40, 14); Dab(b, pTrim); b.Lathe(foot, { { 0.152f, 0.13f }, { 0.175f, 0.12f }, { 0.215f, 0.075f }, { 0.215f, 0.03f }, { 0.235f, 0.02f }, { 0.235f, 0.0f } }, 40); b.Lathe(V3(foot.x, top, foot.z), { { 0.24f, 0.0f }, { 0.24f, -0.05f }, { 0.19f, -0.08f }, { 0.165f, -0.15f }, { 0.150f, -0.17f } }, 40);
            CoiledDragon(b, foot + V3(0, 0.12f, 0), 0.148f, top - 0.18f - y0 - 0.12f, sd);
            const V3 at(sd * (h.hw - 0.42f), h.floor, h.zF + 1.62f); PorcelainVase(b, at, 1.55f); const V3 v = at + V3(0, 0.84f, 0); for (int k = 0; k < 6; k++) { const float a = 1.05f * (float)k + 0.4f; const V3 o(std::cos(a) - 0.35f * sd, 0, std::sin(a)); CherryBranch(b, { v, v + V3(0, 0.26f, 0) + o * 0.06f, v + V3(0, 0.56f + 0.05f * (float)(k % 3), 0) + o * 0.17f, v + V3(0, 0.86f + 0.10f * (float)(k % 3), 0) + o * 0.33f }, 0.0125f, 0.0035f, Norm(V3(-sd, 0.3f, 0.4f)), 8091 + k + 10 * (uint32_t)(e + 1), 0.062f, 0.030f); }
        }
        Boxed(b, pWood, f, -h.hw, h.hw, top, C, 0, 0.56f); Boxed(b, pTrim, f, -h.hw, h.hw, top - 0.012f, top + 0.004f, 0, 0.57f); const float gap = top - h.top; if (gap > 0.62f) { const int n = 9; const float X = Min(h.open + 0.3f, x - 0.2f), y1 = top - 0.02f, yy = y1 - Min(0.34f, 0.5f * gap); for (int k = 0; k < n; k++) { const float a = Mix(-X, X, (float)k / n), e = Mix(-X, X, (float)(k + 1) / n), m = 0.5f * (a + e), r = 0.36f * (y1 - yy); Moulded(b, pTrim, f, a, e, yy, y1, 0.013f, 0.030f); std::vector<V3> c; for (int q = 0; q < 28; q++) { const float w2 = 2 * kPi * (float)q / 28; c.push_back(f.At(m + r * std::cos(w2), 0.5f * (yy + y1) + r * std::sin(w2), 0.02f)); } Rod(b, pTrim, c, 0.008f, 6, true); if (k % 2 == 0) Brushed(b, pTrim, [&](float p, float q, float d) { return f.At(m + p, 0.5f * (yy + y1) + q, 0.014f + d); }, f.n, 0, 0, 0, 1.25f * r, 0.008f); else { b.mat = SakuraPetal; Flower(b, f.At(m, 0.5f * (yy + y1), 0.022f), f.n, 0.62f * r, (uint32_t)(8041 + k)); } } }
    }
}
inline void LunarSeat(const SeatKit& k) { k.Piping(pTrim, 0.0068f); k.Cups(pTrim); SewnDragon(k.b, pEmblem, k.OnShell(0.355f, 0.235f), k.Behind(), 0.0042f); }
inline std::vector<Glow> LunarGlows(const Hall& h)
{
    std::vector<Glow> g; for (const Run& r : LunarRuns(h)) Shine(g, LookOf(ThemeLunar), { r }, r.paint == pLine ? 1.8f : 0.7f, 0.9f); const Tray t = LunarTray(h); const V3 warm(1.0f, .52f, .17f);
    for (int e = -1; e <= 1; e += 2) { for (int j = 0; j < 4; j++) g.push_back({ V3((float)e * (t.x - 0.23f), h.cornice + t.deep - 0.10f, Mix(t.z0, t.z1, ((float)j + 0.5f) / 4)), V3(0, -1, 0), 0.40f, 0.7f, warm * 0.80f }); g.push_back({ V3(0, h.cornice + t.deep - 0.10f, e < 0 ? t.z0 + 0.23f : t.z1 - 0.23f), V3(0, -1, 0), 0.55f, 0.7f, warm * 0.80f }); g.push_back({ V3((float)e * 0.55f, h.cornice - 0.02f, 0.5f * (t.z0 + t.z1)), V3(0, -1, 0), 0.55f, 0.7f, warm * 0.70f }); }
    for (int k = 0; k < 5; k++) g.push_back({ V3(Mix(-2.3f, 2.3f, (float)k / 4), Mix(LastRow(h) + 0.8f, h.cornice - 0.2f, 0.5f), h.zB - 0.07f), V3(0, 0, -1), 0.60f, 0.8f, warm * 0.55f });
    const Round w = LunarWindow(h); g.push_back({ V3(h.hw - 0.05f, w.y, w.z), V3(-1, 0, 0), 1.3f, 0.6f, V3(.85f, .26f, .12f) * 0.42f });
    for (int e = -1; e <= 1; e += 2) g.push_back({ V3((float)e * Min(h.hw - 0.62f, h.open + 1.53f) - (float)e * 0.45f, h.cornice - 0.13f, h.zF + 1.15f), Norm(V3((float)e * 0.4f, -1, -0.6f)), 0.030f, 0, warm * 6.0f });
    g.push_back({ V3(-h.hw + 1.0f, h.cornice - 0.10f, h.zF + 2.35f * h.bay), Norm(V3(-0.5f, -1, 0.1f)), 0.025f, 0, warm * 5.0f });
    return g;
}
inline Mirrors LunarMirrors(const Hall& h) { const Tray t = LunarTray(h); const Round w = LunarWindow(h); const V3 c = LunarLamp(h); return { { { t.x, h.cornice, t.z0, t.z1 }, { h.zF + 0.6f, h.zB - 0.2f, h.floor + 1.2f, h.cornice - 0.3f }, { w.z - w.r, w.z + w.r, w.y - w.r, w.y + w.r }, { c.x, c.y, c.z, 0.36f } } }; }
inline Texel LunarCarpetTexel(float u, float v)
{
    // Clouds and coins in gold on red.
    const float x = Frac(2 * u) - 0.5f, y = Frac(2 * v) - 0.5f, r = std::hypot(x, y), a = std::atan2(y, x), qx = 0.5f - std::fabs(x), qy = 0.5f - std::fabs(y), cr = std::hypot(qx, qy); const float s = Max(std::fabs(x), std::fabs(y));
    bool gold = std::fabs(r - 0.325f) < 0.009f || std::fabs(r - 0.290f) < 0.004f || std::fabs(s - 0.075f) < 0.008f || std::fabs(cr - 0.105f - 0.028f * std::cos(8 * std::atan2(qy, qx))) < 0.007f || cr < 0.022f;
    for (int k = 0; k < 4 && !gold; k++) { const float t = 0.5f * kPi * (float)k, px = x - 0.185f * std::cos(t), py = y - 0.185f * std::sin(t), pr = std::hypot(px, py), pa = std::atan2(py, px) - t; gold = pr < 0.080f && std::fabs(Frac(pr / 0.034f - pa / (2 * kPi)) - 0.5f) < 0.16f; }
    const bool ground = r > 0.325f; (void)a; const float tuft = TileNoise(u * 420, v * 420, 420, 420, 8051), soft = TileFbm(u, v, 12, 12, 4, 8053); const V3 c = gold ? V3(.210f, .098f, .022f) : ground ? V3(.068f, .0050f, .0052f) : V3(.098f, .0066f, .0062f);
    return { c * ((0.70f + 0.50f * tuft) * (0.78f + 0.44f * soft)), 0.5f, 0.25f + 0.5f * tuft + (gold ? 0.10f : 0.0f) };
}
inline float Ridge(float x, float at, float tall, uint32_t id) { return at + tall * (0.55f * Noise3(V3(x * 3.1f, 1.7f, 0), id) + 0.30f * Noise3(V3(x * 7.3f, 5.1f, 0), id + 1) + 0.15f * Noise3(V3(x * 17.0f, 9.1f, 0), id + 2)); }
inline Texel PagodaTexel(float u, float v)
{
    // Dusk over hills, a tall pagoda before the sun, mist between them. (v runs down.)
    const float y = 1 - v; V3 c = Mix(V3(1.0f, .36f, .075f), V3(.36f, .055f, .085f), Smooth(0.36f, 0.72f, y)); c = Mix(c, V3(.075f, .028f, .085f), Smooth(0.66f, 1.0f, y));
    const float d = std::hypot(u - 0.36f, y - 0.56f); c = c + V3(1.0f, .42f, .10f) * (0.42f * std::exp(-d * 5.5f)); if (d < 0.105f) c = V3(1.35f, .72f, .24f);
    const float cloud = Fbm3(V3(u * 3.2f, y * 12.0f, 2.0f), 5, 8061); c = Mix(c, V3(1.0f, .34f, .12f), 0.55f * Smooth(0.52f, 0.72f, cloud) * Smooth(0.42f, 0.60f, y));
    for (int k = 0; k < 4; k++) { const float top = Ridge(u + 0.37f * (float)k, 0.44f - 0.085f * (float)k, 0.155f, 8071 + 10 * k); if (y < top) { c = Mix(Mix(V3(.52f, .135f, .090f), V3(.026f, .010f, .016f), Smooth(0.0f, 3.0f, (float)k)), V3(.80f, .28f, .11f), 0.55f * Smooth(0.085f, 0.0f, y - (top - 0.17f)) * (1 - 0.28f * (float)k)); } }
    // The pagoda: roofs that turn up, each smaller.
    const float px = u - 0.655f; bool dark = false, lit = false; float yb = 0.17f, w = 0.115f;
    for (int k = 0; k < 7; k++) { const float tall = 0.066f - 0.0035f * (float)k, ax = std::fabs(px), eave = w * 1.55f, roof = yb + tall * 0.62f + 0.55f * (ax / eave) * (ax / eave) * 0.022f; if (ax < w * 0.80f && y >= yb && y < yb + tall * 0.70f) { dark = true; if (y > yb + 0.14f * tall && y < yb + 0.52f * tall && std::fabs(Frac(px / (w * 0.40f)) - 0.5f) < 0.30f) lit = true; } if (ax < eave && y > roof && y < roof + 0.030f * (1 - Smooth(w * 0.65f, eave, ax)) + 0.0065f) { dark = true; lit = false; } yb += tall; w *= 0.865f; }
    if (std::fabs(px) < 0.0042f && y > yb && y < yb + 0.075f) dark = true; if (y < 0.19f && std::fabs(px) < 0.18f) { dark = true; lit = false; }
    if (dark) c = lit ? V3(1.0f, .46f, .10f) : V3(.030f, .0095f, .0110f);
    // A pine's bough over the top corner, leaves below.
    const float bough = std::fabs(y - (0.90f - 0.32f * u * u - 0.03f * std::sin(9 * u))); if (u < 0.52f && (bough < 0.006f + 0.012f * (0.52f - u) || Fbm3(V3(u * 15, y * 26, 6), 4, 8111) > 0.54f + 3.6f * bough - 0.12f * (0.45f - u))) c = V3(.012f, .010f, .012f); if (y < 0.10f + 0.09f * Noise3(V3(u * 26, 3, 0), 8113)) c = V3(.010f, .006f, .009f);
    return { c * 0.95f, 0.5f, 0 };
}

// ------------------------------------------------------------------- the samurai cinema
enum SamuraiPaint { sPaper = pFirst, sPlate, sLace, sGold, sSteel, sInk, sWhite, sLeaf, sBark, sPot, sSilk, sSun, sLantern, sMask };
inline Look SamuraiLook()
{
    std::vector<Paint> p((size_t)sMask + 1);
    p[pBlack] = Matt(V3(.006f, .006f, .006f), 0.4f); p[pCarpet] = Made(Fabric, V3(1, 1, 1), 0.06f, 0.40f, 0, 1.6f); p[pSeat] = Made(Hide, V3(.0125f, .0100f, .0098f), 0.66f, 0, 3, 0.36f); p[pNosing] = LightOf(V3(.90f, .045f, .016f)); p[pStep] = LightOf(V3(.90f, .045f, .016f));
    p[pCase] = Made(Grained, V3(.022f, .0120f, .0080f), 0.62f); p[pWall] = Made(Plain, V3(.078f, .0078f, .0066f), 0.25f); p[pCeiling] = Made(Grained, V3(.036f, .0185f, .0115f), 0.52f); p[pMetal] = MetalOf(V3(.74f, .46f, .17f), 0.66f); p[pDark] = MetalOf(V3(.060f, .055f, .052f), 0.52f);
    p[pWaxen] = Made(Waxen, V3(.60f, .45f, .28f)); p[pWaxen].emit = V3(2.0f, .84f, .20f); p[pFlame] = LightOf(V3(8, 3.4f, .8f), Flaming); p[pLampA] = LightOf(V3(2.1f, 1.02f, .30f), PaperLit, V3(.4f, .32f, .22f)); p[pLampB] = LightOf(V3(2.4f, 1.25f, .46f)); p[pLine] = LightOf(V3(3.0f, .085f, .026f)); p[pLine2] = p[pLine];
    p[pCloth] = Made(Fabric, V3(.105f, .0068f, .0062f), 0.28f, 0.8f); p[pCloth2] = p[pCloth]; p[pStone] = Made(Carven, V3(.13f, .115f, .10f), 0.4f); p[pWood] = Made(Grained, V3(.040f, .0195f, .0115f), 0.56f); p[pTrim] = Made(Fabric, V3(.190f, .0095f, .0080f), 0.4f, 0.3f); p[pEmblem] = MetalOf(V3(.80f, .49f, .165f), 0.64f, Woven); p[pEmblem].c = V3(.29f, .155f, .040f);
    p[sPaper] = LightOf(V3(1.15f, .52f, .135f), Glowing, V3(.4f, .33f, .22f)); p[sPlate] = Matt(V3(.030f, .0200f, .0180f), 0.86f); p[sLace] = Made(Fabric, V3(.200f, .0100f, .0085f), 0.28f, 0.5f); p[sGold] = MetalOf(V3(.88f, .55f, .18f), 0.72f); p[sSteel] = MetalOf(V3(.56f, .56f, .58f), 0.80f); p[sInk] = Matt(V3(.012f, .009f, .008f), 0.35f);
    p[sWhite] = Made(Fabric, V3(.56f, .49f, .39f), 0.15f, 0.3f); p[sLeaf] = Matt(V3(.310f, .0210f, .0090f), 0.35f, 0.4f); p[sBark] = Made(Carven, V3(.120f, .078f, .050f), 0.3f); p[sPot] = Matt(V3(.035f, .055f, .062f), 0.80f); p[sSilk] = Made(Fabric, V3(.026f, .0120f, .0140f), 0.3f, 0.5f); p[sSun] = Made(Fabric, V3(.270f, .0100f, .0080f), 0.2f, 0.3f); p[sLantern] = LightOf(V3(2.0f, .27f, .070f), PaperLit, V3(.3f, .03f, .02f)); p[sMask] = Matt(V3(.030f, .012f, .010f), 0.72f);
    Look l = Basic(p); l.is[Bark] = sBark; l.is[SakuraPetal] = sLeaf;
    l.wall = V3(.046f, .011f, .007f); l.up = V3(.060f, .034f, .014f); l.down = V3(.022f, .005f, .003f); l.cove = V3(1.0f, .060f, .022f); l.left = V3(.090f, .035f, .014f); l.right = V3(.14f, .045f, .015f); l.ring = V3(1.1f, .60f, .22f);
    l.air = V3(.044f, .014f, .008f); l.toe = 0.016f; l.gain = 1.14f; l.line = V3(1.0f, .055f, .02f); l.edge = V3(.028f, .0016f, .0005f);
    return l;
}
inline Tray SamuraiTray(const Hall& h) { return { h.hw - 1.00f, h.zF + 1.05f, h.zB - 0.95f, 0.16f }; }
inline V3 SamuraiLamp(const Hall& h) { const Tray t = SamuraiTray(h); return V3(0, h.cornice - 0.12f, Mix(t.z0, t.z1, 0.5f)); }
inline std::vector<V3> SamuraiWallLamps(const Hall& h) { std::vector<V3> v; for (int e = -1; e <= 1; e += 2) for (int k = 1; k < h.bays; k++) { const float z = h.zF + (float)k * h.bay; v.push_back(V3((float)e * (h.hw - 0.24f), Max(h.FloorAt((float)e * h.hw, z) + 1.62f, h.cornice - 1.05f), z)); } return v; }
inline std::vector<V3> SamuraiStands(const Hall& h) { std::vector<V3> v; for (int e = -1; e <= 1; e += 2) { const float x = (float)e * (h.hw - 0.26f); v.push_back(V3(x, h.FloorAt(x, h.zF + 2.42f), h.zF + 2.42f)); v.push_back(V3(x, LastRow(h), h.zB - 0.34f)); } return v; }
inline Round SamuraiWindow(const Hall& h) { const float z = h.zF + 1.50f * h.bay, r = Min(0.95f, 0.5f * h.bay - 0.18f); const float lo = h.FloorAt(h.hw, z + r) + 0.62f; return { z, Max(lo + r, h.cornice - 0.30f - r), r }; }
inline void SamuraiLayout(Hall& h)
{
    SalonLayout(h, 0.16f); h.lamps.push_back({ SamuraiLamp(h), 0.85f }); for (const V3& p : SamuraiWallLamps(h)) h.lamps.push_back({ p, 0.26f }); for (const V3& p : SamuraiStands(h)) h.lamps.push_back({ p + V3(0, 0.38f, 0), 0.20f });
}
inline std::vector<Run> SamuraiRuns(const Hall& h)
{
    std::vector<Run> r; for (int e = -1; e <= 1; e += 2) { const Frame f = SideWall(h, e); r.push_back(LineOf(pLine, { f.At(h.zF + 0.10f, h.cornice - 0.20f, 0), f.At(h.zB - 0.06f, h.cornice - 0.20f, 0) }, false, f.n, 0.010f, 0.04f, 0.22f)); }
    const Frame f = RearWall(h); r.push_back(LineOf(pLine, { f.At(-h.hw + 0.06f, h.cornice - 0.20f, 0), f.At(h.hw - 0.06f, h.cornice - 0.20f, 0) }, false, f.n, 0.010f, 0.04f, 0.22f)); return r;
}
// The suit of armour on its stand, 1.75 to the helmet's crown and more to its horns.
struct Armour { Blob plate, lace, gold, helm, mask, cloth; };
inline Armour MakeArmour(float cell)
{
    Armour a; auto M = [](const V3& q) { return V3(std::fabs(q.x), q.y, q.z); };
    // Lames: rows of plates with a step at each, laced in red between them.
    auto lames = [](float y, float pitch, float& row) { const float q = y / pitch; row = q - std::floor(q); return 0.0085f * row; };
    auto hull = [](const V3& p) { return Join(Egg(p, V3(0, 1.21f, 0), V3(0.205f, 0.215f, 0.155f)), Max(std::hypot(p.x * 0.80f, p.z) - 0.145f, std::fabs(p.y - 1.10f) - 0.13f), 0.05f); };
    auto skirt = [](const V3& p, float& seam) { const float an = std::atan2(p.x, p.z), n = 7, q = an / (2 * kPi) * n, c = std::fabs(Frac(q) - 0.5f) * 2, t = Sat((0.97f - p.y) / 0.30f), r = Mix(0.175f, 0.275f, t); seam = c; return Max(std::fabs(std::hypot(p.x * 0.88f, p.z) - r) - 0.010f, Max(p.y - 0.97f, 0.655f - p.y)); };
    auto sleeve = [](const V3& m) { const V3 c(0.335f, 1.255f, 0.0f); const float t = Sat((1.42f - m.y) / 0.34f), bow = 0.040f * (1 - (m.z / 0.17f) * (m.z / 0.17f)); return Max(std::fabs(m.x - (0.255f + 0.105f * t) - bow) - 0.012f, Max(std::fabs(m.z) - 0.150f - 0.015f * t, std::fabs(m.y - c.y) - 0.165f)); };
    a.plate = Net(V3(-0.50f, 0.02f, -0.36f), V3(0.50f, 1.50f, 0.38f), cell, [=](const V3& p)
    {
        const V3 m = M(p); float row, seam; float d = Max(hull(p) - 0.006f + lames(p.y, 0.052f, row), Max(p.y - 1.40f, 0.98f - p.y)); d = Join(d, Limb(m, V3(0.12f, 1.38f, 0.10f), V3(0.13f, 1.43f, -0.02f), 0.030f, 0.030f), 0.01f);
        const float s = skirt(p, seam); d = Min(d, Max(s + lames(p.y, 0.062f, row), seam - 0.90f)); d = Min(d, sleeve(m) + lames(m.y, 0.052f, row));
        // Shin guards, splints on the arms.
        const float an = std::atan2(m.x - 0.13f, m.z); d = Min(d, Max(std::fabs(Limb(m, V3(0.13f, 0.44f, 0.01f), V3(0.135f, 0.13f, 0.0f), 0.074f, 0.052f)) - 0.009f + 0.0045f * std::cos(an * 10), -m.z - 0.02f)); d = Min(d, Egg(m, V3(0.130f, 0.480f, 0.045f), V3(0.070f, 0.062f, 0.048f)));
        d = Min(d, Limb(m, V3(0.370f, 1.02f, 0.10f), V3(0.300f, 0.90f, 0.24f), 0.050f, 0.040f) + 0.004f * std::cos(std::atan2(m.x - 0.33f, m.y - 0.95f) * 8)); d = Min(d, Egg(m, V3(0.285f, 0.870f, 0.275f), V3(0.048f, 0.042f, 0.052f)));
        return Min(d, Egg(m, V3(0.140f, 0.060f, 0.075f), V3(0.052f, 0.045f, 0.120f)));
    });
    a.lace = Net(V3(-0.50f, 0.60f, -0.34f), V3(0.50f, 1.46f, 0.36f), cell * 0.80f, [=](const V3& p)
    {
        const V3 m = M(p); float row, seam; auto stitch = [&](float along) { return std::fabs(Frac(along / 0.0290f) - 0.5f) * 0.0290f - 0.0072f; };
        lames(p.y, 0.052f, row); const float an = std::atan2(p.x, p.z); float d = Max(Max(hull(p) - 0.0085f, stitch(an * 0.19f)), Max(std::fabs(row - 0.62f) * 0.052f - 0.0165f, Max(p.y - 1.27f, 0.985f - p.y)));
        const float s = skirt(p, seam); lames(p.y, 0.062f, row); d = Min(d, Max(Max(s - 0.004f, stitch(an * 0.24f)), Max(std::fabs(row - 0.60f) * 0.062f - 0.0195f, (seam - 0.84f) * 0.1f))); lames(m.y, 0.052f, row); d = Min(d, Max(Max(sleeve(m) - 0.004f, stitch(m.z)), std::fabs(row - 0.60f) * 0.052f - 0.0165f));
        // A cord knotted on the breast.
        d = Min(d, Limb(m, V3(0, 1.275f, 0.166f), V3(0.045f, 1.255f, 0.170f), 0.009f, 0.013f)); return Min(d, Limb(m, V3(0.010f, 1.26f, 0.170f), V3(0.022f, 1.165f, 0.185f), 0.008f, 0.010f));
    });
    a.cloth = Net(V3(-0.46f, 0.08f, -0.26f), V3(0.46f, 1.50f, 0.30f), cell, [=](const V3& p) { const V3 m = M(p); float d = Min(Limb(m, V3(0.25f, 1.33f, 0), V3(0.365f, 1.05f, 0.06f), 0.082f, 0.072f), Limb(m, V3(0.365f, 1.05f, 0.06f), V3(0.30f, 0.90f, 0.23f), 0.060f, 0.045f)) + 0.006f * std::sin(p.y * 60 + 30 * m.z); d = Min(d, Limb(m, V3(0.11f, 0.86f, 0), V3(0.13f, 0.40f, 0.01f), 0.115f, 0.082f) + 0.008f * std::sin(std::atan2(m.x - 0.12f, m.z) * 7)); return Min(d, Limb(p, V3(0, 1.36f, 0), V3(0, 1.52f, 0), 0.075f, 0.070f)); });
    auto bowl = [](const V3& p) { return Egg(p, V3(0, 1.665f, -0.005f), V3(0.118f, 0.118f, 0.136f)); };
    a.helm = Net(V3(-0.30f, 1.44f, -0.32f), V3(0.30f, 1.84f, 0.26f), cell * 0.72f, [=](const V3& p)
    {
        const V3 m = M(p); const float an = std::atan2(p.x, p.z), ribs = 0.0035f * std::pow(std::fabs(std::cos(an * 9)), 6.0f); float d = Max(bowl(p) - ribs, 1.655f - p.y); d = Min(d, Max(std::fabs(p.y - 1.668f + 0.55f * Max(p.z - 0.10f, 0.0f)) - 0.006f, std::hypot(p.x, p.z * 0.86f - 0.012f) - 0.150f - 0.02f * Smooth(0.0f, 0.15f, p.z)));
        // The neck guard flares in five steps, turned back at the front.
        const float t = (1.655f - p.y) / 0.17f, row = Frac(t * 5), r = 0.128f + 0.115f * Sat(t) + 0.012f * row; float g = Max(std::fabs(std::hypot(p.x, p.z * 0.95f + 0.01f) - r) * 0.80f - 0.007f, Max(Max(p.y - 1.655f, 1.485f - p.y), (p.z - 0.055f) * 0.9f)); g = Min(g, Limb(V3(m.x, m.y, m.z), V3(0.135f, 1.615f, 0.062f), V3(0.200f, 1.660f, 0.075f), 0.015f, 0.024f)); return Min(d, g);
    });
    a.gold = Net(V3(-0.36f, 0.94f, -0.20f), V3(0.36f, 2.10f, 0.30f), cell * 0.62f, [=](const V3& p)
    {
        const V3 m = M(p); // Horns like a stag beetle's, a disc between them, rims.
        auto horn = [&]() { const V3 c[6] = { V3(0.025f, 1.735f, 0.150f), V3(0.120f, 1.775f, 0.150f), V3(0.205f, 1.850f, 0.140f), V3(0.245f, 1.945f, 0.125f), V3(0.235f, 2.030f, 0.110f), V3(0.205f, 2.085f, 0.100f) }; float d = 9; for (int k = 0; k < 5; k++) { const float w = 0.026f - 0.0045f * (float)k; V3 q = m; q.z = c[k].z + (m.z - c[k].z) * 2.6f; d = Min(d, Limb(q, c[k], c[k + 1], w, w - 0.0045f)); } return d * 0.6f; };
        float d = Min(horn(), Max(Egg(p, V3(0, 1.755f, 0.158f), V3(0.046f, 0.046f, 0.022f)), -9.0f)); d = Min(d, Max(std::fabs(bowl(p)) - 0.007f, std::fabs(p.y - 1.672f) - 0.0065f)); d = Min(d, Egg(p, V3(0, 1.788f, -0.005f), V3(0.022f, 0.018f, 0.022f)));
        d = Min(d, Max(std::fabs(hull(p) - 0.002f) - 0.010f, std::fabs(p.y - 1.402f) - 0.007f + (p.y > 1.45f ? 1.0f : 0.0f))); return Min(d, Max(Egg(p, V3(0, 1.345f, 0.160f), V3(0.030f, 0.030f, 0.018f)), -9.0f));
    });
    a.mask = Net(V3(-0.13f, 1.44f, -0.02f), V3(0.13f, 1.70f, 0.24f), cell * 0.52f, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z); float d = Egg(p, V3(0, 1.585f, 0.030f), V3(0.086f, 0.100f, 0.105f)); d = Join(d, Limb(p, V3(0, 1.500f, 0.10f), V3(0.035f, 1.505f, 0.09f), 0.026f, 0.022f), 0.02f); d = Join(d, Limb(p, V3(0, 1.612f, 0.128f), V3(0, 1.572f, 0.156f), 0.012f, 0.019f), 0.015f); d = Join(d, Egg(p, V3(0.016f, 1.569f, 0.143f), V3(0.012f, 0.010f, 0.012f)), 0.006f);
        d = Join(d, Limb(p, V3(0.014f, 1.633f, 0.130f), V3(0.066f, 1.652f, 0.090f), 0.011f, 0.009f), 0.012f); d = Carve(d, Egg(p, V3(0.036f, 1.614f, 0.128f), V3(0.021f, 0.0085f, 0.030f)), 0.004f); d = Carve(d, Limb(p, V3(0, 1.534f, 0.140f), V3(0.036f, 1.527f, 0.122f), 0.0105f, 0.0065f), 0.004f); d = Join(d, Limb(p, V3(0.020f, 1.583f, 0.128f), V3(0.052f, 1.545f, 0.105f), 0.010f, 0.008f), 0.010f);
        for (int k = 0; k < 4; k++) d = Join(d, Limb(p, V3(0.012f + 0.014f * (float)k, 1.553f, 0.140f - 0.006f * (float)k), V3(0.030f + 0.022f * (float)k, 1.536f - 0.004f * (float)k, 0.140f - 0.012f * (float)k), 0.0050f, 0.0018f), 0.003f); return Max(d, -0.0f - p.z);
    });
    return a;
}
inline void Katana(Builder& b, const V3& tip, const V3& butt, const V3& bow, float k, int sheath, int cord)
{
    const float len = Len(butt - tip); auto on = [&](float t) { return Mix(tip, butt, t) + bow * (0.045f * len * (4 * t * (1 - t))); }; auto part = [&](int paint, float a, float e, float r) { std::vector<V3> p; for (int q = 0; q <= 24; q++) p.push_back(on(Mix(a, e, (float)q / 24))); Rod(b, paint, p, r * k, 12); };
    part(sheath, 0.0f, 0.735f, 0.0170f); part(cord, 0.755f, 0.985f, 0.0155f); const V3 d = Norm(on(0.76f) - on(0.73f)); Dab(b, sGold); LatheOn(b, on(0.745f), d, { { 0.004f, 0.006f * k }, { 0.036f * k, 0.004f * k }, { 0.040f * k, 0.0f }, { 0.036f * k, -0.004f * k }, { 0.004f, -0.006f * k } }, 28); part(sGold, 0.978f, 1.0f, 0.0175f); part(sGold, 0.0f, 0.025f, 0.0185f); part(sLace, 0.60f, 0.63f, 0.0195f); part(sLace, 0.645f, 0.655f, 0.0195f);
    // The grip's wrapping: diamonds of cord.
    for (int e = -1; e <= 1; e += 2) { std::vector<V3> p; const V3 s = Norm(Cross(d, bow)), u = Cross(s, d); for (int q = 0; q <= 90; q++) { const float t = (float)q / 90, a = (float)e * 2 * kPi * 5.5f * t; p.push_back(on(Mix(0.765f, 0.975f, t)) + (s * std::cos(a) + u * std::sin(a)) * (0.0162f * k)); } Rod(b, sLace, p, 0.0028f * k, 5); }
}
inline void MapleTree(Builder& b, const V3& at, float k)
{
    // A dwarf maple in a glazed tray: a leaning trunk, clouds of red leaves.
    Dab(b, sPot); Block(b, at + V3(0, 0.065f * k, 0), V3(0.150f * k, 0.045f * k, 0.215f * k), 0.018f, 4); Block(b, at + V3(0, 0.108f * k, 0), V3(0.165f * k, 0.010f * k, 0.230f * k), 0.006f, 3); for (int x = -1; x <= 1; x += 2) for (int z = -1; z <= 1; z += 2) Block(b, at + V3(0.10f * k * (float)x, 0.012f * k, 0.16f * k * (float)z), V3(0.022f, 0.014f, 0.028f) * k, 0.006f, 2);
    Dab(b, sBark); b.Surface(20, 8, [&](float u, float v) { const float a = 2 * kPi * u; return at + V3(0.135f * v * std::cos(a), 0.112f + 0.035f * (1 - v * v), 0.20f * v * std::sin(a)) * k; }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 1, 0); });
    auto P = [&](float x, float y, float z) { return at + V3(x, y, z) * k; }; std::vector<std::vector<V3>> limb{ { P(0, 0.12f, 0.05f), P(0.03f, 0.24f, 0.0f), P(-0.02f, 0.36f, -0.07f), P(0.01f, 0.48f, -0.03f), P(0, 0.62f, 0.02f) }, { P(-0.01f, 0.33f, -0.05f), P(-0.05f, 0.40f, -0.17f), P(-0.04f, 0.42f, -0.29f) }, { P(0, 0.42f, -0.05f), P(-0.05f, 0.49f, 0.08f), P(-0.06f, 0.50f, 0.23f) }, { P(0.01f, 0.30f, -0.02f), P(0.08f, 0.38f, 0.06f), P(0.09f, 0.40f, 0.16f) }, { P(0, 0.52f, 0), P(-0.02f, 0.60f, -0.12f), P(0, 0.62f, -0.19f) } }; float r0 = 0.034f;
    for (const std::vector<V3>& l : limb) { b.mat = Bark; b.NewPiece(); Limbed(b, Through(l, 0.02f), 10, [&](float s, float total, float a) { return k * Mix(r0, 0.35f * r0, s / total) * (1 + 0.16f * std::sin(3 * a + 40 * s) + 0.10f * std::sin(5 * a - 23 * s)); }); r0 = 0.015f; }
    struct Pad { V3 c; float r; }; int id = 0; for (const Pad& q : { Pad{ V3(0, 0.67f, 0.02f), 0.155f }, Pad{ V3(-0.04f, 0.45f, -0.31f), 0.125f }, Pad{ V3(-0.05f, 0.54f, 0.25f), 0.135f }, Pad{ V3(0.09f, 0.43f, 0.18f), 0.095f }, Pad{ V3(0, 0.65f, -0.20f), 0.115f }, Pad{ V3(-0.05f, 0.56f, -0.08f), 0.110f } })
        for (int j = 0; j < 170; j++)
        {
            // Leaves with five points.
            const float a = 6.2832f * Hash01(++id, 8201), y = 2 * Hash01(id, 8203) - 1, rr = q.r * std::pow(Hash01(id, 8205), 0.30f), h = std::sqrt(Max(1 - y * y, 0.0f)); const V3 c = at + (q.c + V3(rr * h * std::cos(a), 0.42f * rr * y + 0.02f, 1.15f * rr * h * std::sin(a))) * k; const V3 n = Norm(V3(0.6f * h * std::cos(a), 0.9f + 0.4f * y, 0.6f * h * std::sin(a)) + V3(Hash01(id, 8207) - 0.5f, 0, Hash01(id, 8209) - 0.5f)), s = Norm(Cross(n, V3(std::cos(5.0f * a), 0.2f, std::sin(5.0f * a)))), t = Cross(n, s);
            if (j % 40 == 0) Dab(b, sLeaf); const uint32_t base = b.Add(c, n, 0, 0); const float sz = (0.017f + 0.009f * Hash01(id, 8211)) * k; for (int e = 0; e < 10; e++) { const float w = 2 * kPi * (float)e / 10, l = sz * (e & 1 ? 0.42f : (e == 0 ? 1.1f : e == 2 || e == 8 ? 0.95f : 0.62f)); b.Add(c + s * (l * std::cos(w)) + t * (l * std::sin(w)) - n * (0.18f * l), n, l, 0); } for (uint32_t e = 0; e < 10; e++) { b.mesh.i.push_back(base); b.mesh.i.push_back(base + 1 + e); b.mesh.i.push_back(base + 1 + (e + 1) % 10); }
        }
}
inline void WarBanner(Builder& b, const Frame& f, float s, float y0, float y1, float w, int what)
{
    // Hemp on a rod, cut to a point; two characters, or the sun.
    const float H = y1 - y0, tip = 0.62f * w; const Laid at = [&](float x, float y, float d) { return f.At(s + x, y0 + y, 0.045f + 0.010f * std::sin(4 * y + 5 * x) * (1 - y / H) + 0.004f * std::sin(11 * x + 2 * y) + d); };
    auto foot = [&](float x) { return what == 0 ? tip * std::fabs(x) / w : 0.0f; };
    Dab(b, sWhite); b.Surface(24, 30, [&](float u, float v) { const float x = (2 * u - 1) * w; return at(x, Mix(foot(x), H, v), 0); }, [&](float u, float v) { return P2{ u * 2 * w, v * H }; }, [&](const V3&) { return f.n; });
    Rod(b, pWood, { at(-w - 0.06f, H, 0), at(w + 0.06f, H, 0) }, 0.015f, 12); for (int e = -1; e <= 1; e += 2) { Dab(b, sGold); Spike(b, at((float)e * (w + 0.05f), H, 0), at((float)e * (w + 0.08f), H, 0), 0.020f, 0.016f, 12); Rod(b, sLace, { at((float)e * w, H, 0.01f), at(0.5f * (float)e * w, H + 0.08f, 0), at(0, H + 0.15f, 0) }, 0.004f, 5); }
    if (what == 0) { const float z = Min(1.55f * w, 0.36f * H); Brushed(b, sInk, at, f.n, 5, 0, 0.74f * H, z, 0.0016f, 1.35f); Brushed(b, sInk, at, f.n, 6, 0, 0.40f * H, z, 0.0016f, 1.35f); return; }
    Rod(b, pWood, { at(-w - 0.03f, 0, 0), at(w + 0.03f, 0, 0) }, 0.012f, 12);
    if (what == 2) { Brushed(b, sInk, at, f.n, 7, 0, 0.62f * H, 1.55f * w, 0.0016f, 1.45f); const float z = 0.17f * w, y = 0.20f * H; Badge(b, sSun, at, f.n, { { -z, y - z }, { z, y - z }, { z, y + z }, { -z, y + z } }, { 0, y }, 0.0016f, 2, 0.02f); return; }
    const float R = Min(0.66f * w, 0.30f * H); std::vector<P2> disc; for (const P2& q : Polygon(56, R, R, 0)) disc.push_back({ q.a, q.b + 0.58f * H }); Badge(b, sSun, at, f.n, disc, { 0, 0.58f * H }, 0.0016f, 2, 0.02f);
}
inline void WarMask(Builder& b, int paint, const Laid& at, const V3& n, float t)
{
    // The seats' emblem: a horned helmet over a scowling mask, in thread.
    auto both = [&](const std::vector<P2>& o, const P2& m, float th, float round_ = 0.25f) { for (int e = -1; e <= 1; e += 2) { std::vector<P2> q; for (const P2& p : o) q.push_back({ p.a * (float)e, p.b }); Badge(b, paint, at, n, q, { m.a * (float)e, m.b }, th, 2, round_); } };
    Badge(b, paint, at, n, { { -0.50f, 0.20f }, { -0.44f, 0.52f }, { -0.22f, 0.72f }, { 0, 0.79f }, { 0.22f, 0.72f }, { 0.44f, 0.52f }, { 0.50f, 0.20f }, { 0.22f, 0.28f }, { 0, 0.22f }, { -0.22f, 0.28f } }, { 0, 0.48f }, t);
    both({ { 0.05f, 0.40f }, { 0.30f, 0.56f }, { 0.62f, 0.80f }, { 0.74f, 1.16f }, { 0.56f, 1.36f }, { 0.60f, 1.10f }, { 0.46f, 0.90f }, { 0.20f, 0.72f } }, { 0.48f, 0.82f }, 1.5f * t); both({ { 0.54f, 0.22f }, { 0.84f, 0.06f }, { 0.94f, -0.28f }, { 0.74f, -0.16f }, { 0.58f, -0.02f } }, { 0.72f, 0.0f }, t);
    both({ { 0.06f, 0.10f }, { 0.44f, 0.20f }, { 0.47f, 0.10f }, { 0.12f, -0.02f } }, { 0.27f, 0.09f }, 1.3f * t); both({ { 0.48f, 0.02f }, { 0.50f, -0.32f }, { 0.34f, -0.62f }, { 0.22f, -0.44f }, { 0.34f, -0.26f }, { 0.22f, -0.10f } }, { 0.40f, -0.24f }, t); both({ { 0.02f, -0.02f }, { 0.08f, -0.12f }, { 0.15f, -0.24f }, { 0.06f, -0.30f }, { 0.0f, -0.28f } }, { 0.05f, -0.19f }, 1.4f * t);
    both({ { 0.02f, -0.36f }, { 0.20f, -0.33f }, { 0.31f, -0.42f }, { 0.18f, -0.42f }, { 0.02f, -0.43f } }, { 0.16f, -0.385f }, t); Badge(b, paint, at, n, { { -0.26f, -0.60f }, { -0.14f, -0.55f }, { 0.14f, -0.55f }, { 0.26f, -0.60f }, { 0.14f, -0.88f }, { 0, -0.96f }, { -0.14f, -0.88f } }, { 0, -0.72f }, t); for (int k = -2; k <= 2; k++) Drawn(b, paint, at, n, { { 0.055f * (float)k, -0.445f }, { 0.055f * (float)k, -0.515f } }, [](float u) { return 0.021f * (1.2f - u); }, t);
}
inline void BuildSamurai(Builder& b, const Hall& h)
{
    static const Armour suit = MakeArmour(0.0098f);
    SalonShell(b, h, pCeiling); BuildFloor(b, h);
    const Tray t = SamuraiTray(h); const float C = h.cornice; for (const Run& r : SamuraiRuns(h)) Strip(b, r);
    PaperCeiling(b, t, C + t.deep - 0.005f, sPaper, pWood, 4, 5, sSun);
    // Heavy beams across, on brackets.
    for (int k = 0; k <= h.bays; k++) { const float z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.12f), h.zB - 0.12f); if (z > t.z0 + 0.1f && z < t.z1 - 0.1f) { for (int e = -1; e <= 1; e += 2) Bar(b, pWood, V3((float)e * h.hw, C - 0.075f, z), V3((float)e * (t.x + 0.02f), C - 0.075f, z), 0.17f, 0.15f); } else Bar(b, pWood, V3(-h.hw, C - 0.075f, z), V3(h.hw, C - 0.075f, z), 0.17f, 0.15f); }
    for (int k = 0; k < 4; k++) { const std::vector<V3> c = TrayPath(t, C - 0.035f, 0.06f); Bar(b, pWood, c[(size_t)k], c[(size_t)((k + 1) % 4)], 0.12f, 0.09f); }
    { const V3 c = SamuraiLamp(h) + V3(0, -0.12f, 0); SilkLantern(b, c, 0.34f, 0.24f, 0.10f, pLampA, pDark, sLace, C + t.deep, 7, sInk, 4); }
    const Round w = SamuraiWindow(h); const Frame R = RightWall(h), L{ V3(-h.hw, 0, 0), V3(0, 0, -1), V3(1, 0, 0) };
    auto shoji = [&](const Frame& f, float s0, float s1, float y0, float y1) { Flat(b, sPaper, f, s0, s1, y0, y1, 0.012f, 0.16f); Moulded(b, pWood, f, s0 - 0.01f, s1 + 0.01f, y0 - 0.01f, y1 + 0.01f, 0.045f, 0.045f); const int nx = std::max(2, (int)std::lround((s1 - s0) / 0.24f)), ny = std::max(3, (int)std::lround((y1 - y0) / 0.30f)); for (int k = 1; k < nx; k++) { const float s = Mix(s0, s1, (float)k / nx); Bar(b, pWood, f.At(s, y0, 0.022f), f.At(s, y1, 0.022f), 0.013f, 0.018f, f.n); } for (int k = 1; k < ny; k++) { const float y = Mix(y0, y1, (float)k / ny); Bar(b, pWood, f.At(s0, y, 0.023f), f.At(s1, y, 0.023f), 0.013f, 0.018f, f.n); } };
    for (int side = -1; side <= 1; side += 2)
    {
        const Frame f = SideWall(h, side); const float sd = (float)side; Boxed(b, pWood, f, h.zF, h.zB, C - 0.17f, C, 0, 0.055f);
        for (int k = 0; k <= h.bays; k++) { const float z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.09f), h.zB - 0.09f), y0 = h.FloorAt(sd * h.hw, z - 0.09f); Boxed(b, pWood, f, z - 0.085f, z + 0.085f, y0 - 0.02f, C, 0, 0.105f); Bar(b, pWood, V3(sd * (h.hw - 0.10f), C - 0.44f, z), V3(sd * (h.hw - 0.42f), C - 0.13f, z), 0.075f, 0.085f); }
        for (int k = 0; k < h.bays; k++)
        {
            const float a = h.zF + (float)k * h.bay + 0.10f, e = h.zF + (float)(k + 1) * h.bay - 0.10f, y0 = h.FloorAt(sd * h.hw, e) + 0.02f, y1 = y0 + 0.52f; Boxed(b, pWood, f, a, e, y1, y1 + 0.060f, 0, 0.050f); const int n = 5; for (int q = 0; q < n; q++) { const float s0 = Mix(a, e, (float)q / n) + 0.004f, s1 = Mix(a, e, (float)(q + 1) / n) - 0.004f; Boxed(b, pWood, f, s0, s1, y0, y1, 0, 0.022f); }
            if (k == 3) { shoji(f, a + 0.05f, e - 0.05f, y1 + 0.14f, C - 0.28f); continue; }
            if (side > 0 && w.z > a && w.z < e) continue;
            // A grille of thin battens under the ceiling, and a rail.
            const float r0 = C - 0.66f, r1 = C - 0.26f; Boxed(b, pWood, f, a, e, r0 - 0.05f, r0, 0, 0.045f); Boxed(b, pWood, f, a, e, r1, r1 + 0.04f, 0, 0.045f); const int gn = std::max(8, (int)((e - a) / 0.060f)); for (int q = 0; q <= gn; q++) { const float s = Mix(a, e, (float)q / gn); Bar(b, pWood, f.At(s, r0, 0.024f), f.At(s, r1, 0.024f), 0.016f, 0.022f, f.n); } Bar(b, pWood, f.At(a, 0.5f * (r0 + r1), 0.030f), f.At(e, 0.5f * (r0 + r1), 0.030f), 0.020f, 0.020f, f.n);
        }
    }
    // Right: the window on bamboo, a shelf with the maple and swords.
    MoonDoor(b, R, w, pWood, pDark); { auto chord = [](float q) { return std::sqrt(Max(1 - q * q, 0.0f)); }; auto bar = [&](float x0, float y0, float x1, float y1) { Bar(b, pWood, R.At(w.z + w.r * x0, w.y + w.r * y0, 0.055f), R.At(w.z + w.r * x1, w.y + w.r * y1, 0.055f), 0.024f, 0.026f, R.n); }; for (float q : { -0.36f, 0.36f }) bar(q, -chord(q), q, chord(q)); for (float q : { -0.42f, 0.42f }) bar(-chord(q), q, chord(q), q); }
    {
        const float a = h.zF + 2 * h.bay + 0.12f, e = h.zF + 3 * h.bay - 0.12f, y0 = h.FloorAt(h.hw - 0.3f, e + 0.1f), y1 = y0 + 0.64f, m = 0.5f * (a + e); LacquerTable(b, R, a + 0.05f, e - 0.05f, y0, y1, 0.36f); MapleTree(b, R.At(m, y1, 0.19f), 0.92f);
        WarBanner(b, L, -(h.zF + 1.5f * h.bay), h.FloorAt(-h.hw, h.zF + 2 * h.bay) + 0.66f, C - 0.76f, 0.40f, 2);
        // Five swords on the left wall.
        const float s = -(h.zF + 2.5f * h.bay), q0 = h.FloorAt(-h.hw, h.zF + 3 * h.bay) + 0.78f, q1 = Min(q0 + 1.05f, C - 0.40f); for (int c = -1; c <= 1; c += 2) Boxed(b, pWood, L, s + 0.36f * (float)c - 0.030f, s + 0.36f * (float)c + 0.030f, q0 - 0.06f, q1 + 0.10f, 0, 0.026f); for (float y : { q0 - 0.09f, q1 + 0.10f }) Boxed(b, pWood, L, s - 0.50f, s + 0.50f, y, y + 0.045f, 0, 0.040f);
        const int cords[5] = { sInk, sLace, sWhite, sInk, sLace }, sheaths[5] = { sPlate, sSilk, sPlate, sSun, sPlate }; for (int k = 0; k < 5; k++) { const float y = Mix(q0, q1, (float)k / 4); for (int c = -1; c <= 1; c += 2) Rod(b, pWood, { L.At(s + 0.36f * (float)c, y - 0.018f, 0.02f), L.At(s + 0.36f * (float)c, y - 0.030f, 0.060f), L.At(s + 0.36f * (float)c, y - 0.010f, 0.092f), L.At(s + 0.36f * (float)c, y + 0.014f, 0.096f) }, 0.009f, 7); Katana(b, L.At(s - 0.60f, y, 0.060f), L.At(s + 0.60f, y, 0.060f), V3(0, -0.55f, 0), 1.05f, sheaths[k], cords[k]); }
    }
    // The armour on its dais, by the screen on the left; on the right a rack of spears and a lamp.
    {
        const V3 p(-h.hw + 0.60f, h.floor, h.zF + 1.42f); const float k = Min(0.92f, (C - 0.24f - h.floor - 0.22f) / 2.12f); for (int j = 0; j < 2; j++) { Dab(b, j ? sSilk : pWood); Block(b, p + V3(0, 0.055f + 0.11f * (float)j, 0), V3(0.40f - 0.05f * (float)j, 0.055f, 0.40f - 0.05f * (float)j), 0.012f, 4); }
        const Placed at = Facing(p + V3(0, 0.22f, 0), Norm(V3(0.9f, 0, 0.9f)), k); Set(b, sPlate, suit.plate, at); Set(b, sLace, suit.lace, at); Set(b, sGold, suit.gold, at); Set(b, sPlate, suit.helm, at); Set(b, sMask, suit.mask, at); Set(b, sSilk, suit.cloth, at); { std::vector<V3> q; for (int j = 0; j < 40; j++) { const float a = 2 * kPi * (float)j / 40; q.push_back(at.P(V3(0.208f * std::cos(a), 0.985f, 0.178f * std::sin(a)))); } for (float d : { -0.016f, 0.0f, 0.016f }) { std::vector<V3> r = q; for (V3& p2 : r) p2.y += d; Rod(b, sLace, r, 0.0115f * k, 8, true); } } Katana(b, at.P(V3(0.30f, 0.62f, -0.42f)), at.P(V3(0.215f, 1.03f, 0.40f)), V3(0, -0.5f, 0), k, sPlate, sInk);
        const float x = h.hw - 0.24f; for (int j = 0; j < 3; j++) { const float z = h.zF + 0.95f + 0.26f * (float)j; const V3 a(x + 0.02f, h.floor + 0.03f, z), e(x + 0.13f, C - 0.34f, z); Rod(b, j == 1 ? sSun : sPlate, { a, Mix(a, e, 0.5f), e }, 0.0125f, 10); const V3 d = Norm(e - a); Dab(b, sSteel); if (j == 1) { Spike(b, e, e + d * 0.24f, 0.020f, 0.0015f, 4, 3); } else { Spike(b, e, e + d * 0.20f, 0.017f, 0.0015f, 4, 3); for (int c = -1; c <= 1; c += 2) { Spike(b, e + d * 0.02f, e + d * 0.05f + V3(0, 0, 0.085f * (float)c), 0.010f, 0.007f, 6); Spike(b, e + d * 0.05f + V3(0, 0, 0.085f * (float)c), e + d * 0.115f + V3(0, 0, 0.095f * (float)c), 0.007f, 0.001f, 6); } } Dab(b, sGold); b.Lathe(e, { { 0.013f, 0.01f }, { 0.018f, 0.0f }, { 0.018f, -0.05f }, { 0.013f, -0.06f } }, 14); Rod(b, sLace, { e - d * 0.08f, e - d * 0.10f + V3(-0.03f, -0.05f, 0), e - d * 0.10f + V3(-0.035f, -0.16f, 0) }, 0.010f, 6); }
        for (float y : { h.floor + 0.06f, h.floor + 1.05f }) Bar(b, pWood, V3(x + 0.01f, y, h.zF + 0.80f), V3(x + 0.01f, y, h.zF + 1.62f), 0.05f, 0.10f);
    }
    for (const V3& p : SamuraiWallLamps(h)) { const float sd = p.x < 0 ? 1.0f : -1.0f; Bar(b, pWood, V3(-sd * (h.hw - 0.09f), p.y + 0.30f, p.z), V3(p.x + sd * 0.05f, p.y + 0.30f, p.z), 0.035f, 0.040f); PaperStand(b, p - V3(0, 0.36f, 0), pLampA, 0.080f, 0.60f); }
    for (const V3& p : SamuraiStands(h)) PaperStand(b, p, pLampA);
    // Behind: the rising sun between paper screens.
    { const Frame f = RearWall(h); const float y0 = LastRow(h) + 0.02f, X = Min(3.1f, h.hw - 0.55f); Boxed(b, pWood, f, -h.hw, h.hw, C - 0.17f, C, 0, 0.055f); Boxed(b, pWood, f, -h.hw, h.hw, y0 + 0.52f, y0 + 0.58f, 0, 0.050f); for (int k = 0; k < 18; k++) { const float a = Mix(-h.hw, h.hw, (float)k / 18) + 0.004f, e = Mix(-h.hw, h.hw, (float)(k + 1) / 18) - 0.004f; Boxed(b, pWood, f, a, e, y0, y0 + 0.52f, 0, 0.022f); } for (int e = -1; e <= 1; e += 2) { const float a = (float)e * 1.18f, c = (float)e * X; shoji(f, Min(a, c), Max(a, c), y0 + 0.66f, C - 0.28f); Boxed(b, pWood, f, (float)e * 1.10f - 0.05f, (float)e * 1.10f + 0.05f, y0, C - 0.17f, 0, 0.080f); } WarBanner(b, f, 0, y0 + 0.74f, C - 0.40f, 0.88f, 1); }
    // The front: posts and a beam of dark timber round the screen, red walls and banners beside it.
    {
        const Frame f = FrontWall(h); const float in = h.open + 0.40f, y0 = h.floor + NeonStage(h), top = C - 0.12f;
        for (int e = -1; e <= 1; e += 2)
        {
            const float sd = (float)e, a = sd * in, c = sd * h.hw; Flat(b, pWall, f, Min(a, c), Max(a, c), y0 - 0.1f, top, 0.004f, 0.10f); for (float x : { in, h.hw - 0.09f }) Boxed(b, pWood, f, sd * x - 0.085f, sd * x + 0.085f, y0 - 0.02f, top, 0, 0.150f);
            const float room = h.hw - in - 0.30f, w = Min(0.36f, 0.42f * room), y1 = top - 0.52f; if (w > 0.12f) WarBanner(b, f, sd * (in + 0.5f * (h.hw - in)), Max(y0 + 0.75f, y1 - 4.6f * w), y1, w, e < 0 ? 0 : 1); Boxed(b, pWood, f, Min(a, c), Max(a, c), top - 0.26f, top - 0.18f, 0, 0.06f);
        }
        Boxed(b, pWood, f, -h.hw, h.hw, top - 0.02f, C, 0, 0.18f); Boxed(b, pWood, f, -in, in, h.top + 0.30f, h.top + 0.42f, 0, 0.12f);
    }
}
inline void SamuraiSeat(const SeatKit& k) { k.Piping(sSun, 0.0068f); k.Cups(sGold); WarMask(k.b, pEmblem, k.OnShell(0.365f, 0.118f), k.Behind(), 0.0040f); }
inline std::vector<Glow> SamuraiGlows(const Hall& h)
{
    std::vector<Glow> g; Shine(g, LookOf(ThemeSamurai), SamuraiRuns(h), 0.85f, 1.0f); const Tray t = SamuraiTray(h); const V3 warm(1.0f, .55f, .21f);
    for (int e = -1; e <= 1; e += 2) for (int j = 0; j < 4; j++) g.push_back({ V3((float)e * 0.75f * t.x, h.cornice + t.deep - 0.09f, Mix(t.z0, t.z1, ((float)j + 0.5f) / 4)), V3(0, -1, 0), 0.55f, 0.7f, warm * 0.85f });
    for (int e = -1; e <= 1; e += 2) { const float X = Min(3.1f, h.hw - 0.55f), y = Mix(LastRow(h) + 0.6f, h.cornice - 0.2f, 0.5f); g.push_back({ V3((float)e * 0.5f * (1.18f + X), y, h.zB - 0.08f), V3(0, 0, -1), 0.80f, 0.8f, warm * 0.42f }); g.push_back({ V3((float)e * (h.hw - 0.08f), y, h.zF + 3.5f * h.bay), V3(-(float)e, 0, 0), 0.80f, 0.8f, warm * 0.42f }); }
    const Round w = SamuraiWindow(h); g.push_back({ V3(h.hw - 0.05f, w.y, w.z), V3(-1, 0, 0), 1.3f, 0.6f, V3(1.0f, .50f, .20f) * 0.50f }); g.push_back({ V3(-h.hw + 1.35f, h.cornice - 0.12f, h.zF + 2.1f), Norm(V3(-0.55f, -1, -0.45f)), 0.045f, 0, warm * 15.0f }); g.push_back({ V3(-h.hw + 1.0f, h.cornice - 0.10f, h.zF + 2.5f * h.bay), Norm(V3(-0.7f, -1, 0)), 0.030f, 0, warm * 5.0f }); g.push_back({ V3(h.hw - 0.9f, h.cornice - 0.10f, h.zF + 2.5f * h.bay), Norm(V3(0.6f, -1, 0)), 0.030f, 0, warm * 5.0f }); g.push_back({ V3(-h.hw + 1.0f, h.cornice - 0.10f, h.zF + 1.4f * h.bay), Norm(V3(-0.7f, -1, 0)), 0.025f, 0, warm * 4.0f });
    return g;
}
inline Mirrors SamuraiMirrors(const Hall& h) { const Round w = SamuraiWindow(h); const V3 c = SamuraiLamp(h); return { { { 0, 0, 0, 0 }, { h.zF + 3 * h.bay + 0.2f, h.zB - 0.2f, LastRow(h) + 0.7f, h.cornice - 0.3f }, { w.z - w.r, w.z + w.r, w.y - w.r, w.y + w.r }, { c.x, c.y - 0.1f, c.z, 0.34f } } }; }
inline Texel SamuraiCarpetTexel(float u, float v)
{
    // Waves of three rings on a deep red.
    const float n = 6; float best = 0; for (int k = -1; k <= 1 && best == 0; k++) for (int i = -1; i <= 1; i++) { const float row = std::floor(2 * n * v) + (float)k, cy = row / (2 * n), off = std::fmod(std::fabs(row), 2.0f) * 0.5f, cx = (std::floor(n * u) + (float)i + off + 0.5f) / n, r = std::hypot(u - cx, v - cy) * n; if (v - cy < 0 || r > 0.5f) continue; best = 1; for (float q : { 0.47f, 0.33f, 0.19f }) if (std::fabs(r - q) < 0.020f) best = 2; if (best > 0) break; }
    const float tuft = TileNoise(u * 420, v * 420, 420, 420, 8301), soft = TileFbm(u, v, 12, 12, 4, 8303); const V3 c = best > 1.5f ? V3(.105f, .034f, .018f) : V3(.060f, .0052f, .0046f); return { c * ((0.70f + 0.50f * tuft) * (0.78f + 0.44f * soft)), 0.5f, 0.25f + 0.5f * tuft };
}
inline Texel BambooTexel(float u, float v)
{
    // Lit paper with a red sun on it, and the shadow of bamboo. (v runs down.)
    const float y = 1 - v, fibre = 0.86f + 0.28f * Fbm3(V3(u * 60, y * 26, 0), 4, 8311), d = std::hypot(u - 0.52f, y - 0.55f); V3 c = V3(1.05f, .60f, .235f) * (fibre * (1.0f - 0.55f * Smooth(0.15f, 0.62f, std::hypot(u - 0.5f, y - 0.5f)))); c = Mix(c, V3(.92f, .040f, .016f) * fibre, Smooth(0.262f, 0.256f, d));
    float ink = 0; for (int k = 0; k < 9; k++)
    {
        const float x0 = 0.03f + 0.118f * (float)k + 0.05f * (Hash01(k, 8351) - 0.5f), lean = 0.10f * (Hash01(k, 8353) - 0.5f), x = u - x0 - lean * y * y, w = 0.0050f + 0.0075f * Hash01(k, 8355), seg = 0.115f + 0.05f * Hash01(k, 8357), q = Frac(y / seg + Hash01(k, 8359)), node = Smooth(0.05f, 0.0f, Min(q, 1 - q)); if (std::fabs(x) < w * (1 + 0.28f * node)) ink = Max(ink, 1 - 0.30f * Smooth(0.0f, 1.0f, node * (q < 0.5f ? 1.0f : 0.0f)));
        // Leaves in fans from some of the joints.
        for (int j = 0; j < 5; j++) { const float yy = (0.40f + 0.145f * (float)j + 0.09f * Hash01(k, j, 8361)), xx = x0 + lean * yy * yy, sd = Hash01(k, j, 8363) < 0.5f ? -1.0f : 1.0f; for (int l = 0; l < 5; l++) { const float a = -0.35f - 0.42f * (float)l + 0.25f * (Hash01(k * 8 + l, j, 8365) - 0.5f), len = 0.085f + 0.050f * Hash01(k * 8 + l, j, 8367), bx = xx + sd * 0.032f, by = yy + 0.018f, ex = sd * std::cos(a), ey = std::sin(a), px = u - bx, py = y - by, t = (px * ex + py * ey) / len, o = std::fabs(px * ey - py * ex); if (t > 0 && t < 1 && o < 0.0072f * std::sin(kPi * std::pow(t, 0.6f))) ink = 1; } }
    }
    if (y < 0.07f + 0.07f * Noise3(V3(u * 30, 1, 0), 8371)) ink = 1; c = Mix(c, c * 0.10f, 0.92f * ink); return { c * 0.95f, 0.5f, 0 };
}
} // namespace lux
