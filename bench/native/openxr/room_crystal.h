#pragma once

// The crystal cinema (XHALLS.md): a salon (room_salon.h) of violet marble under the dungeon's
// ribbed vaults (room_dungeon.h), its ribs and columns in gold; clusters of quartz with a light
// in them on gold stands, a ball of crystal, and a chandelier of hanging points.

namespace lux
{
enum CrystalPaint { cViolet = pFirst, cIce, cRose, cClear, cBall, cStitch, cGlass, cEmblemGlow };
inline Look CrystalLook()
{
    std::vector<Paint> p((size_t)cEmblemGlow + 1); const V3 gold(1.75f, 1.14f, .44f);
    p[pBlack] = Matt(V3(.006f, .006f, .007f), 0.4f); p[pCarpet] = Made(Veined, V3(.105f, .088f, .135f), 0.62f); p[pCarpet].metal = V3(.42f, .34f, .56f); p[pSeat] = Made(Hide, V3(.330f, .275f, .270f), 0.70f, 0, 3, 0.36f); p[pNosing] = LightOf(V3(1.25f, .74f, .36f)); p[pStep] = LightOf(V3(1.2f, .70f, .34f));
    p[pCase] = Made(Hide, V3(.200f, .160f, .160f), 0.60f, 0, 3, 0.36f); p[pWall] = Made(Veined, V3(.215f, .165f, .300f), 0.58f); p[pWall].metal = V3(.90f, .78f, 1.10f); p[pCeiling] = p[pWall]; p[pMetal] = MetalOf(gold, 0.80f); p[pDark] = MetalOf(gold * 0.9f, 0.76f);
    p[pWaxen] = Made(Waxen, V3(.60f, .50f, .60f)); p[pWaxen].emit = V3(1.0f, .7f, 1.2f); p[pFlame] = LightOf(V3(5, 4, 7), Flaming); p[pLampA] = LightOf(V3(1.5f, 1.0f, 2.4f)); p[pLampB] = LightOf(V3(2.2f, 1.7f, 2.9f)); p[pLine] = LightOf(V3(1.15f, .50f, 2.8f)); p[pLine2] = LightOf(V3(2.4f, 1.42f, .68f));
    p[pCloth] = Made(Fabric, V3(.040f, .029f, .060f), 0.34f, 0.9f); p[pCloth2] = p[pCloth]; p[pStone] = Made(Veined, V3(.285f, .225f, .390f), 0.66f); p[pStone].metal = V3(.95f, .84f, 1.15f); p[pWood] = MetalOf(gold, 0.78f); p[pTrim] = MetalOf(gold, 0.82f); p[pEmblem] = p[pTrim];
    auto quartz = [](const V3& emit, const V3& other) { Paint q = Made(Gemlike, V3(.05f, .05f, .05f), 0.96f); q.emit = emit * 2.6f; q.metal = other * 2.6f; return q; };
    p[cViolet] = quartz(V3(.78f, .34f, 1.45f), V3(1.10f, .58f, 1.25f)); p[cIce] = quartz(V3(.42f, .62f, 1.45f), V3(.80f, .62f, 1.40f)); p[cRose] = quartz(V3(1.20f, .46f, 1.10f), V3(.62f, .50f, 1.40f)); p[cClear] = quartz(V3(.86f, .74f, 1.22f), V3(1.15f, .92f, 1.10f)); p[cBall] = quartz(V3(.60f, .50f, 1.15f), V3(.95f, .60f, 1.20f));
    p[cStitch] = Made(Fabric, V3(.200f, .160f, .160f), 0.3f, 0.2f); p[cGlass] = Matt(V3(.03f, .025f, .045f), 0.95f); p[cEmblemGlow] = LightOf(V3(1.7f, 1.05f, 1.05f));
    Look l = Basic(p); l.is[Carved] = pTrim; l.is[Rock] = pWall; l.is[Lattice] = pWall;
    l.wall = V3(.200f, .145f, .290f); l.up = V3(.290f, .220f, .400f); l.down = V3(.110f, .085f, .150f); l.cove = V3(.60f, .28f, 1.40f); l.left = V3(.30f, .16f, .62f); l.right = V3(.30f, .16f, .62f); l.ring = V3(1.3f, 1.0f, 1.8f);
    l.air = V3(.070f, .050f, .120f); l.thick = 0.005f; l.toe = 0.016f; l.gain = 1.12f; l.line = V3(1.0f, .62f, .32f); l.edge = V3(.034f, .021f, .0105f);
    return l;
}
// ------------------------------------------------------------------- the layout
struct Gems { V3 at; float stand, tall; uint32_t id; };       // a cluster on its stand
inline std::vector<Gems> CrystalStands(const Hall& h)
{
    std::vector<Gems> v; const float in = h.open + 0.62f;
    for (int e = -1; e <= 1; e += 2)
    {
        const float s = (float)e; v.push_back({ V3(s * (h.hw - 0.62f), h.floor, h.zF + 1.60f), 0.66f, 1.36f, (uint32_t)(9100 + e) });
        if (h.hw - 1.35f > in) v.push_back({ V3(s * 0.5f * (in + h.hw - 1.15f), h.floor, h.zF + 0.62f), 0.40f, 0.82f, (uint32_t)(9200 + e) });
        const float x = s * (h.hw - 0.50f), z = h.zF + 3.0f * h.bay - 0.62f; v.push_back({ V3(x, h.FloorAt(x, z - 0.2f), z), 0.52f, 0.78f, (uint32_t)(9300 + e) });
        v.push_back({ V3(s * (h.hw - 0.52f), LastRow(h), h.zB - 0.55f), 0.50f, 1.05f, (uint32_t)(9400 + e) });
    }
    return v;
}
inline V3 CrystalBall(const Hall& h) { const float x = h.hw - 0.46f, z = BayMiddle(h, 1); return V3(x, h.FloorAt(x, z), z); }
struct Points { V3 c; float R, drop; };
inline Points CrystalPoints(const Hall& h) { const float z = Mix(h.zF, h.zB, 0.44f), y = h.apex - 0.46f; return { V3(0, y, z), 1.08f, Min(1.02f, Max(y - SightLine(h, z) - 0.22f, 0.34f)) }; }
inline void CrystalLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear(); h.spots.clear(); h.flames.clear();
    const Points c = CrystalPoints(h); h.lamps.push_back({ c.c - V3(0, 0.45f * c.drop, 0), 1.15f });
    for (const Gems& g : CrystalStands(h)) h.lamps.push_back({ g.at + V3(g.at.x < 0 ? 0.10f : -0.10f, g.stand + 0.55f * g.tall, 0.05f), 0.30f * g.tall + 0.06f });
    h.lamps.push_back({ CrystalBall(h) + V3(0, 1.16f, 0), 0.20f });
}
inline std::vector<Run> CrystalRuns(const Hall& h)
{
    std::vector<Run> r; const float y = WindowOf(h).y0 - 0.44f; for (int e = -1; e <= 1; e += 2) { const Frame f = SideWall(h, e); r.push_back(LineOf(pLine, { f.At(h.zF + 0.10f, y, 0), f.At(h.zB - 0.06f, y, 0) }, false, f.n, 0.010f, 0.18f, 0.06f)); }
    const Frame f = RearWall(h); r.push_back(LineOf(pLine, { f.At(-h.hw + 0.06f, y, 0), f.At(h.hw - 0.06f, y, 0) }, false, f.n, 0.010f, 0.18f, 0.06f)); return r;
}
// ------------------------------------------------------------------- quartz
// A point of quartz: six faces of unequal width, and a tip of six more, off its middle.
inline void Quartz(Builder& b, int paint, const V3& base, const V3& dir, float r, float len, uint32_t id, float tip = 0.24f, bool both = false)
{
    const V3 d = Norm(dir), s = Norm(Cross(d, std::fabs(d.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), t = Cross(d, s); const float turn = 6.28f * Hash01(id, 1); float an[6], rr[6], cut[6];
    for (int k = 0; k < 6; k++) { an[k] = turn + kPi / 3 * ((float)k + 0.42f * (Hash01(id, k, 2) - 0.5f)); rr[k] = r * (0.90f + 0.20f * Hash01(id, k, 3)); cut[k] = len * (1 - tip * (0.62f + 0.62f * Hash01(id, k, 4))); }
    const float foot = both ? len * 0.16f : 0; auto at = [&](int k, float y, float w) { k %= 6; return base + d * y + (s * std::cos(an[k]) + t * std::sin(an[k])) * (rr[k] * w); };
    const V3 top = base + d * len + (s * (Hash01(id, 5) - 0.5f) + t * (Hash01(id, 6) - 0.5f)) * (0.55f * r), mid = base + d * (0.5f * len);
    auto face = [&](const V3& a, const V3& c, const V3& e, const V3& g) { const V3 o = (a + c + e + g) * 0.25f; b.Surface(1, 1, [&](float u, float v) { return Mix(Mix(a, c, u), Mix(g, e, u), v); }, [&](float u, float v) { return P2{ u, Mix(Dot(Mix(a, c, u) - base, d), Dot(Mix(g, e, u) - base, d), v) / len }; }, [&](const V3&) { const V3 q = o - mid; return q - d * (0.6f * Dot(q, d)); }); };
    Dab(b, paint); for (int k = 0; k < 6; k++)
    {
        const V3 a0 = at(k, foot, 0.90f), a1 = at(k + 1, foot, 0.90f), c0 = at(k, cut[k], 0.98f), c1 = at(k + 1, cut[(k + 1) % 6], 0.98f); face(a0, a1, c1, c0); face(c0, c1, Mix(top, c1, 0.02f), Mix(top, c0, 0.02f));
        if (both) face(Mix(base, a0, 0.02f), Mix(base, a1, 0.02f), a1, a0);
    }
}
inline void Cluster(Builder& b, const V3& at, float R, float tall, uint32_t id, float lean = 0)
{
    // The tallest in the middle, the others leaning out, small ones round the foot.
    const int hue[5] = { cViolet, cClear, cIce, cViolet, cRose }; Quartz(b, cClear, at - V3(0, 0.05f, 0), V3(0.05f + lean, 1, 0.03f), 0.105f * tall, tall, id, 0.20f);
    const int n = 26; for (int k = 0; k < n; k++)
    {
        const float q = ((float)k + 0.5f) / n, a = 2.39996f * (float)k + Hash01(id, k, 11), out = R * std::sqrt(q) * 0.92f, l = tall * (0.86f - 0.66f * std::pow(q, 0.72f)) * (0.78f + 0.42f * Hash01(id, k, 12)); const V3 o(std::cos(a), 0, std::sin(a));
        Quartz(b, hue[Hash(id, (uint32_t)k, 13) % 5], at + o * out - V3(0, 0.05f, 0), V3(0, 1, 0) + o * (0.10f + 0.62f * q + 0.18f * (Hash01(id, k, 14) - 0.5f)), l * (0.115f + 0.045f * Hash01(id, k, 15)), l, Hash(id, (uint32_t)k, 16), 0.26f);
    }
}
// A stand of gold: a dish on a ring of arched ribs round dark glass, on a round foot.
inline void GemStand(Builder& b, const V3& at, float r, float tall)
{
    Dab(b, pTrim); b.Lathe(at, { { 0.001f, tall }, { 0.90f * r, tall }, { 0.93f * r, tall + 0.022f }, { r, tall + 0.022f }, { 1.03f * r, tall + 0.006f }, { 1.03f * r, tall - 0.030f }, { 0.95f * r, tall - 0.046f }, { 0.90f * r, tall - 0.075f }, { 0.55f * r, tall - 0.080f } }, 56);
    b.Lathe(at, { { 0.62f * r, 0.085f }, { 0.80f * r, 0.075f }, { 0.86f * r, 0.055f }, { 0.86f * r, 0.030f }, { 0.94f * r, 0.024f }, { 0.94f * r, 0.0f } }, 56); Dab(b, cGlass); b.Lathe(at, { { 0.60f * r, tall - 0.07f }, { 0.52f * r, 0.5f * tall }, { 0.60f * r, 0.08f } }, 48);
    const int n = 10; for (int k = 0; k < n; k++)
    {
        const float a = 2 * kPi * (float)k / n, e = kPi / n; auto P = [&](float w, float q, float y) { return at + V3(w * r * std::cos(a + q), y, w * r * std::sin(a + q)); };
        for (int s = -1; s <= 1; s += 2) { std::vector<V3> p; for (int j = 0; j <= 16; j++) { const float t = (float)j / 16; p.push_back(P(Mix(0.70f, 0.90f, t * t), (float)s * e * std::pow(t, 2.6f), Mix(0.07f, tall - 0.07f, t))); } Rod(b, pTrim, p, 0.0105f, 8); }
        if (k % 2 == 0) { Dab(b, pLine2); const std::vector<V3> p{ P(0.60f, e, 0.12f), P(0.545f, e, 0.5f * tall), P(0.60f, e, tall - 0.12f) }; b.Tube(p, false, 0.004f, 6); }
    }
}
inline void PointChandelier(Builder& b, const Hall& h, const Points& c)
{
    auto ring = [&](float R, float y, float w, float t) { std::vector<P2> p{ { R + w, y + t }, { R + w + 0.008f, y }, { R + w, y - t }, { R - w, y - t }, { R - w - 0.008f, y }, { R - w, y + t }, { R + w, y + t } }; Dab(b, pTrim); b.Lathe(c.c, p, 96); Dab(b, pLine2); std::vector<V3> l; for (int k = 0; k < 96; k++) { const float a = 2 * kPi * (float)k / 96; l.push_back(c.c + V3((R + w + 0.008f) * std::cos(a), y, (R + w + 0.008f) * std::sin(a))); } b.Tube(l, true, 0.0045f, 6); };
    ring(c.R, 0, 0.030f, 0.042f); ring(0.62f * c.R, 0.10f, 0.022f, 0.026f); ring(0.30f * c.R, 0.17f, 0.020f, 0.022f);
    for (int k = 0; k < 8; k++) { const float a = 2 * kPi * (float)k / 8; const V3 o(std::cos(a), 0, std::sin(a)); std::vector<V3> p; for (int j = 0; j <= 14; j++) { const float t = (float)j / 14; p.push_back(c.c + o * (c.R * (1 - 0.94f * t)) + V3(0, 0.03f + 0.27f * std::sin(0.5f * kPi * t), 0)); } Rod(b, pTrim, p, 0.0095f, 8); }
    Dab(b, pTrim); b.Lathe(c.c, { { 0.012f, h.apex - c.c.y }, { 0.012f, 0.36f }, { 0.075f, 0.33f }, { 0.085f, 0.28f }, { 0.05f, 0.24f }, { 0.001f, 0.22f } }, 28);
    // The points: each hangs from its ring, the longest in the middle.
    struct Tier { float r, y, l0, l1, w; int n; }; uint32_t id = 9501; const int hue[4] = { cClear, cViolet, cClear, cIce };
    for (const Tier& t : { Tier{ 1.0f, -0.04f, 0.26f, 0.44f, 0.028f, 34 }, Tier{ 0.80f, 0.02f, 0.32f, 0.52f, 0.027f, 26 }, Tier{ 0.62f, 0.07f, 0.44f, 0.66f, 0.030f, 22 }, Tier{ 0.44f, 0.12f, 0.56f, 0.80f, 0.031f, 16 }, Tier{ 0.27f, 0.15f, 0.72f, 0.96f, 0.034f, 10 }, Tier{ 0.10f, 0.20f, 0.95f, 1.12f, 0.038f, 4 }, Tier{ 0.0f, 0.22f, 1.22f, 1.22f, 0.052f, 1 } })
        for (int k = 0; k < t.n; k++) { const float a = 2 * kPi * ((float)k + 0.3f * Hash01(++id, 1)) / t.n, l = c.drop * Mix(t.l0, t.l1, Hash01(id, 2)); const V3 p = c.c + V3(t.r * c.R * std::cos(a), t.y - 0.02f, t.r * c.R * std::sin(a)); Dab(b, pTrim); Spike(b, p + V3(0, 0.05f, 0), p - V3(0, 0.02f, 0), 0.006f, 0.012f, 8); Quartz(b, hue[k % 4], p - V3(0, 0.012f, 0), V3(0, -1, 0), t.w * (0.85f + 0.3f * Hash01(id, 3)), l, id, 0.34f, true); }
}
inline void BuildCrystal(Builder& b, const Hall& h)
{
    BuildDungeonShell(b, h, { 0, false, false, false }); VaultFront(b, h, pTrim); BuildFloor(b, h);
    for (const Run& r : CrystalRuns(h)) Strip(b, r);
    PointChandelier(b, h, CrystalPoints(h));
    // Gold rods up both sides of every column, and a band under its capital.
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k <= h.bays; k++) { const float sd = (float)side, z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.16f), h.zB - 0.20f), x = sd * (h.hw - 0.13f), y0 = h.FloorAt(x - sd * 0.2f, z - 0.30f), y1 = Springing(h) - 0.36f; for (float a : { -1.05f, -0.52f, 0.0f, 0.52f, 1.05f }) { const V3 p(x - sd * 0.232f * std::cos(a), 0, z + 0.232f * std::sin(a)); if (p.z < h.zB - 0.01f && p.z > h.zF + 0.01f) Rod(b, pTrim, { p + V3(0, y0 + 0.22f, 0), p + V3(0, 0.5f * (y0 + y1), 0), p + V3(0, y1 + 0.03f, 0) }, 0.0125f, 10); } Dab(b, pTrim); for (float y : { y0 + 0.24f, y1 }) b.Lathe(V3(x, y, z), { { 0.225f, 0.045f }, { 0.262f, 0.038f }, { 0.270f, 0.0f }, { 0.262f, -0.038f }, { 0.225f, -0.045f } }, 40); }
    for (const Gems& g : CrystalStands(h)) { const float r = 0.17f + 0.15f * g.tall; GemStand(b, g.at, r, g.stand); Cluster(b, g.at + V3(0, g.stand, 0), 0.86f * r, g.tall, g.id); }
    // Dark velvet in every niche and beside the screen.
    const Lancet w = WindowOf(h); for (int side = -1; side <= 1; side += 2) for (int k = 0; k < h.bays; k++)
    {
        const Frame f = SideWall(h, side); const float z = BayMiddle(h, k); Drape(b, pCloth, Frame{ f.o - f.n * 0.205f, f.s, f.n }, z - w.r - 0.01f, z + w.r + 0.01f, w.y0, w.Top(0) + 0.02f, 0.0f, -1, 0, 0.022f);
        // A gold line round the arch, a shelf of crystals across it.
        std::vector<V3> p; for (const P2& q : w.Path()) p.push_back(f.At(z + 0.93f * q.a, q.b + 0.02f, -0.12f)); Rod(b, pTrim, p, 0.010f, 7, true);
        const float y = Mix(w.y0, w.spring, 0.60f); Boxed(b, pTrim, Frame{ f.o - f.n * 0.19f, f.s, f.n }, z - w.r + 0.02f, z + w.r - 0.02f, y - 0.018f, y + 0.006f, 0, 0.20f); const float room = w.Top(0.12f) - y; for (int q = 0; q < 5; q++) { const float s = z + (w.r - 0.12f) * (-0.95f + 0.475f * (float)q), l = Min(0.46f, 0.62f * room) * (q == 2 ? 1.0f : q % 2 ? 0.52f : 0.32f); const uint32_t id = 9601 + 40 * k + 8 * (side + 1) + q; Quartz(b, q == 2 ? cClear : q % 2 ? cViolet : cIce, f.At(s, y, -0.085f), V3(0.06f * (Hash01(id, 1) - 0.5f), 1, 0.10f * (Hash01(id, 2) - 0.5f)), 0.16f * l + 0.008f, l, id, 0.26f); }
    }
    {
        const Frame f = FrontWall(h); const float in = h.open + 0.30f, out = Min(in + 1.1f, h.hw - 0.40f), top = Min(h.top + 1.05f, BarrelAt(h, out) - 0.10f); for (int e = -1; e <= 1; e += 2) if (out - in > 0.3f) { const float a = (float)e * in, c = (float)e * out; Drape(b, pCloth, f, Min(a, c), Max(a, c), h.floor + NeonStage(h) + 0.06f, top, 0.05f, -1, 0, 0.045f); Rod(b, pTrim, { f.At(a - (float)e * 0.06f, top, 0.10f), f.At(c + (float)e * 0.06f, top, 0.10f) }, 0.018f, 12); }
        // Over the screen, a fan of points on a gold bar.
        const float y = h.top + 0.40f, room = h.apex - y - 0.25f; if (room > 0.5f) for (int k = -6; k <= 6; k++) { const float t = (float)k / 6, l = Min(1.0f, 0.78f * room) * (1 - 0.62f * std::fabs(t)); Quartz(b, k % 3 == 0 ? cClear : k % 2 ? cViolet : cIce, V3(0.62f * t, y - 0.03f, h.zF + 0.13f), V3(0.95f * t, 1, 0.05f), 0.095f * l + 0.012f, l, (uint32_t)(9801 + k), 0.24f); } Dab(b, pTrim); Block(b, V3(0, y - 0.02f, h.zF + 0.12f), V3(0.78f, 0.030f, 0.10f), 0.014f, 4);
    }
    // The ball, on a stand of its own, by the right wall.
    {
        const V3 p = CrystalBall(h); const float y = 0.92f, r = 0.215f; GemStand(b, p, 0.215f, y); Dab(b, pTrim); b.Lathe(p, { { 0.080f, y + 0.050f }, { 0.125f, y + 0.040f }, { 0.150f, y + 0.0f } }, 40);
        // Facets: a geodesic, each triangle flat.
        const float g = 1.618034f; std::vector<V3> v{ V3(-1, g, 0), V3(1, g, 0), V3(-1, -g, 0), V3(1, -g, 0), V3(0, -1, g), V3(0, 1, g), V3(0, -1, -g), V3(0, 1, -g), V3(g, 0, -1), V3(g, 0, 1), V3(-g, 0, -1), V3(-g, 0, 1) }; const int f[20][3] = { { 0, 11, 5 }, { 0, 5, 1 }, { 0, 1, 7 }, { 0, 7, 10 }, { 0, 10, 11 }, { 1, 5, 9 }, { 5, 11, 4 }, { 11, 10, 2 }, { 10, 7, 6 }, { 7, 1, 8 }, { 3, 9, 4 }, { 3, 4, 2 }, { 3, 2, 6 }, { 3, 6, 8 }, { 3, 8, 9 }, { 4, 9, 5 }, { 2, 4, 11 }, { 6, 2, 10 }, { 8, 6, 7 }, { 9, 8, 1 } };
        const V3 c = p + V3(0, y + 0.045f + r, 0); Dab(b, cBall); for (const auto& t : f) for (int i = 0; i < 3; i++) for (int j = 0; j < 3 - i; j++) for (int up = 0; up < 2; up++) { if (up && i + j > 1) continue; auto at = [&](int a, int e) { return Norm(v[(size_t)t[0]] * (float)(3 - a - e) + v[(size_t)t[1]] * (float)a + v[(size_t)t[2]] * (float)e); }; const V3 q[3] = { up ? at(i + 1, j) : at(i, j), up ? at(i + 1, j + 1) : at(i + 1, j), at(i, j + 1) }; const V3 n = Norm(q[0] + q[1] + q[2]); b.Surface(1, 1, [&](float s, float w2) { return c + Mix(Mix(q[0], q[1], s), q[2], 0.995f * w2) * r; }, [&](float s, float w2) { return P2{ s, w2 }; }, [&](const V3&) { return n; }); }
    }
}
inline void CrystalSeat(const SeatKit& k)
{
    k.Piping(pTrim, 0.0064f); k.Cups(pTrim); const V3 n = k.Behind();
    // Quilted below the emblem: stitches both ways.
    const Laid at = k.OnShell(0.30f, 1.0f); const float X = k.w - 0.035f, y0 = -0.215f, y1 = 0.07f; for (int e = -1; e <= 1; e += 2) for (int j = -7; j <= 7; j++) { std::vector<V3> p; for (int q = 0; q <= 30; q++) { const float y = Mix(y0, y1, (float)q / 30), x = 0.082f * (float)j + (float)e * 0.62f * (y - 0.5f * (y0 + y1)); if (std::fabs(x) < X) p.push_back(at(x, y, 0.0004f)); } if (p.size() > 3) Rod(k.b, cStitch, p, 0.0019f, 5); }
    // The kite, cut in facets, in a line of light.
    const Laid on = k.OnShell(0.435f, 0.112f); const std::vector<P2> o{ { 0, 1.0f }, { 0.50f, 0.28f }, { 0, -1.0f }, { -0.50f, 0.28f } }; std::vector<V3> rim; for (size_t q = 0; q < 4; q++) for (int s = 0; s < 6; s++) { const P2 a = o[q], c = o[(q + 1) % 4]; rim.push_back(on(1.12f * Mix(a.a, c.a, (float)s / 6), 1.12f * Mix(a.b, c.b, (float)s / 6), 0.002f)); } Rod(k.b, cEmblemGlow, rim, 0.0042f, 7, true);
    const P2 in[4] = { { 0, 0.34f }, { 0.19f, 0.22f }, { 0, -0.02f }, { -0.19f, 0.22f } }; for (size_t q = 0; q < 4; q++) { const size_t m = (q + 1) % 4; Dab(k.b, q % 2 ? cViolet : cClear); const V3 a = on(o[q].a, o[q].b, 0.001f), c = on(o[m].a, o[m].b, 0.001f), e = on(in[m].a, in[m].b, 0.015f), g = on(in[q].a, in[q].b, 0.015f); k.b.Surface(1, 1, [&](float u, float v) { return Mix(Mix(a, c, u), Mix(g, e, u), v); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return n; }); }
    Dab(k.b, cIce); { const V3 a = on(0, 0.34f, 0.015f), c = on(0.19f, 0.22f, 0.015f), e = on(0, -0.02f, 0.015f), g = on(-0.19f, 0.22f, 0.015f); k.b.Surface(1, 1, [&](float u, float v) { return Mix(Mix(a, c, u), Mix(g, e, u), v); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return n; }); }
    // A small cut stone on every arm, in a gold setting, behind the cup.
    k.Arms([&](float ax) { const V3 c = k.place(V3(ax, 0.640f, -0.185f)), u = Norm(k.place(V3(ax, 1.640f, -0.185f)) - c); Dab(k.b, pTrim); LatheOn(k.b, c, u, { { 0.001f, 0.006f }, { 0.030f, 0.006f }, { 0.036f, 0.0f }, { 0.036f, -0.012f } }, 24); Quartz(k.b, cViolet, c + u * 0.002f, u, 0.022f, 0.052f, Hash((uint32_t)(ax * 100 + 500), (uint32_t)k.row, (uint32_t)k.col), 0.42f, true); });
}
inline std::vector<Glow> CrystalGlows(const Hall& h)
{
    std::vector<Glow> g; Shine(g, LookOf(ThemeCrystal), CrystalRuns(h), 0.85f, 1.0f); const V3 lilac(.78f, .62f, 1.0f), warm(1.0f, .66f, .42f); const Points c = CrystalPoints(h);
    g.push_back({ c.c - V3(0, c.drop + 0.05f, 0), V3(0, -1, 0), 0.60f, 0.8f, lilac * 1.6f }); g.push_back({ c.c + V3(0, 0.12f, 0), V3(0, 1, 0), 0.60f, 0.8f, lilac * 1.2f });
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < h.bays; k++) g.push_back({ V3((float)e * (h.hw - 0.95f), Springing(h) + 0.25f, BayMiddle(h, k)), Norm(V3((float)e, -0.55f, 0)), 0.030f, 0, (k % 2 ? lilac : warm) * 4.5f });
    return g;
}
inline Mirrors CrystalMirrors(const Hall& h) { const Points c = CrystalPoints(h); const float y0 = WindowOf(h).y0 - 0.6f; return { { { 0, 0, 0, 0 }, { h.zF + 0.4f, h.zB - 0.3f, y0, y0 + 0.9f }, { h.zF + 0.4f, h.zB - 0.3f, y0, y0 + 0.9f }, { c.c.x, c.c.y - 0.4f * c.drop, c.c.z, 0.8f * c.R } } }; }
} // namespace lux
