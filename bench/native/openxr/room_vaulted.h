#pragma once

// The gothic and the Knights Templar cinemas (XHALLS.md): salons (room_salon.h) under the
// dungeon's ribbed vaults (room_dungeon.h). One is dark, with red glass, velvet and gargoyles;
// the other warm sandstone, with knights, white banners and candles.

namespace lux
{
// ------------------------------------------------------------------- what the two share
// The black opening with the screen in it, in a moulded frame, and a stage of dressed stone.
inline void VaultFront(Builder& b, const Hall& h, int frame)
{
    const Frame f = FrontWall(h);
    b.mat = Black; b.NewPiece(); b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, -h.open - 0.25f, h.open + 0.25f, h.bottom - 0.25f, h.top + 0.25f, 0, false, 0.35f);
    ScreenSurface(b, h);
    const std::vector<P2> open{ { -h.open, h.bottom }, { h.open, h.bottom }, { h.open, h.top }, { -h.open, h.top } };
    b.mat = Black; b.NewPiece(); b.Sweep(f, open, true, Outwards({ { 0.0f, -h.zF - 0.09f }, { 0.0f, 0.045f }, { 0.012f, 0.055f }, { 0.130f, 0.055f } }), 0.14f);
    Dab(b, frame); b.Sweep(f, open, true, Outwards({ { 0.130f, 0.050f }, { 0.135f, 0.085f }, { 0.160f, 0.105f }, { 0.200f, 0.095f }, { 0.215f, 0.070f }, { 0.250f, 0.060f }, { 0.255f, -0.01f } }), 0.14f);
    const float P = StageHalf(h) + 0.42f, top = h.floor + NeonStage(h) + 0.05f;
    const int n = std::max(6, (int)(2 * P / 0.55f));
    for (int i = 0; i < n; i++) { const float a = Mix(-P, P, (float)i / n), e = Mix(-P, P, (float)(i + 1) / n); Dab(b, pStone); Block(b, V3(0.5f * (a + e), 0.5f * (h.floor + top), h.zF + 0.33f), V3(0.5f * (e - a) - 0.003f, 0.5f * (top - h.floor), 0.33f), 0.016f, 4); }
}
// Six or so candles on curling arms over a tall stem.
inline void Candelabrum(Builder& b, const V3& at, float tall, int arms, float reach, bool floor_ = true)
{
    const int metal = floor_ ? pDark : pMetal; const float k = Min(tall / 1.4f, 1.0f);
    Dab(b, metal);
    b.Lathe(at, { { 0.010f, tall }, { 0.030f * k, tall - 0.04f * k }, { 0.014f * k, tall - 0.08f * k }, { 0.016f * k, 0.72f * tall }, { 0.042f * k, 0.69f * tall }, { 0.046f * k, 0.66f * tall }, { 0.018f * k, 0.62f * tall }, { 0.015f * k, 0.40f * tall }, { 0.034f * k, 0.36f * tall }, { 0.034f * k, 0.33f * tall }, { 0.016f * k, 0.29f * tall }, { 0.020f * k, 0.13f * tall }, { 0.050f * k, 0.10f * tall }, { 0.022f * k, 0.06f * tall }, { 0.002f, 0.05f * tall } }, 16);
    for (int q = 0; q < 3; q++)
    {
        const float a = 2 * kPi * (float)q / 3 + 0.5f; const V3 o(std::cos(a), 0, std::sin(a)); std::vector<V3> p;
        for (int s = 0; s <= 14; s++) { const float t = (float)s / 14; p.push_back(at + o * (k * (0.02f + 0.24f * t + 0.03f * std::sin(5 * t))) + V3(0, k * (0.135f * (1 - t) * (1 - t) + 0.055f * std::sin(kPi * t) + 0.016f), 0)); }
        Rod(b, metal, p, 0.012f * k, 7); Dab(b, metal); b.Lathe(at + o * (0.265f * k), { { 0.004f, 0.036f * k }, { 0.020f * k, 0.024f * k }, { 0.020f * k, 0.010f * k }, { 0.004f, 0.0f } }, 10);
    }
    auto cup = [&](const V3& p, float s) { Dab(b, metal); b.Lathe(p, { { 0.020f, 0.022f }, { 0.040f, 0.032f }, { 0.042f, 0.024f }, { 0.020f, 0.004f }, { 0.012f, -0.022f }, { 0.001f, -0.030f } }, 14); WaxCandle(b, p + V3(0, 0.020f, 0), 0.0185f, s); };
    for (int q = 0; q < arms; q++)
    {
        const float a = 2 * kPi * ((float)q + 0.25f) / arms, y0 = 0.68f * tall, y1 = tall - 0.10f * k; const V3 o(std::cos(a), 0, std::sin(a)); std::vector<V3> p;
        for (int s = 0; s <= 18; s++) { const float t = (float)s / 18; p.push_back(at + o * (0.02f + (reach - 0.02f) * std::sin(0.5f * kPi * t)) + V3(0, y0 - 0.35f * reach * std::sin(kPi * t) + (y1 - y0) * t * t, 0)); }
        Rod(b, metal, p, 0.0095f, 7); cup(at + o * reach + V3(0, y1, 0), 0.10f + 0.06f * Hash01(q, (uint32_t)(std::fabs(at.x) * 100), 6001));
        // A leaf curls back under each arm.
        std::vector<V3> c; for (int s = 0; s <= 12; s++) { const float t = 4.2f * (float)s / 12, r = 0.052f * (1 - 0.18f * t); c.push_back(at + o * (0.45f * reach + r * std::cos(t)) + V3(0, y0 - 0.25f * reach - 0.02f + r * std::sin(t) - 0.03f, 0)); } Rod(b, metal, c, 0.0055f, 6);
    }
    cup(at + V3(0, tall, 0), 0.16f);
}
// A round table on a turned foot.
inline void RoundTable(Builder& b, const V3& at, float r, float tall, int paint = pWood)
{
    Dab(b, paint);
    b.Lathe(at, { { 0.001f, tall }, { r - 0.012f, tall }, { r, tall - 0.010f }, { r, tall - 0.026f }, { r - 0.020f, tall - 0.036f }, { 0.05f, tall - 0.045f }, { 0.030f, tall - 0.08f }, { 0.048f, 0.66f * tall }, { 0.052f, 0.55f * tall }, { 0.024f, 0.47f * tall }, { 0.030f, 0.33f * tall }, { 0.055f, 0.25f * tall }, { 0.035f, 0.17f * tall }, { 0.02f, 0.14f * tall } }, 40);
    for (int q = 0; q < 3; q++) { const float a = 2 * kPi * (float)q / 3 + 0.3f; const V3 o(std::cos(a), 0, std::sin(a)); std::vector<V3> p; for (int s = 0; s <= 12; s++) { const float t = (float)s / 12; p.push_back(at + o * (0.02f + 0.85f * r * t) + V3(0, 0.02f + 0.20f * tall * (1 - t) * (1 - t) + 0.035f * std::sin(kPi * t), 0)); } Rod(b, paint, p, 0.021f, 8); }
}
// A closed book lying at `at`, turned by `turn`.
inline void ClosedBook(Builder& b, const V3& at, float w, float l, float t, float turn, int cover, int pages)
{
    const float c = std::cos(turn), s = std::sin(turn); auto put = [&](const V3& p) { return at + V3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c); };
    Dab(b, pages); b.Cushion(V3(0.5f * w - 0.006f, 0.5f * t - 0.004f, 0.5f * l - 0.006f), 0.002f, 0, 2, [&](const V3& p) { return put(p + V3(0.002f, 0.5f * t, 0)); });
    for (float y : { 0.0025f, t - 0.0025f }) { Dab(b, cover); b.Cushion(V3(0.5f * w, 0.0025f, 0.5f * l), 0.0015f, 0, 2, [&](const V3& p) { return put(p + V3(0, y, 0)); }); }
    Dab(b, cover); b.Cushion(V3(0.006f, 0.5f * t, 0.5f * l), 0.005f, 0, 3, [&](const V3& p) { return put(p + V3(-0.5f * w, 0.5f * t, 0)); });
    for (int e = -1; e <= 1; e += 2) { Dab(b, pTrim); b.Cushion(V3(0.45f * w, 0.0008f, 0.0012f), 0.0005f, 0, 1, [&](const V3& p) { return put(p + V3(0, t + 0.0006f, (float)e * 0.42f * l)); }); b.Cushion(V3(0.0012f, 0.0008f, 0.42f * l), 0.0005f, 0, 1, [&](const V3& p) { return put(p + V3((float)e * 0.44f * w, t + 0.0006f, 0)); }); }
}
inline void OldGoblet(Builder& b, const V3& at) { As(b, pMetal, [&]() { Goblet(b, at); }); }
// Lancets lit from behind, in lead: the shell's own (room_dungeon.h) with this glass.
inline std::vector<Glow> WindowGlows(const Hall& h, const V3& hue, bool left, bool right)
{
    std::vector<Glow> g; const Lancet w = WindowOf(h);
    for (int k = 0; k < h.bays; k++) for (int j = 0; j < 2; j++) for (int e = -1; e <= 1; e += 2) if (e < 0 ? left : right) g.push_back({ V3((float)e * (h.hw + 0.05f), Mix(w.y0, w.spring + 0.2f, ((float)j + 0.5f) / 2), BayMiddle(h, k)), V3((float)-e, 0, 0), 0.42f, 0.5f, hue, true });
    return g;
}
inline Mirrors VaultMirrors(const Hall& h)
{
    const Hoop c = Hoops(h)[0]; const float y0 = h.floor + 1.2f, y1 = h.apex - 0.8f;
    return { { { 0, 0, 0, 0 }, { h.zF + 0.5f, h.zB - 0.3f, y0, y1 }, { h.zF + 0.5f, h.zB - 0.3f, y0, y1 }, { c.c.x, c.c.y, c.c.z, c.r } } };
}
inline Tray NoTray(const Hall& h) { return { h.hw - 0.5f, h.zF + 0.5f, h.zB - 0.5f, 0 }; }
inline V3 SideTable(const Hall& h, int side) { const float x = (float)side * (h.hw - 0.62f), z = h.Edge(1, h.hw) + 0.98f; return V3(x, h.FloorAt(x, z - 0.25f), z); }

// ------------------------------------------------------------------- the gothic cinema
enum GothicPaint { gGlass = pFirst, gBone, gThrow, gPage, gValance };
inline Look GothicLook()
{
    std::vector<Paint> p((size_t)gValance + 1); const V3 red(2.3f, 0.050f, 0.022f);
    p[pBlack] = Matt(V3(.006f, .006f, .006f), 0.4f); p[pCarpet] = Made(Fabric, V3(1, 1, 1), 0.06f, 0.45f, 0, 1.8f); p[pSeat] = Made(Hide, V3(.085f, .0095f, .0100f), 0.62f, 0, 3, 0.36f); p[pNosing] = LightOf(V3(.85f, .022f, .010f)); p[pStep] = LightOf(V3(.85f, .022f, .010f));
    p[pCase] = Made(Hide, V3(.026f, .0070f, .0070f), 0.55f, 0, 3, 0.36f); p[pWall] = Made(Carven, V3(.092f, .092f, .098f), 0.40f, 0, 1, 3.30f); p[pCeiling] = p[pWall]; p[pMetal] = MetalOf(V3(.62f, .40f, .16f), 0.62f); p[pDark] = MetalOf(V3(.075f, .070f, .070f), 0.48f);
    p[pWaxen] = Made(Waxen, V3(.60f, .42f, .27f)); p[pWaxen].emit = V3(2.0f, .74f, .15f); p[pFlame] = LightOf(V3(8, 3.1f, .60f), Flaming); p[pLampA] = LightOf(red * 0.42f, Glowing, V3(.12f, .01f, .01f)); p[pLampB] = LightOf(V3(2.6f, 1.2f, .36f)); p[pLine] = LightOf(V3(2.4f, .06f, .026f)); p[pLine2] = p[pLine];
    p[pCloth] = Made(Fabric, V3(.115f, .0070f, .0125f), 0.34f, 0.95f); p[pCloth2] = Made(Damasked, V3(.050f, .0040f, .0070f), 0.2f, 0.7f); p[pCloth2].metal = V3(.115f, .010f, .014f); p[pStone] = Made(Carven, V3(.118f, .118f, .126f), 0.42f); p[pWood] = Made(Grained, V3(.050f, .023f, .014f), 0.62f); p[pTrim] = MetalOf(V3(.70f, .44f, .17f), 0.66f); p[pEmblem] = MetalOf(V3(.66f, .40f, .14f), 0.58f, Woven); p[pEmblem].c = V3(.21f, .115f, .038f);
    p[gGlass] = Made(Glazed, V3(.02f, .01f, .01f), 0.8f, 0, -1, 0.130f); p[gGlass].emit = V3(1.05f, .022f, .014f); p[gGlass].metal = V3(1.15f, .20f, .035f); p[gBone] = Made(Carven, V3(.44f, .33f, .20f), 0.42f); p[gThrow] = Made(Fabric, V3(.090f, .0055f, .0110f), 0.30f, 0.95f); p[gPage] = Matt(V3(.42f, .33f, .21f), 0.2f); p[gValance] = MetalOf(V3(.34f, .26f, .19f), 0.56f);
    Look l = Basic(p);
    for (int m : { (int)Rock }) l.is[(size_t)m] = pWall;
    for (int m : { (int)Lattice }) l.is[(size_t)m] = gGlass;
    for (int m : { (int)Bone }) l.is[(size_t)m] = gBone;
    l.wall = V3(.024f, .010f, .007f); l.up = V3(.018f, .010f, .008f); l.down = V3(.020f, .004f, .003f); l.cove = V3(); l.left = V3(.10f, .006f, .004f); l.right = V3(.13f, .008f, .005f); l.ring = V3(.55f, .10f, .04f);
    l.air = V3(.050f, .010f, .008f); l.thick = 0.009f; l.toe = 0.010f; l.gain = 1.28f; l.line = V3(1, .045f, .03f); l.edge = V3(.030f, .0014f, .0008f);
    return l;
}
inline void GothicLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear(); h.spots.clear(); h.flames.clear();
    const std::vector<Hoop> hoops = Hoops(h);
    for (const Hoop& q : hoops) h.lamps.push_back({ q.c + V3(0, 0.16f, 0), q.r > 0.5f ? 0.95f : 0.26f });
    for (int e = -1; e <= 1; e += 2) h.lamps.push_back({ BrazierAt(h, e) + V3(0, 1.72f, 0.1f), 0.42f });
    for (const WallLamp& q : WallLamps(h)) if (h.lamps.size() < 12) h.lamps.push_back({ q.p + V3((float)-q.side * 0.16f, 0.30f, 0), 0.24f });
}
// The great lantern: six panes of red glass in iron, spired, over a ring of candles.
inline void GothicChandelier(Builder& b, const Hall& h, const Hoop& q)
{
    const float R = 0.42f, y0 = -0.40f, y1 = 0.34f; const V3 c = q.c;
    auto at = [&](int k, float r, float y) { const float a = kPi * (float)k / 3 + 0.2f; return c + V3(r * std::cos(a), y, r * std::sin(a)); };
    for (int k = 0; k < 6; k++)
    {
        const V3 A0 = at(k, 0.80f * R, y0), B0 = at(k + 1, 0.80f * R, y0), A1 = at(k, R, y1), B1 = at(k + 1, R, y1), out = Norm(at(k, 1, 0) + at(k + 1, 1, 0) - c * 2.0f);
        Dab(b, pLampA); b.Surface(8, 12, [&](float u, float v) { return Mix(Mix(A0, B0, u), Mix(A1, B1, u), v) - out * 0.012f; }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return out; });
        Rod(b, pDark, { A0, A1 }, 0.014f, 8); Rod(b, pDark, { A0, B0 }, 0.014f, 8); Rod(b, pDark, { A1, B1 }, 0.016f, 8);
        // Tracery on the pane: two lights and an eye.
        auto on = [&](float x, float y) { return Mix(Mix(A0, B0, x), Mix(A1, B1, x), y) + out * 0.004f; };
        for (int s = 0; s < 2; s++) { std::vector<V3> p; const float m = 0.27f + 0.46f * (float)s; p.push_back(on(m - 0.20f, 0.0f)); for (int j = 0; j <= 14; j++) { const float t = 2 * (float)j / 14 - 1; p.push_back(on(m + 0.20f * t, 0.52f + 0.20f * Pointed(t))); } p.push_back(on(m + 0.20f, 0.0f)); Rod(b, pDark, p, 0.0065f, 6); }
        { std::vector<V3> p; for (int j = 0; j < 40; j++) { const float a = 2 * kPi * (float)j / 40, r = 0.72f + 0.28f * std::fabs(std::cos(2 * a)); p.push_back(on(0.5f + 0.15f * r * std::cos(a), 0.83f + 0.095f * r * std::sin(a))); } Rod(b, pDark, p, 0.0060f, 6, true); }
        // A pinnacle on every corner, a drop under it, a gable between.
        Dab(b, pDark); Spike(b, A1, A1 + V3(0, 0.24f, 0), 0.022f, 0.002f, 8, 3); Spike(b, A0, A0 - V3(0, 0.13f, 0), 0.018f, 0.002f, 8, 2); Stud(b, A1 + V3(0, 0.05f, 0), Norm(A1 - c), 0.020f);
        const V3 m = Mix(A1, B1, 0.5f) + V3(0, 0.15f, 0); Rod(b, pDark, { A1, m }, 0.009f, 6); Rod(b, pDark, { B1, m }, 0.009f, 6); Dab(b, pDark); Spike(b, m, m + V3(0, 0.08f, 0), 0.012f, 0.001f, 6);
        // The roof's ribs, up to the crown, with crockets.
        std::vector<V3> p; for (int j = 0; j <= 12; j++) { const float t = (float)j / 12; p.push_back(at(k, Mix(R, 0.035f, std::pow(t, 0.62f)), y1 + 0.52f * t)); } Rod(b, pDark, p, 0.011f, 7);
        for (int j = 2; j < 11; j += 2) { const V3 o = Norm(p[(size_t)j] - V3(c.x, p[(size_t)j].y, c.z)); Dab(b, pDark); Spike(b, p[(size_t)j], p[(size_t)j] + o * 0.045f + V3(0, 0.030f, 0), 0.009f, 0.002f, 6); }
        // An arm out to a candle.
        std::vector<V3> s; for (int j = 0; j <= 14; j++) { const float t = (float)j / 14; s.push_back(at(k, Mix(0.80f * R, R + 0.26f, t), y0 + 0.06f - 0.13f * std::sin(kPi * t) + 0.12f * t * t)); } Rod(b, pDark, s, 0.011f, 7);
        const V3 e = s.back(); Dab(b, pDark); b.Lathe(e, { { 0.020f, 0.022f }, { 0.046f, 0.034f }, { 0.048f, 0.024f }, { 0.020f, 0.004f }, { 0.001f, -0.050f } }, 14); WaxCandle(b, e + V3(0, 0.02f, 0), 0.022f, 0.15f + 0.05f * Hash01(k, 6011));
    }
    Dab(b, pDark); b.Lathe(c, { { 0.001f, y1 + 0.70f }, { 0.018f, y1 + 0.62f }, { 0.045f, y1 + 0.54f }, { 0.045f, y1 + 0.49f } }, 14); b.Lathe(c, { { 0.80f * R, y0 }, { 0.10f, y0 - 0.10f }, { 0.05f, y0 - 0.16f }, { 0.07f, y0 - 0.20f }, { 0.001f, y0 - 0.34f } }, 6);
    Chain(b, c + V3(0, y1 + 0.68f, 0), V3(c.x, VaultAt(h, c.x, c.z) + 0.02f, c.z), 0);
}
// A valance of pierced arches hanging over the screen.
inline void Tracery(Builder& b, int paint, const Frame& f, float half, float y, float tall, float d)
{
    const int n = std::max(5, 2 * (int)(half / 0.34f) + 1); const float w = 2 * half / (float)n;
    Boxed(b, paint, f, -half - 0.05f, half + 0.05f, y - 0.030f, y + 0.045f, d - 0.05f, d + 0.045f); Boxed(b, paint, f, -half - 0.08f, half + 0.08f, y + 0.045f, y + 0.075f, d - 0.07f, d + 0.07f);
    for (int k = 0; k < n; k++)
    {
        const float m = -half + ((float)k + 0.5f) * w, r = 0.5f * w; auto line = [&](std::vector<P2> q, float t, bool closed = false) { std::vector<V3> p; for (const P2& e : q) p.push_back(f.At(m + e.a, y + e.b, d)); Rod(b, paint, p, t, 7, closed); };
        std::vector<P2> arch, in, eye;
        for (int j = 0; j <= 18; j++) { const float t = 2 * (float)j / 18 - 1; arch.push_back({ r * t, -tall + 0.72f * tall * Pointed(t) }); in.push_back({ 0.74f * r * t, -0.94f * tall + 0.46f * tall * Pointed(t) + 0.05f * tall * std::fabs(std::sin(2 * kPi * t)) }); }
        for (int j = 0; j < 40; j++) { const float a = 2 * kPi * (float)j / 40, q = r * 0.34f * (0.66f + 0.34f * std::fabs(std::cos(1.5f * a))); eye.push_back({ q * std::cos(a + 0.5f * kPi), -0.145f * tall + q * std::sin(a + 0.5f * kPi) }); }
        line(arch, 0.014f); line(in, 0.008f); 
        for (int e = -1; e <= 1; e += 2) { std::vector<P2> q; for (int j = 0; j < 24; j++) { const float a = 2 * kPi * (float)j / 24; q.push_back({ (float)e * 0.68f * r + 0.20f * r * std::cos(a), -0.17f * tall + 0.20f * r * std::sin(a) }); } line(q, 0.007f, true); }
        line(eye, 0.007f, true);
        Dab(b, paint); Spike(b, f.At(m - r, y - 0.80f * tall, d), f.At(m - r, y - tall - 0.13f, d), 0.024f, 0.002f, 8, 3); b.Lathe(f.At(m - r, y - 0.99f * tall, d), { { 0.010f, 0.03f }, { 0.034f, 0.015f }, { 0.034f, -0.005f }, { 0.010f, -0.02f } }, 10);
        Spike(b, f.At(m, y + 0.075f, d), f.At(m, y + 0.21f, d), 0.020f, 0.002f, 8, 3); for (int e = -1; e <= 1; e += 2) Spike(b, f.At(m, y + 0.115f, d), f.At(m + (float)e * 0.050f, y + 0.140f, d), 0.010f, 0.004f, 6);
    }
}
// An ornate cross: arms that end in three buds, a ring behind.
inline void OrnateCross(Builder& b, int paint, const Laid& at, const V3& face, float thick)
{
    Badge(b, paint, at, face, { { -0.075f, -0.075f }, { -0.11f, -1.12f }, { 0.11f, -1.12f }, { 0.075f, -0.075f }, { 0.62f, -0.10f }, { 0.62f, 0.10f }, { 0.075f, 0.075f }, { 0.10f, 0.62f }, { -0.10f, 0.62f }, { -0.075f, 0.075f }, { -0.62f, 0.10f }, { -0.62f, -0.10f } }, { 0, 0 }, thick);
    auto bud = [&](float x, float y, float r) { std::vector<P2> p; for (const P2& q : Polygon(14, r, 0)) p.push_back({ q.a + x, q.b + y }); Badge(b, paint, at, face, p, { x, y }, thick, 1, 0.6f); };
    for (int k = 0; k < 4; k++) { const float a = 0.5f * kPi * (float)k, c = std::cos(a), s = std::sin(a), l = k == 3 ? 1.12f : 0.62f; bud(c * (l + 0.13f), s * (l + 0.13f), 0.115f); for (int e = -1; e <= 1; e += 2) bud(c * l - s * 0.135f * (float)e, s * l + c * 0.135f * (float)e, 0.090f); }
    std::vector<P2> ring; for (int k = 0; k <= 40; k++) { const float a = 2 * kPi * (float)k / 40; ring.push_back({ 0.40f * std::cos(a), 0.40f * std::sin(a) }); }
    Drawn(b, paint, at, face, ring, [](float) { return 0.036f; }, thick * 0.8f); bud(0, 0, 0.13f);
    for (int k = 0; k < 4; k++) { const float a = kPi * (0.25f + 0.5f * (float)k); bud(0.55f * std::cos(a), 0.55f * std::sin(a), 0.055f); }
}
inline void BuildGothic(Builder& b, const Hall& h)
{
    static const Blob beast = Beast(0.0135f), skull = ManSkull(0.030f);
    BuildDungeonShell(b, h, { 3, false, false, true });
    VaultFront(b, h, gValance);
    BuildFloor(b, h);
    const std::vector<Hoop> hoops = Hoops(h);
    GothicChandelier(b, h, hoops[0]);
    for (size_t k = 1; k < hoops.size(); k++) BuildHoop(b, h, hoops[k]);
    uint32_t id = 6101;
    for (const Pier& p : Piers(h))
    {
        StonePier(b, p.foot, p.half, p.tall, id++);
        b.mat = Gargoyles; b.NewPiece(); Stamp(b, beast, Facing(p.foot + V3(0, p.tall - 0.004f, 0), p.face, Min(0.86f, 2.0f * p.half + 0.12f)));
        for (int k = 0; k < 3; k++) WaxCandle(b, p.foot + V3((p.face.x > 0 ? 1.0f : -1.0f) * (p.half + 0.17f), 0, -0.15f + 0.13f * (float)k), 0.026f, 0.07f + 0.05f * (float)(k % 2));
    }
    // Velvet round the screen: two pairs of curtains tied back, a swag, tracery over it.
    const Frame f = FrontWall(h); const float top = Min(h.top + 0.95f, BarrelAt(h, h.open + 0.5f) - 0.25f), foot = h.floor + NeonStage(h) + 0.06f, A = h.open + 0.30f, room = Min(h.hw - 0.42f - A, 1.15f);
    for (int e = -1; e <= 1; e += 2)
    {
        if (room > 0.3f) { const float a = (float)e * A, c = (float)e * (A + room); Drape(b, pCloth, f, Min(a, c), Max(a, c), foot, top, 0.10f, 0.56f, (float)e * (A + 0.86f * room), 0.055f); }
        if (room > 0.3f) Candelabrum(b, BrazierAt(h, e) + V3(0, 0, 0.12f), 1.55f, 5, 0.24f);
    }
    for (int k = -1; k <= 1; k++) Swag(b, pCloth, f, ((float)k - 0.5f) * 0.72f * A, ((float)k + 0.5f) * 0.72f * A, top - 0.02f, Min(0.42f, 0.75f * (top - h.top) - 0.05f), 0.13f);
    Tracery(b, gValance, f, Min(A + Max(room, 0.1f), h.hw - 0.45f), top + 0.02f, Min(0.44f, 0.8f * (top - h.top)), 0.29f);
    // Lanterns on the columns.
    for (const WallLamp& q : WallLamps(h))
    {
        const float sd = (float)q.side; const V3 wall(sd * (h.hw + 0.005f), q.p.y + 0.06f, q.p.z), end = q.p + V3(-sd * 0.10f, 0.28f, 0);
        Dab(b, pDark); b.Cushion(V3(0.014f, 0.20f, 0.040f), 0.008f, 0, 3, [&](const V3& p) { return wall + p; });
        std::vector<V3> s; for (int k = 0; k <= 16; k++) { const float t = (float)k / 16; s.push_back(wall + V3(-sd * (0.01f + (std::fabs(end.x - wall.x) - 0.01f) * std::sin(0.5f * kPi * t)), -0.10f + (end.y - wall.y + 0.26f) * t, 0)); } Rod(b, pDark, s, 0.011f, 7);
        Dab(b, pDark); Spike(b, s.back(), end, 0.006f, 0.006f, 6); HexLantern(b, end - V3(0, 0.46f, 0), 1.0f);
    }
    // Hangings at the back, a table with a skull, and candles at the rows' ends.
    for (int e = -1; e <= 1; e++) { const float x = 0.52f * (float)e * h.hw, y = Min(BarrelAt(h, x) - 0.75f, LastRow(h) + 3.6f); As(b, pCloth2, [&]() { BuildBanner(b, V3(x, y, h.zB - 0.36f), V3(0, 0, -1), e ? 0.40f : 0.52f, e ? 2.0f : 2.4f); }); OrnateCross(b, pEmblem, [&](float u, float v, float d) { const float a = 0.17f * u; const V3 o(x - a, y - 0.85f + 0.17f * v, h.zB - 0.36f); const float phase = 0; (void)phase; return o + V3(0, 0, -0.040f - d); }, V3(0, 0, -1), 0.006f); if (e) Candelabrum(b, V3(x + (float)e * 0.70f, LastRow(h), h.zB - 0.40f), 1.45f, 5, 0.22f); }
    for (int e = -1; e <= 1; e += 2)
    {
        const V3 t = SideTable(h, e); const float y = 0.62f;
        RoundTable(b, t, 0.27f, y);
        ClosedBook(b, t + V3(0.02f, y, 0.03f), 0.20f, 0.27f, 0.045f, 0.4f * (float)e, pSeat, gPage); ClosedBook(b, t + V3(0.03f, y + 0.046f, 0.02f), 0.17f, 0.24f, 0.035f, -0.3f, pWood, gPage);
        Set(b, gBone, skull, Facing(t + V3(0.03f, y + 0.081f + 0.016f, 0.02f), V3(-(float)e, 0, 0.35f), 0.145f));
        OldGoblet(b, t + V3(-(float)e * 0.15f, y, -0.13f)); for (int k = 0; k < 3; k++) WaxCandle(b, t + V3((float)e * (0.10f + 0.05f * (float)k), y, -0.17f + 0.07f * (float)k), 0.022f, 0.06f + 0.06f * (float)((k + 1) % 3));
        for (int r = 0; r < kRows; r++)
        {
            const V3 c = CrateAt(h, r, e) + V3((float)e * 0.04f, 0, 0); RoundTable(b, c, 0.18f, 0.55f);
            if (r == 1) { OldGoblet(b, c + V3(0, 0.55f, 0.06f)); WaxCandle(b, c + V3(0.05f, 0.55f, -0.07f), 0.024f, 0.07f); } else As(b, pDark, [&]() {}), HexLantern(b, c + V3(0, 0.55f, 0), 0.66f);
        }
    }
}
inline void GothicSeat(const SeatKit& k)
{
    k.Nails(pTrim); k.Cups(pTrim);
    OrnateCross(k.b, pEmblem, k.OnShell(0.385f, 0.115f), k.Behind(), 0.0042f);
    // Buttons drawn deep into the back's leather.
    const V3 n = Norm(k.back(V3(0, 0, -1)) - k.back(V3(0, 0, 0)));
    Dab(k.b, pSeat); for (int j = 0; j < 2; j++) for (int i = -2; i <= 2; i++) if (!(j && std::abs(i) == 2)) Stud(k.b, k.back(V3(0.13f * ((float)i + (j ? 0.0f : 0.0f)), j ? 0.315f : 0.180f, -0.083f)), n, 0.0125f);
    if (k.row == 2 && k.col == 0) { const uint32_t id = 6121; As(k.b, gThrow, [&]() { Throw(k.b, k.back, -0.32f, 0.16f, 0.36f, 0.12f, Knit, id); }); }
}
inline std::vector<Glow> GothicGlows(const Hall& h)
{
    std::vector<Glow> g = WindowGlows(h, V3(.20f, .026f, .018f), true, true); const V3 wax(1.0f, .46f, .14f);
    for (int e = -1; e <= 1; e += 2)
    {
        for (int r = 0; r < kRows; r++) g.push_back({ CrateAt(h, r, e) + V3((float)e * 0.04f, 0.76f, 0), V3(), 0.014f, 0.10f, V3(1.0f, .07f, .03f) * 5.0f });
        g.push_back({ SideTable(h, e) + V3((float)e * 0.14f, 0.86f, -0.10f), V3(), 0.0060f, 0.10f, wax * 6.0f });
        g.push_back({ V3((float)e * (0.52f * h.hw + 0.70f), LastRow(h) + 1.66f, h.zB - 0.40f), V3(), 0.016f, 0.24f, wax * 6.0f });
    }
    for (const Pier& p : Piers(h)) g.push_back({ p.foot + V3((p.face.x > 0 ? 1.0f : -1.0f) * (p.half + 0.17f), 0.22f, 0), V3(), 0.0040f, 0.10f, wax * 6.0f });
    return g;
}
inline Texel GothicCarpetTexel(float u, float v)
{
    // A figured carpet: crosses in quatrefoils on wine, leaves between them.
    const float x = Frac(2 * u) - 0.5f, y = Frac(2 * v) - 0.5f, a = std::fabs(x), c = std::fabs(y), r = std::hypot(x, y), an = std::atan2(y, x);
    const float foil = r - 0.36f - 0.055f * std::cos(4 * an), corner = std::hypot(0.5f - a, 0.5f - c), in = r - 0.25f - 0.030f * std::cos(4 * an + kPi);
    const float arm = Min(Max(a - 0.030f - 0.18f * c, c - 0.17f), Max(c - 0.030f - 0.18f * a, a - 0.17f));
    const bool gold = std::fabs(foil) < 0.010f || std::fabs(in) < 0.005f || arm < 0 || std::fabs(corner - 0.085f - 0.03f * std::cos(8 * std::atan2(0.5f - c, 0.5f - a))) < 0.008f;
    const bool leaf = !gold && foil < 0 && in > 0 && std::sin(12 * an) * std::sin(r * 70) > 0.35f;
    const float tuft = TileNoise(u * 420, v * 420, 420, 420, 6131), soft = TileFbm(u, v, 12, 12, 4, 6133);
    const V3 col = gold ? V3(.110f, .058f, .024f) : leaf ? V3(.100f, .0110f, .0100f) : foil < 0 ? V3(.050f, .0045f, .0060f) : V3(.026f, .0042f, .0050f);
    return { col * ((0.70f + 0.50f * tuft) * (0.78f + 0.44f * soft)), 0.5f, 0.25f + 0.5f * tuft + (gold ? 0.10f : 0.0f) };
}

// ------------------------------------------------------------------- the Knights Templar cinema
enum TemplarPaint { tWhite = pFirst, tRed, tPlate, tMail, tMap, tInk, tWax, tShield, tLeatherDark };
inline Look TemplarLook()
{
    std::vector<Paint> p((size_t)tLeatherDark + 1);
    p[pBlack] = Matt(V3(.006f, .006f, .006f), 0.4f); p[pCarpet] = Made(Plain, V3(2.6f, 2.5f, 2.35f), 0.42f, 0, 0, 2.6f); p[pSeat] = Made(Hide, V3(.135f, .058f, .0245f), 0.62f, 0, 3, 0.36f); p[pNosing] = Made(Carven, V3(.20f, .145f, .090f), 0.4f); p[pStep] = LightOf(V3(1.5f, .62f, .16f));
    p[pCase] = Made(Grained, V3(.066f, .030f, .014f), 0.60f); p[pWall] = Made(Carven, V3(.330f, .232f, .140f), 0.32f, 0, 1, 3.30f); p[pCeiling] = p[pWall]; p[pMetal] = MetalOf(V3(.72f, .48f, .20f), 0.64f); p[pDark] = MetalOf(V3(.085f, .075f, .068f), 0.46f);
    p[pWaxen] = Made(Waxen, V3(.72f, .56f, .36f)); p[pWaxen].emit = V3(2.0f, .84f, .20f); p[pFlame] = LightOf(V3(8, 3.4f, .8f), Flaming); p[pLampA] = LightOf(V3(2.2f, 1.0f, .28f)); p[pLampB] = LightOf(V3(2.6f, 1.2f, .36f)); p[pLine] = LightOf(V3(2.0f, .85f, .22f)); p[pLine2] = p[pLine];
    p[pCloth] = Made(Fabric, V3(.140f, .0075f, .0085f), 0.30f, 0.85f); p[pCloth2] = p[pCloth]; p[pStone] = Made(Carven, V3(.370f, .262f, .160f), 0.34f); p[pWood] = Made(Grained, V3(.100f, .047f, .021f), 0.58f); p[pTrim] = MetalOf(V3(.74f, .48f, .19f), 0.66f); p[pEmblem] = Made(Woven, V3(.215f, .0100f, .0095f), 0.30f, 0.4f);
    p[tWhite] = Made(Fabric, V3(.58f, .53f, .45f), 0.12f, 0.35f); p[tRed] = Made(Fabric, V3(.300f, .0110f, .0105f), 0.16f, 0.4f); p[tPlate] = MetalOf(V3(.50f, .49f, .47f), 0.74f); p[tMail] = MetalOf(V3(.26f, .255f, .25f), 0.50f); p[tMap] = Matt(V3(.52f, .40f, .24f), 0.15f); p[tInk] = Matt(V3(.075f, .038f, .018f), 0.2f); p[tWax] = Matt(V3(.26f, .012f, .010f), 0.70f); p[tShield] = Made(Plain, V3(.62f, .57f, .49f), 0.48f); p[tLeatherDark] = Made(Hide, V3(.045f, .019f, .009f), 0.5f, 0, 3, 0.36f);
    Look l = Basic(p);
    l.is[Rock] = pWall; l.is[Lattice] = pWall; l.is[Banner] = tWhite;
    l.wall = V3(.080f, .046f, .020f); l.up = V3(.060f, .034f, .015f); l.down = V3(.040f, .021f, .010f); l.ring = V3(.75f, .36f, .11f);
    l.air = V3(.085f, .046f, .019f); l.thick = 0.009f; l.toe = 0.018f; l.gain = 1.08f; l.line = V3(1.0f, .52f, .19f); l.edge = V3(.030f, .0135f, .0040f);
    return l;
}
inline void TemplarLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear(); h.spots.clear(); h.flames.clear();
    for (const Hoop& q : Hoops(h)) h.lamps.push_back({ q.c + V3(0, 0.20f, 0), q.r > 0.5f ? 0.95f : 0.36f });
    for (int e = -1; e <= 1; e += 2) h.lamps.push_back({ BrazierAt(h, e) + V3(0, 1.72f, 0.1f), 0.50f });
    for (const WallLamp& q : WallLamps(h)) if (h.lamps.size() < 12) h.lamps.push_back({ q.p + V3((float)-q.side * 0.12f, 0.20f, 0), 0.34f });
}
// A knight at rest, hands on his sword, 1.8 to the shoulder's crown: his parts.
struct Knight { Blob coat, cloak, mail, plate, helm, brass, sword, belt; };
inline float KnightCoat(const V3& p)
{
    const float an = std::atan2(p.x, p.z), y = p.y;
    float d = Join(Egg(p, V3(0, 1.26f, 0), V3(0.232f, 0.215f, 0.155f)), Egg(p, V3(0, 1.02f, 0), V3(0.190f, 0.18f, 0.145f)), 0.08f);
    d = Join(d, Limb(p, V3(-0.17f, 1.435f, 0), V3(0.17f, 1.435f, 0), 0.072f, 0.072f), 0.05f);
    const float t = Sat((1.02f - y) / 0.72f), r = Mix(0.176f, 0.262f, t) + 0.016f * t * std::sin(an * 9 + 1.3f) + 0.007f * t * std::sin(an * 19);
    d = Join(d, Max((std::hypot(p.x, p.z * 1.18f) - r) * 0.85f, Max(y - 1.02f, 0.30f + 0.012f * std::sin(an * 7) - y)), 0.04f);
    // Slit before, for the saddle.
    return Carve(d, Limb(p, V3(0, 0.74f, 0.24f), V3(0, 0.2f, 0.32f), 0.004f, 0.050f), 0.012f);
}
inline Knight MakeKnight(float cell)
{
    Knight k;
    k.coat = Net(V3(-0.36f, 0.24f, -0.32f), V3(0.36f, 1.56f, 0.34f), cell, KnightCoat);
    k.cloak = Net(V3(-0.56f, 0.02f, -0.60f), V3(0.56f, 1.58f, 0.24f), cell, [](const V3& p)
    {
        const float t = Sat((1.50f - p.y) / 1.44f), an = std::atan2(p.x, -p.z), r = Mix(0.205f, 0.400f, std::pow(t, 0.8f)) + t * (0.030f * std::sin(an * 8 + 0.7f) + 0.012f * std::sin(an * 17 + 2 * p.y));
        const float shell = std::fabs(std::hypot(p.x * 0.86f, p.z * 1.08f) - r) * 0.8f - 0.011f, edge = p.z - Mix(0.085f, 0.030f, t);
        const float top = Join(Max(shell, Max(edge, Max(p.y - 1.46f, 0.055f + 0.012f * std::sin(an * 6) - p.y))), Max(Limb(p, V3(-0.19f, 1.450f, -0.02f), V3(0.19f, 1.450f, -0.02f), 0.090f, 0.090f), Max(p.z - 0.075f, 1.42f - p.y)), 0.02f);
        return Join(top, Limb(V3(std::fabs(p.x), p.y, p.z), V3(0.00f, 1.420f, 0.150f), V3(0.150f, 1.475f, 0.070f), 0.011f, 0.011f), 0.01f);
    });
    auto ringed = [](const V3& p, float d) { return d + 0.0030f * std::sin(p.y * 205) * std::sin((p.x + p.z) * 205); };
    k.mail = Net(V3(-0.42f, 0.10f, -0.30f), V3(0.42f, 1.62f, 0.38f), cell * 0.92f, [&](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z);
        float d = Min(Limb(p, V3(0.245f, 1.405f, 0.0f), V3(0.330f, 1.165f, 0.055f), 0.074f, 0.060f), Limb(p, V3(0.330f, 1.165f, 0.055f), V3(0.075f, 1.085f, 0.250f), 0.058f, 0.042f));
        d = Min(d, Min(Limb(p, V3(0.105f, 0.60f, 0), V3(0.125f, 0.36f, 0.015f), 0.080f, 0.064f), Limb(p, V3(0.125f, 0.36f, 0.015f), V3(0.135f, 0.12f, 0), 0.060f, 0.046f)));
        d = Join(d, Limb(q, V3(0, 1.44f, 0), V3(0, 1.58f, 0.005f), 0.118f, 0.096f), 0.03f);
        return ringed(q, d);
    });
    k.plate = Net(V3(-0.42f, -0.01f, -0.20f), V3(0.42f, 1.24f, 0.38f), cell * 0.92f, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z);
        // Knee cops, sabatons in lames, elbow cops, gauntlets folded on the grip.
        float d = Min(Egg(p, V3(0.128f, 0.350f, 0.030f), V3(0.072f, 0.070f, 0.062f)), Join(Egg(p, V3(0.140f, 0.050f, 0.075f), V3(0.052f, 0.048f, 0.135f)), Limb(p, V3(0.135f, 0.15f, 0), V3(0.137f, 0.055f, 0.01f), 0.050f, 0.050f), 0.03f) + 0.003f * std::sin(p.z * 130));
        d = Max(d, -p.y + 0.002f);
        d = Min(d, Egg(p, V3(0.336f, 1.160f, 0.045f), V3(0.066f, 0.066f, 0.066f)));
        d = Min(d, Limb(p, V3(0.150f, 1.108f, 0.200f), V3(0.075f, 1.085f, 0.250f), 0.056f, 0.044f));
        d = Min(d, Min(Fist(q, V3(0.012f, 1.130f, 0.285f), V3(0, 1, 0), V3(0, 0, 1), 1.12f), Fist(q, V3(-0.012f, 1.045f, 0.285f), V3(0, 1, 0), V3(0, 0, 1), 1.12f)));
        return d;
    });
    auto pot = [](const V3& p, float grow) { const float r = Mix(0.112f, 0.126f, Smooth(1.86f, 1.62f, p.y)) + grow, front = 0.018f * std::exp(-p.x * p.x / 0.0012f) * Smooth(-0.02f, 0.05f, p.z); return Max((std::hypot(p.x * 1.10f, p.z * 0.92f) - r - front) * 0.88f, Max(p.y - 1.845f - grow - 0.010f * (1 - (p.x * p.x + p.z * p.z) / 0.013f), 1.548f - grow - p.y - 0.05f * Max(p.z, 0.0f) / 0.12f)); };
    k.helm = Net(V3(-0.17f, 1.44f, -0.19f), V3(0.17f, 1.90f, 0.20f), cell * 0.70f, [&](const V3& p)
    {
        const V3 m(std::fabs(p.x), p.y, p.z); float d = pot(p, 0);
        d = Max(d, -Limb(m, V3(0.018f, 1.738f, 0.155f), V3(0.092f, 1.738f, 0.105f), 0.0095f, 0.0095f));            // the eyes' slits
        for (int j = 0; j < 4; j++) for (int i = 0; i < 3; i++) d = Max(d, -Egg(m, V3(0.034f + 0.021f * (float)i, 1.672f - 0.026f * (float)j, 0.146f - 0.013f * (float)i), V3(0.0052f, 0.0052f, 0.030f)));
        return d;
    });
    k.brass = Net(V3(-0.17f, 1.46f, -0.02f), V3(0.17f, 1.90f, 0.20f), cell * 0.60f, [&](const V3& p)
    {
        const float up = std::fabs(p.x) - Mix(0.0095f, 0.017f, Sat(std::fabs(p.y - 1.738f) / 0.16f)), across = Max(std::fabs(std::fabs(p.y - 1.738f) - 0.016f) - 0.0065f, -p.z + 0.01f);
        return Max(pot(p, 0.0060f), Max(Min(up, across), -pot(p, -0.012f)));
    });
    k.sword = Net(V3(-0.17f, 0.02f, 0.22f), V3(0.17f, 1.27f, 0.35f), cell * 0.62f, [](const V3& p)
    {
        const V3 q(p.x, p.y, p.z - 0.290f); const float w = Mix(0.030f, 0.016f, Smooth(0.9f, 0.08f, p.y)) * Smooth(0.03f, 0.13f, p.y) + 0.002f;
        const float blade = Max(std::fabs(q.x) * 0.24f + std::fabs(q.z) - 0.0085f + 0.0028f * std::exp(-q.x * q.x / 0.00004f), Max(std::fabs(q.x) - w, Max(p.y - 0.985f, 0.035f - p.y)));
        float d = Min(blade, Limb(q, V3(-0.130f, 0.978f, 0), V3(0.130f, 0.978f, 0), 0.0125f, 0.0125f)); d = Min(d, Min(Egg(q, V3(-0.132f, 0.978f, 0), V3(0.020f, 0.020f, 0.017f)), Egg(q, V3(0.132f, 0.978f, 0), V3(0.020f, 0.020f, 0.017f))));
        d = Min(d, Limb(q, V3(0, 0.98f, 0), V3(0, 1.19f, 0), 0.0145f, 0.0125f)); return Min(d, Egg(q, V3(0, 1.222f, 0), V3(0.036f, 0.036f, 0.022f)));
    });
    k.belt = Net(V3(-0.28f, 0.62f, -0.24f), V3(0.28f, 1.08f, 0.26f), cell, [](const V3& p)
    {
        const float own = KnightCoat(p); float d = Max(std::fabs(own - 0.004f) - 0.008f, std::fabs(p.y - 1.005f) - 0.022f);
        d = Min(d, Max(Max(own - 0.022f, 0.002f - own), Max(std::fabs(p.x - 0.055f) - 0.027f, std::fabs(p.y - 1.005f) - 0.030f) - (p.z > 0 ? 0.0f : -9.0f) + (p.z > 0 ? 0.0f : 9.0f)));
        return Min(d, Max(std::fabs(own - 0.004f) - 0.007f, Max(std::fabs(p.x - 0.075f) - 0.016f, std::fabs(p.y - 0.86f) - 0.14f) + (p.z > 0 ? 0.0f : 9.0f)));
    });
    return k;
}
// What lies on the front of a shape: (x, y) there, d off it.
inline Laid Cling(const std::function<float(const V3&)>& shape, const Placed& at, float x0, float y0, float s, float from = 0.45f)
{
    return [=](float x, float y, float d) { V3 p(x0 + s * x, y0 + s * y, from); for (int k = 0; k < 40; k++) { const float q = shape(p); if (q < 0.0015f) break; p.z -= 0.75f * q; } p.z += d; return at.P(p); };
}
inline void StampKnight(Builder& b, const Knight& k, const Placed& at)
{
    Set(b, tWhite, k.coat, at); Set(b, tWhite, k.cloak, at); Set(b, tMail, k.mail, at); Set(b, tPlate, k.plate, at); Set(b, tPlate, k.helm, at); Set(b, pTrim, k.brass, at); Set(b, tPlate, k.sword, at); Set(b, tLeatherDark, k.belt, at);
    Badge(b, tRed, Cling(KnightCoat, at, 0, 1.318f, 0.105f), at.N(V3(0, 0, 1)), Pattee(0.46f, 0.11f), { 0, 0 }, 0.003f, 5, 0.06f);
}
// A knight's shield, its point down, 1 tall and hung on a wall or a chain.
inline void Shield(Builder& b, const Placed& at)
{
    auto edge = [](float y) { return y > 0.18f ? 0.38f : 0.38f * std::pow(Max((y + 0.5f) / 0.68f, 0.0f), 0.62f); };
    const auto on = [&](float x, float y, float d) { return at.P(V3(x, y, 0.075f - 0.38f * x * x - 0.05f * y * y + d)); };
    for (int s = 0; s < 2; s++) { Dab(b, s ? pWood : tShield); b.Surface(20, 26, [&](float u, float v) { const float y = Mix(-0.5f, 0.5f, v); return on((2 * u - 1) * edge(y), y, s ? -0.016f : 0.0f); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return at.N(V3(0, 0, s ? -1.0f : 1.0f)); }); }
    std::vector<V3> rim; for (int k = 0; k <= 24; k++) { const float y = Mix(-0.5f, 0.5f, (float)k / 24); rim.push_back(on(edge(y), y, -0.006f)); } for (int k = 1; k < 10; k++) rim.push_back(on(0.38f * (1 - 2 * (float)k / 10), 0.5f, -0.006f)); for (int k = 24; k > 0; k--) { const float y = Mix(-0.5f, 0.5f, (float)k / 24); rim.push_back(on(-edge(y), y, -0.006f)); }
    const float scale = Len(at.x); Rod(b, tPlate, rim, 0.016f * scale, 8, true);
    Badge(b, tRed, [&](float x, float y, float d) { return on(0.31f * x, 0.10f + 0.31f * y, d); }, at.N(V3(0, 0, 1)), Pattee(0.42f, 0.10f, 1.25f), { 0, 0 }, 0.006f, 5, 0.06f);
    Dab(b, tPlate); LatheOn(b, on(0, 0.10f, 0.004f), at.N(V3(0, 0, 1)), { { 0.0f, 0.045f * scale }, { 0.035f * scale, 0.036f * scale }, { 0.055f * scale, 0.010f * scale }, { 0.075f * scale, 0.006f * scale }, { 0.080f * scale, 0.0f } }, 24);
}
// A long white banner with a red cross, three-tailed, on a rod.
inline void CrossBanner(Builder& b, const V3& top, const V3& n, float half, float length)
{
    const V3 s = Norm(Cross(V3(0, 1, 0), n)); const float phase = 6.28f * Hash01((uint32_t)std::lround(top.x * 100 + 5000), (uint32_t)std::lround(top.z * 100), 6201);
    auto at = [&](float a, float y, float d) { return top + s * a + V3(0, -y, 0) + n * (0.016f * std::sin(a * 15 + phase + 0.7f * std::sin(1.6f * y)) * (0.3f + 0.7f * Sat(y / 0.7f)) + 0.010f * std::sin(2.8f * y + phase) + d); };
    auto end = [&](float a) { const float q = std::fabs(a) / half; return length * (0.86f + 0.14f * std::fabs(std::cos(1.5f * kPi * q))); };
    Dab(b, tWhite); b.Surface(30, 44, [&](float u, float v) { const float a = (2 * u - 1) * half; return at(a, v * end(a), 0); }, [&](float u, float v) { return P2{ (2 * u - 1) * half, v * length }; }, [&](const V3&) { return n; });
    for (int e = -1; e <= 1; e += 2) { std::vector<P2> p; for (int k = 0; k <= 12; k++) p.push_back({ (float)e * (half - 0.022f), 0.03f + (0.90f * length - 0.05f) * (float)k / 12 }); Drawn(b, tRed, at, n, p, [](float) { return 0.0095f; }, 0.002f); }
    const float r = 0.66f * half; Badge(b, tRed, [&](float x, float y, float d) { return at(r * x, 0.36f * length - r * y, d); }, n, Pattee(0.44f, 0.10f, 1.35f), { 0, 0 }, 0.0025f, 5, 0.04f);
    const V3 bar = top + V3(0, 0.018f, 0); Rod(b, pDark, { bar - s * (half + 0.07f), bar, bar + s * (half + 0.07f) }, 0.013f, 8);
    for (int e = -1; e <= 1; e += 2) { Dab(b, pDark); Spike(b, bar + s * ((float)e * (half + 0.06f)), bar + s * ((float)e * (half + 0.16f)), 0.026f, 0.002f, 8); Rod(b, pDark, { bar + s * ((float)e * 0.7f * half), bar + s * ((float)e * 0.7f * half) + V3(0, 0.06f, 0) - n * 0.32f }, 0.007f, 6); }
}
inline void TemplarTable(Builder& b, const V3& t, float sd)
{
    // An oak chest-table with a map, a wax seal, books, a goblet and candles.
    const float hx = 0.30f, hz = 0.42f, y = 0.66f; auto put = [&](float x, float yy, float z) { return t + V3(x * sd, yy, z); };
    for (int k = 0; k < 4; k++) { Dab(b, pWood); Block(b, put(-hx + (2 * hx) * ((float)k + 0.5f) / 4, y - 0.018f, 0), V3(hx / 4 - 0.002f, 0.018f, hz), 0.005f, 3); }
    Dab(b, pWood); Block(b, put(0, 0.33f, 0), V3(hx - 0.05f, 0.27f, hz - 0.05f), 0.008f, 3); Block(b, put(0, 0.05f, 0), V3(hx - 0.02f, 0.05f, hz - 0.02f), 0.012f, 3);
    for (int e = -1; e <= 1; e += 2) for (float yy : { 0.13f, 0.54f }) Bar(b, pDark, put(-hx + 0.044f, yy, (float)e * (hz - 0.11f) - 0.025f), put(-hx + 0.044f, yy, (float)e * (hz - 0.11f) + 0.025f), 0.050f, 0.008f, V3(1, 0, 0));
    const Placed sh{ put(-hx + 0.047f, 0.34f, 0), V3(0, 0, sd * 0.30f), V3(0, 0.30f, 0), V3(-sd * 0.30f, 0, 0) }; Badge(b, tRed, [&](float x, float yy, float d) { return sh.P(V3(0.55f * x, 0.55f * yy, 0.01f + d)); }, V3(-sd, 0, 0), Pattee(0.44f, 0.1f), { 0, 0 }, 0.02f, 3, 0.1f);
    const auto map = [&](float x, float z, float d) { return put(-0.06f + 0.19f * x, y + 0.004f + 0.010f * std::pow(std::fabs(z), 6.0f) + 0.004f * std::sin(4 * x + 2 * z) * x * x + d, -0.10f + 0.26f * z); };
    Dab(b, tMap); b.Surface(14, 18, [&](float u, float v) { return map(2 * u - 1, 2 * v - 1, 0); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 1, 0); });
    for (int k = 0; k < 9; k++) { std::vector<P2> p; const float a0 = 6.28f * Hash01(k, 6211), x0 = 1.5f * (Hash01(k, 6213) - 0.5f), z0 = 1.6f * (Hash01(k, 6215) - 0.5f); for (int q = 0; q < 7; q++) p.push_back({ Min(Max(x0 + 0.10f * (float)q * std::cos(a0 + 0.5f * std::sin((float)(q + k))), -0.9f), 0.9f), Min(Max(z0 + 0.10f * (float)q * std::sin(a0 + 0.8f * std::sin((float)(2 * q + k))), -0.92f), 0.92f) }); Drawn(b, tInk, map, V3(0, 1, 0), p, [](float) { return 0.011f; }, 0.0004f); }
    Dab(b, tWax); b.Lathe(put(0.02f, y + 0.005f, 0.09f), { { 0.001f, 0.004f }, { 0.018f, 0.004f }, { 0.020f, 0.008f }, { 0.027f, 0.007f }, { 0.030f, 0.0f } }, 20);
    ClosedBook(b, put(0.16f, y, 0.27f), 0.19f, 0.25f, 0.050f, 0.2f, tLeatherDark, tMap); ClosedBook(b, put(0.16f, y + 0.051f, 0.27f), 0.17f, 0.23f, 0.040f, -0.15f, pSeat, tMap);
    OldGoblet(b, put(-0.10f, y, 0.28f)); for (int k = 0; k < 3; k++) WaxCandle(b, put(0.18f + 0.05f * (float)(k % 2), y, -0.31f + 0.09f * (float)k), 0.024f, 0.08f + 0.07f * (float)((k * 2) % 3));
}
struct Stand { V3 p, face; };
inline std::vector<Stand> KnightStands(const Hall& h)
{
    std::vector<Stand> v;
    for (int e = -1; e <= 1; e += 2) { const float sd = (float)e, x = sd * (h.hw - 0.40f); const float z = BayMiddle(h, 0) + 0.35f; v.push_back({ V3(x, h.floor, z), Norm(V3(-sd, 0, 0.55f)) }); const float z2 = BayMiddle(h, h.bays - 1), x2 = sd * (h.hw - 0.40f); v.push_back({ V3(x2, h.FloorAt(x2, z2 - 0.3f), z2), Norm(V3(-sd, 0, -0.30f)) }); }
    return v;
}
inline void BuildTemplar(Builder& b, const Hall& h)
{
    static const Knight knight = MakeKnight(0.0105f);
    BuildDungeonShell(b, h, { 0, false, false, false });
    VaultFront(b, h, pStone);
    BuildFloor(b, h);
    const std::vector<Hoop> hoops = Hoops(h);
    for (const Hoop& q : hoops) BuildHoop(b, h, q);
    // Shields hang under the great hoop, one to each side.
    for (int e = -1; e <= 1; e += 2) Shield(b, Facing(hoops[0].c + V3(0, -0.36f, (float)e * 0.03f), V3(0, 0, (float)e), 0.44f));
    for (const Stand& s : KnightStands(h))
    {
        const float half = 0.33f, tall = 0.22f; for (int j = 0; j < 2; j++) { Dab(b, pStone); Block(b, s.p + V3(0, tall * (0.25f + 0.5f * (float)j), 0), V3(half - 0.04f * (float)j, 0.25f * tall, half - 0.04f * (float)j), 0.014f, 5); }
        StampKnight(b, knight, Facing(s.p + V3(0, tall, 0), s.face, 0.98f));
    }
    const Lancet w = WindowOf(h);
    for (int e = -1; e <= 1; e += 2) for (int k = 1; k + 1 < h.bays; k++) CrossBanner(b, V3((float)e * (h.hw + 0.06f), w.spring + 0.25f, BayMiddle(h, k)), V3((float)-e, 0, 0), Min(w.r - 0.06f, 0.40f), Min(w.spring + 0.20f - w.y0, 1.9f));
    // The front: red curtains, shields and crosses over the screen.
    const Frame f = FrontWall(h); const float A = h.open + 0.30f, room = Min(h.hw - 0.42f - A, 0.95f), top = Min(h.top + 0.40f, BarrelAt(h, A + 0.5f) - 0.3f), foot = h.floor + NeonStage(h) + 0.06f;
    for (int e = -1; e <= 1; e += 2)
    {
        if (room > 0.3f) { const float a = (float)e * A, c = (float)e * (A + room); Drape(b, pCloth, f, Min(a, c), Max(a, c), foot, top, 0.08f, 0.60f, (float)e * (A + 0.80f * room), 0.050f); Rod(b, pDark, { f.At(a - (float)e * 0.08f, top + 0.02f, 0.14f), f.At(c + (float)e * 0.08f, top + 0.02f, 0.14f) }, 0.017f, 10); Candelabrum(b, BrazierAt(h, e) + V3(0, 0, 0.12f), 1.55f, 6, 0.25f); }
        const float x = (float)e * 0.62f * A, y = h.top + 0.62f; if (y + 0.4f < BarrelAt(h, x)) Shield(b, Facing(f.At(x, y, 0.02f), V3(0, 0, 1), 0.62f));
    }
    if (h.apex - h.top > 1.5f) { const float y = Mix(h.top + 0.25f, h.apex, 0.42f); Dab(b, pStone); std::vector<P2> ring; for (int k = 0; k < 48; k++) { const float a = 2 * kPi * (float)k / 48; ring.push_back({ 0.42f * std::cos(a), y + 0.42f * std::sin(a) }); } b.Sweep(f, ring, true, Outwards({ { 0, 0 }, { 0.0f, 0.05f }, { 0.02f, 0.07f }, { 0.06f, 0.07f }, { 0.09f, 0.0f } }), 0.1f); Badge(b, tRed, [&](float x, float yy, float d) { return f.At(0.36f * x, y + 0.36f * yy, d); }, f.n, Pattee(0.44f, 0.10f), { 0, 0 }, 0.035f, 4, 0.12f); }
    // Swords crossed under the shields: on the back wall, with three banners.
    for (int e = -1; e <= 1; e++) { const float x = 0.52f * (float)e * h.hw, y = Min(BarrelAt(h, x) - 0.75f, LastRow(h) + 3.5f); CrossBanner(b, V3(x, y, h.zB - 0.34f), V3(0, 0, -1), e ? 0.40f : 0.50f, e ? 2.0f : 2.3f); if (e) Candelabrum(b, V3(x + (float)e * 0.72f, LastRow(h), h.zB - 0.42f), 1.45f, 5, 0.22f); }
    for (const WallLamp& q : WallLamps(h))
    {
        // Two candles on an iron bracket.
        const float sd = (float)q.side; const V3 wall(sd * (h.hw + 0.005f), q.p.y, q.p.z);
        Dab(b, pDark); b.Cushion(V3(0.014f, 0.17f, 0.045f), 0.008f, 0, 3, [&](const V3& p) { return wall + p; }); Badge(b, pDark, [&](float x, float y, float d) { return wall + V3(-sd * (0.014f + d), 0.21f + 0.075f * y, 0.075f * x); }, V3(-sd, 0, 0), Pattee(0.44f, 0.1f), { 0, 0 }, 0.010f, 2, 0.2f);
        for (int e = -1; e <= 1; e += 2) { std::vector<V3> s; for (int k = 0; k <= 14; k++) { const float t = (float)k / 14; s.push_back(wall + V3(-sd * (0.01f + 0.17f * std::sin(0.5f * kPi * t)), -0.10f - 0.05f * std::sin(kPi * t) + 0.10f * t * t, (float)e * 0.13f * t)); } Rod(b, pDark, s, 0.0105f, 7); const V3 c = s.back(); Dab(b, pDark); b.Lathe(c, { { 0.020f, 0.022f }, { 0.050f, 0.036f }, { 0.052f, 0.026f }, { 0.020f, 0.004f }, { 0.001f, -0.045f } }, 14); WaxCandle(b, c + V3(0, 0.02f, 0), 0.026f, 0.12f + 0.05f * Hash01((uint32_t)(q.p.z * 100), e + 3, 6221)); }
    }
    for (int e = -1; e <= 1; e += 2)
    {
        const V3 t = SideTable(h, e) + V3((float)e * 0.18f, 0, 0); TemplarTable(b, t, (float)e);
        for (int r = 0; r < kRows; r++) { const V3 c = CrateAt(h, r, e) + V3((float)e * 0.04f, 0, 0); RoundTable(b, c, 0.18f, 0.55f); if (r == 1) { OldGoblet(b, c + V3(0, 0.55f, 0.07f)); WaxCandle(b, c + V3(0.04f, 0.55f, -0.07f), 0.026f, 0.08f); } else for (int k = 0; k < 3; k++) { const float a = 2.1f * (float)k; WaxCandle(b, c + V3(0.065f * std::cos(a), 0.55f, 0.065f * std::sin(a)), 0.024f, 0.05f + 0.04f * (float)k); } }
    }
}
inline void TemplarSeat(const SeatKit& k)
{
    k.Nails(pTrim); k.Cups(pTrim);
    Badge(k.b, pEmblem, k.OnShell(0.385f, 0.118f), k.Behind(), Pattee(0.44f, 0.10f), { 0, 0 }, 0.0040f, 4, 0.10f);
    const V3 n = Norm(k.back(V3(0, 0, -1)) - k.back(V3(0, 0, 0)));
    Dab(k.b, pSeat); for (int j = 0; j < 2; j++) for (int i = -1; i <= 1; i++) Stud(k.b, k.back(V3(0.17f * (float)i, j ? 0.315f : 0.170f, -0.083f)), n, 0.0125f);
    if (k.row == 2 && k.col == 0) As(k.b, tRed, [&]() { Throw(k.b, k.back, -0.32f, 0.16f, 0.36f, 0.12f, Knit, 6231); });
}
inline std::vector<Glow> TemplarGlows(const Hall& h)
{
    std::vector<Glow> g; const V3 wax(1.0f, .50f, .17f);
    // Lamps hidden at the columns' feet light the stone upwards.
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k <= h.bays; k++) { const float z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.40f), h.zB - 0.45f), x = (float)e * (h.hw - 0.52f); g.push_back({ V3(x, h.FloorAt(x, z) + 0.10f, z), Norm(V3((float)e * 0.35f, 1, 0)), 0.012f, 0, V3(1.0f, .52f, .19f) * 7.0f }); g.push_back({ V3((float)e * (h.hw - 0.42f), Springing(h) + 0.06f, z), Norm(V3(-(float)e * 0.6f, 1, 0)), 0.012f, 0, V3(1.0f, .52f, .19f) * 6.0f }); }
    for (int e = -1; e <= 1; e += 2)
    {
        for (int r = 0; r < kRows; r++) g.push_back({ CrateAt(h, r, e) + V3((float)e * 0.04f, 0.72f, 0), V3(), 0.0060f, 0.10f, wax * 6.0f });
        g.push_back({ SideTable(h, e) + V3((float)e * 0.38f, 0.90f, -0.20f), V3(), 0.0070f, 0.10f, wax * 6.0f });
        g.push_back({ V3((float)e * (0.52f * h.hw + 0.72f), LastRow(h) + 1.66f, h.zB - 0.42f), V3(), 0.016f, 0.24f, wax * 6.0f });
    }
    return g;
}
} // namespace lux
