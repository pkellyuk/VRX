#pragma once

// The art deco cinema (XHALLS.md): a salon (room_salon.h) of black marble and gold. A stepped
// ceiling with sunbursts, a chandelier in tiers, lit grilles beside the screen, gowned statues
// that hold up lamps, and a window with a gold skyline in it.

namespace lux
{
enum DecoPaint { dGlass = pFirst, dSatin, dBronze, dRay, dLeadLine, dNight };
inline Look DecoLook()
{
    const V3 gold(0.80f, 0.50f, 0.185f);
    std::vector<Paint> p((size_t)dNight + 1);
    p[pBlack] = Matt(V3(.006f, .006f, .006f), 0.4f); p[pCarpet] = Made(Fabric, V3(1, 1, 1), 0.06f, 0.45f, 0, 2.4f); p[pSeat] = Made(Fabric, V3(.062f, .0042f, .0095f), 0.34f, 0.95f); p[pNosing] = LightOf(V3(1.15f, 0.56f, 0.15f)); p[pStep] = LightOf(V3(1.0f, 0.48f, 0.12f));
    p[pCase] = MetalOf(gold * 0.32f, 0.62f); p[pWall] = Made(Veined, V3(.020f, .017f, .018f), 0.86f); p[pWall].metal = V3(.80f, .52f, .24f); p[pCeiling] = Matt(V3(.017f, .012f, .010f), 0.80f);
    p[pMetal] = MetalOf(gold, 0.78f); p[pDark] = MetalOf(V3(.17f, .11f, .06f), 0.55f); p[pWaxen] = Made(Waxen, V3(.66f, .50f, .31f)); p[pWaxen].emit = V3(2.0f, .84f, .20f); p[pFlame] = LightOf(V3(8, 3.4f, .8f), Flaming);
    p[pLampA] = LightOf(V3(2.5f, 1.52f, 0.66f), PaperLit, V3(.4f, .34f, .26f)); p[pLampB] = LightOf(V3(2.9f, 2.0f, 1.12f), Glowing, V3(.5f, .45f, .36f)); p[pLine] = LightOf(V3(5.6f, 2.9f, 0.86f)); p[pLine2] = LightOf(V3(3.0f, 1.5f, 0.42f));
    p[pCloth] = Made(Fabric, V3(.085f, .0050f, .0115f), 0.34f, 0.95f); p[pCloth2] = p[pCloth]; p[pStone] = p[pWall]; p[pWood] = Made(Grained, V3(.060f, .026f, .014f), 0.75f); p[pTrim] = MetalOf(gold, 0.80f); p[pEmblem] = MetalOf(gold * 0.95f, 0.70f, Woven); p[pEmblem].c = V3(.30f, .17f, .055f);
    p[dGlass] = LightOf(V3(1.45f, 0.78f, 0.26f), PaperLit, V3(.3f, .25f, .18f)); p[dSatin] = MetalOf(V3(.86f, .60f, .27f), 0.62f); p[dBronze] = MetalOf(V3(.86f, .52f, .185f), 0.70f); p[dRay] = MetalOf(V3(.72f, .42f, .14f), 0.72f); p[dLeadLine] = LightOf(V3(1.15f, 0.56f, 0.15f)); p[dNight] = Matt(V3(.010f, .012f, .018f), 0.90f);
    Look l = Basic(p);
    l.wall = V3(.040f, .022f, .010f); l.up = V3(.060f, .034f, .014f); l.down = V3(.026f, .008f, .007f);
    l.cove = V3(1.9f, 1.0f, 0.32f); l.left = V3(.16f, .085f, .030f); l.right = V3(.22f, .125f, .045f); l.ring = V3(1.5f, 0.92f, 0.40f);
    l.air = V3(.045f, .025f, .012f); l.toe = 0.016f; l.gain = 1.12f; l.line = V3(1.0f, .52f, .17f); l.edge = V3(.030f, .015f, .005f);
    return l;
}
inline Tray DecoTray(const Hall& h) { return { h.hw - 0.86f, h.zF + 0.80f, h.zB - 0.80f, 0.20f }; }
inline Tray DecoInner(const Hall& h) { const Tray t = DecoTray(h); return { t.x - 0.62f, t.z0 + 0.62f, t.z1 - 0.62f, 0.17f }; }
inline V3 DecoLamp(const Hall& h) { const Tray t = DecoTray(h); return V3(0, h.cornice + t.deep + 0.17f - 0.10f, Mix(t.z0, t.z1, 0.48f)); }
inline float DecoLampR(const Hall& h) { return Min(0.72f, 0.42f * DecoInner(h).x); }
inline V3 DecoStatue(const Hall& h, int side) { return V3((float)side * (h.hw - 0.46f), h.floor, h.zF + 1.42f); }
inline float DecoStatueTall(const Hall& h) { return Min(1.02f, (h.cornice - h.floor - 0.98f) / 2.42f); }
inline std::vector<V3> DecoSconces(const Hall& h)
{
    std::vector<V3> v;
    for (int side = -1; side <= 1; side += 2) for (int k = 1; k < h.bays; k++) { const float z = h.zF + ((float)k + 0.02f) * h.bay; if (side > 0 && k == 1) continue; v.push_back(V3((float)side * h.hw, Max(h.FloorAt((float)side * h.hw, z) + 1.55f, h.cornice - 1.35f), z)); }
    return v;
}
struct Arched { float z, r, y0, spring; };
inline Arched DecoWindow(const Hall& h) { const float z = h.zF + 1.56f * h.bay, r = Min(0.98f, 0.5f * h.bay - 0.20f), top = h.cornice - 0.26f; return { z, r, Max(h.FloorAt(h.hw, z + r) + 0.42f, top - r - 1.75f), top - r }; }
inline void DecoLayout(Hall& h)
{
    SalonLayout(h, 0.37f);
    const V3 c = DecoLamp(h);
    h.lamps.push_back({ c + V3(0, -0.34f, 0), 1.05f });
    for (int e = -1; e <= 1; e += 2) h.lamps.push_back({ DecoStatue(h, e) + V3(-(float)e * 0.03f, 0.74f + 2.32f * DecoStatueTall(h), 0.03f), 0.34f });
    for (const V3& p : DecoSconces(h)) h.lamps.push_back({ p + V3(p.x < 0 ? 0.20f : -0.20f, 0.02f, 0), 0.15f });
}
// A gowned woman holding a lamp over her head, 1 to the crown of it: her gown falls in folds.
inline Blob GownedLady(float cell)
{
    return Net(V3(-0.46f, -0.02f, -0.40f), V3(0.46f, 2.24f, 0.40f), cell, [](const V3& p)
    {
        // She stands on one leg, her hip out; her right arm up, her left down with a fold of her gown.
        const float sway = 0.030f * std::sin(2.2f * p.y - 0.3f); const V3 q(p.x - sway, p.y, p.z);
        const V3 m(std::fabs(q.x), q.y, q.z);
        const float an = std::atan2(q.x, q.z), low = Smooth(0.95f, 0.10f, q.y);
        float gown = Join(Egg(q, V3(0, 1.255f, 0.0f), V3(0.150f, 0.170f, 0.098f)), Egg(q, V3(0, 0.955f, -0.006f), V3(0.158f, 0.190f, 0.120f)), 0.085f);
        gown = Join(gown, Egg(m, V3(0.056f, 1.245f, 0.056f), V3(0.066f, 0.064f, 0.062f)), 0.05f);
        const float r = Mix(0.128f, 0.250f, std::pow(low, 1.8f)), skirt = Max((std::hypot(q.x, (q.z + 0.03f * low) * 1.12f) - r) * 0.92f, Max(q.y - 1.0f, 0.02f - q.y));
        gown = Join(gown, skirt, 0.09f);
        // Its folds hang from the hip; a sash crosses to the shoulder.
        gown += (0.0125f * std::sin(an * 11 + 2.6f * q.y) + 0.0055f * std::sin(an * 23 - 3.1f * q.y)) * Smooth(1.06f, 0.55f, q.y);
        gown += 0.0055f * std::sin(q.y * 62 + 36 * q.x) * Smooth(0.86f, 0.98f, q.y) * Smooth(1.40f, 1.22f, q.y);
        gown = Join(gown, Limb(q, V3(-0.13f, 0.98f, 0.075f), V3(0.10f, 1.36f, 0.055f), 0.042f, 0.030f), 0.024f);
        // A train down her left side from the hand.
        const float t = Sat((0.92f - q.y) / 0.85f); const V3 c(0.235f + 0.02f * std::sin(5 * q.y), 0, 0.02f - 0.05f * t);
        gown = Join(gown, Max((std::hypot((q.x - c.x) / 0.60f, q.z - c.z) - (0.060f + 0.055f * t) + 0.010f * std::sin(std::atan2(q.x - c.x, q.z - c.z) * 7 + 3 * q.y)) * 0.6f, Max(q.y - 0.93f, 0.05f - q.y)), 0.03f);
        float d = Join(gown, Limb(q, V3(-0.145f, 1.385f, 0), V3(0.145f, 1.385f, 0), 0.046f, 0.046f), 0.035f);
        d = Join(d, Limb(q, V3(0, 1.38f, -0.005f), V3(0, 1.50f, 0.006f), 0.043f, 0.036f), 0.028f);
        // Arms.
        d = Join(d, Min(Limb(q, V3(-0.155f, 1.395f, 0), V3(-0.215f, 1.66f, 0.030f), 0.044f, 0.034f), Limb(q, V3(-0.215f, 1.66f, 0.030f), V3(-0.060f, 1.930f, 0.040f), 0.034f, 0.023f)), 0.018f);
        d = Join(d, Min(Limb(q, V3(0.155f, 1.390f, 0), V3(0.240f, 1.15f, -0.040f), 0.043f, 0.033f), Limb(q, V3(0.240f, 1.15f, -0.040f), V3(0.235f, 0.915f, 0.030f), 0.033f, 0.022f)), 0.018f);
        d = Join(d, Egg(q, V3(-0.048f, 1.975f, 0.042f), V3(0.028f, 0.046f, 0.026f)), 0.016f);
        for (int k = 0; k < 5; k++) { const float a = 1.35f * (float)k; d = Join(d, Limb(q, V3(-0.045f + 0.024f * std::cos(a), 1.995f, 0.042f + 0.024f * std::sin(a)), V3(-0.045f + 0.050f * std::cos(a), 2.045f, 0.042f + 0.050f * std::sin(a)), 0.0095f, 0.0075f), 0.008f); }
        d = Join(d, Egg(q, V3(0.236f, 0.880f, 0.030f), V3(0.024f, 0.050f, 0.030f)), 0.014f);
        // Her head, tilted to the light; hair in finger waves, rolled at the nape.
        const float tl = 0.30f; const V3 o = q - V3(0, 1.475f, 0.012f); const V3 hd(o.x, o.y * std::cos(tl) + o.z * std::sin(tl), -o.y * std::sin(tl) + o.z * std::cos(tl));
        d = Join(d, Visage(hd * 1.0f), 0.012f);
        const V3 hm(std::fabs(hd.x), hd.y, hd.z);
        float hair = Carve(Egg(hm, V3(0, 0.146f, -0.018f), V3(0.092f, 0.105f, 0.104f)), Egg(hm, V3(0, 0.082f, 0.094f), V3(0.066f, 0.100f, 0.062f)), 0.010f) + 0.0042f * std::sin(hd.y * 105 + 14 * hd.z + 3 * std::sin(22 * hd.x));
        hair = Join(hair, Egg(hd, V3(0, 0.075f, -0.095f), V3(0.066f, 0.038f, 0.036f)) + 0.002f * std::sin(hd.x * 190), 0.010f);
        d = Join(d, hair, 0.004f);
        // Her feet on the plinth.
        return Join(d, Egg(m, V3(0.075f, 0.030f, 0.235f), V3(0.040f, 0.028f, 0.075f)), 0.012f);
    });
}
inline void DecoFan(Builder& b, int paint, const Laid& at, const V3& face, float thick)
{
    // A spread fan: a stepped tower between feathers.
    Badge(b, paint, at, face, { { -0.13f, -0.20f }, { 0.0f, -0.62f }, { 0.13f, -0.20f }, { 0.25f, 1.0f }, { -0.25f, 1.0f } }, { 0, 0.2f }, thick);
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 3; k++)
    {
        const float a = 0.5f * kPi - (float)e * (0.42f + 0.30f * (float)k), l = 1.16f - 0.17f * (float)k, c = std::cos(a), s = std::sin(a), w0 = 0.022f, w1 = 0.088f - 0.010f * (float)k, x0 = (float)e * (0.06f + 0.035f * (float)k), y0 = -0.52f + 0.11f * (float)k;
        Badge(b, paint, at, face, { { x0 - w0 * s, y0 + w0 * c }, { x0 + w0 * s, y0 - w0 * c }, { x0 + l * c + w1 * s, y0 + l * s - w1 * c }, { x0 + (l + 0.07f) * c, y0 + (l + 0.07f) * s }, { x0 + l * c - w1 * s, y0 + l * s + w1 * c } }, { x0 + 0.55f * l * c, y0 + 0.55f * l * s }, thick);
    }
    Badge(b, paint, at, face, Polygon(16, 0.10f, 0), { 0, 0 }, 0.0f);
}
// A lamp of fluted glass in a gold cage on the wall.
inline void DecoSconce(Builder& b, const V3& p)
{
    const float sd = p.x < 0 ? 1.0f : -1.0f;
    const Frame f{ V3(p.x, p.y, p.z), V3(0, 0, 1), V3(sd, 0, 0) };
    auto half = [&](int paint, const std::vector<P2>& pr, int facets, float swell)
    {
        Dab(b, paint);
        for (size_t q = 0; q + 1 < pr.size(); q++) b.Surface(facets * 3, 4, [&](float u, float v) { const float a = kPi * u, r = Mix(pr[q].a, pr[q + 1].a, v) * (1 + swell * std::fabs(std::sin(a * (float)facets))); return f.At(-r * std::cos(a), Mix(pr[q].b, pr[q + 1].b, v), 0.012f + 0.85f * r * std::sin(a)); }, [&](float u, float v) { return P2{ u * 2, (Mix(pr[q].b, pr[q + 1].b, v) + 0.55f) / 0.95f }; }, [&](const V3& w) { return w - p; });
    };
    half(dGlass, { { 0.020f, -0.42f }, { 0.095f, -0.16f }, { 0.118f, 0.10f }, { 0.122f, 0.30f } }, 5, 0.05f);
    half(dGlass, { { 0.135f, 0.32f }, { 0.150f, 0.44f } }, 5, 0.05f);
    half(pTrim, { { 0.0f, -0.52f }, { 0.012f, -0.50f }, { 0.026f, -0.44f }, { 0.028f, -0.41f } }, 5, 0); half(pTrim, { { 0.128f, 0.285f }, { 0.146f, 0.295f }, { 0.146f, 0.325f }, { 0.132f, 0.332f } }, 5, 0); half(pTrim, { { 0.150f, 0.432f }, { 0.162f, 0.440f }, { 0.162f, 0.458f }, { 0.146f, 0.462f } }, 5, 0); half(pTrim, { { 0.104f, -0.165f }, { 0.108f, -0.158f }, { 0.108f, -0.146f }, { 0.100f, -0.140f } }, 5, 0);
    for (int k = 0; k <= 5; k++) { const float a = kPi * (float)k / 5; std::vector<V3> w; for (const P2& q : { P2{ 0.024f, -0.42f }, P2{ 0.100f, -0.16f }, P2{ 0.123f, 0.10f }, P2{ 0.128f, 0.30f }, P2{ 0.154f, 0.44f } }) w.push_back(f.At(-q.a * std::cos(a), q.b, 0.014f + 0.85f * q.a * std::sin(a))); Rod(b, pTrim, w, 0.0048f, 6); }
    Boxed(b, pTrim, f, -0.075f, 0.075f, -0.30f, 0.52f, 0, 0.016f);
}
inline void DecoChandelier(Builder& b, const Hall& h)
{
    const V3 c = DecoLamp(h); const float R = DecoLampR(h); const int n = 24;
    // Drums of glass, each smaller and lower, framed in gold.
    const float r[4] = { R, 0.70f * R, 0.43f * R, 0.17f * R }, y1[4] = { 0.0f, -0.155f, -0.30f, -0.43f }, y0[4] = { -0.20f, -0.33f, -0.455f, -0.58f };
    for (int k = 0; k < 4; k++)
    {
        const int m = k == 3 ? 8 : n - 6 * k; const float ro = r[k], ri = k < 3 ? r[k + 1] * 0.96f : 0.012f, foot = k == 3 ? 0.25f : 0.97f;
        Dab(b, dGlass);
        b.Surface(m, 3, [&](float u, float v) { const float a = 2 * kPi * u, q = Mix(ro * foot, ro, v); return c + V3(q * std::cos(a), Mix(y0[k], y1[k], v), q * std::sin(a)); }, [&](float u, float v) { return P2{ 3 * u, 0.2f + 0.5f * v }; }, [&](const V3& p) { return V3(p.x - c.x, 0, p.z - c.z); });
        if (k < 3) { Dab(b, dGlass); b.Surface(m, 3, [&](float u, float v) { const float a = 2 * kPi * u, q = Mix(ro * foot, ri, v); return c + V3(q * std::cos(a), y0[k] + 0.012f * v, q * std::sin(a)); }, [&](float u, float v) { return P2{ 3 * u, 0.30f + 0.2f * v }; }, [&](const V3&) { return V3(0, -1, 0); }); }
        for (float y : { y0[k], y1[k] }) { const float q = y == y0[k] ? ro * foot : ro; std::vector<V3> ring; for (int s = 0; s < m; s++) { const float a = 2 * kPi * (float)s / m; ring.push_back(c + V3(q * std::cos(a), y, q * std::sin(a))); } Rod(b, pTrim, ring, k == 0 ? 0.013f : 0.010f, 8, true); }
        for (int s = 0; s < m; s++) { const float a = 2 * kPi * (float)s / m; const V3 d(std::cos(a), 0, std::sin(a)); Bar(b, pTrim, c + d * (ro * foot) + V3(0, y0[k], 0), c + d * ro + V3(0, y1[k], 0), 0.010f, 0.013f, d); if (k < 3 && s % 2 == 0) Bar(b, pTrim, c + d * (ro * foot) + V3(0, y0[k], 0), c + d * ri + V3(0, y0[k] + 0.012f, 0), 0.007f, 0.008f); }
    }
    Dab(b, pTrim); b.Lathe(c, { { 0.036f, -0.565f }, { 0.040f, -0.585f }, { 0.018f, -0.62f }, { 0.026f, -0.64f }, { 0.001f, -0.70f } }, 20);
    Dab(b, pTrim); const float up = h.cornice + DecoTray(h).deep + DecoInner(h).deep - c.y; b.Lathe(c, { { R * 1.03f, up }, { R * 1.05f, 0.4f * up }, { R * 1.02f, 0.01f }, { R * 0.98f, 0.0f } }, 48);
}
// A tall lit panel in gold bars: a fountain of plumes over a stepped tower.
inline void DecoGrille(Builder& b, const Frame& f, float mid, float half, float y0, float y1)
{
    const float H = y1 - y0;
    Boxed(b, pCeiling, f, mid - half - 0.07f, mid + half + 0.07f, y0 - 0.07f, y1 + 0.07f, 0, 0.030f);
    Dab(b, dGlass); b.Surface(8, 24, [&](float u, float v) { return f.At(mid + half * (2 * u - 1), Mix(y0, y1, v), 0.034f); }, [&](float u, float v) { return P2{ u * 1.7f, 0.12f + 0.62f * v * (1.35f - v) }; }, [&](const V3&) { return f.n; });
    // Behind the bars, dark ground above, so that the light rises from below.
    const Laid at = [&](float x, float y, float d) { return f.At(mid + x * half, y0 + y * H, 0.038f + d); };
    for (int e = -1; e <= 1; e += 2) Badge(b, dNight, at, f.n, { { (float)e * 0.99f, 1.0f }, { (float)e * 0.30f, 1.0f }, { (float)e * 0.24f, 0.78f }, { (float)e * 0.52f, 0.66f }, { (float)e * 0.99f, 0.62f } }, { (float)e * 0.70f, 0.82f }, 0.002f, 2, 0.02f);
    Badge(b, dNight, at, f.n, { { -0.62f, 0.0f }, { 0.62f, 0.0f }, { 0.62f, 0.19f }, { 0.36f, 0.27f }, { 0.0f, 0.29f }, { -0.36f, 0.27f }, { -0.62f, 0.19f } }, { 0, 0.12f }, 0.014f, 2, 0.05f);
    Moulded(b, pTrim, f, mid - half, mid + half, y0, y1, 0.032f, 0.075f);
    auto bar = [&](float x0, float ya, float x1, float yb, float w = 0.016f) { Bar(b, pTrim, at(x0, ya, 0.016f), at(x1, yb, 0.016f), w, 0.022f, f.n); };
    for (float x : { -0.36f, -0.18f, 0.0f, 0.18f, 0.36f }) bar(x, 0.0f, x, 0.27f - 0.10f * std::fabs(x));
    bar(-0.62f, 0, -0.62f, 0.19f); bar(0.62f, 0, 0.62f, 0.19f); bar(-0.62f, 0.19f, 0, 0.29f); bar(0.62f, 0.19f, 0, 0.29f);
    for (int e = -1; e <= 1; e += 2)
    {
        const float s = (float)e;
        bar(s * 0.07f, 0.44f, s * 0.07f, 0.965f); bar(s * 0.20f, 0.42f, s * 0.20f, 0.93f); bar(s * 0.07f, 0.965f, s * 0.20f, 0.93f); bar(s * 0.33f, 0.40f, s * 0.33f, 0.86f); bar(s * 0.20f, 0.90f, s * 0.33f, 0.86f);
        for (int k = 0; k < 4; k++)
        {
            // Plumes that rise and fall outwards.
            std::vector<V3> p; const float x1 = s * (0.50f + 0.155f * (float)k), top = 0.80f - 0.115f * (float)k, from = 0.30f - 0.055f * (float)k;
            for (int q = 0; q <= 16; q++) { const float t = (float)q / 16; p.push_back(at(Mix(s * (0.10f + 0.12f * (float)k), x1, std::pow(t, 0.55f)), Mix(from, top, t) , 0.014f)); }
            Rod(b, pTrim, p, 0.0085f, 6);
            if (k < 3) bar(x1, top, s * 0.985f, top + 0.05f + 0.03f * (float)k, 0.010f);
        }
    }
    // The lamp at its heart, cut like a stone.
    Badge(b, pLampB, at, f.n, { { -0.16f, 0.31f }, { 0.16f, 0.31f }, { 0.20f, 0.385f }, { 0.0f, 0.44f }, { -0.20f, 0.385f } }, { 0, 0.37f }, 0.045f, 1, 0.7f);
}
inline void DecoSkyline(Builder& b, const Hall& h)
{
    const Arched w = DecoWindow(h); const Frame f = RightWall(h);
    auto arch = [&](float r, int n = 40) { std::vector<P2> p{ { w.z - r, w.y0 } }; for (int k = 0; k <= n; k++) { const float a = kPi * (1 - (float)k / n); p.push_back({ w.z + r * std::cos(a), w.spring + r * std::sin(a) }); } p.push_back({ w.z + r, w.y0 }); std::reverse(p.begin(), p.end()); return p; };
    // Dark glass, a glow at its foot; then a deep gold frame in steps.
    Dab(b, dNight); b.Surface(24, 30, [&](float u, float v) { const float x = (2 * u - 1) * w.r, top = w.spring + std::sqrt(Max(w.r * w.r - x * x, 0.0f)); return f.At(w.z + x, Mix(w.y0, top, v), 0.010f); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return f.n; });
    for (int k = 0; k < 2; k++) { Dab(b, pTrim); b.Sweep(f, arch(w.r + 0.002f + 0.085f * (float)k), true, Outwards({ { 0.0f, 0.0f }, { 0.0f, 0.075f - 0.025f * (float)k }, { 0.016f, 0.090f - 0.025f * (float)k }, { 0.060f, 0.090f - 0.025f * (float)k }, { 0.085f, 0.055f - 0.020f * (float)k }, { 0.085f, 0.0f } }), 0.10f); }
    auto bar = [&](float x0, float y0, float x1, float y1, float t = 0.011f, int paint = pTrim, float d = 0.020f) { Bar(b, paint, f.At(w.z + x0 * w.r, y0, d), f.At(w.z + x1 * w.r, y1, d), t, 0.014f, f.n); };
    const float S = w.spring, B = w.y0, r = w.r;
    // The leads: an inner arch, rays from it, a ladder down the sides.
    std::vector<V3> in; for (int k = 0; k <= 32; k++) { const float a = kPi * (float)k / 32; in.push_back(f.At(w.z + 0.72f * r * std::cos(a), S + 0.72f * r * std::sin(a), 0.020f)); }
    in.insert(in.begin(), f.At(w.z + 0.72f * r, B, 0.020f)); in.push_back(f.At(w.z - 0.72f * r, B, 0.020f)); Rod(b, pTrim, in, 0.0075f, 6);
    for (int k = 0; k <= 8; k++) { const float a = kPi * (float)k / 8, c = std::cos(a), s = std::sin(a); bar(0.72f * c, S + 0.72f * r * s, 0.99f * c, S + 0.99f * r * s, 0.010f); }
    for (int k = 1; k < 6; k++) for (int e = -1; e <= 1; e += 2) bar((float)e * 0.72f, Mix(B, S, (float)k / 6), (float)e * 0.99f, Mix(B, S, (float)k / 6), 0.010f);
    for (float a : { 0.92f, 2.22f }) bar(0.10f * std::cos(a), S - 0.02f, 0.72f * std::cos(a), S + 0.72f * r * std::sin(a), 0.008f);
    // The towers: gold faces with windows' lines on them.
    const float base = B + 0.24f * (S - B), k = (S - base) + 0.55f * r;
    struct Block_ { float x, w, h; int lines; };
    for (const Block_& q : { Block_{ -0.52f, 0.075f, 0.34f, 2 }, Block_{ -0.37f, 0.085f, 0.46f, 3 }, Block_{ -0.24f, 0.055f, 0.36f, 2 }, Block_{ 0.27f, 0.060f, 0.30f, 2 }, Block_{ 0.40f, 0.085f, 0.52f, 3 }, Block_{ 0.55f, 0.070f, 0.36f, 2 }, Block_{ 0.0f, 0.165f, 0.56f, 7 }, Block_{ 0.0f, 0.120f, 0.70f, 5 }, Block_{ 0.0f, 0.075f, 0.79f, 3 } })
    {
        const float s0 = w.z + (q.x - q.w) * r, s1 = w.z + (q.x + q.w) * r, y1 = base + q.h * k, d = q.x == 0 ? 0.030f + 0.012f * (1 - q.h) : 0.022f + 0.02f * q.w;
        Boxed(b, dNight, f, s0, s1, base, y1, 0.011f, d); Moulded(b, pTrim, Frame{ f.o + f.n * d, f.s, f.n }, s0 + 0.008f, s1 - 0.008f, base + 0.008f, y1 - 0.008f, 0.008f, 0.006f);
        for (int c = 0; c < q.lines; c++) { const float s = Mix(s0, s1, ((float)c + 0.5f + 0.0f) / q.lines); Bar(b, c % 2 ? pTrim : dLeadLine, f.At(s, base + 0.02f, d + 0.002f), f.At(s, y1 - 0.025f, d + 0.002f), 0.45f * (s1 - s0) / (float)q.lines, 0.006f, f.n); }
    }
    Dab(b, pTrim); Spike(b, f.At(w.z, base + 0.79f * k, 0.034f), f.At(w.z, base + 0.86f * k, 0.034f), 0.028f, 0.016f, 10); Spike(b, f.At(w.z, base + 0.86f * k, 0.034f), f.At(w.z, base + 1.06f * k, 0.034f), 0.010f, 0.0015f, 8);
    std::vector<V3> hill; for (int q = 0; q <= 24; q++) { const float x = 2 * (float)q / 24 - 1; hill.push_back(f.At(w.z + 0.72f * r * x, base - 0.10f + 0.12f * (1 - x * x), 0.034f)); } Rod(b, dLeadLine, hill, 0.010f, 8);
    for (int q = -3; q <= 3; q++) bar(0.235f * (float)q, B, 0.235f * (float)q, base - 0.10f + 0.12f * (1 - 0.105f * (float)(q * q)), 0.008f);
    // Its sill.
    Boxed(b, pWall, f, w.z - r - 0.24f, w.z + r + 0.24f, w.y0 - 0.10f, w.y0 - 0.01f, 0, 0.20f); Boxed(b, pTrim, f, w.z - r - 0.25f, w.z + r + 0.25f, w.y0 - 0.115f, w.y0 - 0.098f, 0, 0.205f);
}
inline std::vector<Run> DecoRuns(const Hall& h)
{
    std::vector<Run> r; const Tray t = DecoTray(h), u = DecoInner(h);
    r.push_back(LineOf(pLine, TrayPath(t, h.cornice, 0.045f), true, V3(0, -1, 0), 0.013f, 0.04f, 0.26f));
    r.push_back(LineOf(pLine, TrayPath(u, h.cornice + t.deep, 0.045f), true, V3(0, -1, 0), 0.013f, 0.04f, 0.30f));
    for (int side = -1; side <= 1; side += 2) { const Frame f = SideWall(h, side); r.push_back(LineOf(pLine2, { f.At(h.zF + 0.12f, h.cornice - 0.09f, 0), f.At(h.zB - 0.08f, h.cornice - 0.09f, 0) }, false, f.n, 0.009f, 0.06f, 0.16f)); }
    return r;
}
inline void BuildDeco(Builder& b, const Hall& h)
{
    static const Blob lady = GownedLady(0.0088f);
    const Tray t = DecoTray(h), u = DecoInner(h);
    SalonShell(b, h, pCeiling, true, &u);
    BuildFloor(b, h);
    const float C = h.cornice;
    // The second step of the tray, and gold along every edge.
    {
        const float y = C + t.deep;
        const std::vector<V3> c = TrayPath(u, y);
        for (int k = 0; k < 4; k++) { const V3 a = c[(size_t)k], e = c[(size_t)((k + 1) % 4)], in = Norm(V3(-0.5f * (a.x + e.x), 0, 0.5f * (u.z0 + u.z1) - 0.5f * (a.z + e.z))); Bar(b, pTrim, a + V3(0, -0.010f, 0) + in * 0.01f, e + V3(0, -0.010f, 0) + in * 0.01f, 0.026f, 0.030f); Bar(b, pTrim, a + V3(0, -0.006f, 0) - in * 0.30f, e + V3(0, -0.006f, 0) - in * 0.30f, 0.012f, 0.014f); }
        const std::vector<V3> o = TrayPath(t, C);
        for (int k = 0; k < 4; k++) { const V3 a = o[(size_t)k], e = o[(size_t)((k + 1) % 4)], in = Norm(V3(-0.5f * (a.x + e.x), 0, 0.5f * (t.z0 + t.z1) - 0.5f * (a.z + e.z))); Bar(b, pTrim, a + V3(0, 0.020f, 0) + in * 0.012f, e + V3(0, 0.020f, 0) + in * 0.012f, 0.026f, 0.036f); Bar(b, pTrim, a + V3(0, 0.165f, 0) + in * 0.010f, e + V3(0, 0.165f, 0) + in * 0.010f, 0.020f, 0.026f); Bar(b, pTrim, a - in * 0.36f + V3(0, -0.004f, 0), e - in * 0.36f + V3(0, -0.004f, 0), 0.012f, 0.014f); }
        // Sunbursts from both ends towards the lamp, and from the sides.
        const V3 m = DecoLamp(h); const float yy = y + u.deep - 0.007f, R = DecoLampR(h) + 0.10f;
        auto rays = [&](const V3& from, float a0, float a1, int n) { for (int k = 0; k < n; k++) { const float a = Mix(a0, a1, (float)k / (n - 1)); const V3 d(std::cos(a), 0, std::sin(a)); float l = 0.1f; while (l < 6) { const V3 q = from + d * l; if (std::fabs(q.x) > u.x - 0.13f || q.z < u.z0 + 0.13f || q.z > u.z1 - 0.13f || (from.z < m.z ? q.z > m.z - 0.10f : q.z < m.z + 0.10f) || std::hypot(q.x - m.x, q.z - m.z) < R) break; l += 0.03f; } if (l > 0.3f) Bar(b, dRay, V3(from.x, yy, from.z) + d * 0.12f, V3(from.x, yy, from.z) + d * l, k % 2 ? 0.013f : 0.024f, 0.012f); } };
        rays(V3(0, y, u.z0 + 0.13f), 0.10f, kPi - 0.10f, 13); rays(V3(0, y, u.z1 - 0.13f), kPi + 0.10f, 2 * kPi - 0.10f, 13);
        for (int e = -1; e <= 1; e += 2) for (int k = -1; k <= 1; k++) Bar(b, k ? dRay : pTrim, V3((float)e * (R + 0.02f), yy, m.z + 0.05f * (float)k), V3((float)e * (u.x - 0.13f), yy, m.z + 0.05f * (float)k), 0.014f, 0.012f);
        for (int e = 0; e < 2; e++) { const V3 p(0, y, e ? u.z1 - 0.10f : u.z0 + 0.10f); Dab(b, pLampB); b.Surface(24, 5, [&](float s, float v) { const float a = kPi * (s + (float)e), q = 0.125f * v; return p + V3(q * std::cos(a), u.deep - 0.012f - 0.030f * std::sqrt(1 - v * v), q * std::sin(a)); }, [&](float s, float v) { return P2{ s, v }; }, [&](const V3&) { return V3(0, -1, 0); }); }
    }
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < h.bays; k++) Downlight(b, V3((float)side * (h.hw - 0.40f), C, h.zF + ((float)k + 0.55f) * h.bay), pLampB, pTrim, 0.060f);
    DecoChandelier(b, h);
    for (const Run& r : DecoRuns(h)) Strip(b, r);

    // Walls: tall fields between gold fillets, a dado, velvet beside the window.
    const Arched w = DecoWindow(h);
    for (int side = -1; side <= 1; side += 2)
    {
        const Frame f = SideWall(h, side);
        Boxed(b, pTrim, f, h.zF, h.zB, C - 0.045f, C - 0.005f, 0, 0.050f); Boxed(b, pTrim, f, h.zF, h.zB, C - 0.155f, C - 0.140f, 0, 0.022f);
        for (int k = 0; k <= h.bays; k++)
        {
            // Pilasters: three gold flutes on black.
            const float z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.16f), h.zB - 0.16f), y0 = h.FloorAt((float)side * h.hw, Min(z + 0.16f, h.zB));
            if (side > 0 && std::fabs(z - w.z) < w.r + 0.35f) continue;
            Boxed(b, pCeiling, f, z - 0.15f, z + 0.15f, h.floor, C - 0.16f, 0, 0.045f);
            for (int e = -1; e <= 1; e++) { Dab(b, pTrim); Spike(b, f.At(z + 0.085f * (float)e, y0 + 0.16f, 0.045f), f.At(z + 0.085f * (float)e, C - 0.24f, 0.045f), 0.017f, 0.017f, 10, 14); }
            Boxed(b, pTrim, f, z - 0.17f, z + 0.17f, y0 + 0.10f, y0 + 0.16f, 0, 0.075f); Boxed(b, pTrim, f, z - 0.17f, z + 0.17f, C - 0.24f, C - 0.16f, 0, 0.078f);
        }
        for (int k = 0; k < h.bays; k++)
        {
            const float a = h.zF + (float)k * h.bay + 0.26f, e = h.zF + (float)(k + 1) * h.bay - 0.26f, y0 = h.FloorAt((float)side * h.hw, e + 0.26f) + 0.18f;
            if (side > 0 && e > w.z - w.r - 0.4f && a < w.z + w.r + 0.4f) continue;
            const float rail = y0 + 0.62f;
            Moulded(b, pTrim, f, a, e, y0, rail - 0.10f, 0.020f, 0.022f); Boxed(b, pTrim, f, a - 0.10f, e + 0.10f, rail - 0.030f, rail, 0, 0.030f);
            Moulded(b, pTrim, f, a, e, rail + 0.10f, C - 0.26f, 0.026f, 0.030f); Moulded(b, pTrim, f, a + 0.075f, e - 0.075f, rail + 0.175f, C - 0.335f, 0.009f, 0.012f);
            // A plume in the middle of the field.
            if (e - a > 0.9f && !(k == 0)) { const float m = 0.5f * (a + e), y = Mix(rail, C - 0.26f, 0.44f); DecoFan(b, dRay, [&](float x, float yy, float d) { return f.At(m + 0.30f * x, y + 0.42f * yy, 0.004f + d); }, f.n, 0.014f); }
        }
    }
    for (int e = -1; e <= 1; e += 2) { const float a = w.z + (float)e * (w.r + 0.24f), o = a + (float)e * 0.46f; if (o > h.zF + 0.3f && o < h.zB) Drape(b, pCloth, RightWall(h), Min(a, o), Max(a, o), h.FloorAt(h.hw, Max(a, o)) + 0.02f, C - 0.17f, 0.012f, -1, 0, 0.045f); }
    Boxed(b, pTrim, RightWall(h), w.z - w.r - 0.74f, w.z + w.r + 0.74f, C - 0.20f, C - 0.155f, 0, 0.15f);
    DecoSkyline(b, h);
    // The rear wall: two grilles either side of a great sunburst.
    {
        const Frame f = RearWall(h); const float y0 = LastRow(h) + 0.24f, y1 = C - 0.30f, x = Min(2.45f, h.hw - 0.72f), m = Mix(y0, y1, 0.34f);
        for (int e = -1; e <= 1; e += 2) DecoGrille(b, f, (float)e * x, 0.33f, y0, y1);
        Moulded(b, pTrim, f, -x + 0.62f, x - 0.62f, y0, y1, 0.030f, 0.034f);
        for (int k = 0; k <= 18; k++) { const float a = kPi * (float)k / 18, c = std::cos(a), s = std::sin(a), lx = x - 0.70f, ly = y1 - m - 0.09f, l = Min(lx / Max(std::fabs(c), 1e-3f), ly / Max(s, 1e-3f)); Bar(b, k % 2 ? dRay : pTrim, f.At(0.30f * c, m + 0.30f * s, 0.006f), f.At(l * c, m + l * s, 0.006f), k % 2 ? 0.014f : 0.034f, 0.014f, f.n); }
        for (float r : { 0.30f, 0.235f }) { Dab(b, r > 0.25f ? pTrim : pLampB); b.Surface(36, 6, [&](float u2, float v) { const float a = kPi * u2, q = r * v; return f.At(q * std::cos(a), m + q * std::sin(a), 0.012f + (r > 0.25f ? 0.012f : 0.050f * std::sqrt(1 - v * v) + 0.014f)); }, [&](float u2, float v) { return P2{ u2, v }; }, [&](const V3&) { return f.n; }); }
        Boxed(b, pTrim, f, -x + 0.66f, x - 0.66f, m - 0.035f, m - 0.005f, 0, 0.030f);
        Boxed(b, pTrim, f, -h.hw, h.hw, C - 0.045f, C - 0.005f, 0, 0.050f);
    }
    // Fluted marble and gold round the screen's wall.
    {
        const Frame f = FrontWall(h); const float y0 = h.floor + NeonStage(h), y1 = C - 0.16f;
        for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 3; k++) { const float s = (float)e * (h.open + 0.22f + 0.055f * (float)k); if (std::fabs(s) < h.hw - 0.1f) Boxed(b, pTrim, f, s - 0.010f, s + 0.010f, y0, y1, 0, 0.022f); }
        for (int k = 0; k < 3; k++) Boxed(b, pTrim, f, -h.hw + 0.02f, h.hw - 0.02f, y1 - 0.055f * (float)k - 0.010f, y1 - 0.055f * (float)k + 0.010f, 0, 0.018f);
    }
    // Beside the screen: grilles, then the statues on marble drums.
    {
        const Frame f = FrontWall(h); const float in = h.open + 0.42f, room = h.hw - 0.12f - in, y0 = h.floor + NeonStage(h) + 0.10f, y1 = Min(C - 0.22f, y0 + 2.75f);
        if (room > 0.62f) for (int e = -1; e <= 1; e += 2) DecoGrille(b, f, (float)e * (in + Min(0.5f * room, 0.62f)), Min(0.30f, 0.5f * room - 0.14f), y0, y1);
        Boxed(b, pTrim, f, -h.hw, h.hw, C - 0.045f, C - 0.005f, 0, 0.050f);
        Boxed(b, pTrim, f, -h.hw + 0.01f, h.hw - 0.01f, h.floor + NeonStage(h) - 0.022f, h.floor + NeonStage(h) + 0.004f, 0.69f, 0.716f);
    }
    for (int e = -1; e <= 1; e += 2)
    {
        const V3 p = DecoStatue(h, e); const float k = DecoStatueTall(h), sd = (float)e;
        Dab(b, pStone); b.Lathe(p, { { 0.255f, 0.66f }, { 0.255f, 0.36f }, { 0.255f, 0.10f } }, 40);
        Dab(b, pTrim); b.Lathe(p, { { 0.262f, 0.115f }, { 0.275f, 0.10f }, { 0.275f, 0.0f } }, 40); b.Lathe(p, { { 0.001f, 0.745f }, { 0.205f, 0.745f }, { 0.220f, 0.735f }, { 0.220f, 0.690f }, { 0.262f, 0.680f }, { 0.268f, 0.660f }, { 0.255f, 0.650f } }, 40);
        const Placed at = Facing(p + V3(0, 0.735f, 0), Norm(V3(-sd, 0, 0.9f)), k);
        Placed way = at; if (e > 0) way.x = way.x * -1.0f;               // (a pair: one is the other's mirror)
        Set(b, dBronze, lady, way);
        const V3 o = way.P(V3(-0.045f, 2.045f, 0.042f)); const float r = 0.150f;
        Dab(b, pTrim); b.Lathe(o, { { 0.082f, 0.028f }, { 0.070f, 0.010f }, { 0.020f, -0.006f }, { 0.012f, -0.030f } }, 24);
        Dab(b, pLampB); b.Surface(36, 18, [&](float u2, float v) { const float a = 2 * kPi * u2, q = kPi * Mix(0.0f, 0.86f, v); return o + V3(r * std::sin(q) * std::cos(a), 0.012f + r * (0.92f + std::cos(q)), r * std::sin(q) * std::sin(a)); }, [&](float u2, float v) { return P2{ u2, v }; }, [&](const V3& q) { return q - o - V3(0, 0.012f + 0.92f * r, 0); });
    }
    for (const V3& p : DecoSconces(h)) DecoSconce(b, p);
    // A lamp on a small table by the last row.
    {
        const V3 p(h.hw - 0.34f, h.FloorAt(h.hw - 0.34f, h.Edge(1, h.hw) + 0.9f), h.Edge(1, h.hw) + 0.75f);
        Dab(b, pTrim); b.Lathe(p, { { 0.028f, 0.56f }, { 0.028f, 0.06f }, { 0.15f, 0.03f }, { 0.16f, 0.0f } }, 28); Dab(b, pStone); b.Lathe(p, { { 0.001f, 0.600f }, { 0.200f, 0.600f }, { 0.200f, 0.572f }, { 0.03f, 0.560f } }, 36); Dab(b, pTrim); b.Lathe(p, { { 0.200f, 0.602f }, { 0.210f, 0.594f }, { 0.210f, 0.574f }, { 0.198f, 0.566f } }, 36);
        const V3 o = p + V3(0, 0.60f, 0);
        b.Lathe(o, { { 0.012f, 0.27f }, { 0.018f, 0.20f }, { 0.040f, 0.16f }, { 0.024f, 0.10f }, { 0.052f, 0.05f }, { 0.080f, 0.02f }, { 0.084f, 0.0f } }, 24);
        b.Surface(36, 10, [&](float u2, float v) { const float a = 2 * kPi * u2, q = 0.5f * kPi * v; return o + V3(0.155f * std::sin(q) * std::cos(a), 0.235f + 0.115f * std::cos(q), 0.155f * std::sin(q) * std::sin(a)); }, [&](float u2, float v) { return P2{ u2, v }; }, [&](const V3& q) { return q - o - V3(0, 0.2f, 0); });
        Dab(b, pLampB); b.Lathe(o, { { 0.150f, 0.236f }, { 0.146f, 0.222f }, { 0.02f, 0.226f } }, 32);
    }
}
inline void DecoSeat(const SeatKit& k)
{
    k.Piping(pTrim, 0.0068f); k.Cups(pTrim);
    DecoFan(k.b, pEmblem, k.OnShell(0.475f, 0.082f), k.Behind(), 0.0042f);
}
inline std::vector<Glow> DecoGlows(const Hall& h)
{
    std::vector<Glow> g; const Look& l = LookOf(ThemeDeco); const V3 warm(1.0f, 0.60f, 0.24f);
    Shine(g, l, DecoRuns(h), 2.5f, 0.9f);
    // The cove throws its light up into both steps.
    const Tray t = DecoTray(h), u = DecoInner(h);
    for (int k = 0; k < 10; k++) { const float z = Mix(u.z0, u.z1, ((float)(k / 2) + 0.5f) / 5); g.push_back({ V3((k & 1 ? 1.0f : -1.0f) * (u.x - 0.30f), h.cornice + t.deep - 0.14f, z), V3(0, 1, 0), 0.050f, (u.z1 - u.z0) / 5, warm * 1.9f }); }
    const float in = h.open + 0.42f, room = h.hw - 0.12f - in, y0 = h.floor + NeonStage(h) + 0.10f;
    if (room > 0.62f) for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 2; k++) g.push_back({ V3((float)e * (in + Min(0.5f * room, 0.62f)), y0 + 0.55f + 0.7f * (float)k, h.zF + 0.12f), V3(0, 0, 1), 0.14f, 0, warm * 1.3f });
    const float x = Min(2.45f, h.hw - 0.72f), m = LastRow(h) + 0.9f;
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 2; k++) g.push_back({ V3((float)e * x, m + 0.7f * (float)k, h.zB - 0.12f), V3(0, 0, -1), 0.14f, 0, warm * 1.3f });
    for (const V3& p : DecoSconces(h)) for (float y : { -0.72f, 0.62f }) g.push_back({ p + V3(p.x < 0 ? 0.10f : -0.10f, y, 0), V3(0, y > 0 ? 1.0f : -1.0f, 0), 0.016f, 0, warm * 2.4f });
    const V3 q(h.hw - 0.34f, h.FloorAt(h.hw - 0.34f, h.Edge(1, h.hw) + 0.9f) + 0.80f, h.Edge(1, h.hw) + 0.75f); g.push_back({ q, V3(0, -1, 0), 0.03f, 0, warm * 2.4f });
    return g;
}
inline Texel DecoCarpetTexel(float u, float v)
{
    // Wine pile with gold sunbursts, back to back.
    const float cu = Frac(u) - 0.5f; const bool up = v < 0.5f; const float cv = up ? v : 1 - v, yy = 2 * cv;            // two fans to a repeat
    const float a = std::atan2(yy * 1.0f + 0.02f, cu * 2), r = std::hypot(cu * 2, yy), beams = 9, q = a / kPi * beams, w = std::fabs(Frac(q) - 0.5f);
    const bool ray = w < ((int)std::floor(q) % 2 ? 0.055f : 0.15f) && r > 0.16f && r < 0.94f;
    const bool rim = std::fabs(r - 0.965f) < 0.010f || std::fabs(r - 0.14f) < 0.010f || cv < 0.006f;
    const float tuft = TileNoise(u * 420, v * 420, 420, 420, 5101), soft = TileFbm(u, v, 12, 12, 4, 5103);
    const V3 c = ray || rim ? V3(.215f, .108f, .030f) : V3(.058f, .0042f, .0090f);
    return { c * ((0.70f + 0.50f * tuft) * (0.78f + 0.44f * soft)), 0.5f, 0.25f + 0.5f * tuft + (ray || rim ? 0.12f : 0.0f) };
}
inline Mirrors DecoMirrors(const Hall& h)
{
    const Tray t = DecoTray(h); const Arched w = DecoWindow(h); const V3 c = DecoLamp(h);
    return { { { t.x, h.cornice, t.z0, t.z1 }, { h.zF + 0.6f, h.zB - 0.2f, h.floor + 0.9f, h.cornice - 0.25f }, { w.z - w.r, w.z + w.r, w.y0, w.spring + 0.6f * w.r }, { c.x, c.y - 0.2f, c.z, DecoLampR(h) } } };
}
} // namespace lux
