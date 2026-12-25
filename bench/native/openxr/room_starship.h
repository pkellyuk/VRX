#pragma once

// The starship (XHALLS.md): a salon (room_salon.h) in a ship's lounge. A great oval of lit
// segments overhead, walls that curve in at head and foot between ribs with a line of amber down
// each, screens of controls on the left, slanting windows on the right with a planet below them.
// The ship, its emblem (a ringed world) and its name are our own.

namespace lux
{
enum StarshipPaint { vHull = pFirst, vHullB, vRib, vScreen, vAmber, vOrange, vLilac, vPale, vSpace, vHead, vGold, vBlue, vGlass, vDim };
inline Look StarshipLook()
{
    std::vector<Paint> p((size_t)vDim + 1);
    p[pBlack] = Matt(V3(.006f, .006f, .007f), 0.4f); p[pCarpet] = Made(Fabric, V3(1, 1, 1), 0.10f, 0.40f, 0, 1.2f); p[pSeat] = Made(Hide, V3(.0135f, .0105f, .0125f), 0.80f, 0, 3, 0.36f); p[pNosing] = LightOf(V3(2.7f, .92f, .020f)); p[pStep] = p[pNosing];
    p[pCase] = MetalOf(V3(.040f, .038f, .047f), 0.62f); p[pWall] = Matt(V3(.024f, .023f, .031f), 0.56f); p[pCeiling] = Matt(V3(.022f, .021f, .029f), 0.60f); p[pMetal] = MetalOf(V3(.30f, .28f, .30f), 0.70f); p[pDark] = MetalOf(V3(.070f, .064f, .070f), 0.58f);
    p[pWaxen] = Made(Waxen, V3(.66f, .50f, .31f)); p[pFlame] = LightOf(V3(8, 3.5f, .85f), Flaming); p[pLampA] = LightOf(V3(3.4f, 1.3f, .16f)); p[pLampB] = LightOf(V3(2.4f, 2.1f, 2.6f)); p[pLine] = LightOf(V3(3.0f, 1.02f, .022f)); p[pLine2] = LightOf(V3(1.7f, .95f, 3.4f));
    p[pCloth] = Made(Fabric, V3(.030f, .012f, .014f), 0.3f, 0.7f); p[pCloth2] = p[pCloth]; p[pStone] = p[pWall]; p[pWood] = p[pWall]; p[pTrim] = MetalOf(V3(.20f, .19f, .21f), 0.68f); p[pEmblem] = LightOf(V3(1.7f, .66f, .085f));
    p[vHull] = MetalOf(V3(.098f, .092f, .118f), 0.60f); p[vHullB] = MetalOf(V3(.056f, .053f, .069f), 0.56f); p[vRib] = MetalOf(V3(.052f, .046f, .052f), 0.62f); p[vScreen] = Matt(V3(.0045f, .0045f, .0060f), 0.90f);
    p[vAmber] = LightOf(V3(1.95f, .70f, .018f)); p[vOrange] = LightOf(V3(1.75f, .36f, .030f)); p[vLilac] = LightOf(V3(.56f, .31f, 1.65f)); p[vPale] = LightOf(V3(2.0f, 1.75f, 1.55f)); p[vSpace] = LightOf(V3(1, 1, 1), Orbital);
    p[vHead] = Made(Hide, V3(.050f, .0066f, .0075f), 0.70f, 0, 3, 0.36f); p[vGold] = MetalOf(V3(.78f, .50f, .17f), 0.70f); p[vBlue] = LightOf(V3(.22f, 1.15f, 4.8f)); p[vGlass] = Matt(V3(.010f, .012f, .018f), 0.95f); p[vDim] = LightOf(V3(.52f, .215f, .035f));
    Look l = Basic(p);
    l.wall = V3(.024f, .015f, .030f); l.up = V3(.030f, .018f, .036f); l.down = V3(.018f, .009f, .008f); l.cove = V3(); l.left = V3(.070f, .034f, .032f); l.right = V3(.035f, .070f, .165f); l.ring = V3(.40f, .20f, .20f);
    l.air = V3(.030f, .022f, .032f); l.thick = 0.005f; l.toe = 0.010f; l.gain = 1.55f; l.line = V3(1.0f, .46f, .055f); l.edge = V3(.30f, .115f, .012f);
    return l;
}

// ------------------------------------------------------------------- its shape
inline float ShipPost(const Hall& h, int k) { return Min(Max(h.zF + (float)k * h.bay, h.zF + 0.16f), h.zB - 0.16f); }
// How far the wall stands in at a height: least at the middle, most at the head.
inline float HullDepth(const Hall& h, float y) { const float q = Sat((y - h.floor) / (h.cornice - h.floor)) * 2 - 1, a = std::fabs(q); return 0.15f + (q > 0 ? 0.42f : 0.20f) * std::pow(a, 2.3f); }
inline V3 OnHull(const Hall& h, int side, float z, float y, float d) { return V3((float)side * (h.hw - HullDepth(h, y) - d), y, z); }
inline float SillOf(const Hall& h, int k) { return Max(h.FloorAt(h.hw, ShipPost(h, k) + 0.1f), h.FloorAt(h.hw, ShipPost(h, k + 1) - 0.1f)); }
struct RingShape { V3 c; float a, b, y; };                // the ring overhead: its middle, half axes (x, z) and the height of its underside
inline RingShape ShipOval(const Hall& h)
{
    RingShape o; o.a = Min(h.hw - 1.12f, 2.55f); o.b = Min(0.62f * o.a + 0.35f, 0.5f * (h.zB - h.zF) - 0.7f); o.c = V3(0, h.cornice, h.zF + 0.42f + o.b); o.y = h.cornice - 0.15f; return o;
}
inline V3 OnOval(const RingShape& o, float a, float r, float y) { return V3(o.a * r * std::cos(a), y, o.c.z + o.b * r * std::sin(a)); }
inline void StarshipLayout(Hall& h)
{
    SalonLayout(h, 0.12f);
    // (No lamps: every light here is a surface, and would only get a glare of its own on top.)
}
inline std::vector<Run> ShipRuns(const Hall& h)
{
    std::vector<Run> r; const float C = h.cornice;
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k <= h.bays; k++)
    {
        const float z = ShipPost(h, k), y0 = h.FloorAt((float)side * h.hw, z) + 0.50f, y1 = C - 0.10f; std::vector<V3> p; for (int q = 0; q <= 14; q++) p.push_back(OnHull(h, side, z, Mix(y0, y1, (float)q / 14), 0.090f));
        r.push_back(LineOf(pLine, p, false, V3((float)-side, 0, 0), 0.0145f, 0.10f, 0.10f));
    }
    const float y = h.floor + NeonStage(h); r.push_back(LineOf(pLine, { V3(-h.hw + 0.75f, y - 0.035f, h.zF + 0.62f), V3(h.hw - 0.75f, y - 0.035f, h.zF + 0.62f) }, false, V3(0, 0, 1), 0.012f, 0.03f, 0.16f));
    return r;
}

// ------------------------------------------------------------------- lettering and controls
// Capitals of plain strokes, 0.6 wide and 1 high; `true` for a stroke that curves.
inline const std::vector<std::vector<P2>>& ShipLetter(char c)
{
    static const std::map<char, std::vector<std::vector<P2>>> f = []()
    {
        std::map<char, std::vector<std::vector<P2>>> m; const float R = 0.6f;
        const std::vector<P2> O{ { 0, .22f }, { .06f, .07f }, { .2f, 0 }, { .4f, 0 }, { .54f, .07f }, { R, .22f }, { R, .78f }, { .54f, .93f }, { .4f, 1 }, { .2f, 1 }, { .06f, .93f }, { 0, .78f }, { 0, .22f } };
        const std::vector<P2> P{ { 0, 1 }, { .38f, 1 }, { .54f, .94f }, { R, .77f }, { .54f, .60f }, { .38f, .53f }, { 0, .53f } };
        m['A'] = { { { 0, 0 }, { .3f, 1 } }, { { .3f, 1 }, { .6f, 0 } }, { { .11f, .33f }, { .49f, .33f } } }; m['B'] = { { { 0, 0 }, { 0, 1 } }, P, { { 0, .53f }, { .40f, .53f }, { .56f, .45f }, { R, .27f }, { .55f, .07f }, { .38f, 0 }, { 0, 0 } } };
        m['C'] = { { { R, .80f }, { .53f, .94f }, { .4f, 1 }, { .2f, 1 }, { .06f, .93f }, { 0, .78f }, { 0, .22f }, { .06f, .07f }, { .2f, 0 }, { .4f, 0 }, { .53f, .06f }, { R, .20f } } }; m['D'] = { { { 0, 0 }, { 0, 1 } }, { { 0, 1 }, { .32f, 1 }, { .52f, .92f }, { R, .72f }, { R, .28f }, { .52f, .08f }, { .32f, 0 }, { 0, 0 } } };
        m['E'] = { { { 0, 0 }, { 0, 1 } }, { { 0, 1 }, { .55f, 1 } }, { { 0, .52f }, { .46f, .52f } }, { { 0, 0 }, { .55f, 0 } } }; m['G'] = { m['C'][0], { { R, .20f }, { R, .46f } }, { { R, .46f }, { .34f, .46f } } }; m['H'] = { { { 0, 0 }, { 0, 1 } }, { { R, 0 }, { R, 1 } }, { { 0, .52f }, { R, .52f } } };
        m['I'] = { { { .3f, 0 }, { .3f, 1 } } }; m['L'] = { { { 0, 1 }, { 0, 0 } }, { { 0, 0 }, { .52f, 0 } } }; m['M'] = { { { 0, 0 }, { 0, 1 } }, { { 0, 1 }, { .3f, .40f } }, { { .3f, .40f }, { R, 1 } }, { { R, 1 }, { R, 0 } } }; m['N'] = { { { 0, 0 }, { 0, 1 } }, { { 0, 1 }, { R, 0 } }, { { R, 0 }, { R, 1 } } };
        m['O'] = { O }; m['P'] = { { { 0, 0 }, { 0, 1 } }, P }; m['R'] = { { { 0, 0 }, { 0, 1 } }, P, { { .30f, .53f }, { R, 0 } } }; m['S'] = { { { .57f, .82f }, { .50f, .95f }, { .36f, 1 }, { .20f, 1 }, { .06f, .93f }, { .02f, .77f }, { .08f, .62f }, { .30f, .52f }, { .52f, .42f }, { R, .24f }, { .53f, .07f }, { .38f, 0 }, { .20f, 0 }, { .06f, .06f }, { 0, .20f } } };
        m['T'] = { { { 0, 1 }, { R, 1 } }, { { .3f, 1 }, { .3f, 0 } } }; m['U'] = { { { 0, 1 }, { 0, .22f }, { .06f, .07f }, { .2f, 0 }, { .4f, 0 }, { .54f, .07f }, { R, .22f }, { R, 1 } } }; m['V'] = { { { 0, 1 }, { .3f, 0 } }, { { .3f, 0 }, { R, 1 } } }; m['X'] = { { { 0, 0 }, { R, 1 } }, { { 0, 1 }, { R, 0 } } }; m['Y'] = { { { 0, 1 }, { .3f, .48f } }, { { R, 1 }, { .3f, .48f } }, { { .3f, .48f }, { .3f, 0 } } };
        m['0'] = { O }; m['1'] = { { { .10f, .80f }, { .32f, 1 } }, { { .32f, 1 }, { .32f, 0 } } }; m['2'] = { { { .02f, .78f }, { .10f, .94f }, { .28f, 1 }, { .48f, .96f }, { .57f, .78f }, { .50f, .56f }, { .24f, .26f }, { 0, 0 } }, { { 0, 0 }, { R, 0 } } }; m['4'] = { { { .42f, 0 }, { .42f, 1 } }, { { .42f, 1 }, { 0, .30f } }, { { 0, .30f }, { R, .30f } } }; m['7'] = { { { 0, 1 }, { R, 1 } }, { { R, 1 }, { .22f, 0 } } };
        m['-'] = { { { .10f, .48f }, { .50f, .48f } } }; m[' '] = {};
        return m;
    }();
    const auto it = f.find(c); return it == f.end() ? f.at(' ') : it->second;
}
inline float WordWidth(const char* s, float size) { return size * (0.84f * (float)std::strlen(s) - 0.24f); }
inline void ShipWord(Builder& b, int paint, const Laid& at, const V3& face, const char* s, float x, float y, float size, float weight = 0.075f, int anchor = 0)
{
    if (anchor) x -= WordWidth(s, size) * 0.5f;
    for (; *s; s++, x += 0.84f * size) for (const std::vector<P2>& q : ShipLetter(*s)) { std::vector<P2> p; for (const P2& e : q) p.push_back({ x + size * e.a, y + size * e.b }); Drawn(b, paint, at, face, p, [=](float) { return weight * size; }, 0.0015f, q.size() == 2 ? 0.25f * size : 0.09f * size); }
}
inline std::vector<P2> RoundedPlate(float x0, float x1, float y0, float y1, const std::array<float, 4>& r)   // corners: right top, left top, left bottom, right bottom
{
    std::vector<P2> p; const float cx[4] = { x1, x0, x0, x1 }, cy[4] = { y1, y1, y0, y0 }, sx[4] = { -1, 1, 1, -1 }, sy[4] = { -1, -1, 1, 1 };
    for (int k = 0; k < 4; k++) { const float R = Max(r[(size_t)k], 0.0015f); for (int q = 0; q <= 6; q++) { const float a = 0.5f * kPi * ((float)k + (float)q / 6); p.push_back({ cx[k] + sx[k] * R + R * std::cos(a), cy[k] + sy[k] * R + R * std::sin(a) }); } }
    return p;
}
inline void PadKey(Builder& b, int paint, const Laid& at, const V3& face, float x0, float x1, float y0, float y1, const std::array<float, 4>& r = { 0, 0, 0, 0 }) { if (x1 - x0 < 0.004f || y1 - y0 < 0.004f) return; Badge(b, paint, at, face, RoundedPlate(x0, x1, y0, y1, r), { 0.5f * (x0 + x1), 0.5f * (y0 + y1) }, 0.0035f, 1, 0.04f); }
// A band that turns a corner at (x, y): `w` wide where it runs down, `t` where it runs across.
inline void Elbow(Builder& b, int paint, const Laid& at, const V3& face, float x, float y, float across, float down, float w, float t, int sx = 1, int sy = -1)
{
    const float R = 1.25f * Max(w, t) * 0.62f + 0.01f, r = 0.45f * w; std::vector<P2> p; const auto put = [&](float u, float v) { p.push_back({ x + (float)sx * u, y - (float)sy * -v }); };
    for (int k = 0; k <= 8; k++) { const float a = 0.5f * kPi * (float)k / 8; put(R - R * std::cos(a), -(R - R * std::sin(a)) * (float)(sy < 0 ? 1 : -1)); }
    const float s = sy < 0 ? -1.0f : 1.0f; for (float u = Mix(R, across, 0.25f); u < across * 0.99f; u += 0.25f * (across - R) + 1e-4f) put(u, 0); put(across, 0); put(across, s * t);
    for (float q : { 0.75f, 0.5f, 0.25f }) put(Mix(w + r, across, q), s * t); for (int k = 0; k <= 6; k++) { const float a = 0.5f * kPi * (float)k / 6; put(w + r - r * std::sin(a), s * (t + r - r * std::cos(a))); }
    for (float q : { 0.35f, 0.7f }) put(w, s * Mix(t + r, down, q)); put(w, s * down); put(0, s * down); put(0, s * Mix(down, R, 0.5f));
    Badge(b, paint, at, face, p, { x + (float)sx * 0.72f * w, y + s * 0.72f * t }, 0.0035f, 1, 0.04f);
}
// The ship's emblem: a ringed world with a star over it. 1 from the middle to the ring's ends.
inline void ShipEmblem(Builder& b, int paint, const Laid& at, const V3& face, float x, float y, float k, float line = 0.050f, float thick = 0.003f)
{
    std::vector<P2> world, front, back; const float tilt = 0.42f, c = std::cos(tilt), s = std::sin(tilt);
    for (int q = 0; q <= 40; q++) { const float a = 2 * kPi * (float)q / 40; world.push_back({ x + 0.56f * k * std::cos(a), y + 0.56f * k * std::sin(a) }); }
    for (int q = 0; q <= 30; q++) { const float a = -1.13f * kPi + 1.26f * kPi * (float)q / 30, u = 1.0f * std::cos(a), v = 0.27f * std::sin(a); front.push_back({ x + k * (u * c - v * s), y + k * (u * s + v * c) }); }
    Drawn(b, paint, at, face, world, [=](float) { return line * k; }, thick); Drawn(b, paint, at, face, front, [=](float u) { return line * k * (0.35f + 1.35f * std::sin(kPi * Mix(0.06f, 0.94f, u))); }, thick * 1.5f);
    std::vector<P2> star; for (const P2& e : Polygon(4, 0.30f * k, 0.075f * k)) star.push_back({ x - 0.36f * k + e.a, y + 0.86f * k + e.b }); Badge(b, paint, at, face, star, { x - 0.36f * k, y + 0.86f * k }, thick, 1, 0.7f);
}
// One screen of controls, w by t round (0, 0).
inline void ShipScreen(Builder& b, const Laid& at, const V3& n, float w, float t, int kind)
{
    const float X = 0.5f * w, Y = 0.5f * t, u = Min(w, t / 1.45f), g = 0.012f * u + 0.003f, a = 0.17f * u, hd = 0.095f * u, R = 0.09f * u;
    {
        // (In rows, as the wall under it bends.)
        Dab(b, vScreen); b.Surface(8, 40, [&](float p, float q) { const float y = Y * (2 * q - 1), e = Max(std::fabs(y) - (Y - R), 0.0f), x = X - R + std::sqrt(Max(R * R - e * e, 0.0f)); return at(x * (2 * p - 1), y, 0.012f); }, [&](float p, float q) { return P2{ p * w, q * t }; }, [&](const V3&) { return n; });
        std::vector<P2> rim = RoundedPlate(-X, X, -Y, Y, { R, R, R, R }); rim.push_back(rim[0]); Drawn(b, vRib, at, n, rim, [](float) { return 0.016f; }, 0.026f, 0.05f); }
    const Laid on = [&](float x, float y, float d) { return at(x, y, 0.0125f + d); };
    const float x0 = -X + 0.045f * u + 0.012f, x1 = X - 0.045f * u - 0.012f, y0 = -Y + 0.045f * u + 0.012f, y1 = Y - 0.045f * u - 0.012f, xc = x0 + a;
    const auto column = [&](float from, float to, std::initializer_list<int> hues, uint32_t id) { float sum = 0; int k = 0; for (int h : hues) { (void)h; sum += 0.6f + 0.9f * Hash01(id, k++); } float y = from; k = 0; for (int h : hues) { const float l = (from - to) * (0.6f + 0.9f * Hash01(id, k++)) / sum; PadKey(b, h, on, n, x0, xc, y - l + 0.5f * g, y - 0.5f * g); y -= l; } };
    if (kind == 0)
    {
        // The ship: her emblem in a sight, her name.
        PadKey(b, vLilac, on, n, x0, Mix(x0, x1, 0.74f), y1 - hd, y1, { 0, 0.8f * hd, 0, 0 }); PadKey(b, vLilac, on, n, Mix(x0, x1, 0.74f) + g, x1, y1 - hd, y1, { 0.8f * hd, 0, 0, 0 });
        const float yy = y1 - hd - g; Elbow(b, vAmber, on, n, x0, yy, 0.42f * u, 0.27f * u, a, 0.075f * u); PadKey(b, vAmber, on, n, x1 - 0.17f * u, x1, yy - 0.16f * u, yy, { 0.02f * u, 0, 0.07f * u, 0 });
        column(yy - 0.27f * u, y0 + 0.34f * u, { vLilac, vAmber, vLilac }, 8101); PadKey(b, vAmber, on, n, xc + 0.05f * u, x1, y0 + 0.095f * u, y0 + 0.215f * u, { 0.06f * u, 0.06f * u, 0.06f * u, 0.06f * u }); PadKey(b, vLilac, on, n, x0, xc, y0 + 0.095f * u, y0 + 0.34f * u - g, { 0.07f * u, 0, 0, 0 }); PadKey(b, vLilac, on, n, x0, Mix(x0, x1, 0.62f), y0, y0 + 0.055f * u, { 0, 0, 0.05f * u, 0 }); PadKey(b, vOrange, on, n, Mix(x0, x1, 0.62f) + g, x1, y0, y0 + 0.055f * u, { 0, 0, 0, 0.05f * u });
        const float m = 0.5f * (xc + x1) + 0.01f * u, top = yy - 0.10f * u, foot = y0 + 0.44f * u, r = Min(0.5f * (top - foot) - 0.05f * u, 0.5f * (x1 - xc) - 0.05f * u), y = 0.5f * (top + foot) + 0.02f * u;
        std::vector<P2> ring; for (int q = 0; q <= 60; q++) { const float e = 2 * kPi * (float)q / 60; ring.push_back({ m + r * std::cos(e), y + r * std::sin(e) }); } Drawn(b, vDim, on, n, ring, [=](float) { return 0.0050f * u; }, 0.001f, 0.03f * u);
        std::vector<P2> box = RoundedPlate(m - r * 1.02f, m + r * 1.02f, y - r * 1.02f, y + r * 1.02f, { 0.1f * r, 0.1f * r, 0.1f * r, 0.1f * r }); box.push_back(box[0]); Drawn(b, vDim, on, n, box, [=](float) { return 0.0045f * u; }, 0.001f, 0.03f * u);
        for (int q = 0; q < 4; q++) { const float e = 0.5f * kPi * (float)q; Drawn(b, vAmber, on, n, { { m + 0.86f * r * std::cos(e), y + 0.86f * r * std::sin(e) }, { m + 1.14f * r * std::cos(e), y + 1.14f * r * std::sin(e) } }, [=](float) { return 0.0065f * u; }, 0.0015f); }
        ShipEmblem(b, vAmber, on, n, m, y - 0.06f * r, 0.66f * r, 0.060f);
        const float s0 = 0.052f * u, s1 = 0.074f * u; ShipWord(b, vPale, on, n, "MERIDIAN STAR", m, y0 + 0.355f * u, s0 * 0.92f, 0.085f, 1); ShipWord(b, vPale, on, n, "VRX-2147", m, y0 + 0.250f * u, s1, 0.085f, 1);
    }
    else if (kind == 1)
    {
        // What is on: a title and four choices.
        PadKey(b, vLilac, on, n, x0, x1, y1 - hd, y1, { 0.8f * hd, 0.8f * hd, 0, 0 }); const float yy = y1 - hd - g; Elbow(b, vAmber, on, n, x0, yy, 0.25f * u, 0.26f * u, a, 0.05f * u); column(yy - 0.26f * u, y0 + 0.16f * u, { vLilac, vLilac, vAmber, vLilac }, 8103);
        const float m = 0.5f * (xc + x1) + 0.02f * u, s = Min(0.092f * u, (x1 - xc) / 7.4f); ShipWord(b, vAmber, on, n, "STARSHIP", m, yy - 0.10f * u - s, s, 0.095f, 1); ShipWord(b, vAmber, on, n, "CINEMA", m, yy - 0.10f * u - 2.45f * s, s, 0.095f, 1);
        const char* w4[4] = { "MOVIES", "SERIES", "LIBRARY", "SETTINGS" }; const float from = yy - 0.10f * u - 3.1f * s, to = y0 + 0.19f * u, each = (from - to) / 4.35f, bx = xc + 0.055f * u; Elbow(b, vAmber, on, n, bx, from, 0.17f * u, 0.35f * each + 0.02f * u, 0.11f * u, 0.035f * u); PadKey(b, vLilac, on, n, bx + 0.17f * u + g, x1, from - 0.035f * u, from);
        for (int k = 0; k < 4; k++) { const float y = from - 0.35f * each - each * ((float)k + 0.5f); PadKey(b, k == 1 ? vOrange : vAmber, on, n, bx, bx + 0.11f * u, y - 0.5f * each + 0.5f * g + (k ? 0 : 0), y + 0.5f * each - 0.5f * g - (k ? 0 : 0.03f * u)); ShipWord(b, vPale, on, n, w4[k], bx + 0.15f * u, y - 0.030f * u, 0.056f * u, 0.085f); }
        PadKey(b, vAmber, on, n, x0, x0 + 0.34f * u, y0, y0 + 0.12f * u, { 0, 0, 0.09f * u, 0 }); PadKey(b, vLilac, on, n, x0 + 0.34f * u + g, x1, y0, y0 + 0.095f * u, { 0.045f * u, 0, 0, 0.045f * u }); PadKey(b, vOrange, on, n, x0 + 0.34f * u + g, x1 - 0.12f * u, y0 + 0.095f * u + g, y0 + 0.12f * u);
    }
    else if (kind == 2)
    {
        // A chart: worlds on their ways round a sun.
        Elbow(b, vLilac, on, n, x0, y1, x1 - x0, 0.30f * u, a, 0.075f * u); column(y1 - 0.30f * u, y0 + 0.27f * u, { vAmber, vOrange, vAmber }, 8105); Elbow(b, vLilac, on, n, x0, y0, x1 - x0, 0.27f * u - 0.5f * g, a, 0.055f * u, 1, 1);
        const float m = 0.5f * (xc + x1) + 0.02f * u, y = 0.5f * (y0 + y1) + 0.01f * u, r = Min(0.5f * (x1 - xc) - 0.04f * u, 0.5f * (y1 - y0) - 0.15f * u); Badge(b, vAmber, on, n, [&]() { std::vector<P2> q = Polygon(24, 0.10f * r, 0); for (P2& e : q) { e.a += m; e.b += y; } return q; }(), { m, y }, 0.003f, 1);
        for (int k = 0; k < 5; k++) { const float rr = r * (0.24f + 0.19f * (float)k), e0 = 2.4f * (float)k + 0.6f; std::vector<P2> o; for (int q = 0; q <= 56; q++) { const float e = 2 * kPi * (float)q / 56; o.push_back({ m + rr * std::cos(e), y + 0.94f * rr * std::sin(e) }); } Drawn(b, k % 2 ? vDim : pLine2, on, n, o, [=](float) { return 0.0032f * u; }, 0.001f, 0.03f * u); std::vector<P2> w1 = Polygon(16, (0.022f + 0.012f * (float)(k % 3)) * u, 0); const float px = m + rr * std::cos(e0), py = y + 0.94f * rr * std::sin(e0); for (P2& e : w1) { e.a += px; e.b += py; } Badge(b, k % 3 == 1 ? vLilac : k % 3 ? vOrange : vPale, on, n, w1, { px, py }, 0.003f, 1); }
    }
    else
    {
        // Readings: bars, and rows of keys.
        Elbow(b, vAmber, on, n, x0, y1, x1 - x0, 0.28f * u, a, 0.065f * u); column(y1 - 0.28f * u, y0, { vLilac, vAmber, vOrange, vLilac }, 8107);
        const float l = xc + 0.06f * u, mid = Mix(y0, y1, 0.44f); const int nb = 11; for (int k = 0; k < nb; k++) { const float xa = Mix(l, x1, (float)k / nb), xb = Mix(l, x1, (float)(k + 1) / nb) - 0.012f * u, H = (y1 - 0.13f * u - mid) * (0.25f + 0.70f * Hash01(k, 8109)); PadKey(b, k % 4 == 2 ? vOrange : k % 3 ? vAmber : vLilac, on, n, xa, xb, mid, mid + H); }
        PadKey(b, vLilac, on, n, l, x1, mid - 0.030f * u, mid - 0.016f * u); const int rows = std::max(2, (int)((mid - 0.06f * u - y0) / (0.105f * u))); for (int j = 0; j < rows; j++) for (int k = 0; k < 3; k++) { const float xa = Mix(l, x1, (float)k / 3), xb = Mix(l, x1, (float)(k + 1) / 3) - g, yb = Mix(mid - 0.055f * u, y0, (float)(j + 1) / (float)rows) + g, ya = Mix(mid - 0.055f * u, y0, (float)j / (float)rows); const float q = Hash01(j, k, 8111); PadKey(b, q < 0.35f ? vLilac : q < 0.75f ? vAmber : vDim, on, n, xa, xb, yb, ya, { k == 2 ? 0.035f * u : 0, 0, 0, k == 2 ? 0.035f * u : 0 }); }
    }
}

// ------------------------------------------------------------------- the walls
struct Bay { float z0, z1, y0, y1; };              // between two ribs, over the console
inline Bay ShipBay(const Hall& h, int k) { return { ShipPost(h, k) + 0.17f, ShipPost(h, k + 1) - 0.17f, SillOf(h, k) + 0.46f, h.cornice - 0.02f }; }
inline P2 RoundRect(float u, float cx, float cy, float hx, float hy, float r, float lean)       // the point at u of 1 round it
{
    const float q = Frac(u) * 8; const int k = (int)q; const float t = q - (float)k; float x, y; r = Max(r, 0.0f);
    if (k % 2) { const float a = 0.5f * kPi * ((float)(k / 2) + t); const float sx = k == 1 || k == 7 ? 1.0f : -1.0f, sy = k < 4 ? 1.0f : -1.0f; x = sx * (hx - r) + r * std::cos(a); y = sy * (hy - r) + r * std::sin(a); }
    else if (k == 0) { x = hx; y = Mix(-(hy - r), hy - r, t); } else if (k == 2) { x = Mix(hx - r, -(hx - r), t); y = hy; } else if (k == 4) { x = -hx; y = Mix(hy - r, -(hy - r), t); } else { x = Mix(-(hx - r), hx - r, t); y = -hy; }
    return { cx + x + lean * y, cy + y };
}
inline void ShipWindow(Builder& b, const Hall& h, int side, const Bay& w)
{
    const float sd = (float)side, cz = 0.5f * (w.z0 + w.z1), y0 = w.y0 + 0.20f, y1 = w.y1 - 0.24f, cy = 0.5f * (y0 + y1), hy = 0.5f * (y1 - y0), lean = -0.10f, hz = 0.5f * (w.z1 - w.z0) - 0.13f - std::fabs(lean) * hy, r = Min(0.16f, 0.4f * Min(hz, hy)); if (hz < 0.12f || hy < 0.2f) { return; }
    const auto put = [&](const P2& q, float d) { return OnHull(h, side, q.a, Min(Max(q.b, h.floor), h.cornice), d); }; const auto in = [&](const V3&) { return V3(-sd, 0, 0); };
    const auto rim = [&](float u, float off) { return RoundRect(u, cz, cy, hz + off, hy + off, r + off, lean); };
    // The hull round it; a frame of steps; the reveal; space.
    Dab(b, vHull); b.Surface(72, 5, [&](float u, float v) { const P2 a = rim(u, 0.085f), e = RoundRect(u, cz, 0.5f * (w.y0 + w.y1), 0.5f * (w.z1 - w.z0) + 0.02f, 0.5f * (w.y1 - w.y0) + 0.01f, 0, 0); return put({ Mix(a.a, e.a, v), Mix(a.b, e.b, v) }, 0.0f); }, [&](float u, float v) { return P2{ u * 4, v * 0.3f }; }, in);
    static const float F[9][2] = { { 0.090f, -0.004f }, { 0.086f, 0.036f }, { 0.076f, 0.046f }, { 0.036f, 0.046f }, { 0.028f, 0.034f }, { 0.012f, 0.034f }, { 0.002f, 0.020f }, { -0.012f, -0.055f }, { -0.026f, -0.062f } };
    for (int s = 0; s < 8; s++) { Dab(b, s == 4 ? vRib : s < 4 ? vHullB : pTrim); b.Surface(96, 1, [&](float u, float v) { return put(rim(u, Mix(F[s][0], F[s + 1][0], v)), Mix(F[s][1], F[s + 1][1], v)); }, [&](float u, float v) { return P2{ u * 4, v * 0.05f }; }, [&](const V3& p) { return V3(-sd, 0, 0) + Norm(V3(0, cy - p.y, cz - p.z)) * (s == 0 ? -1.5f : 0.35f); }); }
    Dab(b, vSpace); b.Surface(64, 6, [&](float u, float v) { const P2 q = rim(u, -0.020f); return put({ Mix(cz, q.a, v), Mix(cy, q.b, v) }, -0.060f); }, [&](float u, float v) { return P2{ u, v }; }, in);
}
inline void ShipWall(Builder& b, const Hall& h, int side)
{
    const float sd = (float)side, C = h.cornice; const V3 n(-sd, 0, 0); const auto in = [&](const V3&) { return n; };
    const auto skin = [&](int paint, float z0, float z1, float y0, float y1, float d) { if (z1 - z0 < 0.01f || y1 - y0 < 0.01f) return; Dab(b, paint); b.Surface(std::max(2, (int)((z1 - z0) / 0.14f)), std::max(3, (int)((y1 - y0) / 0.10f)), [&](float u, float v) { return OnHull(h, side, Mix(z0, z1, u), Mix(y0, y1, v), d); }, [&](float u, float v) { return P2{ Mix(z0, z1, u), Mix(y0, y1, v) }; }, in); };
    // Ribs: a broad flange, a narrower web in front with the light down it.
    for (int k = 0; k <= h.bays; k++)
    {
        const float z = ShipPost(h, k), y0 = h.floor - 0.02f, y1 = C;
        for (int q = 0; q < 2; q++) { const float w = q ? 0.085f : 0.175f, d0 = q ? 0.050f : -0.02f, d1 = q ? 0.082f : 0.052f, r = 0.016f; const float P[6][2] = { { -w, d0 }, { -w, d1 - r }, { -w + r, d1 }, { w - r, d1 }, { w, d1 - r }, { w, d0 } }; for (int s = 0; s < 5; s++) { Dab(b, q ? vHullB : vRib); b.Surface(s == 2 ? 3 : 1, 24, [&](float u, float v) { return OnHull(h, side, z + Mix(P[s][0], P[s + 1][0], u), Mix(y0, y1, v), Mix(P[s][1], P[s + 1][1], u)); }, [&](float u, float v) { return P2{ u * 0.2f, v * 3 }; }, [&](const V3&) { return n + V3(0, 0, s < 2 ? -0.8f + 0.4f * (float)s : s > 2 ? 0.4f * (float)(s - 2) : 0.0f); }); } }
    }
    for (int k = 0; k < h.bays; k++)
    {
        const Bay w = ShipBay(h, k); const float mid = 0.5f * (w.z0 + w.z1), wide = w.z1 - w.z0, fl = Min(h.FloorAt(sd * h.hw, w.z0), h.FloorAt(sd * h.hw, w.z1)) - 0.02f; const bool window = side > 0 && k > 0;
        if (wide < 0.3f) { skin(vHull, w.z0 - 0.02f, w.z1 + 0.02f, fl, C, 0); continue; }
        // The console under it: a sloping top with keys, doors below, a line of amber.
        const float top = w.y0; const Frame f{ V3(sd * h.hw, 0, 0), V3(0, 0, 1), n }; const float D = 0.44f;
        Boxed(b, vHullB, f, w.z0 - 0.005f, w.z1 + 0.005f, fl, top - 0.08f, 0, D - 0.03f); Dab(b, vHull); b.Cushion(V3(0.5f * D, 0.040f, 0.5f * wide), 0.012f, 0, 3, [&](const V3& q) { return V3(sd * (h.hw - 0.5f * D) + q.x, top - 0.042f + q.y, mid + q.z); });
        const int doors = std::max(1, (int)std::lround(wide / 0.62f)); const float floor = SillOf(h, k); for (int q = 0; q < doors; q++) { const float a = Mix(w.z0, w.z1, (float)q / (float)doors) + 0.035f, e = Mix(w.z0, w.z1, (float)(q + 1) / (float)doors) - 0.035f; Dab(b, vHull); const V3 c(sd * (h.hw - D + 0.022f), 0.5f * (floor + 0.05f + top - 0.15f), 0.5f * (a + e)); b.Cushion(V3(0.014f, 0.5f * (top - 0.20f - floor), 0.5f * (e - a)), 0.010f, 0, 3, [&](const V3& s) { return c + s; }); }
        Dab(b, vRib); Block(b, V3(sd * (h.hw - D + 0.010f), top - 0.105f, mid), V3(0.022f, 0.022f, 0.5f * wide - 0.05f), 0.006f, 3); Dab(b, pLine); Block(b, V3(sd * (h.hw - D - 0.008f), top - 0.105f, mid), V3(0.008f, 0.011f, 0.5f * wide - 0.085f), 0.006f, 4);
        if (window) { ShipWindow(b, h, side, w); continue; }
        skin(vHull, w.z0 - 0.02f, w.z1 + 0.02f, top - 0.10f, C, 0);
        // The screen, a plate over it, one under it with a bar of light.
        const float hi = C - 0.36f, lo = top + 0.10f, t = Min(hi - lo, 1.62f * (wide - 0.12f)), y = 0.5f * (hi + lo), sw = Min(wide - 0.10f, t / 1.10f); const Laid at = [&](float x, float yy, float d) { return OnHull(h, side, mid + sd * x, y + yy, 0.020f + d); };
        ShipScreen(b, at, n, sw, t, side > 0 ? 1 : k == 0 ? 0 : k % 2 ? 2 : 3);
        for (float e : { -1.0f, 1.0f }) if (wide - sw > 0.20f) for (int q = 0; q < 3; q++) { const float a = mid + e * (0.5f * sw + 0.045f), c = mid + e * (0.5f * wide - 0.02f), ya = Mix(lo, hi, (float)q / 3) + 0.012f, yb = Mix(lo, hi, (float)(q + 1) / 3) - 0.012f; skin(vHullB, Min(a, c), Max(a, c), ya, yb, 0.014f); }
        skin(vHullB, w.z0 + 0.03f, w.z1 - 0.03f, hi + 0.05f, C - 0.08f, 0.016f);
    }
}

// ------------------------------------------------------------------- overhead
inline void OvalBand(Builder& b, int paint, const RingShape& o, float a0, float a1, float r0, float r1, float y0, float y1, const V3& face, int cuts = 0)
{
    Dab(b, paint); b.Surface(cuts ? cuts : std::max(2, (int)(std::fabs(a1 - a0) / 0.055f)), std::max(1, (int)(std::fabs(r1 - r0) / 0.09f)), [&](float u, float v) { return OnOval(o, Mix(a0, a1, u), Mix(r0, r1, v), Mix(y0, y1, v)); }, [&](float u, float v) { return P2{ u * (a1 - a0) * o.a, v * 0.3f }; }, [&](const V3& p) { const V3 out = Norm(V3(p.x / (o.a * o.a), 0, (p.z - o.c.z) / (o.b * o.b))); return V3(0, face.y, 0) + out * face.x; });
}
struct Segment { float a, e; int paint; };
inline const std::vector<Segment>& ShipSegments(int ring)
{
    static const std::vector<Segment> outer = { { 8, 58, vAmber }, { 61, 86, vOrange }, { 89, 134, vLilac }, { 137, 176, vAmber }, { 179, 214, vAmber }, { 217, 236, vOrange }, { 239, 262, vAmber }, { 265, 281, vLilac }, { 284, 306, vAmber }, { 309, 341, vAmber }, { 344, 365, vOrange } };
    static const std::vector<Segment> inner = { { 20, 44, vLilac }, { 76, 112, vAmber }, { 140, 168, vLilac }, { 176, 204, vLilac }, { 214, 250, vAmber }, { 253, 287, vOrange }, { 290, 326, vAmber }, { 336, 362, vLilac } };
    return ring ? inner : outer;
}
inline void ShipCeiling(Builder& b, const Hall& h)
{
    const float C = h.cornice; const RingShape o = ShipOval(h); LevelPane(b, pCeiling, -h.hw, h.hw, h.zF, h.zB, C);
    // The disc: its side, a bevel, the underside, a step up within, dark glass in the middle.
    const float P = 2 * kPi, y = o.y; const V3 down(0, -1, 0), out(1, -0.15f, 0), in(-1, -0.15f, 0);
    OvalBand(b, vHullB, o, 0, P, 1.10f, 1.10f, C, C - 0.045f, out); OvalBand(b, vHullB, o, 0, P, 1.10f, 1.0f, C - 0.045f, C - 0.060f, down); OvalBand(b, vRib, o, 0, P, 1.0f, 1.0f, C - 0.060f, y + 0.02f, out); OvalBand(b, vHull, o, 0, P, 1.0f, 0.975f, y + 0.02f, y, V3(0.7f, -1, 0));
    OvalBand(b, vHull, o, 0, P, 0.975f, 0.945f, y, y, down); OvalBand(b, vRib, o, 0, P, 0.945f, 0.935f, y, y + 0.012f, V3(-0.6f, -1, 0)); OvalBand(b, vScreen, o, 0, P, 0.935f, 0.725f, y + 0.012f, y + 0.012f, down); OvalBand(b, vHull, o, 0, P, 0.725f, 0.695f, y - 0.004f, y - 0.004f, down); OvalBand(b, vHullB, o, 0, P, 0.695f, 0.690f, y - 0.004f, y + 0.040f, in);
    OvalBand(b, vScreen, o, 0, P, 0.690f, 0.565f, y + 0.040f, y + 0.040f, down); OvalBand(b, vHull, o, 0, P, 0.565f, 0.545f, y + 0.030f, y + 0.030f, down); OvalBand(b, vRib, o, 0, P, 0.545f, 0.540f, y + 0.030f, C - 0.012f, in); OvalBand(b, vGlass, o, 0, P, 0.540f, 0.0f, C - 0.012f, C - 0.012f, down);
    for (int ring = 0; ring < 2; ring++) for (const Segment& s : ShipSegments(ring)) { const float a = s.a * kPi / 180, e = s.e * kPi / 180, r1 = ring ? 0.676f : 0.918f, r0 = ring ? 0.580f : 0.745f, yy = ring ? y + 0.034f : y + 0.004f, g = 0.008f; OvalBand(b, s.paint, o, a + g, e - g, r1, r0, yy, yy, down); }
    // Plates over what the ring leaves free, thin lines of lilac between them.
    for (int k = 0; k < h.bays; k++)
    {
        const float a = ShipPost(h, k) + 0.15f, e = ShipPost(h, k + 1) - 0.15f; if (e - a < 0.4f || a < o.c.z + 1.10f * o.b) continue;
        const float X = h.hw - HullDepth(h, C) - 0.62f; for (int q = 0; q < 4; q++) { const float x0 = Mix(-X, X, (float)q / 4) + 0.03f, x1 = Mix(-X, X, (float)(q + 1) / 4) - 0.03f; Dab(b, q % 3 ? vHullB : vHull); b.Cushion(V3(0.5f * (x1 - x0), 0.020f, 0.5f * (e - a) - 0.02f), 0.012f, 0, 4, [&](const V3& p) { return V3(0.5f * (x0 + x1), C - 0.014f, 0.5f * (a + e)) + p; }); if (q % 2) { Dab(b, vLilac); Block(b, V3(x1 + 0.03f, C - 0.008f, 0.5f * (a + e)), V3(0.009f, 0.008f, 0.5f * (e - a) - 0.06f), 0.005f, 4); } }
    }
    // Seams across the glass; plates over the ceiling; ribs from wall to ring; bars of light.
    for (int k = 0; k < 6; k++) { const float a = kPi * ((float)k + 0.5f) / 3; Bar(b, vRib, OnOval(o, a, 0.16f, C - 0.013f), OnOval(o, a, 0.535f, C - 0.013f), 0.007f, 0.006f); } OvalBand(b, vHullB, o, 0, P, 0.165f, 0.150f, C - 0.017f, C - 0.017f, down); Downlight(b, V3(0, C - 0.013f, o.c.z), pLampB, pTrim, 0.045f);
    for (int e = -1; e <= 1; e += 2)
    {
        const float sd = (float)e, wall = h.hw - HullDepth(h, C) - 0.05f;
        for (int k = 0; k <= h.bays; k++) { const float z = ShipPost(h, k), q = (z - o.c.z) / (1.10f * o.b), x = std::fabs(q) < 1 ? 1.10f * o.a * std::sqrt(1 - q * q) : 0.0f; Bar(b, vRib, V3(sd * wall, C - 0.030f, z), V3(sd * x, C - 0.030f, z), 0.23f, 0.075f); Bar(b, vHullB, V3(sd * wall, C - 0.074f, z), V3(sd * x, C - 0.074f, z), 0.11f, 0.020f); }
        for (int k = 0; k < h.bays; k++)
        {
            const float a = ShipPost(h, k) + 0.24f, c = ShipPost(h, k + 1) - 0.24f; if (c - a < 0.35f) continue; const float x = wall - 0.30f; const V3 A(sd * (x + 0.02f), C - 0.020f, a), E(sd * (x - 0.05f), C - 0.020f, c); Bar(b, vRib, A, E, 0.190f, 0.045f); const V3 d = Norm(E - A) * 0.035f; Bar(b, vAmber, A + d + V3(0, -0.022f, 0), E - d + V3(0, -0.022f, 0), 0.105f, 0.014f);
        }
    }
}
inline void BuildStarship(Builder& b, const Hall& h)
{
    const float C = h.cornice, G = h.floor - 0.03f; Flat(b, pWall, RearWall(h), -h.hw, h.hw, G, C + 0.005f, 0, 0.115f); for (int e = -1; e <= 1; e += 2) { Flat(b, pBlack, SideWall(h, e), h.zF, h.zB, G, C + 0.005f, 0, 0.3f); ShipWall(b, h, e); }
    ShipCeiling(b, h); NeonScreen(b, h); BuildFloor(b, h); for (const Run& r : ShipRuns(h)) Strip(b, r);
    // Beside the screen: plates, and an upright of light where wall and screen meet; a beam over it.
    const Frame F = FrontWall(h), R = RearWall(h); const float in = h.open + 0.34f, edge = h.hw - 0.20f, st = h.floor + NeonStage(h);
    for (float e : { -1.0f, 1.0f }) if (edge - in > 0.12f) { const int n = 4; for (int k = 0; k < n; k++) { const float a = Mix(st + 0.03f, C - 0.12f, (float)k / n) + 0.010f, c = Mix(st + 0.03f, C - 0.12f, (float)(k + 1) / n) - 0.010f; Dab(b, k % 2 ? vHullB : vHull); const V3 m = F.At(e * 0.5f * (in + edge), 0.5f * (a + c), 0.022f); b.Cushion(V3(0.5f * (edge - in), 0.5f * (c - a), 0.022f), 0.012f, 0, 3, [&](const V3& q) { return m + q; }); } }
    if (C - 0.10f - h.top > 0.30f) Boxed(b, vRib, F, -h.hw, h.hw, C - 0.10f, C, 0, 0.16f);
    if (edge - in > 0.30f) for (float e : { -1.0f, 1.0f })
    {
        Dab(b, vRib); Block(b, F.At(e * (in + 0.10f), 0.5f * (st + C), 0.052f), V3(0.045f, 0.5f * (C - st) - 0.14f, 0.012f), 0.008f, 3); Dab(b, vLilac); Block(b, F.At(e * (in + 0.10f), 0.5f * (st + C), 0.064f), V3(0.013f, 0.5f * (C - st) - 0.20f, 0.007f), 0.006f, 6);
        if (edge - in > 0.9f) { const float m = e * (in + 0.5f * (edge - in) + 0.06f), y = Mix(st, C, 0.5f) + 0.0f; const Laid at = [&](float x, float yy, float d) { return F.At(m + x, y + yy, 0.046f + d); }; ShipEmblem(b, vGold, at, F.n, 0, 0, 0.24f, 0.055f, 0.007f); }
    }
    { const float w = Min(h.open + 0.10f, 1.9f), y = 0.5f * (h.top + 0.30f + C - 0.10f); if (C - 0.10f - h.top - 0.30f > 0.28f) { const Laid at = [&](float x, float yy, float d) { return F.At(x, y + yy, 0.004f + d); }; PadKey(b, vRib, at, F.n, -w, w, -0.090f, 0.090f, { 0.08f, 0.08f, 0.08f, 0.08f }); const Laid on = [&](float x, float yy, float d) { return at(x, yy, 0.004f + d); }; const int hue[7] = { vAmber, vLilac, vAmber, vOrange, vAmber, vLilac, vAmber }; for (int k = 0; k < 7; k++) { const float x0 = Mix(-w + 0.05f, w - 0.05f, (float)k / 7) + 0.008f, x1 = Mix(-w + 0.05f, w - 0.05f, (float)(k + 1) / 7) - 0.008f; PadKey(b, hue[k], on, F.n, x0, x1, -0.022f, 0.022f, { k == 6 ? 0.02f : 0, k == 0 ? 0.02f : 0, k == 0 ? 0.02f : 0, k == 6 ? 0.02f : 0 }); } } }
    // Behind the seats: a pair of doors between two screens.
    {
        const float y0 = LastRow(h), top = Min(y0 + 2.08f, C - 0.22f), W = 0.74f; Boxed(b, vRib, R, -W - 0.16f, W + 0.16f, y0, top + 0.13f, 0, 0.10f); Boxed(b, pBlack, R, -W, W, y0, top, 0.09f, 0.104f);
        for (float e : { -1.0f, 1.0f }) { Dab(b, vHull); const V3 m = R.At(e * 0.5f * W, 0.5f * (y0 + top), 0.118f); b.Cushion(V3(0.5f * W - 0.005f, 0.5f * (top - y0) - 0.006f, 0.016f), 0.010f, 0, 4, [&](const V3& q) { return m + q; }); Dab(b, vHullB); const V3 m2 = R.At(e * 0.5f * W, Mix(y0, top, 0.30f), 0.136f); b.Cushion(V3(0.5f * W - 0.10f, 0.20f * (top - y0), 0.008f), 0.006f, 0, 3, [&](const V3& q) { return m2 + q; });
            Dab(b, pLine); Block(b, R.At(e * (W + 0.08f), 0.5f * (y0 + top), 0.103f), V3(0.012f, 0.5f * (top - y0) - 0.10f, 0.008f), 0.006f, 4); }
        const Laid door = [&](float x, float y, float d) { return R.At(-x, y0 + 0.70f * (top - y0) + y, 0.136f + d); }; ShipEmblem(b, vGold, door, R.n, 0, 0, 0.30f, 0.055f, 0.006f); Dab(b, vAmber); Block(b, R.At(0, top + 0.062f, 0.103f), V3(0.42f, 0.020f, 0.008f), 0.006f, 4);
        const float x0 = W + 0.30f, x1 = h.hw - 0.62f; if (x1 - x0 > 0.6f) for (float e : { -1.0f, 1.0f })
        {
            const float w = x1 - x0, t = Min(C - 0.30f - (y0 + 0.95f), 1.5f * w); Dab(b, vHullB); const V3 m = R.At(e * 0.5f * (x0 + x1), 0.5f * (y0 + C), 0.02f); b.Cushion(V3(0.5f * w + 0.06f, 0.5f * (C - y0) - 0.03f, 0.020f), 0.012f, 0, 4, [&](const V3& q) { return m + q; });
            const Laid at = [&](float x, float y, float d) { return R.At(e * 0.5f * (x0 + x1) - x, Mix(y0 + 0.95f, C - 0.30f, 0.5f) + y, 0.042f + d); }; ShipScreen(b, at, R.n, w, t, e < 0 ? 3 : 2);
            Boxed(b, vRib, R, e < 0 ? -x1 : x0, e < 0 ? -x0 : x1, y0, y0 + 0.72f, 0, 0.26f); Boxed(b, vHull, R, e < 0 ? -x1 - 0.02f : x0 - 0.02f, e < 0 ? -x0 + 0.02f : x1 + 0.02f, y0 + 0.72f, y0 + 0.76f, 0, 0.30f); Dab(b, pLine); Block(b, R.At(e * 0.5f * (x0 + x1), y0 + 0.66f, 0.264f), V3(0.5f * w - 0.06f, 0.011f, 0.008f), 0.006f, 4);
        }
    }
}
inline void StarshipSeat(const SeatKit& k)
{
    // A panel of dark red over the head, seams, the emblem in gold, blue light in the cups.
    const V3 n = k.Behind(); const float w = 0.62f * k.w;
    Dab(k.b, vHead); k.b.Surface(18, 8, [&](float u, float v)
    {
        const float x = Mix(-w, w, u), a = Mix(-0.50f, 0.0f, v) * kPi, e = 0.006f * std::pow(Sat(1 - std::pow(std::fabs(2 * u - 1), 10.0f)), 0.5f);
        return k.Shell(x, Mix(0.688f, 0.560f, Sat(-a / (0.5f * kPi))), 0.004f + e);
    }, [&](float u, float v) { return P2{ u * 0.4f, v * 0.3f }; }, [&](const V3&) { return n; });
    const Laid at = k.OnShell(0.375f, 0.115f); ShipEmblem(k.b, pEmblem, at, n, 0, 0, 1.0f, 0.060f, 0.0035f);
    { std::vector<V3> p; for (int q = 0; q <= 16; q++) { const float x = Mix(-0.93f, 0.93f, (float)q / 16) * k.w; p.push_back(k.Shell(x, 0.205f + 0.020f * std::pow(std::fabs(x / k.w), 3.0f), 0.001f)); } Rod(k.b, pBlack, p, 0.0028f, 6); }
    k.Cups(vBlue); k.Arms([&](float ax) { Dab(k.b, vBlue); k.b.Surface(20, 2, [&](float u, float v) { const float a = 2 * kPi * u, r = 0.043f * v; return k.place(V3(ax + r * std::cos(a), 0.6335f, -0.325f + r * std::sin(a))); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 1, 0); }); });
}

// ------------------------------------------------------------------- its light
inline std::vector<Glow> StarshipGlows(const Hall& h)
{
    std::vector<Glow> g; const RingShape o = ShipOval(h); const Look& l = LookOf(ThemeStarship); const float C = h.cornice; for (const Run& r : ShipRuns(h)) Shine(g, l, { r }, 1.25f, 0.75f);
    for (int ring = 0; ring < 2; ring++) for (const Segment& s : ShipSegments(ring)) { const float a = 0.5f * (s.a + s.e) * kPi / 180, sweep = (s.e - s.a) * kPi / 180, r = ring ? 0.63f : 0.83f; const V3 p = OnOval(o, a, r, o.y - 0.03f); g.push_back({ p, V3(0, -1, 0), sweep * r * 0.5f * (o.a + o.b) * (ring ? 0.10f : 0.17f) * 0.5f * (o.a + o.b), 0, GlowHue(l, s.paint) * (ring ? 0.8f : 1.0f) }); }
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < h.bays; k++)
    {
        const float a = ShipPost(h, k) + 0.24f, c = ShipPost(h, k + 1) - 0.24f, z = 0.5f * (a + c), sd = (float)e; const Bay w = ShipBay(h, k); if (c - a < 0.35f) continue; g.push_back({ V3(sd * (h.hw - HullDepth(h, C) - 0.36f), C - 0.075f, z), V3(0, -1, 0), 0.10f * (c - a), c - a, V3(1, .42f, .05f) * 1.5f });
        g.push_back({ V3(sd * (h.hw - 0.475f), w.y0 - 0.105f, z), V3(-sd, 0, 0), 0.020f * (c - a), c - a, V3(1, .40f, .05f) * 2.4f });
        const float ym = 0.5f * (w.y0 + C); const V3 p = OnHull(h, e, z, ym, 0.09f); if (e > 0 && k > 0) g.push_back({ p, Norm(V3(-1, 0.25f, 0)), 0.55f * (c - a), 0, V3(.17f, .42f, 1.0f) * 0.42f }); else g.push_back({ p, V3(-sd, 0, 0), 0.20f * (c - a), 0, V3(1.0f, .55f, .50f) * 0.55f });
    }
    // A cool wash from the middle of the ring, so that the seats have a shape.
    g.push_back({ V3(0, o.y - 0.02f, o.c.z), V3(0, -1, 0), 0.30f, 0, V3(.52f, .42f, 1.0f) * 1.9f }); g.push_back({ V3(0, C - 0.05f, Min(o.c.z + o.b + 0.9f, h.zB - 0.6f)), V3(0, -1, 0), 0.20f, 0, V3(.62f, .42f, .85f) * 1.9f });
    return g;
}
inline Mirrors StarshipMirrors(const Hall& h) { const RingShape o = ShipOval(h); return { { { 0, 0, 0, 0 }, { h.zF + 0.4f, h.zB - 0.4f, h.floor + 1.1f, h.cornice - 0.4f }, { ShipPost(h, 1) + 0.3f, h.zB - 0.4f, h.floor + 0.8f, h.cornice - 0.4f }, { 0, o.y, o.c.z, 0.5f * (o.a + o.b) * 0.92f } } }; }
inline Texel StarshipCarpetTexel(float u, float v)
{
    // Charcoal, with short dashes woven in at right angles.
    const float x = 12 * u, y = 12 * v; const int i = (int)std::floor(x), j = (int)std::floor(y); const bool turn = (i + j) & 1; const float a = Frac(turn ? x : y), c = Frac(turn ? y : x); const bool dash = std::fabs(Frac(3 * a) - 0.5f) < 0.20f && std::fabs(c - 0.5f) < 0.40f;
    const float tuft = TileNoise(u * 420, v * 420, 420, 420, 8201), soft = TileFbm(u, v, 12, 12, 4, 8203); const V3 q = dash ? V3(.046f, .034f, .036f) : V3(.0165f, .0135f, .0160f); return { q * ((0.65f + 0.60f * tuft) * (0.75f + 0.50f * soft)), 0.5f, 0.25f + 0.5f * tuft + (dash ? 0.12f : 0.0f) };
}
} // namespace lux
