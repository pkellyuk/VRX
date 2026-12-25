#pragma once

// The Studio (XHALLS.md): VRX's light room. Dark panels, a line of LEDs and six downlights in
// the ceiling, two neon pipes along the walls, and one gaming chair - the viewer's. Its viewer
// sits where the Distance slider says (room.h RoomHasSeats is false for it).
// It is made to load at once: few vertices, no pictures, and what is fine about it - the panels'
// grooves, the neon's glow on the walls, its reflections - is worked out by its pixel shader
// (room_studio_shader.h) from StudioMirrors' few numbers. The bake keeps two lights apart:
// lamp.x the white LEDs', lamp.z the neon's, so that the neon can take any colour.

namespace lux
{
enum StudioPaint { uFloor = pFirst, uBlue, uEdge, uStep };
enum StudioFinish { fPlain = 0, fWall = 20, fFloor, fHide, fMetal, fRug, fLed, fNeon, fSpot, fEdge };
inline Look StudioLook()
{
    std::vector<Paint> p((size_t)pFirst, Matt(V3(.02f, .02f, .022f), .3f));
    p[pBlack] = Matt(V3(.008f, .008f, .009f), .45f);
    p[pCarpet] = Made(fRug, V3(.020f, .022f, .028f), .12f, .5f);
    p[pSeat] = Made(fHide, V3(.052f, .055f, .064f), .52f, .25f);
    p[pCase] = Matt(V3(.036f, .038f, .043f), .58f);
    p[pWall] = Made(fWall, V3(.085f, .091f, .105f), .42f);
    p[pCeiling] = Matt(V3(.050f, .053f, .060f), .25f);
    p[pMetal] = MetalOf(V3(.60f, .62f, .66f), .72f, fMetal);
    p[pDark] = Matt(V3(.014f, .015f, .017f), .55f);
    p[pTrim] = MetalOf(V3(.42f, .43f, .45f), .70f, fMetal);
    p[pLampA] = LightOf(V3(1, 1, 1), fSpot);
    p[pLine] = LightOf(V3(1, 1, 1), fLed);
    p[pLine2] = LightOf(V3(1, 1, 1), fNeon);
    p.push_back(Made(fFloor, V3(.020f, .022f, .026f), .95f));
    p.push_back(Made(fHide, V3(.045f, .330f, .590f), .52f, .25f));
    p.push_back(Made(fEdge, V3(.020f, .170f, .330f), .3f));
    p.push_back(Made(fWall, V3(.060f, .064f, .074f), .42f));
    Look l = Basic(p);
    l.wall = V3(.010f, .012f, .016f); l.up = V3(.008f, .009f, .012f); l.down = V3(.003f, .003f, .004f);
    l.air = V3(.004f, .008f, .014f); l.thick = 0.003f; l.toe = 0.012f; l.gain = 1.08f;
    return l;
}

// ------------------------------------------------------------------- where things are
static const float kPipeR = 0.0125f, kPipeOff = 0.055f, kPipeBend = 0.13f;     // half the space between the two pipes is kPipeOff too
struct StudioPlan
{
    float yHi, yLo, turn, up, back;     // the pipes' middle: high from the back wall to z = turn, low to the front, up at |x| = up
    float led, z0, z1;                  // the ceiling's LEDs: |x|, z from and to
    float edge;                         // the viewer's level begins here (no step: the front wall)
    bool step, chair;
};
inline StudioPlan PlanOf(const Hall& h)
{
    StudioPlan s;
    const float drop = h.t0 - h.floor, ez = h.z0;
    s.step = drop > 0.02f;
    // (Its edge clears the view down to the foot of the picture, whose ends a curve brings nearer.)
    const float foot = h.t0 + 1.22f + 0.5f * h.H, clear = ez - (ez - h.sag) * 1.22f / Max(foot, 1.23f) + 0.06f;
    s.edge = s.step ? Max(Max(ez - 1.55f, h.zF + 0.25f), Min(clear, ez - 0.40f)) : h.zF;
    s.yHi = h.cornice - 0.645f; s.yLo = Max(h.floor + 0.565f, h.bottom - 0.9f);
    s.turn = Min(Max(h.zF + 1.2f, 0.625f * ez), h.zB - 1.6f);
    if (s.step && drop > 0.25f) s.turn = Max(Min(s.turn, s.edge - 0.16f), h.zF + 0.5f);
    s.up = 0.5f * h.W + 0.375f; s.back = h.zB - 0.25f;
    s.led = h.hw - 0.75f; s.z0 = h.zF + 0.75f; s.z1 = h.zB - 0.75f;
    s.chair = ez - Max(h.zF, h.sag) > 0.62f;
    return s;
}
struct StudioLamps { float x, z, pitch; int n; };
inline StudioLamps LampsOf(const Hall& h) { const StudioPlan s = PlanOf(h); const int n = 3; const float in = 0.85f; return { 0.53f * s.led, s.z0 + in, (s.z1 - s.z0 - 2 * in) / (float)(n - 1), n }; }
inline void StudioLayout(Hall& h) { h.lamps.clear(); h.coves.clear(); h.spots.clear(); h.flames.clear(); }
// extra[0]: the LEDs' rectangle; [1]: the pipes; [2]: the downlights; [3]: the neon's colour (the renderer's), the floor.
inline Mirrors StudioMirrors(const Hall& h)
{
    const StudioPlan s = PlanOf(h); const StudioLamps q = LampsOf(h);
    return { { { s.led, h.cornice, s.z0, s.z1 }, { s.yHi, s.yLo, s.turn, s.up }, { q.x, q.z, q.pitch, s.back }, { 0, 0, 0, h.zB } } };
}
// One pipe, `e` the side, `o` how far it lies to the front and up of the pair's middle.
inline std::vector<V3> PipePath(const Hall& h, int e, float o)
{
    const StudioPlan s = PlanOf(h); const float x = (float)e * (h.hw - kPipeOff), z = h.zF + kPipeOff, u = (float)e * (s.up + o);
    const std::vector<V3> c{ V3(x, s.yHi + o, s.back), V3(x, s.yHi + o, s.turn - o), V3(x, s.yLo + o, s.turn - o), V3(x, s.yLo + o, z), V3(u, s.yLo + o, z), V3(u, h.cornice - 0.02f, z) };
    // (Bends that stay nested: the outer pipe's is wider.)
    const float r[6] = { 0, kPipeBend + o, kPipeBend - o, 0.05f, kPipeBend - o, 0 };
    std::vector<V3> p{ c[0] };
    for (size_t k = 1; k + 1 < c.size(); k++)
    {
        const V3 a = Norm(c[k - 1] - c[k]), b = Norm(c[k + 1] - c[k]), m = c[k] + (a + b) * r[k]; const int n = k == 3 ? 4 : 9;
        for (int q = 0; q <= n; q++) { const float t = 0.5f * kPi * (float)q / (float)n; p.push_back(m - b * (r[k] * std::cos(t)) - a * (r[k] * std::sin(t))); }
    }
    p.push_back(c.back());
    return p;
}
inline std::vector<V3> LedPath(const Hall& h)
{
    const StudioPlan s = PlanOf(h); const float r = 0.20f; std::vector<V3> p;
    const float cx = s.led - r, cz = 0.5f * (s.z1 - s.z0) - r, mz = 0.5f * (s.z0 + s.z1);
    for (int k = 0; k < 4; k++) for (int q = 0; q <= 8; q++) { const float t = 0.5f * kPi * ((float)k + (float)q / 8); p.push_back(V3((k == 0 || k == 3 ? cx : -cx) + r * std::cos(t), h.cornice - 0.006f, mz + (k < 2 ? cz : -cz) + r * std::sin(t))); }
    return p;
}

// ------------------------------------------------------------------- the light
inline void Strewn(std::vector<Glow>& g, const std::vector<V3>& p, bool closed, const V3& light, float cut, const std::function<V3(const V3&)>& n)
{
    const size_t m = p.size(), sides = closed ? m : m - 1;
    float total = 0; for (size_t k = 0; k < sides; k++) total += Len(p[(k + 1) % m] - p[k]);
    const int want = std::max(1, (int)std::lround(total / cut)); const float each = total / (float)want; float run = 0, next = 0.5f * each;
    for (size_t k = 0; k < sides; k++)
    {
        const V3 a = p[k], e = p[(k + 1) % m]; const float len = Len(e - a);
        while (next <= run + len && len > 1e-6f) { const V3 q = Mix(a, e, (next - run) / len), f = n(q); g.push_back({ q + f * 0.03f, f, 0.05f * each, std::fabs(e.z - a.z) > 0.95f * len ? each : 0.0f, light }); next += each; }
        run += len;
    }
}
inline std::vector<Glow> StudioGlows(const Hall& h)
{
    std::vector<Glow> g; const StudioPlan s = PlanOf(h); const StudioLamps q = LampsOf(h);
    for (int e = -1; e <= 1; e += 2) Strewn(g, PipePath(h, e, 0), false, V3(0, 0, 1.5f), 0.62f, [&](const V3& p) { return p.z < h.zF + 0.08f && std::fabs(p.x) < h.hw - 0.09f ? V3(0, 0, 1) : V3((float)-e, 0, 0); });
    Strewn(g, LedPath(h), true, V3(0.75f, 0, 0), 1.2f, [](const V3&) { return V3(0, -1, 0); });
    for (int k = 0; k < q.n; k++) for (int e = -1; e <= 1; e += 2) g.push_back({ V3((float)e * q.x, h.cornice - 0.02f, q.z + (float)k * q.pitch), V3(0, -1, 0), 0.0079f, 0, V3(9.0f, 0, 0) });
    if (s.step) Strewn(g, { V3(-h.hw + 0.1f, h.t0 - 0.05f, s.edge - 0.02f), V3(h.hw - 0.1f, h.t0 - 0.05f, s.edge - 0.02f) }, false, V3(0, 0, 0.9f), 0.8f, [](const V3&) { return V3(0, 0, -1); });
    return g;
}

// ------------------------------------------------------------------- the chair, facing +z, its sitter's eyes over (0, 1.22, 0)
inline float RoundBox(const V3& p, const V3& b, float r)
{
    const V3 q(std::fabs(p.x) - b.x + r, std::fabs(p.y) - b.y + r, std::fabs(p.z) - b.z + r);
    return Len(V3(Max(q.x, 0.0f), Max(q.y, 0.0f), Max(q.z, 0.0f))) + Min(Max(q.x, Max(q.y, q.z)), 0.0f) - r;
}
struct ChairBack
{
    V3 b; float y, w, side;             // in the back's own axes: y up it, w its half width there
    ChairBack(const V3& p)
    {
        const float a = 0.20f, c = std::cos(a), s = std::sin(a); const V3 q = p - V3(0, 0.53f, -0.17f);
        b = V3(q.x, c * q.y - s * q.z, s * q.y + c * q.z); y = b.y; side = std::fabs(b.x);
        w = y < 0.46f ? Mix(0.205f, 0.262f, Smooth(0.0f, 0.44f, y)) : Mix(0.262f, 0.150f, Smooth(0.50f, 0.80f, y));
    }
    float Hole() const { return RoundBox(V3(side - 0.082f, y - 0.652f + 0.25f * (side - 0.082f), b.z), V3(0.042f, 0.023f, 0.3f), 0.021f); }
    float Shell() const
    {
        float core = RoundBox(V3(b.x * 0.23f / w, y - 0.43f, b.z + 0.35f * b.x * b.x), V3(0.23f, 0.45f, 0.044f), 0.042f) * 0.8f;
        // Padding: channels across the middle, a seam where it meets the wings.
        const float mid = Smooth(0.165f, 0.135f, side) * Smooth(0.60f, 0.54f, y) * Smooth(0.02f, 0.06f, y), front = b.z > 0 ? 1.0f : 0.0f;
        core -= front * mid * (0.011f * std::fabs(std::sin(y * 31.0f)) - 0.002f);
        const float wing = RoundBox(V3(side - w + 0.004f, y - 0.34f, b.z - 0.034f), V3(0.042f, 0.31f, 0.072f), 0.041f);
        float d = Join(core, wing, 0.05f);
        d += 0.006f * front * std::exp(-Sq((side - (w - 0.070f)) / 0.006f)) * Smooth(0.76f, 0.70f, y);
        return Max(d, -Hole());
    }
    static float Sq(float x) { return x * x; }
};
inline float ChairPan(const V3& p)
{
    const V3 q = p - V3(0, 0.495f, 0.07f), m(std::fabs(q.x), q.y, q.z);
    const float across = Smooth(0.175f, 0.145f, m.x);
    const float pan = RoundBox(V3(q.x, q.y + 0.10f * Max(q.z - 0.17f, 0.0f), q.z), V3(0.235f, 0.058f, 0.262f), 0.052f) - (q.y > 0 ? across * (0.010f * std::fabs(std::sin(q.z * 30.0f)) - 0.002f) : 0.0f);
    const float bolster = RoundBox(V3(m.x - 0.236f, q.y - 0.032f + 0.06f * Max(q.z, 0.0f), q.z + 0.005f), V3(0.060f, 0.066f, 0.254f), 0.056f);
    return Join(pan, bolster, 0.030f) + (q.y > 0 ? 0.006f * std::exp(-ChairBack::Sq((m.x - 0.178f) / 0.006f)) : 0.0f);
}
inline float ChairHide(const V3& p) { return Min(ChairBack(p).Shell(), ChairPan(p)); }
inline float ChairBlue(const V3& p)
{
    const ChairBack k(p);              // (pillows, bowed)
    float d = RoundBox(V3(k.b.x, k.y - 0.752f, k.b.z - 0.078f + 0.6f * k.b.x * k.b.x), V3(0.128f, 0.066f, 0.044f), 0.042f);
    d = Min(d, RoundBox(V3(k.b.x, k.y - 0.180f, k.b.z - 0.076f + 0.5f * k.b.x * k.b.x), V3(0.152f, 0.088f, 0.046f), 0.044f));
    return d;
}
inline float ChairCase(const V3& p)
{
    const V3 r(std::fabs(p.x) - 0.350f, p.y, p.z);
    float d = RoundBox(V3(r.x, r.y - 0.700f, r.z - 0.03f), V3(0.049f, 0.017f, 0.138f), 0.015f);
    d = Min(d, RoundBox(r - V3(0, 0.655f, 0.01f), V3(0.021f, 0.045f, 0.036f), 0.011f)); d = Min(d, RoundBox(r - V3(0, 0.545f, 0.01f), V3(0.027f, 0.090f, 0.043f), 0.013f));
    // The recliner's hinges, the tilt's box, its lever, the lift's sleeve.
    d = Min(d, RoundBox(V3(std::fabs(p.x) - 0.262f, p.y - 0.545f, p.z + 0.200f), V3(0.020f, 0.062f, 0.055f), 0.018f));
    d = Min(d, RoundBox(p - V3(0, 0.405f, 0.02f), V3(0.090f, 0.030f, 0.125f), 0.014f)); d = Min(d, Limb(p, V3(-0.05f, 0.400f, 0.05f), V3(-0.27f, 0.385f, 0.05f), 0.007f, 0.012f));
    d = Min(d, Max(std::hypot(p.x, p.z) - 0.034f, std::fabs(p.y - 0.190f) - 0.075f));
    return d;
}
inline V3 OnSpoke(const V3& p) { const float step = 2 * kPi / 5, a = std::atan2(p.x, p.z), t = a - step * std::floor(a / step + 0.5f), r = std::hypot(p.x, p.z); return V3(r * std::sin(t), p.y, r * std::cos(t)); }
inline float ChairMetal(const V3& p)
{
    const V3 g = OnSpoke(p);
    float d = Join(Limb(g, V3(0, 0.118f, 0.03f), V3(0, 0.083f, 0.315f), 0.029f, 0.019f), RoundBox(p - V3(0, 0.115f, 0), V3(0.050f, 0.030f, 0.050f), 0.028f), 0.03f);
    d = Min(d, Max(std::hypot(p.x, p.z) - 0.0165f, std::fabs(p.y - 0.31f) - 0.085f));
    return Min(d, RoundBox(V3(std::fabs(p.x) - 0.235f, p.y - 0.435f, p.z - 0.01f), V3(0.135f, 0.008f, 0.034f), 0.007f));
}
inline float ChairCastor(const V3& p)
{
    const V3 z = OnSpoke(p) - V3(0, 0.031f, 0.318f);
    return Min(Max(std::hypot(z.y, z.z) - 0.031f, std::fabs(std::fabs(z.x) - 0.017f) - 0.0105f), Limb(z, V3(0, 0.0f, 0), V3(0, 0.045f, 0), 0.008f, 0.010f));
}
// Blue piping and stripes, laid on the hide where rays from outside meet it.
struct Trim { std::vector<std::vector<V3>> pipes; std::vector<char> closed; std::vector<std::array<std::vector<V3>, 3>> bands; };
inline Trim ChairTrim()
{
    Trim t; const float a = 0.20f, c = std::cos(a), s = std::sin(a);
    const auto world = [&](const V3& q) { return V3(q.x, c * q.y + s * q.z, -s * q.y + c * q.z) + V3(0, 0.53f, -0.17f); };
    const auto meet = [](const V3& from, const V3& d) { V3 p = from; for (int k = 0; k < 60; k++) { const float f = ChairHide(p); if (Dot(p - from, d) > 0.19f) return from + d * 0.155f; if (f < 0.0003f) break; p = p + d * (0.8f * f); } return p; };
    const auto on = [&](float x, float y, float face) { return meet(world(V3(x, y, 0.20f * face)), Norm(world(V3(0, 0, -face)) - world(V3(0, 0, 0)))); };
    const auto half = [&](float y) { return ChairBack(world(V3(0, y, 0))).w; };
    for (float e : { -1.0f, 1.0f })
    {
        std::vector<V3> seam; for (int k = 0; k <= 44; k++) { const float y = Mix(0.07f, 0.72f, (float)k / 44); seam.push_back(on(e * (half(y) - 0.070f), y, 1)); }
        t.pipes.push_back(seam); t.closed.push_back(0);
        std::array<std::vector<V3>, 3> band; for (int k = 0; k <= 44; k++) { const float y = Mix(0.05f, 0.73f, (float)k / 44); for (int q = 0; q < 3; q++) band[(size_t)q].push_back(on(e * (half(y) - 0.078f + 0.0125f * (float)(q - 1)), y, -1) + (world(V3(0, 0, -1)) - world(V3(0, 0, 0))) * (q == 1 ? 0.0035f : 0.0002f)); }
        t.bands.push_back(band);
        for (float f : { -1.0f, 1.0f }) { std::vector<V3> rim; for (int k = 0; k < 28; k++) { const float g = 2 * kPi * (float)k / 28, x = (std::cos(g) > 0 ? 0.020f : -0.020f) + 0.034f * std::cos(g), y = 0.034f * std::sin(g), px = 0.082f + x; rim.push_back(on(e * px, 0.652f - 0.25f * x + y, f)); } t.pipes.push_back(rim); t.closed.push_back(1); }
    }
    std::vector<V3> ring; for (int k = 0; k < 36; k++) { const float g = 2 * kPi * (float)k / 36; ring.push_back(on(0.056f * std::cos(g), 0.43f + 0.056f * std::sin(g), -1)); } t.pipes.push_back(ring); t.closed.push_back(1);
    std::vector<V3> pan; for (int k = 0; k <= 56; k++) { const float g = Mix(-2.45f, 2.45f, (float)k / 56); const V3 d(std::sin(g), 0, std::cos(g)); V3 p = V3(0, 0.476f, 0.07f) + d * 0.50f; for (int q = 0; q < 60; q++) { const float f = ChairPan(p); if (f < 0.0003f) break; p = p - d * (0.8f * f); } pan.push_back(p); } t.pipes.push_back(pan); t.closed.push_back(0);
    return t;
}
inline void BuildChair(Builder& b, const Placed& at)
{
    struct Parts { Blob hide, blue, casing, metal, castor; };
    static const Parts c = { Net(V3(-0.34f, 0.40f, -0.50f), V3(0.34f, 1.46f, 0.37f), 0.0125f, ChairHide), Net(V3(-0.34f, 0.42f, -0.50f), V3(0.34f, 1.40f, 0.37f), 0.0110f, ChairBlue),
                             Net(V3(-0.42f, 0.10f, -0.30f), V3(0.42f, 0.73f, 0.19f), 0.0095f, ChairCase), Net(V3(-0.39f, 0.05f, -0.36f), V3(0.39f, 0.45f, 0.36f), 0.0090f, ChairMetal),
                             Net(V3(-0.36f, -0.008f, -0.36f), V3(0.36f, 0.09f, 0.36f), 0.0085f, ChairCastor) };
    static const Trim trim = ChairTrim();
    for (size_t k = 0; k < trim.pipes.size(); k++) { std::vector<V3> p; for (const V3& q : trim.pipes[k]) p.push_back(at.P(q)); Rod(b, uBlue, p, 0.0072f, 8, trim.closed[k] != 0); }
    for (const auto& band : trim.bands)
    {
        Dab(b, uBlue); const int n = (int)band[0].size() - 1;
        b.Surface(n, 2, [&](float u, float v) { const float q = Min(Max(u, 0.0f), 1.0f) * (float)n; const int i = std::min((int)q, n - 1), j = v < 0.5f ? 0 : 1; const float g = Min(Max(2 * v - (float)j, 0.0f), 1.0f); return at.P(Mix(Mix(band[(size_t)j][(size_t)i], band[(size_t)j][(size_t)i + 1], q - (float)i), Mix(band[(size_t)j + 1][(size_t)i], band[(size_t)j + 1][(size_t)i + 1], q - (float)i), g)); },
                  [&](float u, float v) { return P2{ u * 0.7f, v * 0.025f }; }, [&](const V3&) { return at.N(V3(0, 0.2f, -1)); });
    }
    Set(b, pSeat, c.hide, at); Set(b, uBlue, c.blue, at); Set(b, pCase, c.casing, at); Set(b, pMetal, c.metal, at); Set(b, pDark, c.castor, at);
}

// ------------------------------------------------------------------- the room
// The picture's thin frame and the back of its panel, on the screen's own curve.
inline void ThinFrame(Builder& b, const Hall& h, float wide = 0.024f)
{
    const auto at = [&](float x, float y, float d) { if (!h.cyl.curved) return V3(x, y, d); const float R = h.cyl.radius, a = x / R; return V3((R - d) * std::sin(a), y, R - (R - d) * std::cos(a)); };
    const std::vector<P2> cut{ { 0.0f, 0.0f }, { 0.004f, 0.007f }, { wide - 0.004f, 0.007f }, { wide, 0.003f }, { wide, -0.045f }, { -0.03f, -0.047f } };
    const int n = h.cyl.curved ? 64 : 6; const float X = 0.5f * h.W, Y = 0.5f * h.H;
    Dab(b, pBlack);
    for (size_t k = 0; k + 1 < cut.size(); k++) for (int side = 0; side < 4; side++)
    {
        const P2 p = cut[k], q = cut[k + 1];
        const float sx = side == 1 ? 1.0f : -1.0f, sy = side == 2 ? 1.0f : -1.0f;
        const auto point = [&](float u, float v) { const float o = Mix(p.a, q.a, v), d = Mix(p.b, q.b, v), t = 2 * u - 1; return side < 2 ? at(sx * (X + o), t * (Y + o), d) : at(t * (X + o), sy * (Y + o), d); };
        b.Surface(side < 2 ? 6 : n, 1, point, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& w) { return k == 4 ? w - at(Min(Max(w.x, -X), X) * 0.98f, w.y, 0.3f) : k == 3 ? (side < 2 ? V3(sx, 0, 0) : V3(0, sy, 0)) : V3(0, 0, 1); });
    }
    b.Surface(n, 6, [&](float u, float v) { return at((2 * u - 1) * X, (2 * v - 1) * Y, -0.047f); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 0, -1); });
}
inline void Level(Builder& b, int paint, float x0, float x1, float z0, float z1, float y, float cell)
{
    if (x1 - x0 < 1e-3f || z1 - z0 < 1e-3f) return;
    Dab(b, paint);
    b.Surface(std::max(2, (int)((x1 - x0) / cell)), std::max(2, (int)((z1 - z0) / cell)), [&](float u, float v) { return V3(Mix(x0, x1, u), y, Mix(z0, z1, v)); }, [&](float u, float v) { return P2{ Mix(x0, x1, u), Mix(z0, z1, v) }; }, [&](const V3&) { return V3(0, 1, 0); });
}
inline void BuildStudio(Builder& b, const Hall& h)
{
    const StudioPlan s = PlanOf(h); const float C = h.cornice, cell = 0.15f;
    for (int side = -1; side <= 1; side += 2) Flat(b, pWall, SideWall(h, side), h.zF, h.zB, h.floor - 0.02f, C + 0.005f, 0, cell);
    Flat(b, pWall, RearWall(h), -h.hw, h.hw, h.floor - 0.02f, C + 0.005f, 0, cell); Flat(b, pWall, FrontWall(h), -h.hw, h.hw, h.floor - 0.02f, C + 0.005f, 0, cell);
    LevelPane(b, pCeiling, -h.hw, h.hw, h.zF, h.zB, C, cell);
    // The floor, and the viewer's level of it when a large screen reaches below the chair.
    Level(b, uFloor, -h.hw, h.hw, h.zF, s.step ? s.edge + 0.01f : h.zB, h.floor, cell);
    const auto skirt = [&](float z0, float z1, float y) { for (int side = -1; side <= 1; side += 2) Boxed(b, pDark, SideWall(h, side), z0, z1, y - 0.01f, y + 0.085f, 0, 0.012f, 0.3f); };
    if (s.step)
    {
        const Frame f{ V3(0, 0, s.edge), V3(1, 0, 0), V3(0, 0, -1) };
        Level(b, uFloor, -h.hw, h.hw, s.edge - 0.02f, h.zB, h.t0, cell);
        Flat(b, uStep, f, -h.hw, h.hw, h.floor - 0.01f, h.t0, 0, cell);
        Boxed(b, pTrim, f, -h.hw, h.hw, Max(h.t0 - 0.016f, h.floor), h.t0 + 0.002f, -0.02f, 0.022f, 0.3f);
        if (h.t0 - h.floor > 0.06f) { Dab(b, pLine2); b.Tube({ V3(-h.hw + 0.02f, h.t0 - 0.026f, s.edge - 0.009f), V3(0, h.t0 - 0.026f, s.edge - 0.009f), V3(h.hw - 0.02f, h.t0 - 0.026f, s.edge - 0.009f) }, false, 0.006f, 8); }
        skirt(h.zF, s.edge, h.floor); skirt(s.edge, h.zB, h.t0);
    }
    else skirt(h.zF, h.zB, h.floor);
    Boxed(b, pDark, FrontWall(h), -h.hw, h.hw, h.floor - 0.01f, h.floor + 0.085f, 0, 0.012f, 0.3f); Boxed(b, pDark, RearWall(h), -h.hw, h.hw, h.t0 - 0.01f, h.t0 + 0.085f, 0, 0.012f, 0.3f);
    ScreenSurface(b, h); ThinFrame(b, h);
    // The ceiling's LEDs and downlights.
    Dab(b, pLine); b.Tube(LedPath(h), true, 0.012f, 10);
    const StudioLamps q = LampsOf(h);
    for (int k = 0; k < q.n; k++) for (int e = -1; e <= 1; e += 2) Downlight(b, V3((float)e * q.x, C - 0.001f, q.z + (float)k * q.pitch), pLampA, pTrim, 0.055f);
    // The pipes, held by clips.
    for (int e = -1; e <= 1; e += 2) for (float o : { -kPipeOff, kPipeOff })
    {
        const std::vector<V3> p = PipePath(h, e, o); Dab(b, pLine2); b.Tube(p, false, kPipeR, 12);
        float run = 0, next = 0.42f;
        for (size_t k = 0; k + 1 < p.size(); k++)
        {
            const float len = Len(p[k + 1] - p[k]); const V3 d = Norm(p[k + 1] - p[k]);
            while (next <= run + len) 
            {
                if (len > 0.25f)
                {
                    const V3 c = Mix(p[k], p[k + 1], Min(Max((next - run) / len, 0.10f), 0.90f)), n = std::fabs(c.x) > h.hw - 0.09f && c.z > h.zF + 0.09f ? V3((float)-e, 0, 0) : V3(0, 0, 1);
                    Dab(b, pDark); b.Tube({ c - d * 0.013f, c + d * 0.013f }, false, kPipeR + 0.0055f, 12);
                    for (float t : { -0.013f, 0.013f }) { Dab(b, pDark); LatheOn(b, c + d * t, d * (t < 0 ? -1.0f : 1.0f), { { kPipeR + 0.0055f, 0.0f }, { kPipeR - 0.001f, 0.0008f } }, 12); }
                    Bar(b, pDark, c - n * (kPipeOff + 0.002f), c - n * (kPipeR + 0.002f), 0.014f, 0.020f, d);
                }
                next += 0.9f;
            }
            run += len;
        }
        Dab(b, pDark); LatheOn(b, p.front() - V3(0, 0, 0.012f), V3(0, 0, 1), { { kPipeR + 0.004f, 0.0f }, { kPipeR + 0.004f, 0.030f }, { 0.001f, 0.032f } }, 12);
        Bar(b, pDark, p.front() + V3((float)e * kPipeOff, 0, 0.008f), p.front() + V3((float)e * kPipeR, 0, 0.008f), 0.014f, 0.018f, V3(0, 0, 1));
        Dab(b, pDark); LatheOn(b, V3(p.back().x, h.cornice, p.back().z), V3(0, -1, 0), { { 0.026f, 0.0f }, { 0.026f, 0.010f }, { kPipeR + 0.001f, 0.014f } }, 16);
    }
    if (!s.chair) return;
    // The mat and the chair.
    const float cx = h.cx, front = Min(1.28f, h.z0 - Max(s.step ? s.edge + 0.03f : h.zF, h.sag) - 0.10f), rear = Min(1.02f, h.zB - h.z0 - 0.15f), X = Min(1.35f, h.hw - std::fabs(cx) - 0.15f), Z = 0.5f * (front + rear), mz = h.z0 + 0.5f * (rear - front), y = h.t0;
    if (front > 0.45f && X > 0.5f)
    {
        const auto outline = [&](float in) { std::vector<V3> p; const float r = 0.18f - in; for (int k = 0; k < 4; k++) for (int q2 = 0; q2 <= 8; q2++) { const float t = 0.5f * kPi * ((float)k + (float)q2 / 8); p.push_back(V3(cx + (k == 0 || k == 3 ? 1.0f : -1.0f) * (X - 0.18f) + r * std::cos(t), 0, mz + (k < 2 ? 1.0f : -1.0f) * (Z - 0.18f) + r * std::sin(t))); } return p; };
        const auto ribbon = [&](int paint, float in0, float in1, float y0, float y1)
        {
            const std::vector<V3> a = outline(in0), e = outline(in1); const size_t n = a.size(); Dab(b, paint);
            std::vector<uint32_t> id; for (size_t k = 0; k <= n; k++) { const V3 p = a[k % n], q2 = e[k % n]; id.push_back(b.Add(V3(p.x, y0, p.z), V3(0, 1, 0), p.x, p.z)); id.push_back(b.Add(V3(q2.x, y1, q2.z), V3(0, 1, 0), q2.x, q2.z)); }
            for (size_t k = 0; k < n; k++) b.Quad(id[2 * k], id[2 * k + 1], id[2 * k + 3], id[2 * k + 2]);
        };
        ribbon(pCarpet, 0.0f, 0.004f, y - 0.002f, y + 0.007f); ribbon(pCarpet, 0.004f, 0.026f, y + 0.007f, y + 0.007f); ribbon(uEdge, 0.026f, 0.038f, y + 0.0072f, y + 0.0072f);
        // Its field: a fine grid under the chair, whose shade lies on it.
        const float R = 0.18f - 0.038f, hx = X - 0.038f, hz = Z - 0.038f; const int nx = std::max(8, (int)(2 * hx / 0.055f)), nz = std::max(8, (int)(2 * hz / 0.055f));
        Dab(b, pCarpet);
        const auto field = [&](float u, float v) { const float zz = (2 * v - 1) * hz, in = Max(std::fabs(zz) - (hz - R), 0.0f), w = hx - R + std::sqrt(Max(R * R - in * in, 0.0f)); return V3(cx + (2 * u - 1) * w, y + 0.007f, mz + zz); };
        b.Surface(nx, nz, field, [&](float u, float v) { const V3 p = field(u, v); return P2{ p.x, p.z }; }, [&](const V3&) { return V3(0, 1, 0); });
    }
    BuildChair(b, { V3(cx, y + 0.008f, h.z0), V3(-1, 0, 0), V3(0, 1, 0), V3(0, 0, -1) });
}
inline void StudioSeat(const SeatKit&) {}
inline Texel PlainTexel(float, float) { Texel t; t.colour = V3(.5f, .5f, .5f); t.gloss = 0.5f; t.height = 0.5f; return t; }
} // namespace lux
