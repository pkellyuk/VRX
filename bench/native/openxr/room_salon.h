#pragma once

// What the salons share (XHALLS.md): the art deco, gothic, Templar, patriot, New Year, samurai and
// crystal cinemas. Each has a Look - a list of paints - and every material of the older halls is
// given one of them, so their builders serve here as well (room_salon_shader.h draws them).
// Included at the end of room_luxury.h, after room_waifu.h and before the rooms.

namespace lux
{
// ------------------------------------------------------------------- paints
// How a paint is drawn. (Its numbers are the shader's.)
enum Finish { Plain = 0, Fabric = 1, Burnished = 2, Glowing = 3, Grained = 4, Veined = 5, PaperLit = 6, Waxen = 7, Flaming = 8, Carven = 9, Glazed = 10, Woven = 11, Gemlike = 12, Hide = 13, Damasked = 14, Furry = 15, Tweed = 16, Orbital = 17 };
struct Paint
{
    V3 c, metal, emit;
    float gloss = 0.4f, sheen = 0; int finish = Plain, layer = -1; float tile = 1;
};
struct Look
{
    std::vector<Paint> paints;
    std::array<uint8_t, MaterialCount> is{};            // which of them an older hall's material is
    V3 wall, up, down;                                  // what a smooth surface mirrors, roughly
    V3 cove, left, right, ring;                         // and the lights in it: the line round the ceiling, a panel on each wall, the great lamp
    V3 air; float thick = 0.005f, toe = 0.022f, gain = 1.10f;
    V3 line, edge;                                      // the light under the steps, and the edge let into them
};
inline Paint Matt(const V3& c, float gloss = 0.35f, float sheen = 0) { Paint p; p.c = c; p.gloss = gloss; p.sheen = sheen; return p; }
inline Paint Made(int finish, const V3& c, float gloss = 0.4f, float sheen = 0, int layer = -1, float tile = 1) { Paint p = Matt(c, gloss, sheen); p.finish = finish; p.layer = layer; p.tile = tile; return p; }
inline Paint MetalOf(const V3& m, float gloss = 0.72f, int finish = Burnished) { Paint p; p.c = m * 0.16f; p.metal = m; p.gloss = gloss; p.finish = finish; return p; }
inline Paint LightOf(const V3& e, int finish = Glowing, const V3& c = V3(0.03f, 0.03f, 0.03f)) { Paint p; p.c = c; p.emit = e; p.gloss = 0.8f; p.finish = finish; return p; }
inline const Look& LookOf(int theme);
inline bool Salon(int theme) { return theme >= ThemeDeco; }

// What every room's list begins with.
enum Common { pBlack = 0, pCarpet, pSeat, pNosing, pStep, pCase, pWall, pCeiling, pMetal, pDark, pWaxen, pFlame, pLampA, pLampB, pLine, pLine2, pCloth, pCloth2, pStone, pWood, pTrim, pEmblem, pFirst };
inline Look Basic(const std::vector<Paint>& paints)
{
    Look l;
    l.paints = paints;
    l.is.fill(pDark);
    auto give = [&](int paint, std::initializer_list<int> mats) { for (int m : mats) l.is[(size_t)m] = (uint8_t)paint; };
    give(pBlack, { Black, Screen, Pane }); give(pCarpet, { Carpet, Rug }); give(pSeat, { Leather }); give(pNosing, { Brass }); give(pStep, { StepLight }); give(pCase, { Case, Grate, Hull, Suit });
    give(pWood, { Wood, Timber, Slat, Bark, Lattice }); give(pMetal, { Gold, Gilt, Chrome, Steel, Copper }); give(pDark, { Iron, Gunmetal, Slate }); give(pWaxen, { Candle }); give(pFlame, { Bulb, Ember, Coal });
    give(pLampA, { Lantern, Globe, Cove }); give(pStone, { Stone, Rock, Carved, Marble, Statue, Relief, Gargoyles }); give(pCloth, { Curtain, Banner, Cloth, Damask, Knit, Plaid });
    return l;
}

// ------------------------------------------------------------------- building with paints
inline void Dab(Builder& b, int paint) { b.mat = Painted; b.NewPiece(); b.seed = (uint8_t)paint; }
// Everything `make` builds, in one paint.
template <typename F>
inline void As(Builder& b, int paint, F make) { const size_t from = b.mesh.v.size(); make(); for (size_t k = from; k < b.mesh.v.size(); k++) { b.mesh.v[k].mat = Painted; b.mesh.v[k].seed = (uint8_t)paint; } Dab(b, paint); }
inline void Bar(Builder& b, int paint, const V3& p, const V3& q, float w, float d, const V3& up = V3(0, 1, 0)) { if (Len(q - p) > 0.004f) As(b, paint, [&]() { Beam(b, p, q, w, d, up); }); }
inline void Rod(Builder& b, int paint, const std::vector<V3>& p, float r, int sides = 8, bool closed = false) { Dab(b, paint); b.Tube(p, closed, r, sides); }
inline Run LineOf(int paint, const std::vector<V3>& p, bool closed, const V3& n, float r = 0.011f, float wa = 0.14f, float wb = 0.14f) { Run u; u.p = p; u.closed = closed; u.n = n; u.r = r; u.wa = wa; u.wb = wb; u.paint = paint; return u; }
inline Frame LeftWall(const Hall& h) { return { V3(-h.hw, 0, 0), V3(0, 0, 1), V3(1, 0, 0) }; }          // on both walls s is z
inline Frame RightWall(const Hall& h) { return { V3(h.hw, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) }; }
inline Frame SideWall(const Hall& h, int side) { return side < 0 ? LeftWall(h) : RightWall(h); }
inline Frame RearWall(const Hall& h) { return { V3(0, 0, h.zB), V3(1, 0, 0), V3(0, 0, -1) }; }
inline Frame FrontWall(const Hall& h) { return { V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) }; }
inline float LastRow(const Hall& h) { return h.t0 + (float)(kRows - 1) * h.riser; }

// A flat moulding round a rectangle.
inline void Moulded(Builder& b, int paint, const Frame& f, float s0, float s1, float y0, float y1, float w, float d)
{
    if (s1 - s0 < 0.02f || y1 - y0 < 0.02f) return;
    Dab(b, paint);
    b.Sweep(f, { { s0, y0 }, { s1, y0 }, { s1, y1 }, { s0, y1 } }, true, Outwards({ { 0.0f, 0.0f }, { 0.0f, 0.55f * d }, { 0.18f * w, d }, { 0.55f * w, d }, { 0.70f * w, 0.60f * d }, { w, 0.45f * d }, { w, 0.0f } }), 0.14f);
}
inline void Flat(Builder& b, int paint, const Frame& f, float s0, float s1, float y0, float y1, float d, float cell = 0.12f) { Dab(b, paint); b.Panel(f, s0, s1, y0, y1, d, false, cell); }
inline void Boxed(Builder& b, int paint, const Frame& f, float s0, float s1, float y0, float y1, float d0, float d1, float cell = 0.12f) { Dab(b, paint); b.Box(f, s0, s1, y0, y1, d0, d1, cell); }
// A picture of the last layer (or another) on a rectangle; `bow` moves it off the wall.
inline void Hung(Builder& b, int layer, const std::function<V3(float, float)>& at, const V3& face, float u0, float u1, float v0, float v1, int nu = 10, int nv = 10)
{
    b.mat = Art; b.NewPiece(); b.seed = (uint8_t)layer;
    b.Surface(nu, nv, at, [&](float u, float v) { return P2{ Mix(u0, u1, u), Mix(v0, v1, v) }; }, [&](const V3&) { return face; });
}

// A shape cut from sheet and laid on a surface: `at`(x, y, height). Its outline is seen from its middle.
typedef std::function<V3(float, float, float)> Laid;
inline void Badge(Builder& b, int paint, const Laid& at, const V3& face, const std::vector<P2>& outline, const P2& mid, float thick, int cuts = 2, float rounded = 0.22f)
{
    Dab(b, paint);
    const int n = (int)outline.size();
    b.Surface(n * cuts, 6, [&](float u, float v)
    {
        const float q = Min(u, 1.0f) * (float)n; const int k = std::min((int)q, n - 1); const P2 a = outline[(size_t)k], e = outline[(size_t)((k + 1) % n)]; const float t = q - (float)k;
        const float r = v < 0.70f ? v / 0.70f * (1 - rounded) : (v < 0.98f ? 1 - rounded + rounded * (v - 0.70f) / 0.28f : 1.0f), rim = v < 0.70f ? 0.0f : Min((v - 0.70f) / 0.28f, 1.0f);
        return at(Mix(mid.a, Mix(a.a, e.a, t), r), Mix(mid.b, Mix(a.b, e.b, t), r), v >= 0.98f && v > 0.99f ? 0.0f : thick * std::sqrt(Max(1 - rim * rim * 0.96f, 0.0f)));
    }, [&](float u, float v) { const float q = Min(u, 1.0f) * (float)n; const int k = std::min((int)q, n - 1); const P2 a = outline[(size_t)k], e = outline[(size_t)((k + 1) % n)]; return P2{ Mix(mid.a, Mix(a.a, e.a, q - (float)k), v), Mix(mid.b, Mix(a.b, e.b, q - (float)k), v) }; }, [&](const V3&) { return face; });
}
// A line drawn on a surface: flat, with rounded ends, its half width by how far along it is.
inline void Drawn(Builder& b, int paint, const Laid& at, const V3& face, const std::vector<P2>& pts, const std::function<float(float)>& half, float thick, float step = 0.0f)
{
    std::vector<V3> c; for (const P2& p : pts) c.push_back(V3(p.a, p.b, 0));
    float total = 0; for (size_t k = 1; k < c.size(); k++) total += Len(c[k] - c[k - 1]);
    if (total < 1e-5f) return;
    std::vector<V3> p = Through(c, step > 0 ? step : Max(total / 26, 1e-4f));
    if (p.size() < 2) return;
    const int n = (int)p.size() - 1;
    auto point = [&](float u) { const float q = Min(Max(u, 0.0f), 1.0f) * (float)n; const int k = std::min((int)q, n - 1); return Mix(p[(size_t)k], p[(size_t)k + 1], q - (float)k); };
    Dab(b, paint);
    b.Surface(std::max(n, 4) + 4, 4, [&](float u, float v)
    {
        // (A few more cuts at both ends, for their roundness.)
        const V3 o = point(u), d = Norm(point(u + 0.03f) - point(u - 0.03f)), s(-d.y, d.x, 0); const float w = half(u), t = 2 * v - 1, end = Min(u, 1 - u) * total, cap = std::sqrt(Sat(1 - std::pow(Max(1 - end / Max(w * 0.8f, 1e-5f), 0.0f), 2.0f)));
        const V3 q = o + s * (w * t * Max(cap, 0.04f));
        return at(q.x, q.y, thick * std::sqrt(Max(1 - t * t, 0.0f)));
    }, [&](float u, float v) { return P2{ u * total, v * 0.02f }; }, [&](const V3&) { return face; });
}
inline std::vector<P2> Polygon(int points, float outer, float inner, float turn = 0.5f * kPi)
{
    std::vector<P2> p; const int n = inner > 0 ? 2 * points : points;
    for (int k = 0; k < n; k++) { const float a = turn + 2 * kPi * (float)k / n, r = inner > 0 && k % 2 ? inner : outer; p.push_back({ r * std::cos(a), r * std::sin(a) }); }
    return p;
}
// The cross pattee, 1 to its ends: four arms that spread, their ends a little hollow.
inline std::vector<P2> Pattee(float wide = 0.44f, float slim = 0.10f, float foot = 1.0f)
{
    std::vector<P2> p;
    for (int k = 0; k < 4; k++)
    {
        const float a = 0.5f * kPi * (float)k, c = std::cos(a), s = std::sin(a), l = k == 3 ? foot : 1.0f;
        auto put = [&](float x, float y) { p.push_back({ x * c - y * s, x * s + y * c }); };
        put(slim, -slim); put(0.55f * l, -Mix(slim, wide, 0.34f)); put(l, -wide); put(0.955f * l, 0); put(l, wide); put(0.55f * l, Mix(slim, wide, 0.34f));
    }
    return p;
}

// Lettering with a brush: strokes on a square, (0, 0) its lower left.
inline const std::vector<std::vector<P2>>& Glyph(int which)
{
    static const std::vector<std::vector<std::vector<P2>>> all = {
        // 0: fortune
        { { { .20f, .95f }, { .27f, .86f } }, { { .06f, .74f }, { .36f, .77f }, { .26f, .60f }, { .06f, .42f } }, { { .23f, .60f }, { .23f, .03f } }, { { .27f, .50f }, { .38f, .40f } }, { { .46f, .90f }, { .95f, .92f } },
          { { .54f, .79f }, { .55f, .60f } }, { { .54f, .78f }, { .87f, .79f }, { .85f, .61f } }, { { .55f, .61f }, { .86f, .62f } }, { { .48f, .48f }, { .50f, .04f } }, { { .48f, .47f }, { .93f, .49f }, { .92f, .04f } }, { { .71f, .48f }, { .71f, .09f } }, { { .50f, .28f }, { .92f, .29f } }, { { .50f, .09f }, { .92f, .09f } } },
        // 1: new
        { { { .24f, .97f }, { .30f, .89f } }, { { .06f, .83f }, { .48f, .86f } }, { { .16f, .79f }, { .21f, .69f } }, { { .40f, .81f }, { .33f, .68f } }, { { .03f, .63f }, { .52f, .66f } }, { { .07f, .46f }, { .48f, .48f } }, { { .28f, .64f }, { .28f, .05f }, { .20f, .11f } }, { { .24f, .42f }, { .06f, .16f } }, { { .33f, .38f }, { .46f, .22f } },
          { { .90f, .94f }, { .62f, .80f } }, { { .64f, .83f }, { .62f, .42f }, { .49f, .04f } }, { { .64f, .56f }, { .97f, .58f } }, { { .82f, .57f }, { .82f, .01f } } },
        // 2: spring
        { { { .18f, .85f }, { .82f, .88f } }, { { .22f, .72f }, { .78f, .75f } }, { { .05f, .58f }, { .95f, .62f } }, { { .49f, .98f }, { .40f, .62f }, { .05f, .25f } }, { { .53f, .61f }, { .70f, .42f }, { .97f, .27f } }, { { .32f, .42f }, { .32f, .01f } }, { { .32f, .41f }, { .70f, .43f }, { .70f, .01f } }, { { .33f, .23f }, { .70f, .24f } }, { { .33f, .05f }, { .70f, .05f } } },
        // 3: great
        { { { .05f, .61f }, { .95f, .65f } }, { { .51f, .97f }, { .44f, .50f }, { .06f, .04f } }, { { .50f, .60f }, { .66f, .28f }, { .97f, .03f } } },
        // 4: luck
        { { { .08f, .81f }, { .92f, .84f } }, { { .50f, .98f }, { .50f, .57f } }, { { .20f, .55f }, { .80f, .58f } }, { { .26f, .40f }, { .28f, .02f } }, { { .26f, .39f }, { .76f, .42f }, { .73f, .02f } }, { { .28f, .07f }, { .73f, .07f } } },
        // 5, 6: warrior
        { { { .14f, .85f }, { .52f, .88f } }, { { .03f, .65f }, { .90f, .70f } }, { { .34f, .62f }, { .34f, .15f } }, { { .34f, .41f }, { .55f, .43f } }, { { .14f, .48f }, { .14f, .13f } }, { { .02f, .07f }, { .30f, .12f }, { .60f, .19f } }, { { .60f, .97f }, { .67f, .46f }, { .86f, .06f }, { .96f, .08f }, { .97f, .24f } }, { { .76f, .93f }, { .87f, .82f } } },
        { { { .05f, .59f }, { .95f, .63f } }, { { .50f, .97f }, { .50f, .09f } }, { { .18f, .06f }, { .82f, .09f } } },
        // 7: one who serves
        { { { .31f, .97f }, { .06f, .52f } }, { { .20f, .72f }, { .20f, .02f } }, { { .44f, .81f }, { .91f, .84f } }, { { .66f, .98f }, { .66f, .62f } }, { { .35f, .60f }, { .98f, .63f } }, { { .39f, .41f }, { .96f, .44f } }, { { .79f, .59f }, { .79f, .05f }, { .65f, .12f } }, { { .49f, .33f }, { .60f, .19f } } } };
    return all[(size_t)which];
}
inline void Brushed(Builder& b, int paint, const Laid& at, const V3& face, int which, float x, float y, float size, float thick, float weight = 1.0f)
{
    uint32_t id = 0;
    for (const std::vector<P2>& s : Glyph(which))
    {
        std::vector<P2> p; for (const P2& q : s) p.push_back({ x + size * (q.a - 0.5f), y + size * (q.b - 0.5f) });
        // (Corners stay corners.)
        if (p.size() > 2) { std::vector<P2> k; for (size_t q = 0; q < p.size(); q++) { if (q && q + 1 < p.size()) { const P2 a = p[q - 1], c = p[q], e = p[q + 1]; const float t = 0.10f; k.push_back({ Mix(c.a, a.a, t), Mix(c.b, a.b, t) }); k.push_back({ Mix(c.a, e.a, t), Mix(c.b, e.b, t) }); } else k.push_back(p[q]); } p = k; }
        const float w = size * weight * 0.044f, tail = Hash01((uint32_t)which, ++id, 5001);
        Drawn(b, paint, at, face, p, [&](float u) { return w * (0.74f + 0.40f * std::exp(-u * 9) + (0.34f * tail) * std::exp(-(1 - u) * 8) - 0.10f * std::sin(kPi * u)); }, thick);
    }
}

// A curtain on frame f, from s0 to s1; with a `tie` (how far down, 0 to 1) it is held there towards `to`.
inline void Drape(Builder& b, int paint, const Frame& f, float s0, float s1, float y0, float y1, float d, float tie = -1, float to = 0, float deep = 0.040f)
{
    if (s1 - s0 < 0.06f || y1 - y0 < 0.2f) return;
    const int folds = std::max(3, (int)std::lround((s1 - s0) / 0.125f));
    const uint32_t id = Hash((uint32_t)std::lround(s0 * 100 + 5000), (uint32_t)std::lround(y1 * 100 + 5000), 5011);
    const float turn = 6.28f * Hash01(id, 1);
    auto held = [&](float v) { return tie < 0 ? 0.0f : (v < tie ? std::pow(Smooth(0.0f, tie, v), 1.4f) : 1 - 0.45f * Smooth(tie, 1.0f, v)); };
    Dab(b, paint);
    b.Surface(folds * 10, 44, [&](float u, float v)
    {
        const float q = held(v), a = 2 * kPi * (float)folds * u + turn + 0.5f * std::sin(9 * u + turn) + 0.25f * std::sin(5 * v + 7 * u), s = Mix(s0, s1, u);
        const float amp = deep * (0.62f + 0.38f * std::sin(17 * u + turn)) * (1 - 0.35f * q), wave = std::sin(a) + 0.22f * std::sin(2 * a + 1);
        const float hem = v > 0.985f ? 0.0f : 0.004f * std::sin(23 * u);
        return f.At(Mix(s, to + (s - to) * 0.26f, q) + 0.012f * std::cos(a) * (1 - q), Mix(y1, y0, v) - 0.07f * q * std::fabs(s - to) * (v < tie ? v / Max(tie, 0.01f) : 1.0f) + hem, d + deep + amp * wave + 0.030f * q);
    }, [&](float u, float v) { return P2{ Mix(s0, s1, u) * 1.6f, Mix(y1, y0, v) }; }, [&](const V3&) { return f.n; });
    if (tie >= 0)
    {
        // The cord that holds it.
        const float y = Mix(y1, y0, tie) - 0.035f * (s1 - s0), w = 0.13f * (s1 - s0) + 0.035f, m = to + (0.5f * (s0 + s1) - to) * 0.26f;
        std::vector<V3> p; for (int k = 0; k <= 20; k++) { const float a = kPi * (float)k / 20; p.push_back(f.At(m - w * std::cos(a), y - 0.05f * std::sin(a), d + 0.01f + 0.115f * std::sqrt(std::sin(a) + 1e-4f))); }
        Dab(b, pTrim); b.Tube(p, false, 0.013f, 8);
        const V3 t = f.At(m, y - 0.055f, d + 0.128f);
        b.Lathe(t, { { 0.006f, 0.02f }, { 0.022f, 0.0f }, { 0.014f, -0.030f }, { 0.024f, -0.050f }, { 0.030f, -0.175f }, { 0.004f, -0.178f } }, 14);
    }
}
// A swag of cloth between two points along s.
inline void Swag(Builder& b, int paint, const Frame& f, float s0, float s1, float y, float drop, float d)
{
    Dab(b, paint);
    b.Surface(44, 26, [&](float u, float v) { const float x = 2 * u - 1, sag = (1 - x * x), a = v * 5.2f * 2 * kPi / 2; return f.At(Mix(s0, s1, u) + 0.02f * std::sin(a) * x, y - (0.02f + v * 0.30f * drop) - drop * sag * (0.22f + 0.70f * v), d + 0.05f + (0.028f * std::sin(a) + 0.045f * std::sin(kPi * v)) * (0.35f + 0.65f * sag)); }, [&](float u, float v) { return P2{ Mix(s0, s1, u) * 1.6f, v }; }, [&](const V3&) { return f.n; });
}
inline V3 GlowHue(const Look& l, int paint) { const V3 e = l.paints[(size_t)paint].emit; const float m = Max(Max(e.x, e.y), Max(e.z, 1e-5f)); return e * (1 / m); }
// Lines of light as patches for the bake.
inline void Shine(std::vector<Glow>& g, const Look& l, const std::vector<Run>& runs, float strength, float cut = 0.7f)
{
    for (const Run& r : runs)
    {
        const size_t n = r.p.size(); const V3 hue = GlowHue(l, r.paint) * strength;
        float total = 0; for (size_t k = 0; k < (r.closed ? n : n - 1); k++) total += Len(r.p[(k + 1) % n] - r.p[k]);
        // By length: many short sides are taken together.
        float run = 0; const int want = std::max(1, (int)std::lround(total / cut)); const float each = total / (float)want; float next = 0.5f * each;
        for (size_t k = 0; k < (r.closed ? n : n - 1); k++)
        {
            const V3 a = r.p[k], e = r.p[(k + 1) % n]; const float len = Len(e - a);
            while (next <= run + len && len > 1e-6f) { g.push_back({ Mix(a, e, (next - run) / len) + r.n * 0.055f, r.n, 0.0235f * each, std::fabs(e.z - a.z) > 0.95f * len ? each : 0.0f, hue }); next += each; }
            run += len;
        }
    }
}

// ------------------------------------------------------------------- the plain salon: walls, a tray in the ceiling
// What the pixel shader mirrors (room_salon_shader.h ThemeMirror): the line round the tray, a lit
// rectangle on either wall (z then y), and the great lamp with its radius.
struct Mirrors { float v[4][4]; };
struct Tray { float x, z0, z1, deep; };
inline Tray TrayOf(const Hall& h);
inline void SalonLayout(Hall& h, float tray) { h.lamps.clear(); h.coves.clear(); h.spots.clear(); h.flames.clear(); h.cornice = h.apex - tray; }
inline std::vector<V3> TrayPath(const Tray& t, float y, float m = 0) { return { V3(-t.x - m, y, t.z0 - m), V3(t.x + m, y, t.z0 - m), V3(t.x + m, y, t.z1 + m), V3(-t.x - m, y, t.z1 + m) }; }
inline void LevelPane(Builder& b, int paint, float x0, float x1, float z0, float z1, float y, float cell = 0.13f)
{
    if (x1 - x0 < 1e-3f || z1 - z0 < 1e-3f) return;
    Dab(b, paint);
    b.Surface(std::max(2, (int)((x1 - x0) / cell)), std::max(2, (int)((z1 - z0) / cell)), [&](float u, float v) { return V3(Mix(x0, x1, u), y, Mix(z0, z1, v)); }, [&](float u, float v) { return P2{ Mix(x0, x1, u), Mix(z0, z1, v) }; }, [&](const V3&) { return V3(0, -1, 0); });
}
// `step`: a second, deeper tray within the first.
inline void SalonShell(Builder& b, const Hall& h, int within = pCeiling, bool stage = true, const Tray* step = nullptr)
{
    const float C = h.cornice, G = h.floor - 0.03f; const Tray t = TrayOf(h);
    for (int side = -1; side <= 1; side += 2) Flat(b, pWall, SideWall(h, side), h.zF, h.zB, G, C + 0.005f, 0, 0.115f);
    Flat(b, pWall, RearWall(h), -h.hw, h.hw, G, C + 0.005f, 0, 0.115f);
    LevelPane(b, pCeiling, -h.hw, h.hw, h.zF, t.z0, C); LevelPane(b, pCeiling, -h.hw, h.hw, t.z1, h.zB, C); LevelPane(b, pCeiling, -h.hw, -t.x, t.z0, t.z1, C); LevelPane(b, pCeiling, t.x, h.hw, t.z0, t.z1, C);
    if (step)
    {
        const Tray& s = *step; const float y = C + t.deep;
        LevelPane(b, within, -t.x, t.x, t.z0, s.z0, y); LevelPane(b, within, -t.x, t.x, s.z1, t.z1, y); LevelPane(b, within, -t.x, -s.x, s.z0, s.z1, y); LevelPane(b, within, s.x, t.x, s.z0, s.z1, y);
        LevelPane(b, within, -s.x, s.x, s.z0, s.z1, y + s.deep);
    }
    else LevelPane(b, within, -t.x, t.x, t.z0, t.z1, C + t.deep);
    for (int k = 0; k < (step ? 8 : 4); k++)
    {
        const Tray& s = k < 4 ? t : *step; const std::vector<V3> c = TrayPath(s, k < 4 ? C : C + t.deep);
        const V3 a = c[(size_t)(k % 4)], e = c[(size_t)((k + 1) % 4)], mid(0, 0, 0.5f * (s.z0 + s.z1));
        Dab(b, pCeiling);
        b.Surface(std::max(2, (int)(Len(e - a) / 0.13f)), 3, [&](float u, float v) { return Mix(a, e, u) + V3(0, s.deep * v, 0); }, [&](float u, float v) { return P2{ u * Len(e - a), v * s.deep }; }, [&](const V3& p) { return V3(mid.x - p.x, 0, mid.z - p.z); });
    }
    if (stage) NeonScreen(b, h);
}
// A small lamp let into a level ceiling.
inline void Downlight(Builder& b, const V3& p, int lit, int rim = pTrim, float r = 0.050f)
{
    Dab(b, rim); b.Lathe(p, { { r + 0.012f, 0.0f }, { r + 0.010f, -0.007f }, { r - 0.004f, -0.009f }, { r - 0.008f, 0.004f } }, 28);
    Dab(b, lit); b.Lathe(p, { { r - 0.007f, -0.003f }, { 0.001f, -0.004f } }, 24);
}
// A lamp's cord or chain to the ceiling.
inline void HungFrom(Builder& b, int paint, const V3& p, float ceiling, float r = 0.006f) { Dab(b, paint); Spike(b, p, V3(p.x, ceiling, p.z), r, r, 8); b.Lathe(V3(p.x, ceiling, p.z), { { 0.075f, 0.0f }, { 0.072f, -0.014f }, { 0.030f, -0.030f }, { r, -0.045f } }, 28); }

// ------------------------------------------------------------------- the seats' trimmings
struct SeatKit
{
    Builder& b; int row, col; const std::function<V3(const V3&)>&place, &back;
    float w = 0.5f * (kSeatPitch - 0.23f);
    // The shell's own back, as BuildSeat has it: (x, y) on it, d off it.
    V3 Shell(float x, float y, float d) const { const float a = x / (w + 0.03f), c = (y - 0.33f) / 0.36f; return back(V3(x, y, 0.1770f + d + 0.022f * std::sqrt(Sat((1 - a * a) * (1 - c * c))))); }
    Laid OnShell(float y0, float scale) const { return [this, y0, scale](float x, float y, float d) { return Shell(-x * scale, y0 + y * scale, d); }; }      // (seen from behind, x runs the other way)
    V3 Behind() const { return back(V3(0, 0, 1)) - back(V3(0, 0, 0)); }
    // The outline of the shell's back.
    std::vector<V3> Outline(float in, float d, float y0 = 0.02f, float y1 = 0.688f) const
    {
        std::vector<V3> p; const float X = w + 0.028f - in, r = 0.055f;
        auto corner = [&](float cx, float cy, float from) { for (int k = 0; k <= 5; k++) { const float t = from + 0.5f * kPi * (float)k / 5; p.push_back(Shell(cx + r * std::cos(t), cy + r * std::sin(t), d)); } };
        corner(X - r, y0 + in + r, -0.5f * kPi); corner(X - r, y1 - in - r, 0.0f); corner(-X + r, y1 - in - r, 0.5f * kPi); corner(-X + r, y0 + in + r, kPi);
        std::vector<V3> q; for (size_t k = 0; k < p.size(); k++) { const V3 a = p[k], e = p[(k + 1) % p.size()]; const int n = std::max(1, (int)(Len(e - a) / 0.06f)); for (int s = 0; s < n; s++) q.push_back(Mix(a, e, (float)s / n)); }
        return q;
    }
    template <typename F> void Arms(F f) const { for (int side = -1; side <= 1; side += 2) if (side < 0 || col == kSeatsPerRow - 1) f((float)side * 0.5f * kSeatPitch); }
    // Round an arm's pad, y over the floor.
    std::vector<V3> ArmLoop(float ax, float y, float X = 0.114f, float Z = 0.421f) const
    {
        std::vector<V3> p; const float rr = 0.035f;
        for (int k = 0; k < 4; k++)
        {
            for (int q = 0; q <= 5; q++) { const float a = 0.5f * kPi * ((float)k + (float)q / 5), cx = (k == 0 || k == 3 ? 1.0f : -1.0f) * (X - rr), cz = (k < 2 ? 1.0f : -1.0f) * (Z - rr); p.push_back(place(V3(ax + cx + rr * std::cos(a), y, -0.040f + cz + rr * std::sin(a)))); }
            if (k % 2) for (int q = 1; q < 6; q++) p.push_back(place(V3(ax + (k == 1 ? -X : X), y, -0.040f + (k == 1 ? 1.0f : -1.0f) * Mix(Z - rr, -(Z - rr), (float)q / 6))));
        }
        return p;
    }
    // Lines of piping: round the back, round every pad, down the arms' ends.
    void Piping(int paint, float r = 0.0065f) const
    {
        Rod(b, paint, Outline(0.026f, 0.003f), r, 7, true);
        Arms([&](float ax)
        {
            Rod(b, paint, ArmLoop(ax, 0.531f), r, 7, true);
            for (float z : { 0.3835f, -0.4535f }) for (float e : { -0.080f, 0.080f }) { std::vector<V3> p; for (int k = 0; k <= 6; k++) p.push_back(place(V3(ax + e, Mix(0.085f, 0.520f, (float)k / 6), z - (z > 0 ? 0.0055f : -0.0055f)))); Rod(b, paint, p, r * 0.9f, 7); }
        });
    }
    // Nails with round heads, close together along the same edges.
    void Nails(int paint, float gap = 0.036f, float r = 0.0072f) const
    {
        auto along = [&](const std::vector<V3>& p, bool closed, const std::function<V3(const V3&)>& n) { float run = 0, next = 0; const size_t m = p.size(); for (size_t k = 0; k < (closed ? m : m - 1); k++) { const V3 a = p[k], e = p[(k + 1) % m]; const float l = Len(e - a); while (next <= run + l && l > 1e-6f) { Stud(b, Mix(a, e, (next - run) / l), n(a), r); next += gap; } run += l; } };
        const V3 out = Norm(Behind());
        Dab(b, paint); along(Outline(0.030f, -0.001f), true, [&](const V3&) { return out; });
        Arms([&](float ax)
        {
            const V3 o = place(V3(0, 0, 0)), n = Norm(place(V3(0, 0, 1)) - o), s = Norm(place(V3(1, 0, 0)) - o);
            for (float z : { 0.381f, -0.451f }) for (float e : { -0.088f, 0.088f }) along({ place(V3(ax + e, 0.085f, z)), place(V3(ax + e, 0.515f, z)) }, false, [&](const V3&) { return n * (z > 0 ? 1.0f : -1.0f); });
            if (std::fabs(ax) > 0 && ((ax < 0 && col == 0) || ax > 0)) { const float x = ax + (ax < 0 ? -0.108f : 0.108f); along({ place(V3(x, 0.505f, -0.41f)), place(V3(x, 0.505f, 0.34f)) }, false, [&](const V3&) { return s * (ax < 0 ? -1.0f : 1.0f); }); }
        });
    }
    // Rims of a paint round the cups.
    void Cups(int paint) const { Arms([&](float ax) { std::vector<V3> p; for (int k = 0; k < 28; k++) { const float t = 2 * kPi * (float)k / 28; p.push_back(place(V3(ax + 0.052f * std::cos(t), 0.6375f, -0.325f + 0.052f * std::sin(t)))); } Rod(b, paint, p, 0.0072f, 8, true); }); }
};
inline void SeatWork(const SeatKit& k, int theme);

// ------------------------------------------------------------------- bodies
// What a body of flat colour looks like from a distance function: stamped in a paint.
inline void Set(Builder& b, int paint, const Blob& s, const Placed& at) { Dab(b, paint); Stamp(b, s, at); }
// A torso and limbs to hang clothes on, 1.80 tall, facing +z.
struct Pose { V3 elbowL{ 0.30f, 1.16f, 0.0f }, handL{ 0.24f, 0.92f, 0.10f }, elbowR{ -0.30f, 1.16f, 0.0f }, handR{ -0.24f, 0.92f, 0.10f }; V3 kneeL{ 0.11f, 0.50f, 0.03f }, footL{ 0.13f, 0.07f, 0.0f }, kneeR{ -0.11f, 0.50f, 0.03f }, footR{ -0.13f, 0.07f, 0.0f }; };
inline float Frock(const V3& p, const Pose& a, float bulk = 1.0f, bool legs = true)
{
    float d = Join(Egg(p, V3(0, 1.28f, 0), V3(0.200f * bulk, 0.200f, 0.128f * bulk)), Egg(p, V3(0, 1.02f, 0), V3(0.160f * bulk, 0.170f, 0.118f * bulk)), 0.09f);
    d = Join(d, Limb(p, V3(-0.19f * bulk, 1.42f, 0), V3(0.19f * bulk, 1.42f, 0), 0.068f * bulk, 0.068f * bulk), 0.05f);
    for (int e = 0; e < 2; e++)
    {
        const V3 s((e ? 0.21f : -0.21f) * bulk, 1.41f, 0), el = e ? a.elbowL : a.elbowR, ha = e ? a.handL : a.handR;
        d = Join(d, Min(Limb(p, s, el, 0.066f * bulk, 0.052f * bulk), Limb(p, el, ha, 0.052f * bulk, 0.040f)), 0.02f);
        if (!legs) continue;
        const V3 hip(e ? 0.10f : -0.10f, 0.92f, 0), kn = e ? a.kneeL : a.kneeR, fo = e ? a.footL : a.footR;
        d = Join(d, Min(Limb(p, hip, kn, 0.092f * bulk, 0.066f * bulk), Limb(p, kn, fo, 0.064f * bulk, 0.045f)), 0.02f);
        d = Join(d, Limb(p, fo + V3(0, -0.02f, -0.03f), fo + V3(0, -0.028f, 0.15f), 0.045f, 0.036f), 0.02f);
    }
    return d;
}
// A hand closed round something at `at`, its knuckles along `along`.
inline float Fist(const V3& p, const V3& at, const V3& along, const V3& out, float k = 1.0f)
{
    float d = Egg(p, at, V3(0.042f, 0.042f, 0.042f) * k);
    for (int q = 0; q < 4; q++) { const V3 o = at + along * ((-0.030f + 0.020f * (float)q) * k); d = Join(d, Limb(p, o + out * (0.034f * k), o + out * (0.006f * k) + Cross(along, out) * (0.040f * k), 0.0125f * k, 0.0115f * k), 0.006f * k); }
    return d;
}
// A head with a face, chin at y = 0 and crown at 0.235; `hair` is added by its user.
inline float Visage(const V3& q)
{
    const V3 m(std::fabs(q.x), q.y, q.z);
    float d = Join(Egg(m, V3(0, 0.140f, -0.006f), V3(0.074f, 0.092f, 0.092f)), Egg(m, V3(0, 0.060f, 0.026f), V3(0.050f, 0.060f, 0.056f)), 0.050f);
    d = Carve(d, Egg(m, V3(0.030f, 0.120f, 0.098f), V3(0.022f, 0.015f, 0.020f)), 0.014f);
    d = Join(d, Egg(m, V3(0.030f, 0.118f, 0.071f), V3(0.0135f, 0.0085f, 0.0115f)), 0.003f);                 // the eyes
    d = Join(d, Limb(m, V3(0.012f, 0.140f, 0.088f), V3(0.052f, 0.139f, 0.066f), 0.0075f, 0.0060f), 0.010f);     // the brows
    d = Join(d, Limb(m, V3(0, 0.134f, 0.086f), V3(0, 0.088f, 0.103f), 0.0070f, 0.0100f), 0.010f);
    d = Join(d, Egg(m, V3(0.009f, 0.083f, 0.094f), V3(0.0070f, 0.0060f, 0.0080f)), 0.004f);
    d = Join(d, Egg(m, V3(0.007f, 0.0600f, 0.0835f), V3(0.0135f, 0.0045f, 0.0075f)), 0.003f); d = Join(d, Egg(m, V3(0, 0.0505f, 0.0815f), V3(0.0145f, 0.0055f, 0.0080f)), 0.003f);
    return Join(d, Egg(m, V3(0, 0.012f, 0.062f), V3(0.020f, 0.015f, 0.016f)), 0.018f);
}
} // namespace lux
