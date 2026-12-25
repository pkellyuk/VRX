#pragma once

// The patriot cinema (XHALLS.md): a salon (room_salon.h) of mahogany and navy. A night of gold
// stars overhead inside blue and red lines, fluted blue columns with bronze capitals, a bronze
// eagle over the screen, Liberty's head and torch, the thirteen-starred flag, a parchment.

namespace lux
{
enum PatriotPaint { rNavy = pFirst, rRed, rWhite, rBronze, rParch, rInk, rGlass, rStar, rSilver, rFeather, rBlueCloth, rBeak };
inline Look PatriotLook()
{
    std::vector<Paint> p((size_t)rBeak + 1);
    p[pBlack] = Matt(V3(.006f, .006f, .006f), 0.4f); p[pCarpet] = Made(Fabric, V3(1, 1, 1), 0.06f, 0.45f, 0, 1.6f); p[pSeat] = Made(Hide, V3(.115f, .043f, .0185f), 0.64f, 0, 3, 0.36f); p[pNosing] = LightOf(V3(1.1f, .46f, .11f)); p[pStep] = LightOf(V3(1.0f, .42f, .10f));
    p[pCase] = Made(Grained, V3(.052f, .0185f, .0100f), 0.72f); p[pWall] = Made(Grained, V3(.085f, .028f, .0135f), 0.74f); p[pCeiling] = p[pWall]; p[pMetal] = MetalOf(V3(.70f, .44f, .17f), 0.68f); p[pDark] = MetalOf(V3(.070f, .066f, .064f), 0.50f);
    p[pWaxen] = Made(Waxen, V3(.66f, .50f, .31f)); p[pWaxen].emit = V3(2.0f, .84f, .20f); p[pFlame] = LightOf(V3(8, 3.4f, .8f), Flaming); p[pLampA] = LightOf(V3(2.3f, 1.15f, .36f), Glowing, V3(.3f, .24f, .16f)); p[pLampB] = LightOf(V3(2.6f, 1.6f, .78f)); p[pLine] = LightOf(V3(.16f, .62f, 5.2f)); p[pLine2] = LightOf(V3(5.2f, .30f, .16f));
    p[pCloth] = Made(Fabric, V3(.0135f, .0330f, .120f), 0.30f, 0.85f); p[pCloth2] = p[pCloth]; p[pStone] = Made(Carven, V3(.36f, .33f, .29f), 0.5f); p[pWood] = Made(Grained, V3(.100f, .037f, .018f), 0.74f); p[pTrim] = MetalOf(V3(.72f, .46f, .18f), 0.70f); p[pEmblem] = MetalOf(V3(.72f, .72f, .74f), 0.70f);
    p[rNavy] = Matt(V3(.0105f, .0170f, .0480f), 0.62f); p[rRed] = Matt(V3(.200f, .0120f, .0125f), 0.45f, 0.3f); p[rWhite] = Matt(V3(.52f, .47f, .39f), 0.30f, 0.3f); p[rBronze] = MetalOf(V3(.60f, .35f, .135f), 0.62f); p[rParch] = Made(Plain, V3(.62f, .47f, .27f), 0.14f, 0, 4, 1.0f); p[rInk] = Matt(V3(.050f, .026f, .014f), 0.2f);
    p[rGlass] = Matt(V3(.012f, .014f, .022f), 0.94f); p[rStar] = LightOf(V3(2.6f, 1.75f, .80f)); p[rSilver] = MetalOf(V3(.78f, .78f, .80f), 0.76f); p[rFeather] = Made(Carven, V3(.60f, .55f, .46f), 0.40f); p[rBlueCloth] = Matt(V3(.018f, .030f, .090f), 0.45f, 0.3f); p[rBeak] = MetalOf(V3(.92f, .58f, .16f), 0.74f);
    Look l = Basic(p);
    l.wall = V3(.040f, .018f, .009f); l.up = V3(.014f, .016f, .040f); l.down = V3(.018f, .008f, .006f); l.cove = V3(.10f, .30f, 1.7f); l.left = V3(.050f, .030f, .016f); l.right = V3(.050f, .030f, .016f);
    l.air = V3(.026f, .018f, .022f); l.toe = 0.011f; l.gain = 1.36f; l.line = V3(1.0f, .45f, .12f); l.edge = V3(.026f, .0100f, .0024f);
    return l;
}
inline Tray PatriotTray(const Hall& h) { return { h.hw - 0.92f, h.zF + 0.90f, h.zB - 0.90f, 0.24f }; }
inline float PatriotPost(const Hall& h, int k) { return Min(Max(h.zF + (float)k * h.bay, h.zF + 0.24f), h.zB - 0.24f); }
inline V3 LibertyAt(const Hall& h) { return V3(-h.hw + 0.62f, h.floor, h.zF + 1.45f); }
inline float LibertyScale(const Hall& h) { return Min(0.62f, (h.cornice - h.floor - 1.35f) / 1.95f); }
inline std::vector<V3> PatriotSconces(const Hall& h)
{
    std::vector<V3> v; for (int e = -1; e <= 1; e += 2) for (int k = 1; k < h.bays; k++) { const float z = PatriotPost(h, k); v.push_back(V3((float)e * (h.hw - 0.17f), Max(h.FloorAt((float)e * h.hw, z) + 1.62f, h.cornice - 1.30f), z)); }
    return v;
}
inline void PatriotLayout(Hall& h)
{
    SalonLayout(h, 0.24f);
    for (const V3& p : PatriotSconces(h)) h.lamps.push_back({ p + V3(p.x < 0 ? 0.16f : -0.16f, -0.02f, 0), 0.30f });
    h.lamps.push_back({ LibertyAt(h) + V3(0.02f, 0.95f + 1.86f * LibertyScale(h), 0.05f), 0.30f });
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 2; k++) h.lamps.push_back({ V3((float)e * 1.9f, h.cornice - 0.04f, k ? h.zB - 0.45f : h.zF + 0.45f), 0.34f });
}
// Lines of light round the tray, blue within red, and round the walls' heads.
inline std::vector<Run> PatriotRuns(const Hall& h)
{
    const Tray t = PatriotTray(h); std::vector<Run> r;
    r.push_back(LineOf(pLine, TrayPath(t, h.cornice, 0.050f), true, V3(0, -1, 0), 0.013f, 0.04f, 0.30f)); r.push_back(LineOf(pLine2, TrayPath(t, h.cornice, 0.42f), true, V3(0, -1, 0), 0.011f, 0.20f, 0.20f));
    for (int e = -1; e <= 1; e += 2) { const Frame f = SideWall(h, e); r.push_back(LineOf(e < 0 ? pLine : pLine2, { f.At(h.zF + 0.10f, h.cornice - 0.10f, 0), f.At(h.zB - 0.06f, h.cornice - 0.10f, 0) }, false, f.n, 0.010f, 0.06f, 0.18f)); }
    return r;
}
inline void PlainStar(Builder& b, int paint, const Laid& at, const V3& face, float x, float y, float r, float thick, float turn = 0.5f * kPi) { std::vector<P2> p; for (const P2& q : Polygon(5, r, 0.42f * r, turn)) p.push_back({ x + q.a, y + q.b }); Badge(b, paint, at, face, p, { x, y }, thick, 1, 0.94f); }
// Bronze with its wings half open, on a ball, its head turned: 1 across the wings.
inline Blob EagleBody(float cell, bool head)
{
    return Net(V3(-0.30f, -0.36f, -0.20f), V3(0.30f, 0.46f, 0.34f), cell, [head](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z), hq(q.x * 0.80f - (q.z - 0.10f) * 0.60f, q.y, 0.10f + q.x * 0.60f + (q.z - 0.10f) * 0.80f), hp(std::fabs(hq.x), hq.y, hq.z);
        const float around = std::atan2(q.x, q.z) * 13 / (2 * kPi), rows = (0.46f - q.y) / 0.036f, row = std::floor(rows), across = std::fabs(Frac(around + 0.5f * std::fmod(row, 2.0f)) - 0.5f) * 2, feather = Frac(rows) + 0.45f * across * across; const float quill = -0.0060f * (feather > 1 ? feather - 1 : feather) + 0.0020f;
        const float crown = Join(Egg(hp, V3(0, 0.335f, 0.110f), V3(0.066f, 0.066f, 0.078f)), Limb(hp, V3(0, 0.300f, 0.080f), V3(0, 0.200f, 0.060f), 0.062f, 0.088f), 0.04f) + 0.7f * quill;
        if (head) return Max(Join(crown, Limb(hp, V3(0.018f, 0.360f, 0.165f), V3(0.052f, 0.366f, 0.110f), 0.014f, 0.012f), 0.012f), 0.185f + 0.018f * std::sin(std::atan2(q.x, q.z) * 9) - q.y);
        float d = Join(Egg(p, V3(0, 0.06f, 0.035f), V3(0.125f, 0.215f, 0.115f)), Limb(p, V3(0, 0.15f, 0.045f), V3(0, 0.235f, 0.06f), 0.110f, 0.074f), 0.06f) + quill;
        d = Join(d, Limb(p, V3(0.070f, -0.10f, 0.045f), V3(0.080f, -0.225f, 0.075f), 0.070f, 0.040f) + quill, 0.03f);
        // The tail, a fan of feathers behind.
        const float t = Sat((-0.06f - q.y) / 0.28f); d = Join(d, Max(std::fabs(q.z + 0.045f + 0.05f * t) - 0.020f - 0.006f * std::cos(q.x / (0.05f + 0.10f * t) * 9), Max(p.x - 0.055f - 0.115f * t, Max(q.y + 0.05f, -0.335f - 0.02f * std::cos(p.x * 60) - q.y))), 0.03f);
        for (int k = 0; k < 4; k++) { const float a = -0.7f + 0.47f * (float)k; const V3 r(0.080f, -0.255f, 0.080f); d = Join(d, k < 3 ? Limb(p, r, r + V3(0.055f * std::sin(a), -0.012f, 0.070f), 0.017f, 0.012f) : Limb(p, r, r + V3(0, -0.012f, -0.05f), 0.017f, 0.011f), 0.01f); }
        return d;
    });
}
inline void BuildEagle(Builder& b, const V3& o, const V3& front, float k)
{
    static const Blob body = EagleBody(0.0078f, false), head = EagleBody(0.0062f, true);
    const Placed at = Facing(o, front, k); Set(b, rBronze, body, at); Set(b, rFeather, head, at);
    // The beak, hooked, and an eye on both sides.
    auto hd = [&](const V3& p) { const float x = p.x, z = p.z - 0.10f; return at.P(V3(x * 0.80f + z * 0.60f, p.y, 0.10f - x * 0.60f + z * 0.80f)); };
    Dab(b, rBeak); std::vector<V3> beak{ hd(V3(0, 0.335f, 0.165f)), hd(V3(0, 0.340f, 0.205f)), hd(V3(0, 0.326f, 0.240f)), hd(V3(0, 0.292f, 0.250f)) };
    for (int s = 0; s < 3; s++) { const float r[4] = { 0.034f * k, 0.029f * k, 0.018f * k, 0.002f }; Spike(b, beak[(size_t)s], beak[(size_t)s + 1], r[s], r[s + 1], 12); } Spike(b, hd(V3(0, 0.314f, 0.165f)), hd(V3(0, 0.302f, 0.222f)), 0.022f * k, 0.005f * k, 10);
    for (int e = -1; e <= 1; e += 2) { Dab(b, pBlack); const V3 c = hd(V3((float)e * 0.0605f, 0.343f, 0.142f)); Stud(b, c, Norm(c - hd(V3(0, 0.343f, 0.12f))), 0.011f * k); }
    for (int e = -1; e <= 1; e += 2)
    {
        // Wings: four tiers of feathers along a bent arm.
        const WingAt lay = [&, e](float x, float y, float d) { const float r = 0.085f + x * 1.02f; return at.P(V3((float)e * r, 0.13f + 0.98f * y, -0.015f - 0.14f * x * x + 0.05f * std::sin(2.4f * x) + d)); };
        const size_t from = b.mesh.v.size(); Wing(b, lay, Gilt, 7); for (size_t q = from; q < b.mesh.v.size(); q++) { b.mesh.v[q].mat = Painted; b.mesh.v[q].seed = rBronze; }
    }
}
// Liberty to the waist: her crown and torch, 1.9 to the flame.
inline Blob LibertyBust(float cell)
{
    return Net(V3(-0.46f, -0.02f, -0.34f), V3(0.42f, 1.62f, 0.38f), cell, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z); const float an = std::atan2(q.x, q.z);
        float d = Join(Egg(q, V3(0, 0.40f, -0.01f), V3(0.255f, 0.245f, 0.165f)), Egg(q, V3(0, 0.10f, 0), V3(0.225f, 0.24f, 0.175f)), 0.10f);
        d = Join(d, Limb(q, V3(-0.20f, 0.565f, -0.01f), V3(0.20f, 0.565f, -0.01f), 0.080f, 0.080f), 0.06f);
        // Folds: from her left shoulder across to the right hip, and down.
        d += (0.0085f * std::sin(25 * (q.y * 0.42f - q.x * 0.91f) + 2.4f * std::sin(5 * q.y)) + 0.0035f * std::sin(61 * (q.y * 0.36f - q.x * 0.93f) + 3 * std::sin(4 * q.y))) * Smooth(0.61f, 0.50f, q.y);
        d = Join(d, Limb(q, V3(0.20f, 0.60f, 0.06f), V3(-0.21f, 0.12f, 0.150f), 0.050f, 0.060f) + 0.005f * std::sin(75 * (q.x * 0.79f + q.y * 0.62f) + 2 * q.y), 0.03f);
        d = Join(d, Max(Egg(p, V3(0, 0.03f, 0), V3(0.255f, 0.12f, 0.205f)) + 0.008f * std::sin(an * 17), 0.0f - q.y), 0.03f);
        d = Join(d, Limb(q, V3(0, 0.58f, -0.01f), V3(0, 0.76f, 0.012f), 0.078f, 0.064f), 0.04f);
        // The right arm up, its sleeve fallen to the shoulder.
        d = Join(d, Limb(q, V3(-0.225f, 0.575f, -0.01f), V3(-0.285f, 0.86f, 0.015f), 0.092f, 0.066f) + 0.0035f * std::sin(q.y * 62 + 40 * q.x) * Smooth(0.90f, 0.80f, q.y), 0.04f);
        d = Join(d, Limb(q, V3(-0.285f, 0.84f, 0.015f), V3(-0.268f, 1.17f, 0.035f), 0.051f, 0.034f), 0.02f);
        d = Join(d, Fist(q, V3(-0.266f, 1.225f, 0.045f), V3(0, 1, 0), V3(0, 0, 1), 1.0f), 0.012f);
        d = Min(d, Limb(q, V3(-0.266f, 1.13f, 0.045f), V3(-0.266f, 1.36f, 0.045f), 0.016f, 0.024f));
        d = Min(d, Max(std::hypot(q.x + 0.266f, q.z - 0.045f) - 0.030f - 0.05f * Smooth(1.34f, 1.42f, q.y), Max(1.33f - q.y, q.y - 1.425f)));
        // The left arm, with the tablet.
        d = Join(d, Min(Limb(q, V3(0.235f, 0.56f, 0), V3(0.300f, 0.24f, 0.02f), 0.086f, 0.064f) + 0.0035f * std::sin(q.y * 40 + 45 * q.x), Limb(q, V3(0.300f, 0.24f, 0.02f), V3(0.200f, 0.17f, 0.215f), 0.060f, 0.034f)), 0.03f);
        const V3 t(q.x - 0.275f, q.y - 0.31f, q.z - 0.205f), r(t.x * 0.80f - t.z * 0.60f, t.y * 0.97f + t.x * 0.2f, t.x * 0.60f + t.z * 0.80f);
        d = Min(d, Max(std::fabs(r.x) - 0.088f, Max(std::fabs(r.y) - 0.135f, std::fabs(r.z) - 0.013f)) * 0.9f);
        // Her head: 1.12 the size of life, hair in waves under the diadem.
        const V3 o = (q - V3(0, 0.755f, 0.018f)) * (1 / 1.16f), m(std::fabs(o.x), o.y, o.z);
        d = Join(d, Visage(o) * 1.16f, 0.012f);
        float hair = Carve(Egg(m, V3(0, 0.146f, -0.022f), V3(0.093f, 0.104f, 0.104f)), Egg(m, V3(0, 0.082f, 0.094f), V3(0.064f, 0.092f, 0.062f)), 0.010f) + 0.0040f * std::sin(o.y * 90 + 26 * o.z);
        hair = Join(hair, Egg(m, V3(0.030f, 0.05f, -0.085f), V3(0.045f, 0.07f, 0.040f)), 0.02f); d = Join(d, hair * 1.16f, 0.004f);
        const float band = Max(std::fabs(std::hypot(o.x * 1.02f, (o.z + 0.012f) * 0.94f) - 0.098f) - 0.007f, Max(std::fabs(o.y - 0.205f - 0.20f * o.z) - 0.026f, -o.z - 0.035f));
        return Join(d, band * 1.16f, 0.004f);
    });
}
inline void BuildLiberty(Builder& b, const Hall& h)
{
    static const Blob bust = LibertyBust(0.0098f); const V3 p = LibertyAt(h); const float k = LibertyScale(h);
    // A mahogany pedestal with a bronze plate.
    Dab(b, pWood); Block(b, p + V3(0, 0.06f, 0), V3(0.31f, 0.06f, 0.31f), 0.016f, 4); Block(b, p + V3(0, 0.155f, 0), V3(0.275f, 0.035f, 0.275f), 0.016f, 4); Block(b, p + V3(0, 0.53f, 0), V3(0.235f, 0.35f, 0.235f), 0.010f, 4); Block(b, p + V3(0, 0.89f, 0), V3(0.265f, 0.020f, 0.265f), 0.012f, 4); Block(b, p + V3(0, 0.93f, 0), V3(0.295f, 0.022f, 0.295f), 0.012f, 4);
    const Frame f{ p + V3(0.236f, 0, 0), V3(0, 0, -1), V3(1, 0, 0) }, g{ p + V3(0, 0, 0.236f), V3(1, 0, 0), V3(0, 0, 1) }; for (const Frame& q : { f, g }) { Moulded(b, pTrim, q, -0.165f, 0.165f, 0.26f, 0.80f, 0.016f, 0.014f); PlainStar(b, pTrim, [&](float x, float y, float d) { return q.At(x, 0.54f + y, d); }, q.n, 0, 0, 0.095f, 0.022f); }
    const Placed at = Facing(p + V3(0, 0.95f, 0), Norm(V3(1.0f, 0, 0.75f)), k); Set(b, rBronze, bust, at);
    Dab(b, rBronze); for (int q = 0; q < 7; q++) { const float a = Mix(-1.15f, 1.15f, (float)q / 6); const V3 o(0, 0.755f + 1.16f * 0.215f, 0.004f), d(std::sin(a), std::cos(a), 0.12f); Spike(b, at.P(o + d * 0.095f), at.P(o + d * 0.265f), 0.015f * k, 0.002f, 8, 2); }
    const V3 t(-0.266f, 1.42f, 0.045f); Dab(b, rBronze); b.Lathe(at.P(t), { { 0.074f * k, 0.018f * k }, { 0.084f * k, 0.014f * k }, { 0.084f * k, -0.004f }, { 0.060f * k, -0.020f * k } }, 24);
    // The flame, in glass.
    Dab(b, pLampA); b.Surface(28, 18, [&](float u, float v) { const float a = 2 * kPi * u, r = 0.078f * std::pow(Max(std::sin(kPi * std::pow(v, 0.62f)), 0.0f), 0.8f) * (1 + 0.13f * std::cos(5 * a + 7 * v)) + 0.001f; return at.P(t + V3(r * std::cos(a) + 0.018f * std::sin(5 * v), 0.012f + 0.26f * v, r * std::sin(a))); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& q) { const V3 o = q - at.P(t); return V3(o.x, 0.02f, o.z); });
}
// The flag of 1777: thirteen stripes, a ring of thirteen stars.
inline void OldFlag(Builder& b, const Laid& at, const V3& face, float w, float t)
{
    for (int k = 0; k < 13; k++) { const float y0 = t * ((float)k / 13 - 0.5f), y1 = t * ((float)(k + 1) / 13 - 0.5f), x0 = k >= 6 ? -0.5f * w + 0.42f * w : -0.5f * w; Dab(b, k % 2 ? rWhite : rRed); b.Surface(26, 3, [&](float u, float v) { return at(Mix(x0, 0.5f * w, u), Mix(y0, y1, v), 0); }, [&](float u, float v) { return P2{ Mix(x0, 0.5f * w, u), Mix(y0, y1, v) }; }, [&](const V3&) { return face; }); }
    Dab(b, rBlueCloth); const float cy = t * (6.0f / 13 - 0.5f); b.Surface(14, 14, [&](float u, float v) { return at(Mix(-0.5f * w, -0.08f * w, u), Mix(cy, 0.5f * t, v), 0); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return face; });
    const float mx = -0.29f * w, my = 0.5f * (cy + 0.5f * t); for (int k = 0; k < 13; k++) { const float a = 0.5f * kPi + 2 * kPi * (float)k / 13; PlainStar(b, rWhite, at, face, mx + 0.140f * w * std::cos(a), my + 0.140f * w * std::sin(a), 0.026f * w, 0.0016f); }
}
// Script, by the pen: "We the People", one unit to a tall letter's height.
inline const std::vector<std::vector<P2>>& PenWords()
{
    static const std::vector<std::vector<P2>> w = {
        // We
        { { 0.00f, 0.86f }, { 0.08f, 0.98f }, { 0.17f, 0.90f }, { 0.19f, 0.45f }, { 0.25f, 0.04f } }, { { 0.25f, 0.04f }, { 0.44f, 0.50f }, { 0.55f, 0.90f } }, { { 0.55f, 0.90f }, { 0.57f, 0.42f }, { 0.64f, 0.04f } }, { { 0.64f, 0.04f }, { 0.84f, 0.55f }, { 0.93f, 1.02f }, { 1.05f, 0.94f } },
        { { 1.00f, 0.22f }, { 1.16f, 0.32f }, { 1.17f, 0.46f }, { 1.06f, 0.46f }, { 1.00f, 0.24f }, { 1.08f, 0.02f }, { 1.27f, 0.13f } },
        // the
        { { 1.70f, 0.80f }, { 1.62f, 0.22f }, { 1.70f, 0.02f }, { 1.82f, 0.12f } }, { { 1.54f, 0.50f }, { 1.84f, 0.54f } }, { { 1.88f, 0.05f }, { 1.98f, 0.60f }, { 2.06f, 0.98f }, { 1.98f, 0.94f }, { 1.92f, 0.35f }, { 1.89f, 0.03f } }, { { 1.91f, 0.22f }, { 2.04f, 0.46f }, { 2.12f, 0.36f }, { 2.09f, 0.06f }, { 2.20f, 0.10f } },
        { { 2.22f, 0.22f }, { 2.38f, 0.32f }, { 2.39f, 0.46f }, { 2.28f, 0.46f }, { 2.22f, 0.24f }, { 2.30f, 0.02f }, { 2.49f, 0.13f } },
        // People
        { { 2.98f, 0.96f }, { 2.93f, 0.45f }, { 2.84f, 0.02f }, { 2.74f, 0.08f } }, { { 2.76f, 0.80f }, { 2.92f, 1.00f }, { 3.24f, 1.02f }, { 3.34f, 0.78f }, { 3.18f, 0.52f }, { 2.96f, 0.50f } }, { { 3.26f, 0.22f }, { 3.42f, 0.32f }, { 3.43f, 0.46f }, { 3.32f, 0.46f }, { 3.26f, 0.24f }, { 3.34f, 0.02f }, { 3.52f, 0.13f } },
        { { 3.70f, 0.47f }, { 3.58f, 0.36f }, { 3.58f, 0.10f }, { 3.70f, 0.02f }, { 3.82f, 0.14f }, { 3.81f, 0.38f }, { 3.70f, 0.47f }, { 3.92f, 0.42f } }, { { 3.97f, 0.48f }, { 3.92f, 0.05f }, { 3.86f, -0.40f } }, { { 3.95f, 0.30f }, { 4.08f, 0.48f }, { 4.19f, 0.36f }, { 4.14f, 0.08f }, { 4.00f, 0.03f }, { 3.93f, 0.12f } },
        { { 4.24f, 0.14f }, { 4.40f, 0.70f }, { 4.46f, 0.98f }, { 4.37f, 0.92f }, { 4.31f, 0.30f }, { 4.36f, 0.03f }, { 4.46f, 0.12f } }, { { 4.46f, 0.22f }, { 4.62f, 0.32f }, { 4.63f, 0.46f }, { 4.52f, 0.46f }, { 4.46f, 0.24f }, { 4.54f, 0.02f }, { 4.78f, 0.16f } } };
    return w;
}
inline void FramedWall(Builder& b, const Frame& f, float mid, float y, float w, float t, int back)
{
    Boxed(b, back, f, mid - 0.5f * w, mid + 0.5f * w, y - 0.5f * t, y + 0.5f * t, 0, 0.012f); Moulded(b, pWood, f, mid - 0.5f * w, mid + 0.5f * w, y - 0.5f * t, y + 0.5f * t, 0.070f, 0.060f); Moulded(b, pTrim, f, mid - 0.5f * w + 0.014f, mid + 0.5f * w - 0.014f, y - 0.5f * t + 0.014f, y + 0.5f * t - 0.014f, 0.016f, 0.026f);
}
inline void BuildPatriot(Builder& b, const Hall& h)
{
    SalonShell(b, h, rNavy); BuildFloor(b, h);
    const Tray t = PatriotTray(h); const float C = h.cornice, top = C + t.deep;
    for (const Run& r : PatriotRuns(h)) Strip(b, r);
    // Stars over the navy, of three sizes, strewn; the ring of thirteen in the middle.
    const V3 mid(0, 0, 0.5f * (t.z0 + t.z1)); const Laid sky = [&](float x, float y, float d) { return V3(x, top - 0.003f - d, mid.z + y); };
    for (int k = 0; k < 13; k++) { const float a = 2 * kPi * (float)k / 13; PlainStar(b, rStar, sky, V3(0, -1, 0), 1.02f * std::cos(a), 1.02f * std::sin(a), 0.105f, 0.016f, a); }
    { std::vector<V3> ring; for (int k = 0; k < 72; k++) { const float a = 2 * kPi * (float)k / 72; ring.push_back(sky(0.72f * std::cos(a), 0.72f * std::sin(a), 0.004f)); } Rod(b, pTrim, ring, 0.012f, 8, true); for (V3& p : ring) p = V3(p.x * 1.32f / 0.72f, p.y, mid.z + (p.z - mid.z) * 1.32f / 0.72f); Rod(b, pTrim, ring, 0.012f, 8, true); }
    PlainStar(b, pTrim, sky, V3(0, -1, 0), 0, 0, 0.50f, 0.055f);
    for (int k = 0; k < 150; k++) { const float x = (2 * Hash01(k, 7001) - 1) * (t.x - 0.16f), y = (Hash01(k, 7003) - 0.5f) * (t.z1 - t.z0 - 0.32f); if (std::hypot(x, y) < 1.50f) continue; const float q = Hash01(k, 7005); PlainStar(b, rStar, sky, V3(0, -1, 0), x, y, q > 0.86f ? 0.060f : q > 0.5f ? 0.034f : 0.018f, 0.006f, 6.28f * q); }
    for (int k = 0; k < 4; k++) { const std::vector<V3> c = TrayPath(t, C, 0.18f); Bar(b, pTrim, c[(size_t)k] + V3(0, -0.004f, 0), c[(size_t)((k + 1) % 4)] + V3(0, -0.004f, 0), 0.020f, 0.022f); }
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 2; k++) Downlight(b, V3((float)e * 1.9f, C, k ? h.zB - 0.45f : h.zF + 0.45f), pLampB, pTrim, 0.055f);
    // The walls: panels of mahogany in mouldings, a rail, blue fluted columns in bronze.
    const Frame rear = RearWall(h);
    for (int side = -1; side <= 1; side += 2)
    {
        const Frame f = SideWall(h, side); const float sd = (float)side;
        Dab(b, pWood); b.Sweep(f, { { h.zB, C }, { h.zF, C } }, false, { { 0.0f, 0.0f }, { 0.0f, 0.060f }, { 0.018f, 0.075f }, { 0.040f, 0.050f }, { 0.055f, 0.020f }, { 0.060f, 0.0f } }, 0.14f);
        for (int k = 0; k <= h.bays; k++)
        {
            const float z = PatriotPost(h, k), y0 = h.FloorAt(sd * h.hw, z - 0.15f), y1 = C - 0.22f, r = 0.135f; const V3 c(sd * (h.hw - 0.035f), y0, z);
            Dab(b, pWood); Block(b, V3(c.x, 0.5f * (y0 + y0 + 0.44f), z), V3(0.175f, 0.22f, 0.20f), 0.012f, 4); Moulded(b, pTrim, { V3(c.x - sd * 0.176f, 0, 0), V3(0, 0, 1), V3(-sd, 0, 0) }, z - 0.14f, z + 0.14f, y0 + 0.09f, y0 + 0.37f, 0.012f, 0.010f);
            Dab(b, pTrim); b.Lathe(V3(c.x, y0 + 0.44f, z), { { r, 0.10f }, { r * 1.16f, 0.085f }, { r * 1.20f, 0.065f }, { r * 1.06f, 0.050f }, { r * 1.10f, 0.035f }, { r * 1.30f, 0.020f }, { r * 1.30f, 0.0f } }, 28);
            As(b, rNavy, [&]() { FlutedShaft(b, V3(c.x, y0 + 0.53f, z), r, y1 - 0.30f - y0 - 0.53f, 14); }); As(b, rBronze, [&]() { Capital(b, V3(c.x, y1 - 0.31f, z), r * 0.88f, 0.31f); });
            Dab(b, pWood); Block(b, V3(c.x, y1 + 0.06f, z), V3(0.20f, 0.06f, 0.225f), 0.010f, 3);
        }
        for (int k = 0; k < h.bays; k++)
        {
            const float a = PatriotPost(h, k) + 0.30f, e = PatriotPost(h, k + 1) - 0.30f, y0 = h.FloorAt(sd * h.hw, e + 0.2f) + 0.12f, rail = y0 + 0.72f; const int n = 2;
            for (int q = 0; q < n; q++) { const float s0 = Mix(a, e, (float)q / n) + 0.03f, s1 = Mix(a, e, (float)(q + 1) / n) - 0.03f; Boxed(b, pWood, f, s0 + 0.065f, s1 - 0.065f, y0 + 0.065f, rail - 0.12f, 0, 0.016f); Moulded(b, pWood, f, s0, s1, y0, rail - 0.055f, 0.050f, 0.034f); }
            Dab(b, pWood); b.Sweep(f, { { e + 0.12f, rail }, { a - 0.12f, rail } }, false, { { -0.028f, 0.0f }, { -0.028f, 0.030f }, { -0.008f, 0.050f }, { 0.018f, 0.050f }, { 0.028f, 0.020f }, { 0.028f, 0.0f } }, 0.14f);
            Moulded(b, pWood, f, a, e, rail + 0.10f, C - 0.20f, 0.060f, 0.040f); Moulded(b, pTrim, f, a + 0.058f, e - 0.058f, rail + 0.158f, C - 0.258f, 0.010f, 0.014f);
        }
        Boxed(b, pWood, f, h.zF, h.zB, h.floor, h.floor + 0.14f, 0, 0.022f);
    }
    auto bayOf = [&](int k, float& m, float& w, float& y, int side) { const float a = PatriotPost(h, k) + 0.30f, e = PatriotPost(h, k + 1) - 0.30f, r = h.FloorAt((float)side * h.hw, e + 0.2f) + 0.84f; m = 0.5f * (a + e); w = e - a - 0.42f; y = 0.5f * (r + 0.10f + C - 0.20f); return C - 0.20f - r - 0.10f - 0.34f; };
    // The left wall: the flag, framed, then medals; the right: a parchment, the flag in folds.
    {
        float m, w, y; float t2 = bayOf(1, m, w, y, -1); const Frame L{ V3(-h.hw, 0, 0), V3(0, 0, -1), V3(1, 0, 0) };
        const float fw = Min(w, 1.75f * t2), ft = Min(0.62f * fw, t2); FramedWall(b, L, -m, y, fw + 0.12f, ft + 0.12f, rNavy);
        OldFlag(b, [&](float x, float yy, float d) { return L.At(-m + x, y + yy, 0.020f + 0.004f * std::sin(9 * x + 3 * yy) + d); }, L.n, fw, ft);
        t2 = bayOf(2, m, w, y, -1); const float cw = Min(w, 0.95f), ct = Min(t2, 0.80f); FramedWall(b, L, -m, y, cw, ct, pCloth);
        for (int j = 0; j < 2; j++) for (int i = 0; i < 4; i++)
        {
            const float x = -m + cw * (((float)i + 0.5f) / 4 - 0.5f) * 0.90f, yy = y + ct * (j ? -0.20f : 0.24f); const Laid on = [&](float a, float c, float d) { return L.At(x + a, yy + c, 0.016f + d); }; const float s = 0.052f;
            for (int q = 0; q < 5; q++) { const int stripe[5] = { rBlueCloth, rWhite, rRed, rWhite, rBlueCloth }; Dab(b, (i + j) % 3 == 1 ? (q % 2 ? rWhite : rBlueCloth) : (i + j) % 3 == 2 ? (q == 2 ? rBlueCloth : rRed) : stripe[q]); b.Surface(1, 4, [&](float u, float v) { return on(s * (((float)q + u) / 5 * 2 - 1) * 0.75f, Mix(0.02f, 0.105f, v), 0.002f); }, [&](float u, float v) { return P2{ u * 0.02f, v * 0.1f }; }, [&](const V3&) { return L.n; }); }
            Rod(b, pTrim, { on(-0.75f * s, 0.106f, 0.003f), on(0.75f * s, 0.106f, 0.003f) }, 0.0042f, 6);
            if ((i + 2 * j) % 3 == 0) PlainStar(b, pTrim, on, L.n, 0, -0.035f, 0.050f, 0.010f); else { Badge(b, (i + j) % 2 ? rSilver : rBronze, on, L.n, Polygon(28, 0.040f, 0), { 0, 0 }, 0.006f); PlainStar(b, (i + j) % 2 ? pTrim : rSilver, [&](float a, float c, float d) { return on(a, c, d + 0.005f); }, L.n, 0, 0, 0.026f, 0.005f); }
        }
        const Frame R = RightWall(h); t2 = bayOf(1, m, w, y, 1); const float pw = Min(w, 1.05f), pt = Min(t2, 1.25f); FramedWall(b, R, m, y, pw, pt, pBlack);
        const Laid page = [&](float x, float yy, float d) { const float cx = 1 - std::fabs(x), cy = 1 - std::fabs(yy); return R.At(m + 0.5f * (pw - 0.16f) * x, y + 0.5f * (pt - 0.16f) * yy, 0.018f + 0.018f * std::exp(-cx * 16) * std::exp(-cy * 9) + d); };
        b.mat = Art; b.NewPiece(); b.seed = 4; b.Surface(22, 26, [&](float u, float v) { return page((2 * u - 1) * (1 - 0.012f * std::sin(23 * v)), (2 * v - 1) * (1 - 0.010f * std::sin(29 * u)), 0); }, [&](float u, float v) { return P2{ Mix(0.01f, 0.99f, u), Mix(0.99f, 0.01f, v) }; }, [&](const V3&) { return R.n; });
        { const float s = 1.55f / 4.8f; const Laid pen = [&](float x, float yy, float d) { return page(-0.775f + s * x, 0.635f + s * 0.84f * (pw / pt) * 1.35f * yy, d); }; for (const std::vector<P2>& q : PenWords()) Drawn(b, rInk, pen, R.n, q, [](float u) { return 0.022f + 0.030f * std::pow(std::sin(kPi * Min(u * 0.92f + 0.04f, 1.0f)), 2.0f); }, 0.0006f); }
        // The folded flag in its three-cornered case.
        t2 = bayOf(2, m, w, y, 1); const float s = Min(0.46f, 0.46f * w), ty = y - 0.34f * s;
        const std::vector<P2> tri{ { m - s, ty }, { m + s, ty }, { m, ty + 0.86f * s } }; Dab(b, pWood); b.Sweep(R, tri, true, Outwards({ { 0.0f, 0.0f }, { 0.0f, 0.085f }, { 0.012f, 0.100f }, { 0.050f, 0.100f }, { 0.062f, 0.080f }, { 0.062f, 0.0f } }), 0.08f);
        const Laid in = [&](float x, float yy, float d) { return R.At(m + s * x, ty + s * yy, d); }; Badge(b, rBlueCloth, in, R.n, { { -0.93f, 0.04f }, { 0.93f, 0.04f }, { 0.0f, 0.81f } }, { 0, 0.28f }, 0.055f, 5, 0.16f);
        for (const P2& q : { P2{ 0.0f, 0.55f }, P2{ -0.24f, 0.31f }, P2{ 0.24f, 0.31f }, P2{ -0.48f, 0.15f }, P2{ 0.0f, 0.15f }, P2{ 0.48f, 0.15f } }) PlainStar(b, rWhite, [&](float x, float yy, float d) { return in(x, yy, 0.056f + d); }, R.n, q.a, q.b, 0.075f, 0.002f);
        Boxed(b, pWood, R, m - 1.12f * s, m + 1.12f * s, ty - 0.115f, ty - 0.063f, 0, 0.16f); Boxed(b, pTrim, R, m - 0.22f, m + 0.22f, ty - 0.200f, ty - 0.135f, 0, 0.010f);
    }
    // The back wall: a great star between columns, stripes of red, white and blue light either side.
    {
        const float y0 = LastRow(h) + 0.14f, y = Mix(y0 + 0.75f, C - 0.2f, 0.52f), R = Min(0.80f, 0.42f * (C - y0 - 0.9f));
        Moulded(b, pWood, rear, -1.35f, 1.35f, y0 + 0.78f, C - 0.20f, 0.060f, 0.040f); Boxed(b, pWood, rear, -h.hw, h.hw, y0 + 0.62f, y0 + 0.68f, 0, 0.045f);
        const Laid at = [&](float x, float yy, float d) { return rear.At(x, y + yy, d); }; for (float r : { R, 0.86f * R }) { Dab(b, r == R ? pTrim : pTrim); std::vector<V3> ring; for (int k = 0; k < 72; k++) { const float a = 2 * kPi * (float)k / 72; ring.push_back(at(r * std::cos(a), r * std::sin(a), 0.02f)); } Rod(b, pTrim, ring, 0.016f, 9, true); }
        Badge(b, rNavy, at, rear.n, Polygon(60, 0.98f * R, 0), { 0, 0 }, 0.008f, 1, 0.02f); PlainStar(b, rBronze, [&](float x, float yy, float d) { return at(x, yy, 0.010f + d); }, rear.n, 0, 0, 0.78f * R, 0.075f);
        for (int e = -1; e <= 1; e += 2) { const float m = (float)e * Min(2.75f, h.hw - 1.1f); for (int k = 0; k < 3; k++) Moulded(b, pWood, rear, m + (float)(k - 1) * 0.80f - 0.36f, m + (float)(k - 1) * 0.80f + 0.36f, y0, y0 + 0.56f, 0.050f, 0.034f); FramedWall(b, rear, m, y, 1.25f, 0.80f, rNavy); const Laid fl = [&](float x, float yy, float d) { return rear.At(m + x, y + yy, 0.020f + 0.004f * std::sin(9 * x) + d); }; OldFlag(b, fl, rear.n, 1.10f, 0.66f); }
    }
    // The front: navy curtains, the eagle over the screen, Liberty.
    {
        const Frame f = FrontWall(h); const float in = h.open + 0.40f, out = Min(in + 0.85f, h.hw - 0.75f), top2 = C - 0.10f, foot = h.floor + NeonStage(h) + 0.01f;
        for (int e = -1; e <= 1; e += 2) if (out - in > 0.25f) { const float a = (float)e * in, c = (float)e * out; Drape(b, pCloth, f, Min(a, c), Max(a, c), foot, top2, 0.02f, 0.58f, (float)e * Mix(in, out, 0.82f), 0.045f); }
        Boxed(b, pWood, f, -h.hw, h.hw, C - 0.13f, C, 0, 0.21f); Boxed(b, pTrim, f, -h.hw, h.hw, C - 0.142f, C - 0.126f, 0, 0.218f);
        const float gap = C - 0.16f - h.top, k = Min(1.05f, gap / 0.98f); if (k > 0.35f) { BuildEagle(b, f.At(0, h.top + 0.30f * k + 0.34f * k, 0.17f), V3(0, 0, 1), k); Dab(b, pTrim); b.Lathe(f.At(0, h.top + 0.36f * k, 0.25f), { { 0.02f, 0.02f }, { 0.12f * k, 0.0f }, { 0.15f * k, -0.03f }, { 0.13f * k, -0.05f * k }, { 0.02f, -0.07f } }, 28); Boxed(b, pWood, f, -0.40f * k, 0.40f * k, h.top + 0.20f * k, h.top + 0.30f * k, 0, 0.40f); }
    }
    BuildLiberty(b, h);
    for (const V3& p : PatriotSconces(h)) { const float sd = p.x < 0 ? 1.0f : -1.0f; const V3 c = p + V3(sd * 0.16f, -0.18f, 0); Rod(b, pDark, { p + V3(0, 0.02f, 0), p + V3(sd * 0.08f, 0.21f, 0), c + V3(0, 0.44f, 0), c + V3(0, 0.33f, 0) }, 0.010f, 8); Dab(b, pLampA); b.Lathe(c, { { 0.012f, 0.245f }, { 0.052f, 0.225f }, { 0.060f, 0.15f }, { 0.052f, 0.075f }, { 0.012f, 0.060f } }, 24); BarnLantern(b, c, 1.12f); }
    // By the right wall: soldiers raise a flag, in bronze.
    {
        static const std::vector<Blob> men = []() { std::vector<Blob> v; const Pose poses[3] = { { V3(0.26f, 1.20f, 0.20f), V3(0.10f, 1.18f, 0.44f), V3(-0.24f, 1.14f, 0.20f), V3(-0.02f, 1.02f, 0.44f), V3(0.12f, 0.56f, 0.26f), V3(0.14f, 0.12f, 0.12f), V3(-0.11f, 0.46f, -0.10f), V3(-0.13f, 0.10f, -0.36f) }, { V3(0.24f, 1.50f, 0.20f), V3(0.08f, 1.66f, 0.42f), V3(-0.26f, 1.42f, 0.22f), V3(-0.04f, 1.50f, 0.44f), V3(0.11f, 0.52f, 0.10f), V3(0.13f, 0.09f, 0.04f), V3(-0.11f, 0.50f, 0.0f), V3(-0.13f, 0.09f, -0.22f) }, { V3(0.25f, 1.10f, 0.24f), V3(0.06f, 0.92f, 0.46f), V3(-0.25f, 1.12f, 0.22f), V3(-0.06f, 0.80f, 0.46f), V3(0.13f, 0.62f, 0.34f), V3(0.13f, 0.18f, 0.30f), V3(-0.12f, 0.42f, -0.14f), V3(-0.12f, 0.12f, -0.46f) } };
            for (int k = 0; k < 3; k++) { const Pose q = poses[k]; v.push_back(Net(V3(-0.50f, -0.02f, -0.62f), V3(0.50f, 1.92f, 0.62f), 0.021f, [q, k](const V3& p) { const float lean = 0.16f + 0.06f * (float)k; V3 o = p; o.z -= lean * Max(p.y - 0.9f, 0.0f); float d = Frock(o, q, 1.12f) + 0.010f * (Fbm3(p * V3(5.0f, 3.4f, 5.0f) + V3(3.0f * (float)k, 0, 0), 4, 7013) - 0.5f) * 2; d = Join(d, Limb(o, V3(0, 1.45f, 0), V3(0, 1.58f, 0.02f), 0.055f, 0.055f), 0.03f); d = Join(d, Egg(o, V3(0, 1.655f, 0.03f), V3(0.080f, 0.105f, 0.095f)), 0.02f); return Min(d, Max(Egg(o, V3(0, 1.700f, 0.015f), V3(0.125f, 0.105f, 0.145f)), 1.665f - o.y)); })); }
            return v; }();
        const V3 p(h.hw - 0.62f, h.floor, h.zF + 1.45f); Dab(b, pWood); Block(b, p + V3(0, 0.05f, 0), V3(0.36f, 0.05f, 0.46f), 0.016f, 4); Block(b, p + V3(0, 0.42f, 0), V3(0.29f, 0.32f, 0.39f), 0.010f, 4); Block(b, p + V3(0, 0.77f, 0), V3(0.34f, 0.030f, 0.44f), 0.014f, 4);
        const Frame f{ p + V3(-0.291f, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) }; Moulded(b, pTrim, f, -0.31f, 0.31f, 0.16f, 0.68f, 0.016f, 0.014f); Boxed(b, pTrim, f, -0.17f, 0.17f, 0.34f, 0.50f, 0, 0.008f);
        const V3 o = p + V3(0, 0.80f, 0); static const Blob rock = Net(V3(-1.4f, -0.05f, -1.1f), V3(1.4f, 0.50f, 1.1f), 0.045f, [](const V3& q) { return Max(Egg(q, V3(0, 0, 0), V3(1.15f, 0.24f, 0.86f)) + 0.12f * (Crag(q * 3.0f, 7011) - 0.45f), -q.y); });
        const float k = Min(0.40f, (C - o.y - 0.2f) / 2.9f); const Placed base = Facing(o, V3(-1, 0, 0), k); Set(b, rBronze, rock, base);
        for (int q = 0; q < 3; q++) { const float x = 0.62f - 0.62f * (float)q; Set(b, rBronze, men[(size_t)q], Placed{ base.P(V3(x, 0.17f, -0.10f + 0.12f * (float)(q % 2))), Norm(base.z) * -k, Norm(base.y) * k, Norm(base.x) * k }); }
        const V3 a = base.P(V3(-0.75f, 0.22f, 0.0f)), e = base.P(V3(0.70f, 2.65f, 0.0f)); (void)a; const V3 f0 = base.P(V3(1.15f, 0.25f, -0.02f)), f1 = base.P(V3(-0.55f, 2.70f, -0.02f)); (void)e; Rod(b, rBronze, { f0, f1 }, 0.0105f, 8);
        const V3 along = Norm(f1 - f0), out = Norm(base.x); OldFlag(b, [&](float x, float y, float d) { const float u = (x + 0.21f) / 0.42f; return f1 - along * (0.16f - y) + out * (0.42f * u * 0.92f) + V3(0, -0.10f * u * u, 0) + V3(-1, 0, 0) * (0.030f * u * std::sin(9 * u) + d); }, V3(-1, 0, 0), 0.42f, 0.25f);
    }
}
inline void PatriotSeat(const SeatKit& k)
{
    k.Nails(pTrim); k.Cups(pLine); const Laid at = k.OnShell(0.385f, 0.125f); const V3 n = k.Behind();
    Badge(k.b, rBlueCloth, at, n, Polygon(48, 1.0f, 0), { 0, 0 }, 0.0024f, 1, 0.04f); std::vector<P2> r1, r2; for (int q = 0; q <= 48; q++) { const float a = 2 * kPi * (float)q / 48; r1.push_back({ 0.93f * std::cos(a), 0.93f * std::sin(a) }); r2.push_back({ 0.80f * std::cos(a), 0.80f * std::sin(a) }); }
    Drawn(k.b, rRed, at, n, r1, [](float) { return 0.075f; }, 0.0044f); Drawn(k.b, pEmblem, at, n, r2, [](float) { return 0.022f; }, 0.0048f); PlainStar(k.b, pEmblem, at, n, 0, 0, 0.72f, 0.0085f);
    if (k.row == 2 && k.col == 0) for (int s = 0; s < 6; s++) As(k.b, s == 0 ? rBlueCloth : s % 2 ? rRed : rWhite, [&]() { const float a = Mix(-0.33f, 0.19f, (float)s / 6); Throw(k.b, k.back, a, a + 0.52f / 6 + 0.001f, 0.36f, 0.12f, Knit, 7021); });
}
inline std::vector<Glow> PatriotGlows(const Hall& h)
{
    std::vector<Glow> g; for (const Run& r : PatriotRuns(h)) Shine(g, LookOf(ThemePatriot), { r }, r.paint == pLine ? 1.9f : 0.75f, 0.9f); const Tray t = PatriotTray(h); const V3 warm(1.0f, .60f, .28f);
    for (int k = 0; k < 8; k++) g.push_back({ V3((k & 1 ? 1.0f : -1.0f) * (t.x - 0.15f), h.cornice + 0.06f, Mix(t.z0, t.z1, ((float)(k / 2) + 0.5f) / 4)), V3(0, 1, 0), 0.050f, (t.z1 - t.z0) / 4, V3(.10f, .28f, 1.0f) * 1.6f });
    // Picture lamps, a wash on the eagle, light on every seat from the stars.
    for (int e = -1; e <= 1; e += 2) for (int k = 1; k < 3; k++) { const float z = 0.5f * (PatriotPost(h, k) + PatriotPost(h, k + 1)); g.push_back({ V3((float)e * (h.hw - 0.32f), h.cornice - 0.12f, z), Norm(V3((float)e * 0.55f, -1, 0)), 0.030f, 0, warm * 4.5f }); }
    g.push_back({ V3(0, h.cornice - 0.10f, h.zF + 0.75f), Norm(V3(0, -0.75f, -1)), 0.040f, 0, warm * 6.0f }); g.push_back({ LibertyAt(h) + V3(0.85f, 0.10f, 0.65f), Norm(V3(-0.6f, 1, -0.45f)), 0.030f, 0, warm * 4.0f }); g.push_back({ V3(h.hw - 1.35f, h.cornice - 0.10f, h.zF + 1.45f), Norm(V3(0.6f, -1, 0)), 0.030f, 0, warm * 5.0f });
    for (int e = -1; e <= 1; e++) g.push_back({ V3((float)e * Min(2.75f, h.hw - 1.1f), h.cornice - 0.12f, h.zB - 0.40f), Norm(V3(0, -1, 0.55f)), 0.030f, 0, warm * 4.5f });
    for (int k = 0; k < 4; k++) g.push_back({ V3((k & 1 ? 1.1f : -1.1f), h.cornice + t.deep - 0.02f, Mix(t.z0, t.z1, k & 2 ? 0.72f : 0.28f)), V3(0, -1, 0), 0.30f, 0, V3(.75f, .55f, .38f) * 0.95f });
    return g;
}
inline Mirrors PatriotMirrors(const Hall& h) { const Tray t = PatriotTray(h); return { { { t.x, h.cornice, t.z0, t.z1 }, { h.zF + 0.6f, h.zB - 0.2f, h.floor + 1.2f, h.cornice - 0.3f }, { h.zF + 0.6f, h.zB - 0.2f, h.floor + 1.2f, h.cornice - 0.3f }, { 0, 0, 0, 0 } } }; }
inline Texel PatriotCarpetTexel(float u, float v)
{
    const float x = Frac(4 * u), y = Frac(4 * v); const int i = (int)(4 * Frac(u)), j = (int)(4 * Frac(v)); const float cx = x - 0.5f, cy = y - 0.5f, a = std::atan2(cy, cx) - 0.5f * kPi, r = std::hypot(cx, cy);
    const float q = std::fabs(Frac(a / (2 * kPi) * 5 + 0.5f) - 0.5f) * 2 * kPi / 5, k = r * std::cos(q) + r * std::sin(q) * 1.376f * 0.99f; const float size = (i + j) % 2 ? 0.150f : 0.075f; const bool star = r < size && k < size * 0.62f, line = Min(Min(x, 1 - x), Min(y, 1 - y)) < 0.012f;
    const float tuft = TileNoise(u * 420, v * 420, 420, 420, 7031), soft = TileFbm(u, v, 12, 12, 4, 7033); const V3 c = star ? V3(.160f, .098f, .040f) : line ? V3(.070f, .010f, .011f) : V3(.0105f, .0140f, .0320f);
    return { c * ((0.70f + 0.50f * tuft) * (0.78f + 0.44f * soft)), 0.5f, 0.25f + 0.5f * tuft + (star ? 0.10f : 0.0f) };
}
inline Texel ParchmentTexel(float u, float v)
{
    // Old vellum with lines of a clerk's hand below the great words.
    const float age = TileFbm(u, v, 5, 5, 5, 7041), fibre = TileNoise(u * 160, v * 40, 160, 40, 7043), rim = Min(Min(u, 1 - u), Min(v, 1 - v)); V3 c = Mix(V3(.36f, .235f, .115f), V3(.68f, .52f, .31f), Sat(0.25f + 0.75f * age + 0.10f * fibre)) * (0.42f + 0.58f * Smooth(0.0f, 0.10f, rim + 0.05f * (age - 0.5f)));
    const float y = (v - 0.29f) / 0.0245f; const int line = (int)std::floor(y); const float f = y - (float)line; float ink = 0;
    if (line >= 0 && line < 23 && u > 0.09f && u < (line == 22 ? 0.52f : line % 7 == 6 ? 0.60f : 0.91f))
    {
        const float s = (u - 0.09f) * 58, word = TileNoise(u * 34 + 3.7f * (float)line, (float)line + 0.5f, 340, 64, 7045);
        if (word > 0.30f) { const float wave = 0.50f + 0.19f * std::sin(6.28f * s * 1.15f + 5 * Hash01(line, 1)) + 0.13f * std::sin(6.28f * s * 0.47f + 9 * Hash01(line, 2)), tall = TileNoise(u * 90, (float)line, 90, 64, 7047) > 0.72f ? 0.26f : 0.0f; const float pen = std::fabs(f - wave) - 0.075f; ink = Smooth(0.05f, -0.03f, Min(pen, tall > 0 ? Max(std::fabs(Frac(s * 1.15f) - 0.4f) * 0.9f - 0.07f, std::fabs(f - 0.38f) - 0.32f) : 9.0f)); }
    }
    // Seals and names at the foot.
    if (v > 0.90f && v < 0.95f && u > 0.12f && u < 0.88f) { const float s = u * 26, w = 0.925f + 0.012f * std::sin(6.28f * s) * std::sin(u * 40); ink = Max(ink, Smooth(0.0035f, 0.0015f, std::fabs(v - w)) * (std::sin(u * 26) > -0.4f ? 1.0f : 0.0f)); }
    return { Mix(c, V3(.055f, .030f, .016f), 0.88f * ink), 0.12f, 0 };
}
} // namespace lux
