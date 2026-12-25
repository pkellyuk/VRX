#pragma once

// The lounge (XHALLS.md): a salon (room_salon.h) with one big corner sofa instead of rows, the
// viewer on it, wherever the Distance slider puts them (room.h RoomSitsFree). Brown velvet and
// timber round a starry ceiling with a violet cove, red-lit curtains beside the screen over a low
// wooden stage, a stone fireplace, a bookcase, plants, candles.
// Nothing between the viewer and the screen stands higher than Clear() allows.

namespace lux
{
enum LoungePaint { oFloor = pFirst, oBeam, oSofa, oCream, oWine, oKnit, oRug, oStoneA, oStoneB, oStoneC, oSlab, oGrout, oSoot, oCoal, oStar, oRed, oRedCloth, oBrass, oCopper, oLeafA, oLeafB, oStem, oPot, oBookA, oBookB, oBookC, oPage, oGlass, oCorn, oShade };
inline Look LoungeLook()
{
    std::vector<Paint> p((size_t)oShade + 1);
    p[pBlack] = Matt(V3(.006f, .006f, .006f), 0.4f); p[pCarpet] = Matt(V3(.02f, .012f, .010f), 0.2f); p[pSeat] = Made(Tweed, V3(.170f, .124f, .096f), 0.10f, 0.40f, -1, 3.6f); p[pNosing] = LightOf(V3(1, .5f, .14f)); p[pStep] = p[pNosing];
    p[pCase] = Made(Grained, V3(.040f, .0205f, .0125f), 0.50f); p[pWall] = Matt(V3(.050f, .0290f, .0205f), 0.30f, 0.12f); p[pCeiling] = Matt(V3(.080f, .046f, .029f), 0.18f); p[pMetal] = MetalOf(V3(.42f, .27f, .13f), 0.62f); p[pDark] = MetalOf(V3(.085f, .066f, .052f), 0.52f);
    p[pWaxen] = Made(Waxen, V3(.66f, .50f, .31f)); p[pWaxen].emit = V3(2.3f, 1.02f, .27f); p[pFlame] = LightOf(V3(8, 3.5f, .85f), Flaming); p[pLampA] = LightOf(V3(6.0f, 2.55f, .62f), PaperLit); p[pLampB] = LightOf(V3(3.0f, 1.9f, .95f)); p[pLine] = LightOf(V3(1.25f, .42f, 3.6f)); p[pLine2] = p[pLine];
    p[pCloth] = Made(Fabric, V3(.036f, .0165f, .0115f), 0.22f, 0.55f); p[pCloth2] = p[pCloth]; p[pStone] = Made(Carven, V3(.24f, .19f, .15f), 0.34f); p[pWood] = Made(Grained, V3(.082f, .036f, .0180f), 0.62f); p[pTrim] = MetalOf(V3(.30f, .20f, .11f), 0.60f); p[pEmblem] = p[pMetal];
    p[oFloor] = Made(Grained, V3(.066f, .030f, .0165f), 0.70f); p[oBeam] = Made(Grained, V3(.125f, .056f, .0265f), 0.46f); p[oSofa] = p[pSeat]; p[oCream] = Made(Tweed, V3(.560f, .405f, .240f), 0.10f, 0.35f, -1, 2.6f); p[oWine] = Made(Fabric, V3(.085f, .0050f, .0095f), 0.26f, 0.72f);
    p[oKnit] = Matt(V3(.60f, .485f, .350f), 0.10f, 0.55f); p[oRug] = Made(Furry, V3(.200f, .128f, .118f), 0.06f, 0.35f);
    p[oStoneA] = Made(Carven, V3(.235f, .180f, .135f), 0.36f); p[oStoneB] = Made(Carven, V3(.185f, .150f, .122f), 0.34f); p[oStoneC] = Made(Carven, V3(.290f, .215f, .150f), 0.38f); p[oSlab] = Made(Carven, V3(.200f, .160f, .125f), 0.44f); p[pLine2] = Matt(V3(.020f, .013f, .085f), 0.2f); p[oGrout] = Matt(V3(.040f, .031f, .025f), 0.1f);
    p[oSoot] = Made(Carven, V3(.030f, .0205f, .0155f), 0.2f); p[oCoal] = LightOf(V3(3.4f, .62f, .045f), Flaming); p[oStar] = LightOf(V3(3.0f, 2.5f, 3.4f)); p[oRed] = LightOf(V3(5.0f, .22f, .06f)); p[oRedCloth] = Made(Fabric, V3(.115f, .0075f, .0075f), 0.26f, 0.70f);
    p[oBrass] = MetalOf(V3(.70f, .47f, .20f), 0.70f); p[oCopper] = MetalOf(V3(.66f, .34f, .19f), 0.72f); p[oLeafA] = Matt(V3(.052f, .125f, .0230f), 0.52f, 0.15f); p[oLeafB] = Matt(V3(.088f, .175f, .0330f), 0.50f, 0.15f); p[oStem] = Matt(V3(.050f, .075f, .020f), 0.3f); p[oPot] = Made(Carven, V3(.090f, .052f, .036f), 0.40f);
    p[oBookA] = Matt(V3(.140f, .034f, .026f), 0.35f); p[oBookB] = Matt(V3(.230f, .160f, .090f), 0.30f); p[oBookC] = Matt(V3(.040f, .044f, .046f), 0.35f); p[oPage] = Matt(V3(.52f, .43f, .30f), 0.1f); p[oGlass] = Matt(V3(.030f, .020f, .017f), 0.92f); p[oCorn] = Matt(V3(.74f, .60f, .34f), 0.15f, 0.2f);
    p[oShade] = LightOf(V3(3.6f, 1.50f, .34f), PaperLit);
    Look l = Basic(p);
    l.is[(size_t)Popcorn] = oCorn; l.is[(size_t)Clay] = pWood; l.is[(size_t)Copper] = oCopper;
    l.wall = V3(.030f, .0165f, .0105f); l.up = V3(.026f, .015f, .018f); l.down = V3(.020f, .010f, .007f); l.cove = V3(.40f, .12f, 1.0f); l.left = V3(.030f, .016f, .009f); l.right = V3(.36f, .115f, .030f);
    l.air = V3(.030f, .016f, .010f); l.thick = 0.006f; l.toe = 0.010f; l.gain = 1.32f; l.line = V3(1, .5f, .15f); l.edge = V3();
    return l;
}

// ------------------------------------------------------------------- where things are
struct LoungePlan
{
    float ez, L, slope;                 // the viewer, their floor, how steeply they look down to the foot of the picture
    float edge; bool step;              // their floor begins here, and is a step up
    float reach;                        // how far ahead of the viewer the sofa's sides come
    float stage;                        // the stage's top
    float fire, fireH, shelf0, shelf1;  // on the right wall: the fireplace's middle and half width, the bookcase
};
inline LoungePlan LoungeOf(const Hall& h)
{
    LoungePlan p; p.ez = h.z0; p.L = h.t0;
    p.slope = (0.5f * h.H + 0.06f + p.L + kRoomLoungeEye) / Max(p.ez - h.sag, 0.4f);
    p.step = h.t0 - h.floor > 0.02f;
    p.edge = p.step ? Min(Max(p.ez - kRoomLoungeEye / p.slope + 0.10f, Max(h.zF, h.sag) + 0.45f), p.ez - 0.40f) : h.zF;
    p.reach = Min(Max((kRoomLoungeEye - 0.74f) / p.slope, 0.12f), Min(1.05f, p.ez - p.edge - 0.10f));
    p.stage = h.floor + Min(0.24f, Max(h.bottom - 0.05f - h.floor, 0.06f));
    p.fireH = 0.92f; p.fire = Min(Max(p.ez - 0.95f, h.zF + 1.15f + p.fireH), h.zB - 0.35f - p.fireH);
    p.shelf1 = p.fire - p.fireH - 0.14f; p.shelf0 = Max(p.shelf1 - 1.25f, h.zF + 0.30f);
    return p;
}
// How high something may stand on the viewer's floor at z.
inline float Clear(const LoungePlan& p, float z) { return kRoomLoungeEye - (p.ez - z) * p.slope - 0.045f; }
inline float LoungeFloor(const Hall& h, float z) { const LoungePlan p = LoungeOf(h); return z >= p.edge ? p.L : h.floor; }
inline Tray LoungeTray(const Hall& h) { return { Min(h.hw - 0.95f, 3.4f), h.zF + 1.05f, h.zB - 0.85f, 0.30f }; }
inline std::vector<V3> LoungeSconces(const Hall& h)
{
    const LoungePlan p = LoungeOf(h); std::vector<V3> v; const float top = h.cornice - 0.20f;
    const auto y = [&](float z) { return Min(LoungeFloor(h, z) + 1.80f, top - 0.32f); };
    const int n = h.bays; for (int k = 0; k <= n; k++) { const float z = Min(Max(h.zF + 0.62f + (h.zB - h.zF - 1.0f) * (float)k / (float)n, h.zF + 0.5f), h.zB - 0.30f); v.push_back(V3(-h.hw + 0.10f, y(z), z)); }
    if (p.shelf0 > h.zF + 0.55f) v.push_back(V3(h.hw - 0.10f, y(p.shelf0 - 0.2f), Max(p.shelf0 - 0.24f, h.zF + 0.34f)));
    if (p.fire + p.fireH + 0.55f < h.zB) v.push_back(V3(h.hw - 0.10f, Min(p.L + 1.80f, top - 0.32f), p.fire + p.fireH + 0.34f));
    return v;
}
inline V3 LoungeTable(const Hall& h) { const LoungePlan p = LoungeOf(h); return V3(Max(h.cx - 2.42f, -h.hw + 0.42f), p.L, p.ez + 0.02f); }
static const float kTableH = 0.52f, kLampH = 0.60f;
inline V3 LoungeHearth(const Hall& h) { const LoungePlan p = LoungeOf(h); return V3(h.hw - 0.20f, p.L + 0.44f, p.fire); }
inline std::vector<V3> LoungeLanterns(const Hall& h)
{
    const LoungePlan p = LoungeOf(h); std::vector<V3> v;
    v.push_back(LoungeTable(h) + V3(-0.06f, kTableH, -0.17f)); v.push_back(V3(h.hw - 0.72f, p.L, p.fire + p.fireH + 0.10f)); 
    v.push_back(V3(0.5f * h.W + 0.98f, p.stage, h.zF + 0.26f)); v.push_back(V3(-0.5f * h.W - 0.98f, p.stage, h.zF + 0.26f));
    return v;
}
inline void LoungeLayout(Hall& h)
{
    SalonLayout(h, 0.30f);
    for (const V3& q : LoungeSconces(h)) if (h.lamps.size() < 9) h.lamps.push_back({ q + V3(q.x < 0 ? 0.03f : -0.03f, 0.0f, 0), 0.24f });
    h.lamps.push_back({ LoungeTable(h) + V3(0.03f, kTableH + 0.44f, 0.05f), 0.55f });
    for (const V3& q : LoungeLanterns(h)) h.lamps.push_back({ q + V3(0, 0.17f, 0), 0.10f });
    const V3 f = LoungeHearth(h);
    for (int k = 0; k < 6; k++) { const float t = (float)k / 5 - 0.5f; h.flames.push_back({ f + V3(-0.02f - 0.05f * (float)(k & 1), 0.075f, 0.50f * t), 0.15f - 0.05f * std::fabs(t), 0.44f - 0.36f * std::fabs(t) + 0.05f * (float)(k & 1) }); }
}

// ------------------------------------------------------------------- small makers
// (Grain runs along v: these turn a piece's texture so that it runs along the timber.)
inline void Turned(Builder& b, size_t from, float shift) { for (size_t k = from; k < b.mesh.v.size(); k++) { Vertex& x = b.mesh.v[k]; std::swap(x.u, x.v); x.u += shift; x.v += 0.37f * shift; } }
inline void Timbered(Builder& b, int paint, const V3& p, const V3& q, float w, float d, const V3& up = V3(0, 1, 0)) { const size_t n = b.mesh.v.size(); Bar(b, paint, p, q, w, d, up); Turned(b, n, 3.1f * std::fabs(p.x) + 1.7f * std::fabs(p.z) + p.y); }
inline void Plank(Builder& b, int paint, const Frame& f, float s0, float s1, float y0, float y1, float d0, float d1, bool along = true) { if (s1 - s0 < 1e-3f || y1 - y0 < 1e-3f) return; const size_t n = b.mesh.v.size(); Boxed(b, paint, f, s0, s1, y0, y1, d0, d1); if (along) Turned(b, n, 2.3f * y0 + s0); }
// Boards of a floor, laid across the room.
inline void Boards(Builder& b, const Hall& h, float x0, float x1, float z0, float z1, float y)
{
    LevelPane(b, pBlack, x0, x1, z0, z1, y - 0.004f, 0.6f);
    const float w = 0.135f; const int n = std::max(1, (int)std::ceil((z1 - z0) / w));
    for (int k = 0; k < n; k++)
    {
        const float a = z0 + w * (float)k + 0.0015f, e = Min(z0 + w * (float)(k + 1) - 0.0015f, z1); if (e - a < 0.01f) continue;
        const uint32_t id = Hash((uint32_t)k, (uint32_t)(int)(z0 * 100 + 5000), 6101); float x = x0 - 1.6f * Hash01(id, 1);
        for (int q = 0; x < x1; q++)
        {
            const float l = 1.1f + 1.0f * Hash01(id, q, 2), p0 = Max(x, x0), p1 = Min(x + l - 0.002f, x1); x += l; if (p1 - p0 < 0.01f) continue;
            const float s = 11 * Hash01(id, q, 3); Dab(b, oFloor);
            b.Surface(std::max(1, (int)((p1 - p0) / 0.16f)), 1, [&](float u, float v) { return V3(Mix(p0, p1, u), y, Mix(a, e, v)); }, [&](float u, float v) { return P2{ v * w + s, Mix(p0, p1, u) + s }; }, [&](const V3&) { return V3(0, 1, 0); });
        }
    }
    (void)h;
}
// One rough stone of a wall.
inline void RoughStone(Builder& b, const Frame& f, float s0, float s1, float y0, float y1, float d, float deep, uint32_t id, int paint = -1)
{
    if (s1 - s0 < 0.02f || y1 - y0 < 0.02f) return;
    const float pick = Hash01(id, 1); Dab(b, paint >= 0 ? paint : pick < 0.45f ? oStoneA : pick < 0.75f ? oStoneB : oStoneC);
    const float ms = 0.5f * (s0 + s1), my = 0.5f * (y0 + y1), hs = 0.5f * (s1 - s0), hy = 0.5f * (y1 - y0), out = deep * (0.62f + 0.38f * Hash01(id, 2)), tilt = 0.10f * (Hash01(id, 3) - 0.5f), lean = 0.10f * (Hash01(id, 4) - 0.5f), seed = 40 * Hash01(id, 5);
    const auto ease = [](float t) { const float a = std::fabs(t); return (t < 0 ? -1.0f : 1.0f) * (1 - std::pow(1 - a, 1.7f)); };
    b.Surface(std::max(7, (int)(hs / 0.0085f)), std::max(6, (int)(hy / 0.0075f)), [&](float u, float v)
    {
        const float a = ease(2 * u - 1), c = ease(2 * v - 1), corner = 1 - 0.10f * a * a * c * c;
        const float rim = std::pow(Max(1 - std::pow(std::fabs(a), 6.0f), 0.0f), 0.42f) * std::pow(Max(1 - std::pow(std::fabs(c), 6.0f), 0.0f), 0.42f);
        const V3 q(ms + a * hs, my + c * hy, seed); const float rough = 0.6f * (Fbm3(q * 13.0f, 3, 6103) - 0.5f) + 0.8f * (Fbm3(q * 34.0f, 3, 6105) - 0.5f) - 0.30f * Smooth(0.09f, 0.0f, std::fabs(Noise3(q * 11.0f, 6107) - 0.5f));
        return f.At(ms + hs * a * corner * (1 + lean * c) , my + hy * c * corner * (1 + tilt * a), d + rim * (out + 0.034f * rough));
    }, [&](float u, float v) { return P2{ Mix(s0, s1, u) + seed, Mix(y0, y1, v) }; }, [&](const V3&) { return f.n; });
}
inline void StoneCourses(Builder& b, const Frame& f, float s0, float s1, float y0, float y1, float d, float deep, uint32_t id, float tall = 0.135f)
{
    if (s1 - s0 < 0.05f || y1 - y0 < 0.03f) return;
    Flat(b, oGrout, f, s0, s1, y0, y1, d + 0.004f);
    const int rows = std::max(1, (int)std::lround((y1 - y0) / tall)); std::vector<float> y{ y0 }; float sum = 0; std::vector<float> w; for (int k = 0; k < rows; k++) { w.push_back(0.75f + 0.5f * Hash01(id, k, 11)); sum += w.back(); }
    for (int k = 0; k < rows; k++) y.push_back(y.back() + (y1 - y0) * w[(size_t)k] / sum);
    for (int k = 0; k < rows; k++)
    {
        std::vector<float> c; float all = 0; const float want = tall * 1.95f; const int n = std::max(1, (int)std::lround((s1 - s0) / want + 0.8f * (Hash01(id, k, 12) - 0.5f)));
        for (int q = 0; q < n; q++) { c.push_back(0.55f + 0.9f * Hash01(id, k * 31 + q, 13)); all += c.back(); }
        float s = s0; for (int q = 0; q < n; q++) { const float e = s + (s1 - s0) * c[(size_t)q] / all; RoughStone(b, f, s + 0.005f, e - 0.005f, y[(size_t)k] + 0.005f, y[(size_t)k + 1] - 0.005f, d, deep, Hash(id, k * 31 + q, 14)); s = e; }
    }
}
// A heart-shaped leaf on its stalk at c.
inline void HeartLeaf(Builder& b, int paint, const V3& c, const V3& along, const V3& up, float l, float wide = 0.46f)
{
    static const float T[11] = { 0.0f, 0.03f, 0.09f, 0.18f, 0.30f, 0.43f, 0.56f, 0.69f, 0.81f, 0.92f, 1.0f }, W[11] = { 0.0f, 0.46f, 0.78f, 0.97f, 1.0f, 0.93f, 0.78f, 0.57f, 0.34f, 0.13f, 0.0f };
    const V3 a = Norm(along), s = Norm(Cross(a, up)), n = Norm(Cross(s, a)); b.mat = Painted; b.seed = (uint8_t)paint;
    const uint32_t base = (uint32_t)b.mesh.v.size();
    for (int k = 0; k < 11; k++)
    {
        const float t = T[k], w = W[k] * wide * l; const V3 m = c + a * (l * t * (1 - 0.10f * t)) - n * (0.26f * l * t * t); const V3 nn = Norm(n + a * (0.42f * t));
        b.Add(m + s * w + n * (0.20f * w) - a * (k > 0 && k < 4 ? 0.10f * l * (1 - (float)(k - 1) / 3) : 0.0f), Norm(nn - s * 0.30f), t, 1); b.Add(m, nn, t, 0); b.Add(m - s * w + n * (0.20f * w) - a * (k > 0 && k < 4 ? 0.10f * l * (1 - (float)(k - 1) / 3) : 0.0f), Norm(nn + s * 0.30f), t, 1);
    }
    for (uint32_t k = 0; k < 10; k++) for (uint32_t q = 0; q < 2; q++) { const uint32_t e = base + 3 * k + q; b.Quad(e, e + 1, e + 4, e + 3); }
}
// A trailing stem from `from`: out along `out`, then down `l`.
inline void Vine(Builder& b, const V3& from, const V3& out, float over, float l, float leaf, uint32_t id)
{
    std::vector<V3> p; const V3 o = Norm(out), s = Norm(Cross(V3(0, 1, 0), o)); const float turn = 6.28f * Hash01(id, 1); const int n = std::max(6, (int)((over + l) / 0.05f));
    for (int k = 0; k <= n; k++) { const float t = (float)k / n, q = t * (over + l), e = over * (1 - std::exp(-q / Max(over, 0.02f))); p.push_back(from + o * e + V3(0, -(q - e) + 0.35f * over * std::exp(-std::pow((q - 0.6f * over) / Max(over, 0.02f), 2.0f)), 0) + s * (0.028f * std::sin(6 * q + turn)) + o * (0.018f * std::sin(8 * q + 2 * turn))); }
    Rod(b, oStem, p, 0.0028f, 5);
    Dab(b, oLeafA); float run = 0, next = 0.02f; int q = 0;
    for (size_t k = 0; k + 1 < p.size(); k++)
    {
        const float len = Len(p[k + 1] - p[k]);
        while (next <= run + len) { const V3 c = Mix(p[k], p[k + 1], (next - run) / len); const float a = turn + 2.4f * (float)q, z = leaf * (0.65f + 0.6f * Hash01(id, q, 2)) * (1 - 0.35f * next / (over + l)); const V3 side = o * std::cos(a) + s * std::sin(a), d = Norm(side + o * 0.45f + V3(0, -0.55f, 0)); Rod(b, oStem, { c, c + d * (0.35f * z) }, 0.0016f, 4); HeartLeaf(b, Hash01(id, q, 3) < 0.55f ? oLeafA : oLeafB, c + d * (0.35f * z), d + V3(0, -0.25f, 0), Norm(o + V3(0, 0.8f, 0)), z); next += 0.42f * leaf + 0.012f; q++; }
        run += len;
    }
}
// Leaves on stalks that lean out of a pot.
inline void Bush(Builder& b, const V3& at, int count, float tall, float spread, float leaf, uint32_t id)
{
    for (int k = 0; k < count; k++)
    {
        const float a = 2.4f * (float)k + Hash01(id, k, 1), r = std::sqrt((float)(k + 1) / (float)count), H = tall * (1.05f - 0.55f * r) * (0.8f + 0.35f * Hash01(id, k, 2)); const V3 o(std::cos(a), 0, std::sin(a)); std::vector<V3> p;
        for (int q = 0; q <= 7; q++) { const float t = (float)q / 7; p.push_back(at + o * (0.02f + spread * r * t * t) + V3(0, H * (1.35f * t - 0.35f * t * t), 0)); }
        Rod(b, oStem, p, 0.0035f, 5); HeartLeaf(b, k % 3 ? oLeafA : oLeafB, p.back(), o + V3(0, 0.25f - 0.6f * r, 0), V3(0, 1, 0) + o * 0.2f, leaf * (0.75f + 0.5f * Hash01(id, k, 3)));
    }
}
inline void FlowerPot(Builder& b, const V3& at, float r, float tall, int paint = oPot)
{
    Dab(b, paint); b.Lathe(at, { { 0.86f * r, tall - 0.02f }, { 0.94f * r, tall }, { 1.02f * r, tall }, { 1.04f * r, tall - 0.035f }, { 0.96f * r, tall - 0.045f }, { 0.74f * r, 0.012f }, { 0.70f * r, 0.0f } }, 28); Dab(b, oStem); b.Lathe(at, { { 0.001f, tall - 0.015f }, { 0.90f * r, tall - 0.025f } }, 16);
}
// A lantern of four posts round a candle.
inline void BoxLantern(Builder& b, const V3& at, float k, float turn)
{
    const float c = std::cos(turn), s = std::sin(turn), w = 0.085f * k, H = 0.255f * k; const auto put = [&](const V3& p) { return at + V3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c); };
    const auto pad = [&](int paint, const V3& m, const V3& half, float r) { Dab(b, paint); b.Cushion(half, r, 0, 2, [&](const V3& p) { return put(m + p); }); };
    pad(pDark, V3(0, 0.014f * k, 0), V3(w + 0.012f * k, 0.014f * k, w + 0.012f * k), 0.004f * k); pad(pDark, V3(0, H, 0), V3(w + 0.014f * k, 0.011f * k, w + 0.014f * k), 0.004f * k);
    for (int q = 0; q < 4; q++) { const float x = q & 1 ? w : -w, z = q & 2 ? w : -w; pad(pDark, V3(x, 0.5f * H, z), V3(0.0065f * k, 0.5f * H, 0.0065f * k), 0.002f * k); }
    for (int q = 0; q < 4; q++) { const V3 m = q < 2 ? V3(0, 0, q ? w : -w) : V3(q == 2 ? w : -w, 0, 0); pad(pDark, m + V3(0, 0.050f * k, 0), q < 2 ? V3(w, 0.004f * k, 0.004f * k) : V3(0.004f * k, 0.004f * k, w), 0.0015f * k); }
    Dab(b, pDark); std::vector<V3> hoop; for (int q = 0; q <= 14; q++) { const float a = kPi * (float)q / 14; hoop.push_back(put(V3(0.055f * k * std::cos(a), H + 0.062f * k + 0.075f * k * std::sin(a), 0))); }
    b.Tube(hoop, false, 0.0042f * k, 6); b.Lathe(at + V3(0, H + 0.010f * k, 0), { { 0.020f * k, 0.055f * k }, { 0.030f * k, 0.040f * k }, { 0.066f * k, 0.012f * k }, { 0.090f * k, 0.0f } }, 4);
    WaxCandle(b, at + V3(0, 0.028f * k, 0), 0.040f * k, 0.105f * k);
}
// A squashy cushion: `at` its middle, x across, y up it, z out of its face.
inline void Pillow(Builder& b, int paint, const Placed& at, float half, float fat, uint32_t id, bool quilted = false)
{
    for (int side = -1; side <= 1; side += 2)
    {
        Dab(b, paint); const float sd = (float)side;
        b.Surface(26, 26, [&](float u, float v)
        {
            const float x = std::sin(0.5f * kPi * (2 * u - 1)), y = std::sin(0.5f * kPi * (2 * v - 1)), k = Max(1 - x * x, 0.0f) * Max(1 - y * y, 0.0f);
            const float px = half * x * (1 - 0.085f * (1 - y * y)), py = half * y * (1 - 0.085f * (1 - x * x));
            float z = fat * std::pow(k, 0.40f); const float w = Smooth(0.0f, 0.4f, k);
            z += fat * 0.13f * w * (Noise3(V3(3.1f * x + 7, 3.1f * y, sd), id) - 0.5f) - fat * 0.10f * (1 - w) * std::fabs(std::sin(9 * x + 5 * y));
            if (quilted) z -= fat * 0.050f * w * Max(std::pow(std::fabs(std::cos(7.5f * (x + y))), 14.0f), std::pow(std::fabs(std::cos(7.5f * (x - y))), 14.0f));
            return at.P(V3(px, py - 0.10f * half * (1 - y * y) * (y < 0 ? 0.6f : 0.0f), sd * z));
        }, [&](float u, float v) { return P2{ half * 2 * u, half * 2 * v }; }, [&](const V3&) { return at.N(V3(0, 0, sd)); });
    }
}
// A chunky knit along a path: columns of stitches.
inline void Knitted(Builder& b, const std::vector<V3>& path, const V3& across, float width, uint32_t id)
{
    std::vector<V3> p = Through(path, 0.012f); float total = 0; std::vector<float> run{ 0 }; for (size_t k = 1; k < p.size(); k++) { total += Len(p[k] - p[k - 1]); run.push_back(total); }
    const auto at = [&](float s, V3& dir) { size_t k = 1; while (k + 1 < p.size() && run[k] < s) k++; dir = Norm(p[k] - p[k - 1]); return Mix(p[k - 1], p[k], Sat((s - run[k - 1]) / Max(run[k] - run[k - 1], 1e-5f))); };
    const int cols = std::max(2, (int)std::lround(width / 0.072f)); const float cw = width / (float)cols, st = 0.047f; const V3 side = Norm(across);
    Dab(b, oKnit);
    for (int c = 0; c < cols; c++)
    {
        const float end = total * (0.93f + 0.07f * Hash01(id, c, 1)); const int n = (int)(end / st);
        for (int k = 0; k < n; k++) for (int e = -1; e <= 1; e += 2)
        {
            V3 d; const float s = ((float)k + 0.5f) * st; const V3 m = at(s, d), out = Norm(Cross(side, d)), o = m + side * (((float)c + 0.5f - 0.5f * (float)cols) * cw + (float)e * 0.235f * cw + 0.012f * std::sin(5 * s + 2.0f * Hash01(id, 7))) + out * (0.012f + 0.010f * std::sin(9.0f * ((float)c / (float)cols) * 2 + 3 * s));
            const V3 along = Norm(d + side * ((float)-e * 0.55f)), w = Norm(Cross(along, out)); const uint32_t base = (uint32_t)b.mesh.v.size(); const float len = 0.040f, fat = 0.0180f;
            for (int j = 0; j <= 5; j++) for (int i = 0; i <= 7; i++) { const float a = kPi * (float)j / 5, g = 2 * kPi * (float)i / 7, r = std::sin(a); const V3 nn = w * (r * std::cos(g)) + out * (r * std::sin(g)); b.Add(o + along * (-len * std::cos(a)) + nn * fat, Norm(nn + along * (-0.45f * std::cos(a))), 0.05f * (float)i, s); }
            for (uint32_t j = 0; j < 5; j++) for (uint32_t i = 0; i < 7; i++) { const uint32_t q = base + j * 8 + i; b.Quad(q, q + 1, q + 9, q + 8); }
        }
    }
}
// A rug of long pile: tufts that borrow the light of the ground under them.
inline void Shaggy(Builder& b, float x0, float x1, float z0, float z1, float y)
{
    if (x1 - x0 < 0.3f || z1 - z0 < 0.3f) return;
    const float cell = 0.085f; const int nx = std::max(2, (int)((x1 - x0) / cell)), nz = std::max(2, (int)((z1 - z0) / cell)); Dab(b, oRug); const uint32_t base = (uint32_t)b.mesh.v.size();
    // (Points over the pile, in no triangle: down among the tufts some would see nothing but tuft.)
    for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) b.Add(V3(Mix(x0, x1, (float)i / (float)nx), y + 0.055f, Mix(z0, z1, (float)j / (float)nz)), V3(0, 1, 0), 0.5f, 0.3f);
    const uint32_t under = (uint32_t)b.mesh.v.size();
    b.Surface(nx, nz, [&](float u, float v) { return V3(Mix(x0, x1, u), y + 0.012f, Mix(z0, z1, v)); }, [&](float, float) { return P2{ 0.5f, 0.30f }; }, [&](const V3&) { return V3(0, 1, 0); });
    for (uint32_t k = under; k < (uint32_t)b.mesh.v.size(); k++) { const V3 q = b.mesh.v[k].p; b.mesh.like.push_back({ k, base + (uint32_t)std::lround((q.z - z0) / (z1 - z0) * (float)nz) * (uint32_t)(nx + 1) + (uint32_t)std::lround((q.x - x0) / (x1 - x0) * (float)nx) }); }
    const float gap = 0.0235f; const int mx = (int)((x1 - x0) / gap), mz = (int)((z1 - z0) / gap);
    for (int j = 0; j <= mz; j++) for (int i = 0; i <= mx; i++)
    {
        const uint32_t id = Hash((uint32_t)i, (uint32_t)j, 6211); const float x = Mix(x0, x1, Sat(((float)i + 0.8f * (Hash01(id, 1) - 0.5f)) / (float)mx)), z = Mix(z0, z1, Sat(((float)j + 0.8f * (Hash01(id, 2) - 0.5f)) / (float)mz));
        const float a = 6.28f * Fbm3(V3(1.6f * x, 0, 1.6f * z), 2, 6213) * 2 + 1.6f * (Hash01(id, 3) - 0.5f), tone = Hash01(id, 4), l = 0.027f + 0.012f * Hash01(id, 5); const V3 lean(std::cos(a), 0, std::sin(a)), s(-lean.z, 0, lean.x), foot(x, y + 0.004f, z), tip = foot + lean * (0.75f * l) + V3(0, l, 0);
        const uint32_t from = base + (uint32_t)std::min((int)((z - z0) / (z1 - z0) * (float)nz + 0.5f), nz) * (uint32_t)(nx + 1) + (uint32_t)std::min((int)((x - x0) / (x1 - x0) * (float)nx + 0.5f), nx);
        const uint32_t k = b.Add(foot - s * 0.0070f, Norm(V3(0, 1, 0) - s * 0.5f), tone, 0.12f); b.Add(foot + s * 0.0070f, Norm(V3(0, 1, 0) + s * 0.5f), tone, 0.12f); b.Add(tip + s * 0.0040f, Norm(V3(0, 1, 0) + s * 0.35f + lean * 0.3f), tone, 1); b.Add(tip - s * 0.0040f, Norm(V3(0, 1, 0) - s * 0.35f + lean * 0.3f), tone, 1); b.Quad(k, k + 1, k + 2, k + 3);
        for (uint32_t q = 0; q < 4; q++) b.mesh.like.push_back({ k + q, from });
    }
}
// Books on a shelf from s0 to s1, their backs at depth d; some lie on their sides.
inline void ShelfOfBooks(Builder& b, const Frame& f, float s0, float s1, float y, float room, float d, uint32_t id)
{
    float s = s0; for (int k = 0; s < s1 - 0.03f && k < 60; k++)
    {
        const uint32_t q = Hash(id, k, 6221);
        if (Hash01(q, 1) < 0.10f && s1 - s > 0.24f) { float yy = y; for (int j = 0; j < 4 && yy - y < 0.6f * room; j++) { const float t = 0.024f + 0.020f * Hash01(q, j, 2), w = 0.19f + 0.03f * Hash01(q, j, 3); Boxed(b, oBookA + (int)(3 * Hash01(q, j, 4)), f, s + 0.005f, s + w, yy, yy + t, d - 0.15f, d - 0.012f * Hash01(q, j, 5), 0.3f); yy += t + 0.001f; } s += 0.235f; continue; }
        const float w = Min(0.018f + 0.026f * Hash01(q, 6), s1 - s), t = Min(0.17f + 0.085f * Hash01(q, 7), room - 0.02f), e = d - 0.018f * Hash01(q, 8); const int paint = oBookA + (int)(3 * Hash01(q, 9));
        Boxed(b, paint, f, s, s + w - 0.0015f, y, y + t, d - 0.15f, e, 0.3f); if (w > 0.022f) for (float g : { 0.16f, 0.82f }) Boxed(b, oBrass, f, s + 0.001f, s + w - 0.0025f, y + g * t, y + g * t + 0.004f, e - 0.002f, e + 0.0008f, 0.3f);
        s += w;
    }
}
inline void Vase(Builder& b, const V3& at, float k, int kind)
{
    Dab(b, oGlass); if (kind == 0) b.Lathe(at, { { 0.012f * k, 0.200f * k }, { 0.016f * k, 0.205f * k }, { 0.014f * k, 0.150f * k }, { 0.020f * k, 0.110f * k }, { 0.048f * k, 0.060f * k }, { 0.050f * k, 0.035f * k }, { 0.036f * k, 0.0f } }, 24);
    else b.Lathe(at, { { 0.022f * k, 0.150f * k }, { 0.028f * k, 0.155f * k }, { 0.018f * k, 0.125f * k }, { 0.050f * k, 0.085f * k }, { 0.056f * k, 0.055f * k }, { 0.030f * k, 0.0f } }, 24);
}

// ------------------------------------------------------------------- the furniture
inline void LoungeSofa(Builder& b, const Hall& h)
{
    const LoungePlan p = LoungeOf(h); const auto S = [&](float x, float y, float z) { return V3(h.cx + x, p.L + y, p.ez + z); };
    const auto pad = [&](int paint, float x0, float x1, float y0, float y1, float z0, float z1, float round, float swell, int cuts = 7) { const V3 c = S(0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.5f * (z0 + z1)); Dab(b, paint); b.Cushion(V3(0.5f * (x1 - x0), 0.5f * (y1 - y0), 0.5f * (z1 - z0)), round, swell, cuts, [&](const V3& q) { return c + q; }); };
    const float F = -Min(0.47f, 0.66f / p.slope), R = Min(-p.reach, F), X = 1.92f, W = 0.98f; const float Rb = -p.reach; // (seat fronts, the sides' seats, the sides' backs)
    // The base, then the seats: three across, one long one down either side.
    pad(oSofa, -X + 0.02f, X - 0.02f, 0.05f, 0.25f, F + 0.03f, 0.66f, 0.03f, 0.004f); if (R < F - 0.06f) for (float e : { -1.0f, 1.0f }) pad(oSofa, Min(e * W, e * (X - 0.02f)), Max(e * W, e * (X - 0.02f)), 0.05f, 0.25f, R + 0.02f, F + 0.07f, 0.03f, 0.004f);
    for (int k = 0; k < 2; k++) pad(oSofa, -W + W * (float)k + 0.004f, -W + W * (float)(k + 1) - 0.004f, 0.245f, 0.425f, F, 0.34f, 0.065f, 0.018f, 8);
    for (float e : { -1.0f, 1.0f }) pad(oSofa, Min(e * W, e * (X - 0.22f)), Max(e * W, e * (X - 0.22f)), 0.245f, 0.425f, R, 0.34f, 0.065f, 0.018f, 8);
    // Backs all round, the rear one in two lengths.
    for (int k = 0; k < 2; k++) pad(oSofa, k ? 0.004f : -X - 0.03f, k ? X + 0.03f : -0.004f, 0.04f, 0.735f, 0.42f, 0.72f, 0.095f, 0.012f, 8);
    for (float e : { -1.0f, 1.0f }) pad(oSofa, Min(e * (X - 0.24f), e * (X + 0.03f)), Max(e * (X - 0.24f), e * (X + 0.03f)), 0.04f, 0.655f, Rb + 0.03f, 0.40f, 0.095f, 0.012f, 8);
    // Soft back cushions behind the viewer, piped.
    for (int k = 0; k < 2; k++) { const V3 c = S(k ? 0.50f : -0.50f, 0.605f, 0.335f); const float t = 0.20f; Dab(b, oSofa); b.Cushion(V3(0.475f, 0.200f, 0.085f), 0.070f, 0.040f, 8, [&](const V3& q) { return c + V3(q.x, q.y * std::cos(t) - q.z * std::sin(t), q.z * std::cos(t) + q.y * std::sin(t)); }); }
    for (float e : { -1.0f, 1.0f }) for (float z : { R + 0.10f, 0.60f }) { Dab(b, pWood); b.Lathe(S(e * (X - 0.10f), 0, z), { { 0.030f, 0.055f }, { 0.022f, 0.0f } }, 14); }
    // Cushions in both corners.
    const auto pillow = [&](int paint, float x, float y, float z, float yaw, float lean, float half, float fat, uint32_t id, bool q = false, float roll = 0) { const V3 f = Norm(V3(std::sin(yaw), std::sin(lean), -std::cos(yaw))); Placed a = Facing(S(x, y, z), f, 1.0f); const V3 rx = a.x * std::cos(roll) + a.y * std::sin(roll); a.y = a.y * std::cos(roll) - a.x * std::sin(roll); a.x = rx; Pillow(b, paint, a, half, fat, id, q); };
    pillow(oWine, -1.42f, 0.645f, 0.27f, 0.35f, 0.42f, 0.245f, 0.085f, 6301, false, 0.10f); pillow(oCream, -1.555f, 0.635f, -0.06f, 1.35f, 0.40f, 0.235f, 0.085f, 6302, true, -0.08f); pillow(oWine, -1.38f, 0.600f, 0.03f, 0.95f, 0.55f, 0.205f, 0.080f, 6303, false, 0.18f);
    pillow(oCream, 1.44f, 0.645f, 0.27f, -0.30f, 0.42f, 0.240f, 0.085f, 6304, true, -0.10f); pillow(oWine, 1.545f, 0.640f, -0.04f, -1.30f, 0.40f, 0.240f, 0.085f, 6305, false, 0.10f); pillow(oCream, 1.36f, 0.595f, 0.04f, -0.85f, 0.55f, 0.200f, 0.075f, 6306, true, -0.16f);
    // The throw over the right side: up from the seat, over the back, down outside.
    const float tz = Rb + (p.reach > 0.64f ? 0.42f : 0.29f);
    Knitted(b, { S(1.20f, 0.462f, tz - 0.03f), S(1.48f, 0.455f, tz - 0.02f), S(1.640f, 0.480f, tz), S(1.672f, 0.590f, tz), S(1.745f, 0.672f, tz), S(1.86f, 0.682f, tz), S(1.955f, 0.655f, tz + 0.01f), S(1.985f, 0.54f, tz + 0.01f), S(2.00f, 0.30f, tz + 0.02f), S(2.035f, 0.07f, tz + 0.03f) }, V3(0, 0, 1), 0.50f, 6310);
}
inline void Trunk(Builder& b, const Hall& h)
{
    const LoungePlan p = LoungeOf(h); const float back = -0.70f, deep = 0.52f, z0 = p.ez + back - deep, H = Min(0.38f, Clear(p, z0) - 0.01f);
    if (H < 0.16f || z0 < p.edge + 0.04f) return;
    const float X = 0.56f, cz = p.ez + back - 0.5f * deep, D = 0.5f * deep, body = 0.76f * H; const V3 c(h.cx, p.L + 0.030f, cz);
    const Frame faces[4] = { { c + V3(0, 0, D), V3(1, 0, 0), V3(0, 0, 1) }, { c - V3(0, 0, D), V3(-1, 0, 0), V3(0, 0, -1) }, { c + V3(X, 0, 0), V3(0, 0, -1), V3(1, 0, 0) }, { c - V3(X, 0, 0), V3(0, 0, 1), V3(-1, 0, 0) } };
    const float top = H - 0.030f;
    for (int k = 0; k < 4; k++)
    {
        const Frame& f = faces[k]; const float s = k < 2 ? X : D;
        Flat(b, pBlack, f, -s + 0.004f, s - 0.004f, 0, top - 0.006f, -0.006f);
        for (int q = 0; q < 3; q++) Plank(b, pWood, f, -s, s, body * (float)q / 3 + 0.0012f, body * (float)(q + 1) / 3 - 0.0012f, -0.02f, 0.0f);
        Plank(b, pWood, f, -s, s, body + 0.006f, top - 0.002f, -0.02f, 0.004f);
        // Bands, corners, nails; latches and a handle on the long sides.
        for (float y : { 0.0f, body - 0.026f, body + 0.010f }) Boxed(b, pDark, f, -s - 0.003f, s + 0.003f, y, y + 0.022f, -0.004f, 0.0058f, 0.2f);
        const int nails = (int)(2 * s / 0.075f); Dab(b, oBrass); for (int q = 0; q <= nails; q++) for (float y : { 0.011f, body - 0.015f, body + 0.021f }) Stud(b, f.At(Mix(-s + 0.02f, s - 0.02f, (float)q / nails), y, 0.0055f), f.n, 0.0055f);
        for (float e : { -1.0f, 1.0f }) for (int hi = 0; hi < 2; hi++) { const float y = hi ? body + 0.004f : 0.0f, t = hi ? top - body - 0.004f : 0.060f; Boxed(b, oBrass, f, Min(e * (s + 0.005f), e * (s - 0.055f)), Max(e * (s + 0.005f), e * (s - 0.055f)), y, y + t, -0.004f, 0.0080f, 0.2f); }
        if (k < 2) for (float x : { -0.30f, 0.0f, 0.30f }) { Boxed(b, oBrass, f, x - 0.026f, x + 0.026f, body - 0.060f, body + 0.050f, 0, 0.010f, 0.2f); Boxed(b, oBrass, f, x - 0.016f, x + 0.016f, body - 0.045f, body + 0.020f, 0.008f, 0.019f, 0.2f); Dab(b, oBrass); Stud(b, f.At(x, body - 0.022f, 0.018f), f.n, 0.010f); }
        else { std::vector<V3> r; for (int q = 0; q <= 14; q++) { const float a = kPi * (float)q / 14; r.push_back(f.At(0.070f * std::cos(a), 0.60f * body - 0.045f * std::sin(a), 0.010f + 0.016f * std::sin(a))); } Rod(b, pDark, r, 0.0075f, 7); }
    }
    const float y = c.y + top; LevelPane(b, pBlack, c.x - X + 0.005f, c.x + X - 0.005f, cz - D + 0.005f, cz + D - 0.005f, y - 0.004f, 0.3f);
    for (int q = 0; q < 5; q++) { const float a = Mix(-D, D, (float)q / 5) + 0.001f, e = Mix(-D, D, (float)(q + 1) / 5) - 0.001f; const size_t n = b.mesh.v.size(); Dab(b, pWood); b.Cushion(V3(X, 0.012f, 0.5f * (e - a)), 0.0035f, 0, 5, [&](const V3& r) { return V3(c.x, y, cz + 0.5f * (a + e)) + r; }); Turned(b, n, 1.7f * (float)q); }
    for (float e : { -1.0f, 1.0f }) { Dab(b, pDark); Block(b, V3(c.x + e * (X - 0.10f), y + 0.0125f, cz), V3(0.018f, 0.0025f, D + 0.002f), 0.0015f, 2); for (float g : { -1.0f, 1.0f }) { Dab(b, oBrass); Block(b, V3(c.x + e * (X - 0.028f), y + 0.010f, cz + g * (D - 0.028f)), V3(0.032f, 0.0055f, 0.032f), 0.003f, 2); } }
    // What stands on it, as high as the picture leaves room for.
    const float T = y + 0.012f, near_ = cz + 0.06f, room = Clear(p, near_ - 0.13f) - (T - p.L);
    if (room < 0.045f) return;
    const float k = Min(room / 0.165f, 1.0f); const V3 tray(c.x - 0.13f, T, near_);
    { Dab(b, pWood); b.Cushion(V3(0.205f, 0.006f, 0.135f), 0.004f, 0, 4, [&](const V3& q) { return tray + V3(q.x, 0.007f + q.y, q.z); }); std::vector<V3> r; for (int q = 0; q < 40; q++) { const float a = 2 * kPi * (float)q / 40, cs = std::cos(a), sn = std::sin(a); r.push_back(tray + V3(0.205f * (cs < 0 ? -1.0f : 1.0f) * std::pow(std::fabs(cs), 0.35f), 0.020f, 0.135f * (sn < 0 ? -1.0f : 1.0f) * std::pow(std::fabs(sn), 0.35f))); } Rod(b, pWood, r, 0.009f, 7, true); }
    const auto mug = [&](const V3& at, float turn) { const float m = 0.9f * k; Dab(b, oCopper); b.Lathe(at, { { 0.030f * m, 0.008f }, { 0.033f * m, 0.088f * m }, { 0.0375f * m, 0.092f * m }, { 0.0365f * m, 0.084f * m }, { 0.0355f * m, 0.030f * m }, { 0.0330f * m, 0.0f } }, 26); std::vector<V3> r; for (int q = 0; q <= 12; q++) { const float a = -0.5f * kPi + kPi * (float)q / 12; r.push_back(at + V3(std::cos(turn), 0, std::sin(turn)) * ((0.034f + 0.026f * std::cos(a)) * m) + V3(0, (0.046f + 0.026f * std::sin(a)) * m, 0)); } Rod(b, oCopper, r, 0.0042f * m, 7); Dab(b, pBlack); b.Lathe(at, { { 0.001f, 0.070f * m }, { 0.033f * m, 0.070f * m } }, 18); };
    mug(tray + V3(-0.125f, 0.013f, 0.02f), 2.4f); mug(tray + V3(-0.030f, 0.013f, -0.045f), 1.1f); WaxCandle(b, tray + V3(0.105f, 0.013f, 0.0f), 0.043f, Max(0.115f * k - 0.03f, 0.025f)); PopcornBowl(b, V3(c.x + 0.26f, T, near_ + 0.01f), Min(1.05f, room / 0.125f), Clay);
}
inline void LoungeSideTable(Builder& b, const Hall& h)
{
    const V3 t = LoungeTable(h); const float R = 0.275f;
    Dab(b, pCase); b.Lathe(t, { { R - 0.040f, kTableH - 0.03f }, { R - 0.040f, 0.02f } }, 40); Dab(b, pWood); b.Lathe(t, { { 0.001f, kTableH }, { R - 0.008f, kTableH }, { R, kTableH - 0.008f }, { R, kTableH - 0.026f }, { R - 0.010f, kTableH - 0.034f }, { R - 0.05f, kTableH - 0.036f } }, 48); b.Lathe(t, { { R - 0.03f, 0.035f }, { R - 0.012f, 0.030f }, { R - 0.012f, 0.0f } }, 48);
    for (int k = 0; k < 30; k++) { const float a = 2 * kPi * (float)k / 30; const V3 o(std::cos(a), 0, std::sin(a)); Timbered(b, k % 3 ? pWood : oBeam, t + o * (R - 0.034f) + V3(0, 0.03f, 0), t + o * (R - 0.034f) + V3(0, kTableH - 0.034f, 0), 0.036f, 0.026f, o); }
    // The lamp: slats round a stem, a linen shade.
    const V3 l = t + V3(0.03f, kTableH, 0.05f); Dab(b, pWood); b.Lathe(l, { { 0.001f, 0.300f }, { 0.030f, 0.298f }, { 0.052f, 0.285f }, { 0.055f, 0.270f }, { 0.036f, 0.255f }, { 0.058f, 0.235f }, { 0.060f, 0.222f }, { 0.050f, 0.215f } }, 28); b.Lathe(l, { { 0.050f, 0.045f }, { 0.074f, 0.036f }, { 0.080f, 0.018f }, { 0.080f, 0.0f } }, 28); Dab(b, pBlack); b.Lathe(l, { { 0.050f, 0.22f }, { 0.050f, 0.04f } }, 24);
    for (int k = 0; k < 14; k++) { const float a = 2 * kPi * (float)k / 14; const V3 o(std::cos(a), 0, std::sin(a)); Timbered(b, oBeam, l + o * 0.054f + V3(0, 0.042f, 0), l + o * 0.054f + V3(0, 0.220f, 0), 0.018f, 0.014f, o); }
    Rod(b, oBrass, { l + V3(0, 0.29f, 0), l + V3(0, 0.40f, 0), l + V3(0, 0.598f, 0) }, 0.005f, 8); Dab(b, oBrass); b.Lathe(l, { { 0.001f, 0.622f }, { 0.010f, 0.614f }, { 0.010f, 0.602f }, { 0.004f, 0.594f } }, 12);
    const float y0 = 0.335f, y1 = 0.575f, r0 = 0.205f, r1 = 0.142f;
    for (int in = 0; in < 2; in++) { Dab(b, oShade); b.Surface(56, 10, [&](float u, float v) { const float a = 2 * kPi * u, r = Mix(r0, r1, v) - 0.003f * (float)in; return l + V3(r * std::cos(a), Mix(y0, y1, v), r * std::sin(a)); }, [&](float u, float v) { return P2{ u * 1.2f, v }; }, [&](const V3& q) { const V3 d = q - l; return V3(d.x, 0.2f, d.z) * (in ? -1.0f : 1.0f); }); }
    for (int e = 0; e < 2; e++) { std::vector<V3> r; for (int k = 0; k < 48; k++) { const float a = 2 * kPi * (float)k / 48, q = e ? r1 : r0; r.push_back(l + V3(q * std::cos(a), e ? y1 : y0, q * std::sin(a))); } Rod(b, pWood, r, 0.0042f, 6, true); }
    BoxLantern(b, LoungeLanterns(h)[0], 0.95f, 0.35f); 
}

// ------------------------------------------------------------------- the walls
inline void Fireplace(Builder& b, const Hall& h)
{
    const LoungePlan p = LoungeOf(h); const float C = h.cornice, G = p.L, D = 0.38f, W = p.fireH, z = p.fire; const Frame f{ V3(h.hw - D, G, 0), V3(0, 0, 1), V3(-1, 0, 0) };
    const float ho = 0.42f, y0 = 0.42f, y1 = 1.00f, ym = 1.27f, Wu = 0.70f, top = C - G;
    const auto sides = [&](float w, float a, float e, uint32_t id) { for (float s : { -1.0f, 1.0f }) { const Frame q{ V3(h.hw - D, G, z + s * w), V3(1, 0, 0), V3(0, 0, s) }; StoneCourses(b, q, 0, D, a, e, 0, 0.030f, id + (s > 0 ? 1u : 0u)); } };
    // The base and its slab, the piers, stones on end over the opening, a course above.
    const Frame base{ V3(h.hw - D - 0.30f, G, 0), V3(0, 0, 1), V3(-1, 0, 0) };
    StoneCourses(b, base, z - W - 0.08f, z + W + 0.08f, 0, 0.36f, 0, 0.032f, 6401); for (float s : { -1.0f, 1.0f }) StoneCourses(b, { V3(h.hw - D - 0.30f, G, z + s * (W + 0.08f)), V3(1, 0, 0), V3(0, 0, s) }, 0, D + 0.30f, 0, 0.36f, 0, 0.030f, 6403);
    { const float x0 = h.hw - D - 0.37f, zw = W + 0.14f; for (int k = 0; k < 3; k++) { const float a = Mix(-zw, zw, (float)k / 3) + 0.002f, e = Mix(-zw, zw, (float)(k + 1) / 3) - 0.002f; Dab(b, oSlab); b.Cushion(V3(0.5f * (h.hw - 0.02f - x0), 0.030f, 0.5f * (e - a)), 0.012f, 0.002f, 7, [&](const V3& q) { return V3(0.5f * (h.hw - 0.02f + x0), G + 0.390f, z + 0.5f * (a + e)) + q; }, [&](const V3& q) { return 0.006f * (Noise3(q * 21.0f + V3((float)k * 5, 0, 0), 6405) - 0.5f); }); } }
    for (float s : { -1.0f, 1.0f }) StoneCourses(b, f, s < 0 ? z - W : z + ho, s < 0 ? z - ho : z + W, y0, y1, 0, 0.038f, 6410 + (s > 0 ? 1u : 0u));
    { Flat(b, oGrout, f, z - W, z + W, y1, ym, 0.004f); const int n = 9; for (int k = 0; k < n; k++) { const float t = 2 * ((float)k + 0.5f) / n - 1, m = z + t * W, w = W / n; RoughStone(b, f, m - w + 0.004f, m + w - 0.004f, y1 + 0.004f, ym - 0.045f - 0.05f * t * t, 0, 0.044f, Hash(6420, k)); } }
    sides(W, y0, ym, 6430);
    StoneCourses(b, f, z - Wu, z + Wu, ym + 0.07f, top, 0, 0.036f, 6440); sides(Wu, ym + 0.07f, top, 6450);
    for (float s : { -1.0f, 1.0f }) { Dab(b, oSlab); Block(b, V3(h.hw - 0.5f * D, G + ym + 0.075f, z + s * 0.5f * (W + Wu)), V3(0.5f * D, 0.012f, 0.5f * (W - Wu) + 0.01f), 0.006f, 3); }
    { const size_t n = b.mesh.v.size(); Dab(b, oBeam); b.Cushion(V3(0.5f * (D + 0.20f), 0.040f, W + 0.10f), 0.012f, 0.002f, 8, [&](const V3& q) { return V3(h.hw - 0.5f * (D + 0.20f), G + ym + 0.035f, z) + q; }, [&](const V3& q) { return 0.008f * (Noise3(V3(q.x * 30, q.y * 30, q.z * 5), 6461) - 0.5f); }); (void)n; }
    // The firebox: soot, an iron frame, a grate with logs and embers.
    { const float xb = h.hw - 0.03f, xf = h.hw - D + 0.012f; const Frame back{ V3(xb, G, 0), V3(0, 0, 1), V3(-1, 0, 0) }; Flat(b, oSoot, back, z - ho, z + ho, y0 - 0.02f, y1 + 0.01f, 0, 0.07f);
      for (float s : { -1.0f, 1.0f }) Flat(b, oSoot, { V3(xf, G, z + s * ho), V3(1, 0, 0), V3(0, 0, -s) }, 0, xb - xf, y0 - 0.02f, y1 + 0.01f, 0, 0.07f);
      Dab(b, oSoot); b.Surface(4, 10, [&](float u, float v) { return V3(Mix(xf, xb, u), G + y1, Mix(z - ho, z + ho, v)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, -1, 0); });
      Moulded(b, pDark, f, z - ho, z + ho, y0, y1, 0.030f, 0.050f); }
    const V3 c = LoungeHearth(h) - V3(0, 0.02f, 0);
    for (int k = 0; k < 9; k++) { const float zz = 0.60f * ((float)k / 8 - 0.5f); Rod(b, pDark, { c + V3(-0.13f, 0.075f, zz), c + V3(0.0f, 0.045f, zz), c + V3(0.12f, 0.055f, zz) }, 0.0075f, 6); } for (float x : { -0.11f, 0.10f }) { Rod(b, pDark, { c + V3(x, 0.048f, -0.33f), c + V3(x, 0.048f, 0.33f) }, 0.010f, 7); for (float e : { -0.32f, 0.32f }) { Dab(b, pDark); b.Lathe(c + V3(x, 0, e), { { 0.012f, 0.20f }, { 0.018f, 0.185f }, { 0.010f, 0.170f }, { 0.010f, 0.0f } }, 10); } }
    for (int k = 0; k < 34; k++) { const float r = 0.020f + 0.018f * Hash01(k, 6471); Dab(b, Hash01(k, 6472) < 0.55f ? oCoal : oSoot); const V3 m = c + V3(0.20f * (Hash01(k, 6473) - 0.5f), 0.060f + 0.012f * Hash01(k, 6474), 0.56f * (Hash01(k, 6475) - 0.5f)); b.Cushion(V3(r, 0.65f * r, r), 0.5f * r, 0, 1, [&](const V3& q) { return m + q; }); }
    const V3 logs[5][2] = { { V3(-0.05f, 0.105f, -0.29f), V3(-0.06f, 0.115f, 0.27f) }, { V3(0.06f, 0.110f, -0.26f), V3(0.05f, 0.105f, 0.30f) }, { V3(0.00f, 0.185f, -0.24f), V3(0.02f, 0.190f, 0.25f) }, { V3(-0.09f, 0.15f, -0.20f), V3(0.09f, 0.255f, 0.02f) }, { V3(-0.08f, 0.17f, 0.23f), V3(0.08f, 0.250f, 0.05f) } };
    for (int k = 0; k < 5; k++) { const V3 A = c + logs[k][0], E = c + logs[k][1], d = Norm(E - A), s = Norm(Cross(d, V3(0, 1, 0))), u2 = Cross(s, d); const float r = k < 3 ? 0.046f : 0.034f; Dab(b, oSoot); b.Surface(18, 14, [&](float u, float v) { const float a = 2 * kPi * u, q = r * (1 + 0.20f * (Noise3(V3(3 * std::cos(a), 3 * std::sin(a), 9 * v + 5 * (float)k), 6481) - 0.5f) + 0.05f * std::sin(9 * a)); return Mix(A, E, v) + s * (q * std::cos(a)) + u2 * (q * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& q) { return q - Mix(A, E, 0.5f) - d * Dot(q - Mix(A, E, 0.5f), d); }); for (int e = 0; e < 2; e++) { Dab(b, oCoal); LatheOn(b, e ? E : A, d * (e ? 1.0f : -1.0f), { { 0.92f * r, 0.0f }, { 0.001f, 0.004f } }, 12); } }
    // On the mantel, the hearth and the floor.
    const float My = G + ym + 0.075f, mx = h.hw - D - 0.07f; const auto candle = [&](float zz, float r, float t) { Dab(b, pDark); b.Lathe(V3(mx, My, z + zz), { { 0.001f, 0.007f }, { r + 0.014f, 0.007f }, { r + 0.018f, 0.011f }, { r + 0.016f, 0.0f } }, 18); WaxCandle(b, V3(mx, My + 0.007f, z + zz), r, t); };
    candle(-0.70f, 0.036f, 0.085f); candle(0.80f, 0.040f, 0.105f); Vase(b, V3(mx, My, z + 0.12f), 1.05f, 0); Vase(b, V3(mx + 0.02f, My, z + 0.30f), 0.95f, 1); Vase(b, V3(mx, My, z + 0.45f), 1.1f, 1); Vase(b, V3(mx + 0.03f, My, z + 0.58f), 0.85f, 0);
    { const V3 m(mx + 0.05f, My + 0.085f, z - 0.32f); Dab(b, pDark); b.Cushion(V3(0.010f, 0.085f, 0.065f), 0.004f, 0, 3, [&](const V3& q) { return m + V3(q.x + 0.18f * q.y, q.y, q.z); }); Dab(b, oPage); b.Cushion(V3(0.002f, 0.068f, 0.050f), 0.001f, 0, 2, [&](const V3& q) { return m + V3(-0.0105f + q.x + 0.18f * q.y, q.y, q.z); }); }
    for (float s : { -1.0f, 1.0f }) { const V3 q(h.hw - D - 0.17f, G + 0.42f, z + s * 0.66f); Dab(b, pDark); b.Lathe(q, { { 0.001f, 0.006f }, { 0.060f, 0.006f }, { 0.064f, 0.010f }, { 0.062f, 0.0f } }, 20); WaxCandle(b, q + V3(0, 0.006f, 0), 0.043f, 0.110f); }
    // Trailing from the mantel's end and the bookcase's head.
    const V3 pot(h.hw - D - 0.02f, My, z - W + 0.02f); FlowerPot(b, pot, 0.075f, 0.12f); Bush(b, pot + V3(0, 0.10f, 0), 26, 0.20f, 0.17f, 0.085f, 6491); for (int k = 0; k < 9; k++) { const float a = -1.35f * kPi + 0.13f * kPi * (float)k; Vine(b, pot + V3(0, 0.115f, 0), V3(std::sin(a) < 0 ? -0.8f : 0.1f - 0.6f * Hash01(k, 6493), 0, std::cos(a) * 0.9f - 0.35f), 0.13f + 0.06f * Hash01(k, 6494), 0.30f + 0.62f * Hash01(k, 6495), 0.078f, 6500 + (uint32_t)k); }
}
inline void Bookcase(Builder& b, const Hall& h)
{
    const LoungePlan p = LoungeOf(h); const float a = p.shelf0, e = p.shelf1; if (e - a < 0.42f) return;
    const Frame f = RightWall(h); const float G = Min(LoungeFloor(h, a), LoungeFloor(h, e)), foot = p.L + 0.10f, top = Min(h.cornice - 0.26f, p.L + 2.45f), d = 0.30f, t = 0.030f;
    Flat(b, pCase, f, a, e, G, top, 0.004f); Plank(b, pCase, f, a, a + t, G, top, 0, d, false); Plank(b, pCase, f, e - t, e, G, top, 0, d, false); Plank(b, pCase, f, a - 0.02f, e + 0.02f, top, top + 0.045f, 0, d + 0.025f); Plank(b, pCase, f, a, e, G, foot, 0, d - 0.01f);
    const int n = std::max(3, (int)std::lround((top - foot) / 0.42f)); const float gap = (top - foot) / (float)n;
    for (int k = 0; k < n; k++)
    {
        const float y = foot + gap * (float)k; Plank(b, pWood, f, a + t, e - t, y - 0.028f, y, 0, d - 0.004f);
        const float s0 = a + t + 0.015f, s1 = e - t - 0.015f, w = s1 - s0; const bool flip = k & 1; const float cut = Mix(s0, s1, flip ? 0.40f : 0.62f); if (w < 0.55f) { ShelfOfBooks(b, f, s0, s1, y, gap - 0.03f, d - 0.05f, 6601 + (uint32_t)k); continue; }
        ShelfOfBooks(b, f, flip ? cut : s0, flip ? s1 : cut, y, gap - 0.03f, d - 0.05f, 6601 + (uint32_t)k);
        const float m0 = flip ? s0 : cut + 0.03f, m1 = flip ? cut - 0.03f : s1, m = 0.5f * (m0 + m1); const V3 q = f.At(m, y, 0.17f);
        if (k % 4 == 1) { Dab(b, oPot); b.Lathe(q, { { 0.001f, 0.020f }, { 0.050f, 0.030f }, { 0.088f, 0.075f }, { 0.094f, 0.078f }, { 0.060f, 0.022f }, { 0.036f, 0.0f } }, 28); }
        else if (k % 4 == 3) { Vase(b, q + V3(0, 0, -0.07f), 1.05f, 0); Vase(b, q + V3(0, 0, 0.06f), 0.95f, 1); }
        else { for (int j = 0; j < 3; j++) Boxed(b, oBookA + (j + k) % 3, f, m - 0.105f + 0.006f * (float)j, m + 0.100f - 0.004f * (float)j, y + 0.032f * (float)j, y + 0.032f * (float)(j + 1) - 0.001f, 0.09f, 0.245f - 0.006f * (float)j, 0.3f); WaxCandle(b, q + V3(0, 0.096f, 0), 0.030f, 0.070f); }
    }
    const V3 pot = f.At(e - 0.20f, top + 0.045f, 0.17f); FlowerPot(b, pot, 0.070f, 0.10f); if (h.cornice - pot.y > 0.20f) { Bush(b, pot + V3(0, 0.08f, 0), 16, 0.11f, 0.13f, 0.065f, 6611); } for (int k = 0; k < 4; k++) Vine(b, pot + V3(0, 0.10f, 0), V3(-1, 0, 0.5f - 0.35f * (float)k), 0.17f, 0.25f + 0.40f * Hash01(k, 6612), 0.062f, 6620 + (uint32_t)k);
}
inline void Sconce(Builder& b, const V3& q)
{
    const float s = q.x < 0 ? 1.0f : -1.0f; Dab(b, pDark); LatheOn(b, q + V3(-s * 0.10f, -0.13f, 0), V3(s, 0, 0), { { 0.036f, 0.0f }, { 0.036f, 0.010f }, { 0.014f, 0.016f }, { 0.009f, 0.030f } }, 20); Rod(b, pDark, { q + V3(-s * 0.09f, -0.13f, 0), q + V3(-s * 0.03f, -0.145f, 0), q + V3(0, -0.135f, 0), q + V3(0, -0.10f, 0) }, 0.0075f, 8);
    Dab(b, pDark); b.Lathe(q, { { 0.052f, -0.088f }, { 0.056f, -0.096f }, { 0.050f, -0.106f }, { 0.012f, -0.116f } }, 24); b.Lathe(q, { { 0.046f, 0.118f }, { 0.052f, 0.116f }, { 0.052f, 0.104f } }, 24);
    Dab(b, pLampA); b.Surface(28, 8, [&](float u, float v) { const float a = 2 * kPi * u; return q + V3(0.047f * std::cos(a), Mix(-0.092f, 0.110f, v), 0.047f * std::sin(a)); }, [&](float u, float v) { return P2{ u * 0.3f, Mix(0.15f, 0.85f, v) }; }, [&](const V3& o) { return V3(o.x - q.x, 0, o.z - q.z); }); b.Lathe(q, { { 0.001f, 0.108f }, { 0.047f, 0.108f } }, 20);
}
inline void BuildLounge(Builder& b, const Hall& h)
{
    const LoungePlan p = LoungeOf(h); const Tray t = LoungeTray(h); const float C = h.cornice, top = C + t.deep, G = h.floor;
    SalonShell(b, h, pLine2, false); Flat(b, pWall, FrontWall(h), -h.hw, h.hw, G - 0.03f, C + 0.005f, 0, 0.115f);
    ScreenSurface(b, h); ThinFrame(b, h, 0.105f);
    // The floors: boards, a tall step between the two when the picture reaches lower than the sofa.
    Boards(b, h, -h.hw, h.hw, h.zF, p.step ? p.edge : h.zB, G);
    if (p.step)
    {
        const Frame f{ V3(0, 0, p.edge), V3(1, 0, 0), V3(0, 0, -1) }; const float drop = p.L - G; Boards(b, h, -h.hw, h.hw, p.edge, h.zB, p.L);
        const float room = p.edge - Max(h.zF + 0.40f, h.sag + 0.1f); const int n = std::max(0, std::min((int)std::ceil(drop / 0.22f) - 1, (int)(room / 0.26f)));
        for (int k = 0; k <= n; k++) { const float y1 = p.L - drop * (float)k / (float)(n + 1), y0 = p.L - drop * (float)(k + 1) / (float)(n + 1), d = 0.26f * (float)k; Plank(b, pCase, f, -h.hw, h.hw, y0 - 0.01f, y1 - 0.030f, d - 0.05f, d); const size_t from = b.mesh.v.size(); Boxed(b, pWood, f, -h.hw, h.hw, y1 - 0.032f, y1 + 0.0015f, d - 0.27f, d + 0.022f); Turned(b, from, (float)k); }
    }
    // The stage, boarded, with a lip.
    { const float d = 0.62f; const Frame f = FrontWall(h); if (Max(h.zF + d, h.sag) < p.edge + 5) { Plank(b, pCase, f, -h.hw, h.hw, G, p.stage - 0.030f, 0, d - 0.03f); Plank(b, pWood, f, -h.hw, h.hw, p.stage - 0.032f, p.stage, 0, d); } }
    // Curtains beside the picture, lit red from below; brown ones to the corners.
    {
        const Frame f = FrontWall(h); const float in = 0.5f * h.W + 0.15f, out = Min(in + 0.78f, h.hw - 0.12f), y1 = C - 0.04f;
        for (float e : { -1.0f, 1.0f }) { Drape(b, oRedCloth, f, Min(e * in, e * out), Max(e * in, e * out), p.stage + 0.01f, y1, 0.035f, -1, 0, 0.050f); if (h.hw - out > 0.18f) Drape(b, pCloth, f, Min(e * (out + 0.02f), e * (h.hw - 0.04f)), Max(e * (out + 0.02f), e * (h.hw - 0.04f)), p.stage + 0.01f, y1, 0.02f, -1, 0, 0.035f);
            const V3 q(e * 0.5f * (in + out), p.stage, h.zF + 0.27f); Dab(b, pDark); b.Lathe(q, { { 0.036f, 0.066f }, { 0.044f, 0.070f }, { 0.046f, 0.060f }, { 0.042f, 0.0f } }, 24); Dab(b, oRed); b.Lathe(q, { { 0.001f, 0.064f }, { 0.037f, 0.062f } }, 20); }
        Plank(b, pCase, f, -h.hw, h.hw, C - 0.13f, C, 0, 0.17f);
    }
    // Timber round the starry tray, and on to the walls.
    const float bw = 0.24f, bd = 0.26f, by = C - 0.06f, X = t.x + 0.5f * bw - 0.012f, Z0 = t.z0 - 0.5f * bw + 0.012f, Z1 = t.z1 + 0.5f * bw - 0.012f; const V3 up(0, 1, 0);
    for (float e : { -1.0f, 1.0f }) { Timbered(b, oBeam, V3(e * X, by, h.zF), V3(e * X, by, h.zB), bw, bd, up); for (float z : { Z0, Z1 }) Timbered(b, oBeam, V3(Min(e * (X + 0.5f * bw), e * h.hw), by + 0.012f, z), V3(Max(e * (X + 0.5f * bw), e * h.hw), by + 0.012f, z), bw * 0.9f, bd * 0.9f, up); }
    for (float z : { Z0, Z1 }) Timbered(b, oBeam, V3(-X + 0.5f * bw, by, z), V3(X - 0.5f * bw, by, z), bw, bd, up);
    Strip(b, LineOf(pLine, TrayPath(t, top - 0.004f, -0.035f), true, V3(0, -1, 0), 0.012f, 0.02f, 0.34f));
    { Dab(b, oStar); const int n = (int)(80 * 4 * t.x * (t.z1 - t.z0) / 4); for (int k = 0; k < n; k++) { const float x = (2 * Hash01(k, 6701) - 1) * (t.x - 0.10f), z = Mix(t.z0 + 0.10f, t.z1 - 0.10f, Hash01(k, 6703)), q = Hash01(k, 6705), r = q > 0.95f ? 0.0105f : q > 0.7f ? 0.0068f : 0.0042f; b.Lathe(V3(x, top - 0.002f, z), { { r, 0.0f }, { 0.0005f, -0.003f } }, 6); } }
    for (float e : { -1.0f, 1.0f }) { const float x = e * 0.5f * (X + 0.5f * bw + h.hw); for (int k = 0; k < 3; k++) Downlight(b, V3(x, C, Mix(Z0 + 0.35f, Z1 - 0.3f, (float)k / 2)), pLampB, pTrim, 0.045f); Downlight(b, V3(e * 0.5f * t.x, C, h.zF + 0.52f), pLampB, pTrim, 0.045f); } Downlight(b, V3(0, C, h.zF + 0.52f), pLampB, pTrim, 0.045f);
    // The left wall: long curtains between posts that hold the sconces.
    const std::vector<V3> lamps = LoungeSconces(h); const Frame L = LeftWall(h), R = RightWall(h), B = RearWall(h); float from = h.zF + 0.04f;
    for (const V3& q : lamps) { Sconce(b, q); if (q.x > 0) continue; const float y0 = Min(LoungeFloor(h, from), LoungeFloor(h, q.z)) + 0.015f; Drape(b, pCloth, L, from, q.z - 0.13f, y0, C - 0.05f, 0.03f, -1, 0, 0.045f); Plank(b, pCase, L, q.z - 0.155f, q.z + 0.155f, G, C, 0, 0.050f, false); from = q.z + 0.13f; }
    if (h.zB - from > 0.15f) Drape(b, pCloth, L, from, h.zB - 0.03f, LoungeFloor(h, from) + 0.015f, C - 0.05f, 0.03f, -1, 0, 0.045f);
    Plank(b, pCase, L, h.zF, h.zB, C - 0.13f, C, 0, 0.15f);
    // The right: bookcase and fireplace among panels.
    Bookcase(b, h); Fireplace(b, h); { const float a = p.fire + p.fireH + 0.10f; if (h.zB - a > 0.3f) { Plank(b, pCase, R, a, h.zB, p.L, p.L + 0.10f, 0, 0.022f); Moulded(b, pCase, R, a + 0.08f, h.zB - 0.10f, p.L + 0.22f, C - 0.30f, 0.045f, 0.022f); } Plank(b, pCase, R, h.zF, h.zB, C - 0.10f, C, 0, 0.030f); }
    // Behind: panels, a long low shelf with books, candles and plants, curtains in the corners.
    {
        const float w = Min(h.hw - 0.75f, 2.4f); Plank(b, pCase, B, -h.hw, h.hw, C - 0.13f, C, 0, 0.13f); for (float e : { -1.0f, 1.0f }) Drape(b, pCloth, B, Min(e * (w + 0.12f), e * (h.hw - 0.02f)), Max(e * (w + 0.12f), e * (h.hw - 0.02f)), p.L + 0.015f, C - 0.05f, 0.03f, -1, 0, 0.045f);
        for (int k = 0; k < 3; k++) Moulded(b, pCase, B, Mix(-w, w, (float)k / 3) + 0.05f, Mix(-w, w, (float)(k + 1) / 3) - 0.05f, p.L + 0.98f, C - 0.28f, 0.050f, 0.026f);
        Plank(b, pWood, B, -w, w, p.L + 0.74f, p.L + 0.78f, 0, 0.34f); Plank(b, pCase, B, -w, w, p.L, p.L + 0.08f, 0, 0.30f); Plank(b, pWood, B, -w + 0.03f, w - 0.03f, p.L + 0.40f, p.L + 0.425f, 0, 0.31f); const int n = 5; for (int k = 0; k <= n; k++) { const float s = Mix(-w, w - 0.03f, (float)k / n); Plank(b, pCase, B, s, s + 0.03f, p.L + 0.05f, p.L + 0.74f, 0, 0.32f, false); if (k < n) for (int j = 0; j < 2; j++) if ((k + j) % 3) ShelfOfBooks(b, B, s + 0.045f, Mix(-w, w, (float)(k + 1) / n) - 0.03f, p.L + (j ? 0.425f : 0.08f), 0.30f, 0.27f, 6801 + (uint32_t)(2 * k + j)); }
        const float y = p.L + 0.78f; for (float s : { -0.72f, -0.55f, 0.62f, 0.80f }) WaxCandle(b, B.At(s * w * 0.9f, y, 0.17f + 0.03f * std::sin(9 * s)), 0.036f, 0.09f + 0.05f * std::fabs(std::sin(7 * s))); Vase(b, B.At(-0.12f * w, y, 0.16f), 1.6f, 1); Vase(b, B.At(0.02f * w, y, 0.18f), 1.8f, 0); for (float s : { -0.28f, 0.34f }) { const V3 q = B.At(s * w, y, 0.18f); FlowerPot(b, q, 0.085f, 0.13f); Bush(b, q + V3(0, 0.11f, 0), 24, 0.26f, 0.20f, 0.095f, 6820 + (uint32_t)(s > 0)); for (int k = 0; k < 4; k++) Vine(b, q + V3(0, 0.125f, 0), V3(1.6f * (Hash01(k, 6822) - 0.5f), 0, -1), 0.17f, 0.20f + 0.35f * Hash01(k, 6823), 0.075f, 6830 + (uint32_t)k); }
    }
    // The rug, the furniture, lanterns, plants.
    Shaggy(b, Max(h.cx - 1.75f, -h.hw + 0.7f), Min(h.cx + 1.75f, h.hw - 1.0f), Max(p.step ? p.edge + 0.07f : h.zF + 0.80f, p.ez - 2.6f), p.ez - 0.30f, p.L);
    LoungeSofa(b, h); Trunk(b, h); LoungeSideTable(b, h);
    const std::vector<V3> lan = LoungeLanterns(h); for (size_t k = 1; k < lan.size(); k++) BoxLantern(b, lan[k], k == 1 ? 1.45f : 1.0f, 0.5f * (float)k);
    const V3 tab = LoungeTable(h); // (Not where a near viewer looks past it at the edge of a wide screen.)
    if (const V3 q(Max(tab.x - 0.18f, -h.hw + 0.30f), p.L, tab.z - 0.62f); h.cx - q.x - 0.45f > (0.5f * h.W + h.cx) * 1.10f / Max(p.ez - h.sag, 0.5f)) { FlowerPot(b, q, 0.150f, 0.30f); Bush(b, q + V3(0, 0.27f, 0), 40, Min(0.72f, 1.0f), 0.36f, 0.170f, 6901); }
    { const V3 q(-h.hw + 0.34f, p.L, Min(tab.z + 0.72f, h.zB - 0.40f)); FlowerPot(b, q, 0.17f, 0.34f); Bush(b, q + V3(0, 0.31f, 0), 34, 1.25f, 0.42f, 0.24f, 6903); }
    // Baskets under the ceiling, trailing down.
    for (int k = 0; k < 2; k++)
    {
        const V3 q(k ? -h.hw + 0.42f : -h.hw + 0.50f, C - (k ? 0.52f : 0.46f), k ? Max(p.ez - 2.35f, h.zF + 0.9f) : p.ez - 0.95f); FlowerPot(b, q, 0.115f, 0.13f, pWood); for (int j = 0; j < 3; j++) { const float a = 2.09f * (float)j; Rod(b, pDark, { q + V3(0.112f * std::cos(a), 0.12f, 0.112f * std::sin(a)), V3(q.x, C - 0.01f, q.z) }, 0.0018f, 4); }
        Bush(b, q + V3(0, 0.11f, 0), 30, 0.22f, 0.24f, 0.125f, 6910 + (uint32_t)k); for (int j = 0; j < 10; j++) { const float a = 0.628f * (float)j; Vine(b, q + V3(0, 0.125f, 0), V3(std::cos(a), 0, std::sin(a)), 0.16f + 0.06f * Hash01(j, 6911), 0.30f + 0.70f * Hash01(j, 6912 + (uint32_t)k), 0.100f, 6920 + (uint32_t)(20 * k + j)); }
    }
}

// ------------------------------------------------------------------- its light
inline std::vector<Glow> LoungeGlows(const Hall& h)
{
    std::vector<Glow> g; const LoungePlan p = LoungeOf(h); const Tray t = LoungeTray(h); const float C = h.cornice; const V3 warm(1.0f, .55f, .22f), fire(1.0f, .36f, .075f), violet(.36f, .12f, 1.0f);
    Shine(g, LookOf(ThemeLounge), { LineOf(pLine, TrayPath(t, C + t.deep - 0.03f, -0.06f), true, V3(0, -1, 0)) }, 0.95f, 0.28f);
    for (int k = 0; k < 6; k++) g.push_back({ V3((k & 1 ? 1.0f : -1.0f) * (t.x - 0.22f), C + 0.05f, Mix(t.z0, t.z1, ((float)(k / 2) + 0.5f) / 3)), V3(0, 1, 0), 0.050f, (t.z1 - t.z0) / 3, violet * 0.55f });
    // The fire, on the hearth and into the room; the lamps' pools; red from the stage.
    const V3 f = LoungeHearth(h); g.push_back({ f + V3(-0.10f, 0.20f, 0), V3(-1, 0, 0), 0.16f, 0.5f, fire * 13.0f }); g.push_back({ f + V3(0.02f, 0.10f, 0), V3(0, 0, 0), 0.012f, 0.4f, fire * 2.6f });
    { const float in = 0.5f * h.W + 0.15f, out = Min(in + 0.78f, h.hw - 0.12f); for (float e : { -1.0f, 1.0f }) g.push_back({ V3(e * 0.5f * (in + out), p.stage + 0.10f, h.zF + 0.26f), Norm(V3(0, 1, -0.35f)), 0.014f, 0, V3(1.0f, .030f, .012f) * 17.0f }); }
    for (float e : { -1.0f, 1.0f }) { const float x = e * 0.5f * (t.x + 0.24f + h.hw); for (int k = 0; k < 3; k++) g.push_back({ V3(x, C - 0.03f, Mix(t.z0 + 0.23f, t.z1 - 0.18f, (float)k / 2)), V3(0, -1, 0), 0.0070f, 0, warm * 24.0f }); }
    for (int k = -1; k <= 1; k++) g.push_back({ V3((float)k * 0.5f * t.x, C - 0.03f, h.zF + 0.52f), V3(0, -1, 0), 0.0065f, 0, warm * 13.0f });
    { const V3 l = LoungeTable(h) + V3(0.03f, kTableH, 0.05f); g.push_back({ l + V3(0, 0.33f, 0), V3(0, -1, 0), 0.05f, 0, warm * 11.0f }); g.push_back({ l + V3(0, 0.58f, 0), V3(0, 1, 0), 0.035f, 0, warm * 11.0f }); }
    // Candles: on the mantel, the hearth, the trunk, the shelf behind.
    const V3 cl = warm * 9.0f; const float My = p.L + 1.27f + 0.20f; for (const V3& q : { V3(h.hw - 0.47f, My, p.fire - 0.70f), V3(h.hw - 0.47f, My, p.fire + 0.80f), V3(h.hw - 0.56f, p.L + 0.58f, p.fire - 0.66f), V3(h.hw - 0.56f, p.L + 0.58f, p.fire + 0.66f) }) g.push_back({ q, V3(0, 0, 0), 0.0032f, 0, cl });
    g.push_back({ V3(h.cx, p.L + 0.56f, p.ez - 0.90f), V3(0, 0, 0), 0.0032f, 0, cl }); for (float s : { -1.0f, 1.0f }) g.push_back({ V3(s * 0.60f * Min(h.hw - 0.75f, 2.4f), p.L + 0.98f, h.zB - 0.18f), V3(0, 0, 0), 0.0050f, 0, cl });
    // A soft fill from the stars, so that the sofa is not lost.
    for (int k = 0; k < 2; k++) g.push_back({ V3(0, C + t.deep - 0.02f, Mix(t.z0, t.z1, k ? 0.75f : 0.35f)), V3(0, -1, 0), 0.30f, 0, V3(.70f, .40f, .24f) * 0.42f });
    return g;
}
inline Mirrors LoungeMirrors(const Hall& h) { const Tray t = LoungeTray(h); const LoungePlan p = LoungeOf(h); return { { { t.x, h.cornice, t.z0, t.z1 }, { h.zF + 0.6f, h.zB - 0.2f, p.L + 1.2f, h.cornice - 0.5f }, { p.fire - 0.42f, p.fire + 0.42f, p.L + 0.42f, p.L + 1.0f }, { 0, 0, 0, 0 } } }; }
inline void LoungeSeat(const SeatKit&) {}
} // namespace lux
