#pragma once

// The open air (XHALLS.md): the halls' rows (room_luxury.h) under a timber barn whose left side
// stands open to the fields at sunset. Draped cloth, strings of bulbs, vines, straw, lanterns,
// lavender; outside, a meadow with its rolls of hay, hedgerows and hills at their true size.
// Included at the end of room_luxury.h, after room_heaven.h.

namespace lux
{
inline float RoofAt(const Hall& h, float x) { return Mix(h.apex, h.cornice, Min(std::fabs(x) / h.hw, 1.15f)); }
static const V3 kCandle(1.0f, 0.55f, 0.21f);

// A sawn timber from p to q, w across and d deep (towards `up`), its edges worn. u runs with the grain.
inline void Beam(Builder& b, const V3& p, const V3& q, float w, float d, const V3& up = V3(0, 1, 0), uint8_t mat = Timber)
{
    const V3 t = Norm(q - p), s = Norm(Cross(up, t)), n = Cross(t, s);
    const float l = Len(q - p), c = 0.10f * Min(w, d), W = 0.5f * w, D = 0.5f * d;
    const P2 e[9] = { { -W + c, -D }, { W - c, -D }, { W, -D + c }, { W, D - c }, { W - c, D }, { -W + c, D }, { -W, D - c }, { -W, -D + c }, { -W + c, -D } };
    const int cuts = std::max(2, (int)std::ceil(l / 0.16f));
    b.mat = mat; b.NewPiece();
    float run = 0;
    for (int k = 0; k < 8; k++)
    {
        const float side = std::sqrt((e[k + 1].a - e[k].a) * (e[k + 1].a - e[k].a) + (e[k + 1].b - e[k].b) * (e[k + 1].b - e[k].b));
        b.Surface(cuts, k % 2 ? 1 : 2, [&](float u, float v) { return p + t * (l * u) + s * Mix(e[k].a, e[k + 1].a, v) + n * Mix(e[k].b, e[k + 1].b, v); }, [&](float u, float v) { return P2{ l * u, run + side * v }; },
                  [&](const V3& o) { const V3 r = o - p; return r - t * Dot(r, t); });
        run += side;
    }
    for (int k = 0; k < 2; k++)
        b.Surface(1, 1, [&](float u, float v) { return (k ? q : p) + s * (W * (2 * u - 1)) + n * (D * (2 * v - 1)); }, [&](float u, float v) { return P2{ u * w * 0.2f, v * d }; }, [&](const V3&) { return k ? t : t * -1.0f; });
}

// ------------------------------------------------------------------- lights
// A storm lantern, its foot at `at`; its candle's flame is 0.115 k above.
inline void BarnLantern(Builder& b, const V3& at, float k, bool hangs = false)
{
    auto part = [&](uint8_t mat, std::vector<P2> p, int sides) { for (P2& q : p) { q.a *= k; q.b *= k; } b.mat = mat; b.NewPiece(); b.Lathe(at, p, sides); };
    part(Iron, { { 0.002f, 0.022f }, { 0.062f, 0.020f }, { 0.074f, 0.012f }, { 0.076f, 0.0f } }, 6);
    part(Iron, { { 0.006f, 0.292f }, { 0.014f, 0.280f }, { 0.018f, 0.262f }, { 0.036f, 0.250f }, { 0.040f, 0.238f }, { 0.066f, 0.212f }, { 0.068f, 0.202f }, { 0.050f, 0.200f } }, 6);
    b.mat = Iron; b.NewPiece();
    for (int q = 0; q < 6; q++)
    {
        const float a = kPi * (float)q / 3, ca = std::cos(a), sa = std::sin(a);
        std::vector<V3> rib;
        for (int s = 0; s <= 6; s++) { const float t = (float)s / 6, r = k * (0.058f + 0.020f * std::sin(kPi * t)); rib.push_back(at + V3(r * ca, k * Mix(0.018f, 0.206f, t), r * sa)); }
        b.Tube(rib, false, 0.0038f * k, 5);
    }
    std::vector<V3> ring;
    for (int q = 0; q < 16; q++) { const float a = 2 * kPi * (float)q / 16; ring.push_back(at + V3(0.026f * std::cos(a), 0.312f + 0.026f * std::sin(a), 0) * k); }
    b.Tube(ring, true, 0.0035f * k, 5);
    if (hangs) { std::vector<V3> wire{ at + V3(0, 0.336f * k, 0), at + V3(0, 0.336f * k + 0.26f, 0) }; b.Tube(wire, false, 0.004f, 5); }
    part(Candle, { { 0.004f, 0.082f }, { 0.022f, 0.084f }, { 0.027f, 0.078f }, { 0.028f, 0.020f } }, 14);
    part(Bulb, { { 0.0f, 0.140f }, { 0.0040f, 0.124f }, { 0.0075f, 0.106f }, { 0.0060f, 0.092f }, { 0.001f, 0.086f } }, 8);
    part(Pane, { { 0.050f, 0.200f }, { 0.066f, 0.160f }, { 0.073f, 0.110f }, { 0.067f, 0.060f }, { 0.054f, 0.022f } }, 18);
}
inline void LooseCandle(Builder& b, const V3& at, float k)
{
    b.mat = Candle; b.NewPiece(); b.Lathe(at, { { 0.004f * k, 0.066f * k }, { 0.024f * k, 0.068f * k }, { 0.028f * k, 0.062f * k }, { 0.028f * k, 0.0f } }, 16);
    b.mat = Bulb; b.NewPiece(); b.Lathe(at, { { 0.0f, 0.116f * k }, { 0.0040f * k, 0.102f * k }, { 0.0072f * k, 0.086f * k }, { 0.001f * k, 0.070f * k } }, 8);
}

// Where the strings of bulbs run: each a line of points it is hung from.
inline std::vector<std::vector<V3>> BarnStrings(const Hall& h)
{
    std::vector<std::vector<V3>> all;
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side;
        std::vector<V3> eave;
        for (int k = 0; k <= 2 * h.bays; k++) eave.push_back(V3(sd * (h.hw - 0.24f), h.cornice - 0.02f, Mix(h.zF + 0.15f, h.zB - 0.15f, (float)k / (2 * h.bays))));
        all.push_back(eave);
        // Across, from the eaves to the ridge, on every other truss's face and between.
        for (int k = 0; k <= h.bays; k++)
        {
            const float z = Min(Max(h.zF + (float)k * h.bay + 0.16f, h.zF + 0.3f), h.zB - 0.25f);
            all.push_back({ V3(sd * (h.hw - 0.28f), h.cornice + 0.02f, z), V3(sd * 0.55f * h.hw, RoofAt(h, 0.55f * h.hw) - 0.46f, z), V3(0, h.apex - 0.52f, z) });
        }
    }
    return all;
}
struct BulbSpot { V3 p; };
inline std::vector<std::vector<V3>> HungLines(const Hall& h, std::vector<BulbSpot>* bulbs)
{
    std::vector<std::vector<V3>> lines;
    for (const std::vector<V3>& s : BarnStrings(h))
    {
        std::vector<V3> p;
        for (size_t k = 0; k + 1 < s.size(); k++)
        {
            const float l = Len(s[k + 1] - s[k]);
            const int n = std::max(3, (int)(l / 0.085f));
            for (int q = k ? 1 : 0; q <= n; q++) { const float t = (float)q / n; p.push_back(Mix(s[k], s[k + 1], t) - V3(0, 0.115f * l * 4 * t * (1 - t) * 0.72f, 0)); }
        }
        if (bulbs) for (size_t k = 2; k + 1 < p.size(); k += 4) bulbs->push_back({ p[k] - V3(0, 0.052f, 0) });
        lines.push_back(p);
    }
    return lines;
}

// ------------------------------------------------------------------- the layout
inline V3 CrateAt(const Hall& h, int row, int side)
{
    const float R = kRowRadius, an = (float)side * (float)(kSeatsPerRow / 2) * kSeatPitch / R, x = (float)side * (0.5f * kSeatPitch + 0.40f), z = -0.02f;
    return V3(h.cx + R * std::sin(an) + x * std::cos(an) + z * std::sin(an), h.t0 + (float)row * h.riser, h.z0 + (float)row * h.pitch - R * (1.0f - std::cos(an)) - x * std::sin(an) + z * std::cos(an));
}
static const float kCrate = 0.47f, kBale = 0.42f;
inline V3 BaleAt(const Hall& h, int side) { return V3((float)side * (h.hw - 0.92f), h.floor, h.zF + 0.62f); }
inline V3 HangingLantern(const Hall& h, int k) { return V3(k % 2 ? 1.05f : -1.35f, h.apex - 1.36f, h.zF + ((float)k + 0.75f) * h.bay); }
inline void BarnLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear();
    auto lamp = [&](const V3& foot, float k, float power) { h.lamps.push_back({ foot + V3(0, 0.115f * k, 0), power }); };
    for (int k = 0; k < std::min(h.bays, 4); k++) lamp(HangingLantern(h, k), 1.15f, 0.13f);
    for (int side = -1; side <= 1; side += 2)
    {
        for (int r = 0; r < kRows; r++) lamp(CrateAt(h, r, side) + V3(0, kCrate, 0), 1.25f, 0.090f);
        lamp(BaleAt(h, side) + V3((float)side * 0.12f, 2 * kBale, -0.05f), 1.35f, 0.10f);
        lamp(V3((float)side * 0.52f * h.open, h.floor, h.zF + 0.42f), 1.15f, 0.060f);
    }
}

// ------------------------------------------------------------------- the barn
inline void BuildFrameOfBarn(Builder& b, const Hall& h)
{
    // Boards over the rafters, and past the eaves.
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side, slope = std::sqrt(h.hw * h.hw + (h.apex - h.cornice) * (h.apex - h.cornice)) / h.hw;
        b.mat = Timber; b.NewPiece();
        b.Surface((int)((h.zB - h.zF) / 0.13f), 46, [&](float u, float v) { const float x = Mix(0.0f, side < 0 ? 1.15f : 1.02f, v) * h.hw; return V3(sd * x, RoofAt(h, x) + 0.02f, Mix(h.zF - 0.02f, h.zB + 0.02f, u)); },
                  [&](float u, float v) { return P2{ Mix(h.zF, h.zB, u), v * h.hw * slope }; }, [&](const V3&) { return V3(-sd * 0.4f, -1, 0); });
        const int rafters = 4 * h.bays;
        for (int k = 0; k <= rafters; k++)
        {
            const float z = Mix(h.zF + 0.06f, h.zB - 0.06f, (float)k / rafters), x1 = (side < 0 ? 1.14f : 1.0f) * h.hw;
            const bool main = k % 4 == 0;
            const float d = main ? 0.20f : 0.12f;
            Beam(b, V3(0, h.apex - 0.5f * d, z), V3(sd * x1, RoofAt(h, x1) - 0.5f * d, z), main ? 0.15f : 0.075f, d);
        }
        for (float t : { 0.36f, 0.70f }) Beam(b, V3(sd * t * h.hw, RoofAt(h, t * h.hw) - 0.17f, h.zF), V3(sd * t * h.hw, RoofAt(h, t * h.hw) - 0.17f, h.zB), 0.12f, 0.12f);
        // The plate along the eaves, and the posts with their braces.
        const float xp = sd * (h.hw - 0.10f);
        Beam(b, V3(xp, h.cornice - 0.10f, h.zF), V3(xp, h.cornice - 0.10f, h.zB), 0.18f, 0.20f);
        for (int k = 0; k <= h.bays; k++)
        {
            const float z = Min(Max(h.zF + (float)k * h.bay, h.zF + 0.11f), h.zB - 0.11f);
            Beam(b, V3(xp, h.floor - 0.4f, z), V3(xp, h.cornice - 0.19f, z), 0.20f, 0.20f, V3(sd, 0, 0));
            for (int e = -1; e <= 1; e += 2)
            {
                if ((k == 0 && e < 0) || (k == h.bays && e > 0)) continue;
                Beam(b, V3(xp, h.cornice - 0.92f, z + (float)e * 0.06f), V3(xp, h.cornice - 0.16f, z + (float)e * 0.72f), 0.10f, 0.12f, V3(sd, 0, 0));
            }
            Beam(b, V3(xp - sd * 0.06f, h.cornice - 0.62f, z), V3(sd * (h.hw - 1.05f), RoofAt(h, h.hw - 1.05f) - 0.18f, z), 0.10f, 0.12f, V3(0, 0, 1));
        }
    }
    Beam(b, V3(0, h.apex - 0.12f, h.zF), V3(0, h.apex - 0.12f, h.zB), 0.14f, 0.22f);
    // The trusses: a tie high enough to see under, a king post, struts.
    for (int k = 1; k <= h.bays; k++)
    {
        const float z = Min(h.zF + (float)k * h.bay, h.zB - 0.10f), y = Max(h.cornice + 0.42f, h.top + 0.42f), x = h.hw * Sat((h.apex - y) / (h.apex - h.cornice));
        if (h.apex - y < 0.35f) continue;
        Beam(b, V3(-x, y, z), V3(x, y, z), 0.16f, 0.20f);
        Beam(b, V3(0, y + 0.08f, z), V3(0, h.apex - 0.14f, z), 0.14f, 0.14f, V3(0, 0, 1));
        for (int e = -1; e <= 1; e += 2) Beam(b, V3((float)e * 0.05f, y + 0.12f, z), V3((float)e * 0.46f * x, RoofAt(h, 0.46f * x) - 0.17f, z), 0.09f, 0.11f, V3(0, 0, 1));
    }
}

inline void BuildBarnWalls(Builder& b, const Hall& h)
{
    const Bezel z(h, 0.15f);
    const float ox = z.hx + z.mx, ot = z.top + z.mt, ob = z.bottom - z.mb;
    // Boards stand upright: u runs up them.
    auto boards = [&](const std::function<V3(float)>& at, float s0, float s1, const std::function<float(float)>& lo, const std::function<float(float)>& hi, const V3& in)
    {
        b.mat = Timber; b.NewPiece();
        b.Surface(26, std::max(2, (int)((s1 - s0) / 0.10f)), [&](float u, float v) { const float s = Mix(s0, s1, v); V3 p = at(s); p.y = Mix(lo(s), Max(hi(s), lo(s)), u); return p; }, [&](float u, float v) { const float s = Mix(s0, s1, v); return P2{ Mix(lo(s), hi(s), u) + 0.3f, s }; }, [&](const V3&) { return in; });
    };
    auto ground = [&](float) { return h.floor - 0.02f; };
    auto roof = [&](float x) { return RoofAt(h, x) + 0.03f; };
    auto front = [&](float s) { return V3(s, 0, h.zF); };
    boards(front, -h.hw, -ox + 0.01f, ground, roof, V3(0, 0, 1)); boards(front, ox - 0.01f, h.hw, ground, roof, V3(0, 0, 1));
    boards(front, -ox, ox, [&](float) { return ot - 0.01f; }, roof, V3(0, 0, 1));
    if (ob > h.floor + 0.005f) boards(front, -ox, ox, ground, [&](float) { return ob + 0.01f; }, V3(0, 0, 1));
    boards([&](float s) { return V3(s, 0, h.zB); }, -h.hw, h.hw, ground, roof, V3(0, 0, -1));
    boards([&](float s) { return V3(h.hw, 0, s); }, h.zF, h.zB, ground, [&](float) { return h.cornice + 0.05f; }, V3(-1, 0, 0));
    // The open side: boards up to the terraces and a rail to lean on.
    boards([&](float s) { return V3(-h.hw, 0, s); }, h.zF, h.zB, [&](float) { return h.floor - 0.5f; }, [&](float s) { return SillAt(h, s) - 0.20f; }, V3(1, 0, 0));
    std::vector<V3> cap;
    for (int k = 0; k < 24; k++) { const float a = Mix(h.zF, h.zB, (float)k / 24), c = Mix(h.zF, h.zB, (float)(k + 1) / 24); if (k % 3 == 0) cap.push_back(V3(-h.hw, SillAt(h, a) - 0.17f, a)); if (k == 23) cap.push_back(V3(-h.hw, SillAt(h, c) - 0.17f, c)); }
    for (size_t k = 0; k + 1 < cap.size(); k++) Beam(b, cap[k] - V3(0, 0, 0.004f), cap[k + 1] + V3(0, 0, 0.004f), 0.20f, 0.055f);
    // The screen: black, with a sawn frame round it.
    b.mat = Black; b.NewPiece();
    b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, -z.hx - 0.3f, z.hx + 0.3f, z.bottom - 0.25f, z.top + 0.3f, 0, false, 0.35f);
    ScreenSurface(b, h);
    FrameRing(b, h, z, Black, { { 0.0f, -h.zF - 0.09f }, { 0.0f, 0.05f }, { 0.9f, 0.055f }, { 1.0f, 0.0f } }, 2, true, 0.004f, 0.004f);
    Beam(b, V3(-ox - 0.20f, ot + 0.12f, h.zF + 0.07f), V3(ox + 0.20f, ot + 0.12f, h.zF + 0.07f), 0.16f, 0.22f);
    for (int side = -1; side <= 1; side += 2) Beam(b, V3((float)side * (ox + 0.10f), h.floor, h.zF + 0.06f), V3((float)side * (ox + 0.10f), ot + 0.02f, h.zF + 0.06f), 0.18f, 0.13f, V3(0, 0, 1));
}

inline void BuildDrapes(Builder& b, const Hall& h)
{
    // Muslin slung under the rafters, bay by bay, over each slope.
    for (int k = 0; k < h.bays; k++) for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side, za = h.zF + (float)k * h.bay + 0.13f, zb = za + h.bay - 0.26f;
        const uint32_t id = Hash(k, side + 5, 1001);
        b.mat = Cloth; b.NewPiece();
        b.Surface(64, 40, [&](float u, float v)
        {
            const float x = Mix(0.10f, 0.985f, v) * h.hw, belly = std::sin(kPi * u), sway = std::sin(kPi * v * 2.0f + 0.6f);
            const float gather = 0.030f * std::sin(2 * kPi * (u * 7.0f + 0.30f * std::sin(5 * v + (float)(id & 7)))) * (0.35f + 0.65f * belly) + 0.012f * std::sin(2 * kPi * (u * 17.0f + 0.5f * v + 0.1f * (float)(id & 15)));
            return V3(sd * x, RoofAt(h, x) - 0.24f - belly * (0.20f + 0.07f * sway) - gather, Mix(za, zb, u));
        }, [&](float u, float v) { return P2{ u * 2.2f, v * h.hw }; }, [&](const V3&) { return V3(0, -1, 0); });
        // Its tail hangs at the eaves.
        b.Surface(48, 12, [&](float u, float v)
        {
            const float belly = std::sin(kPi * u), x = 0.985f * h.hw, gather = 0.035f * std::sin(2 * kPi * (u * 7.0f + 0.30f * std::sin(5.0f + (float)(id & 7))));
            const float len = side < 0 ? 0.13f + 0.10f * std::fabs(2 * u - 1) * std::fabs(2 * u - 1) * 4.0f : 0.12f;
            return V3(sd * (x + 0.03f * std::sin(kPi * v) - gather * v), RoofAt(h, x) - 0.24f - belly * (0.20f + 0.07f * std::sin(kPi * 1.97f + 0.6f)) * (1 - 0.3f * v) - gather * (1 - v) - len * v, Mix(za, zb, u));
        }, [&](float u, float v) { return P2{ u * 2.2f, h.hw + v * 0.3f }; }, [&](const V3&) { return V3(-sd, 0, 0); });
    }
}

inline void BuildStringLights(Builder& b, const Hall& h)
{
    std::vector<BulbSpot> bulbs;
    for (const std::vector<V3>& p : HungLines(h, &bulbs)) { b.mat = Iron; b.NewPiece(); b.Tube(p, false, 0.0045f, 4); }
    for (size_t k = 0; k < bulbs.size(); k++)
    {
        const V3 c = bulbs[k].p;
        b.mat = Iron; if (k % 6 == 0) b.NewPiece(); b.Lathe(c, { { 0.004f, 0.052f }, { 0.009f, 0.046f }, { 0.010f, 0.024f } }, 6);
        b.mat = Bulb; b.Lathe(c, { { 0.010f, 0.024f }, { 0.017f, 0.012f }, { 0.021f, -0.004f }, { 0.018f, -0.020f }, { 0.009f, -0.030f }, { 0.0f, -0.034f } }, 8);
    }
}

// Vines on a line, thick with leaves.
inline void Vines(Builder& b, const std::vector<V3>& path, float spread, int count, float leaf, uint32_t id)
{
    for (int s = 0; s < 3; s++)
    {
        std::vector<V3> p;
        for (size_t k = 0; k < path.size(); k++) { const float a = 0.9f * (float)k + 2.1f * (float)s; p.push_back(path[k] + V3(std::cos(a), 0.3f * std::sin(a * 1.7f), std::sin(a)) * (0.35f * spread)); }
        b.mat = Bark; b.NewPiece(); b.Tube(p, false, 0.011f - 0.002f * (float)s, 5);
    }
    b.mat = Leaf;
    for (int k = 0; k < count; k++)
    {
        const float q = Hash01(id, k, 1) * (float)(path.size() - 1.001f);
        const size_t i = (size_t)q;
        const V3 off = Norm(V3(Hash01(id, k, 2) - 0.5f, Hash01(id, k, 3) - 0.5f, Hash01(id, k, 4) - 0.5f)), c = Mix(path[i], path[i + 1], q - (float)i) + off * (spread * std::sqrt(Hash01(id, k, 5)));
        if ((k & 3) == 0) b.NewPiece();
        // An ivy leaf: five points.
        const V3 along = Norm(V3(off.x, -0.9f, off.z)), s = Norm(Cross(along, off + V3(0, 0, 0.01f))), n = Norm(Cross(s, along));
        const float l = leaf * (0.7f + 0.6f * Hash01(id, k, 6));
        static const P2 shape[7] = { { 0.0f, 0.0f }, { 0.44f, 0.10f }, { 0.30f, 0.42f }, { 0.0f, 1.0f }, { -0.30f, 0.42f }, { -0.44f, 0.10f }, { 0, 0 } };
        const V3 face = Dot(n, off) < 0 ? n * -1.0f : n;
        const uint32_t base = b.Add(c + along * (0.36f * l) + face * (0.06f * l), face, 0.5f, 0);
        for (int e = 0; e < 6; e++) b.Add(c + along * (shape[e].b * l) + s * (shape[e].a * l) - face * (0.10f * l * std::fabs(shape[e].a) * 2), face, shape[e].b, 1);
        for (uint32_t e = 0; e < 6; e++) for (uint32_t w : { base, base + 1 + e, base + 1 + (e + 1) % 6 }) b.mesh.i.push_back(w);
    }
}

// ------------------------------------------------------------------- straw, crates, pots
inline void Bale(Builder& b, const V3& foot, const V3& half, float turn, uint32_t id)
{
    const float ca = std::cos(turn), sa = std::sin(turn);
    auto put = [&](const V3& p) { return foot + V3(p.x * ca + p.z * sa, p.y + half.y, -p.x * sa + p.z * ca); };
    b.mat = Hay; b.NewPiece();
    b.Cushion(half, 0.045f, 0.012f, 12, put, [&](const V3& p) { return 0.022f * (Noise3(p * 16.0f + V3((float)(id % 31), 0, 0), 1011) - 0.5f) - 0.020f * std::exp(-std::pow((std::fabs(p.x) - 0.45f * half.x) / 0.014f, 2.0f)); });
    for (int e = -1; e <= 1; e += 2)
    {
        std::vector<V3> cord;
        const float x = (float)e * 0.45f * half.x, y = half.y + 0.001f, z = half.z + 0.001f, r = 0.045f;
        const P2 c[4] = { { z - r, y - r }, { -z + r, y - r }, { -z + r, -y + r }, { z - r, -y + r } };
        for (int k = 0; k < 4; k++) for (int s = 0; s <= 3; s++) { const float a = 0.5f * kPi * ((float)k + (float)s / 3); cord.push_back(put(V3(x, c[k].b + r * std::sin(a), c[k].a + r * std::cos(a)))); }
        b.mat = Bark; b.NewPiece(); b.Tube(cord, true, 0.0035f, 4);
    }
    // Loose stalks all over it.
    b.mat = Straw;
    for (int k = 0; k < 420; k++)
    {
        if (k % 12 == 0) b.NewPiece();
        const int face = (int)(Hash(id, k, 1) % 5);
        const float s = 2 * Hash01(id, k, 2) - 1, t = 2 * Hash01(id, k, 3) - 1;
        V3 p, n;
        if (face == 0) { p = V3(s * half.x, half.y, t * half.z); n = V3(0, 1, 0); }
        else if (face < 3) { const float e = face == 1 ? 1.0f : -1.0f; p = V3(s * half.x, t * half.y, e * half.z); n = V3(0, 0, e); }
        else { const float e = face == 3 ? 1.0f : -1.0f; p = V3(e * half.x, s * half.y, t * half.z); n = V3(e, 0, 0); }
        V3 d = Norm(V3(Hash01(id, k, 4) - 0.5f, 0.7f * (Hash01(id, k, 5) - 0.62f), Hash01(id, k, 6) - 0.5f) + n * (0.22f + 0.30f * Hash01(id, k, 7)));
        const V3 side = Norm(Cross(d, n + V3(0.01f, 0.02f, 0))) * 0.0021f, at = p * 0.985f, tip = at + d * (0.05f + 0.10f * Hash01(id, k, 8));
        auto dir = [&](const V3& q) { return put(q) - put(V3()); };
        const V3 nn = Norm(dir(n));
        const uint32_t base = b.Add(put(at - side), nn, 0, 0);
        b.Add(put(at + side), nn, 1, 0); b.Add(put(tip + side * 0.5f), nn, 1, 1); b.Add(put(tip - side * 0.5f), nn, 0, 1);
        b.Quad(base, base + 1, base + 2, base + 3);
    }
}
inline void Crate(Builder& b, const V3& foot, float half, float tall)
{
    auto board = [&](const V3& p, const V3& q, float w, float d, const V3& up) { Beam(b, foot + p, foot + q, w, d, up); };
    const float t = 0.022f, e = half - 0.02f;
    for (int k = 0; k < 4; k++)
    {
        const float y = tall * ((float)k + 0.5f) / 4, w = tall / 4 - 0.007f;
        for (int s = -1; s <= 1; s += 2) { board(V3(-half + t, y, (float)s * e), V3(half - t, y, (float)s * e), t, w, V3(0, 1, 0)); board(V3((float)s * e, y, -half + t), V3((float)s * e, y, half - t), t, w, V3(0, 1, 0)); }
        const float z = -half + 2 * half * ((float)k + 0.5f) / 4;
        board(V3(-half - 0.005f, tall, z), V3(half + 0.005f, tall, z), 2 * half / 4 - 0.005f, 0.024f, V3(0, 1, 0));
    }
    for (int x = -1; x <= 1; x += 2) for (int z = -1; z <= 1; z += 2) board(V3((float)x * (half - 0.005f), 0, (float)z * (half - 0.005f)), V3((float)x * (half - 0.005f), tall - 0.01f, (float)z * (half - 0.005f)), 0.040f, 0.040f, V3(1, 0, 0));
}
inline void LavenderPot(Builder& b, const V3& at, float k, int stems, uint32_t id, bool pot = true)
{
    if (pot)
    {
        b.mat = Clay; b.NewPiece();
        b.Lathe(at, { { 0.125f * k, 0.235f * k }, { 0.155f * k, 0.240f * k }, { 0.160f * k, 0.230f * k }, { 0.158f * k, 0.195f * k }, { 0.140f * k, 0.190f * k }, { 0.105f * k, 0.0f } }, 28);
        b.mat = Bark; b.Lathe(at, { { 0.002f, 0.222f * k }, { 0.140f * k, 0.222f * k } }, 18);
    }
    const float foot = pot ? 0.222f * k : 0.0f;
    for (int q = 0; q < stems; q++)
    {
        const float a = 2.4f * (float)q, r = std::sqrt(((float)q + 0.5f) / (float)stems);
        const V3 from = at + V3(0.11f * r * k * std::cos(a), foot, 0.11f * r * k * std::sin(a)), dir = Norm(V3(0.55f * r * std::cos(a), 1.0f, 0.55f * r * std::sin(a)) + V3(Hash01(id, q, 1) - 0.5f, 0, Hash01(id, q, 2) - 0.5f) * 0.25f);
        const float l = k * (0.34f + 0.20f * Hash01(id, q, 3)) * (1.1f - 0.25f * r);
        b.mat = Leaf; b.NewPiece(); Spike(b, from, from + dir * l, 0.0028f * k, 0.0018f * k, 3);
        for (int e = 0; e < 3; e++) { const float t = 0.10f + 0.16f * (float)e; const V3 o = Norm(V3(Hash01(id, q, 10 + e) - 0.5f, 0.45f, Hash01(id, q, 20 + e) - 0.5f)); OneLeaf(b, from + dir * (l * t), o, V3(0, 1, 0), 0.075f * k); }
        // The spike of florets, whorl on whorl.
        b.mat = Lavender; b.NewPiece();
        const V3 s = Norm(Cross(dir, V3(0, 0, 1))), t = Cross(dir, s);
        const int whorls = 7;
        for (int w = 0; w < whorls; w++) for (int e = 0; e < 4; e++)
        {
            const float g = (float)w / (float)(whorls - 1), an = 1.571f * (float)e + 0.9f * (float)w, size = k * 0.021f * (1.1f - 0.6f * g);
            const V3 out = s * std::cos(an) + t * std::sin(an), c = from + dir * (l * (0.62f + 0.42f * g));
            const V3 u = Norm(out + dir * 0.9f), side = Norm(Cross(u, out)) * (0.45f * size), n = Norm(out + dir * 0.2f);
            const uint32_t base = b.Add(c, n, 0, 0);
            b.Add(c + u * (0.55f * size) + side, n, 0.5f, 1); b.Add(c + u * size + out * (0.3f * size), n, 1, 0); b.Add(c + u * (0.55f * size) - side, n, 0.5f, 1);
            b.Quad(base, base + 1, base + 2, base + 3);
        }
    }
}
inline void PopcornBowl(Builder& b, const V3& at, float k, uint8_t mat)
{
    b.mat = mat; b.NewPiece();
    b.Lathe(at, { { 0.108f * k, 0.080f * k }, { 0.116f * k, 0.083f * k }, { 0.120f * k, 0.078f * k }, { 0.098f * k, 0.028f * k }, { 0.058f * k, 0.006f * k }, { 0.055f * k, 0.0f } }, 32);
    b.Lathe(at, { { 0.075f * k, 0.035f * k }, { 0.108f * k, 0.080f * k } }, 32);
    for (int q = 0; q < 110; q++)
    {
        const float a = 2.4f * (float)q, r = 0.102f * std::sqrt((float)q / 110.0f), rr = 0.0115f + 0.005f * Hash01(q, 51);
        const V3 o = at + V3(r * std::cos(a), 0.078f + 0.045f * (1 - r * r / 0.0106f) + 0.008f * Hash01(q, 52), r * std::sin(a)) * k;
        b.mat = Popcorn; if (q % 6 == 0) b.NewPiece();
        b.Surface(6, 4, [&](float u, float v) { const float t = 2 * kPi * u, f = kPi * v, d = k * rr * (1 + 0.45f * (Hash01(q, (uint32_t)(u * 5.99f) % 6, (uint32_t)(v * 4 + 0.5f)) - 0.4f)); return o + V3(d * std::sin(f) * std::cos(t), d * std::cos(f), d * std::sin(f) * std::sin(t)); },
                  [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p - o; });
    }
}
inline void Mug(Builder& b, const V3& at, float turn, uint8_t mat)
{
    b.mat = mat; b.NewPiece();
    b.Lathe(at, { { 0.037f, 0.088f }, { 0.040f, 0.090f }, { 0.043f, 0.088f }, { 0.043f, 0.008f }, { 0.038f, 0.0f } }, 28);
    b.Lathe(at, { { 0.037f, 0.070f }, { 0.037f, 0.088f } }, 28);
    b.mat = Bark; b.Lathe(at, { { 0.002f, 0.074f }, { 0.037f, 0.074f } }, 24);
    std::vector<V3> grip;
    for (int k = 0; k <= 10; k++) { const float t = -1.45f + 2.9f * (float)k / 10, r = 0.040f + 0.027f * std::cos(t); grip.push_back(at + V3(r * std::cos(turn), 0.046f + 0.027f * std::sin(t), r * std::sin(turn))); }
    b.mat = mat; b.Tube(grip, false, 0.0058f, 7);
}

// A throw over a recliner's back: from the head pillow's front over the top and down behind.
inline void Throw(Builder& b, const std::function<V3(const V3&)>& back, float x0, float x1, float front, float behind, uint8_t mat, uint32_t id)
{
    std::vector<P2> line{ { front, -0.100f }, { 0.560f, -0.118f }, { 0.640f, -0.104f }, { 0.700f, -0.048f }, { 0.733f, 0.030f }, { 0.738f, 0.120f }, { 0.708f, 0.190f }, { 0.610f, 0.206f }, { behind, 0.207f } };
    std::vector<float> run{ 0 };
    for (size_t k = 0; k + 1 < line.size(); k++) run.push_back(run.back() + std::hypot(line[k + 1].a - line[k].a, line[k + 1].b - line[k].b));
    const float l = run.back();
    auto at = [&](float u, float s) { size_t k = 0; while (k + 2 < run.size() && s > run[k + 1]) k++; const float t = (s - run[k]) / (run[k + 1] - run[k]); const float y = Mix(line[k].a, line[k + 1].a, t), z = Mix(line[k].b, line[k + 1].b, t);
        const float loose = Smooth(0.18f, 0.42f, s / l - 0.35f), fold = loose * 0.010f * std::sin(2 * kPi * (3.2f * u + 0.25f * std::sin(5 * s) + 0.1f * (float)(id & 7))) + 0.003f * std::sin(9 * u + 14 * s);
        return back(V3(Mix(x0, x1, u) + 0.02f * loose * std::sin(4 * s + (float)(id & 3)), y + (z > 0.1f ? 0.0f : 0.004f), z + (z > 0.12f ? fold + 0.008f : -fold - 0.006f))); };
    const float mid = 0.12f;
    b.mat = mat; b.NewPiece();
    b.Surface(26, 52, [&](float u, float v) { return at(u, v * l); }, [&](float u, float v) { return P2{ u * (x1 - x0), v * l }; }, [&](const V3& p) { return p - back(V3(0.5f * (x0 + x1), 0.45f, mid * 0.35f)); });
    // Its fringe.
    for (int e = 0; e < 2; e++) for (int k = 0; k < 30; k++)
    {
        const V3 p = at(((float)k + 0.5f) / 30, e ? l : 0.0f), q = p + V3(0.006f * std::sin(3.0f * (float)k), -0.045f - 0.012f * Hash01(id, k, e), 0.004f * std::cos(2.0f * (float)k));
        if (k % 10 == 0) b.NewPiece();
        Spike(b, p, q, 0.0030f, 0.0022f, 4);
    }
}
inline void BuildBarnSeat(Builder& b, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back)
{
    const uint32_t id = Hash(row, col, 1021);
    const int what = (row * 5 + col * 3) % 7;
    if (what == 0 || what == 3) Throw(b, back, -0.19f, 0.21f, 0.47f, 0.16f, Plaid, id);
    else if (what == 5) Throw(b, back, -0.22f, 0.17f, 0.50f, 0.22f, Knit, id);
    if (what == 1 || what == 4 || what == 6)
    {
        // A cushion leaning in the corner.
        const float side = id & 1 ? 1.0f : -1.0f, tilt = 0.42f, ct = std::cos(tilt), st = std::sin(tilt), yaw = side * -0.38f, cy = std::cos(yaw), sy = std::sin(yaw);
        b.mat = Cushioned; b.NewPiece();
        b.Cushion(V3(0.175f, 0.165f, 0.055f), 0.050f, 0.030f, 9, [&](const V3& q)
        {
            const float pinch = 1 + 0.10f * std::pow(std::fabs(q.x / 0.175f) * std::fabs(q.y / 0.165f), 2.0f);
            const V3 p(q.x * pinch, q.y * pinch, q.z * (1.15f - 0.75f * std::pow(Max(std::fabs(q.x) / 0.175f, std::fabs(q.y) / 0.165f), 3.0f)));
            const V3 t(p.x, p.y * ct - p.z * st, p.y * st + p.z * ct);
            return place(V3(side * 0.14f + t.x * cy + t.z * sy, 0.615f + t.y, 0.085f - t.x * sy + t.z * cy));
        });
    }
}

// ------------------------------------------------------------------- outside
inline float Meadowland(float x, float z)
{
    const float r = std::sqrt(x * x + z * z);
    float y = 0.35f * std::sin(x * 0.021f + 1.0f) * std::sin(z * 0.017f) * Smooth(10.0f, 60.0f, r);
    y += 26.0f * Smooth(260.0f, 900.0f, r) * (TileFbm(x / 2600.0f + 5, z / 2600.0f + 5, 11, 11, 3, 1031) - 0.30f);
    y += 210.0f * Smooth(900.0f, 3300.0f, r) * Max(TileFbm(x / 5200.0f + 5, z / 5200.0f + 5, 9, 9, 5, 1033) - 0.22f, 0.0f);
    return y;
}
inline float FieldLevel(const Hall& h) { return h.floor - 0.42f; }
inline void Thicket(Builder& b, const V3& foot, float r, float tall, uint32_t id)
{
    const int lumps = 8;
    b.mat = Grove; b.NewPiece();
    for (int k = 0; k < lumps; k++)
    {
        const float a = 6.28f * Hash01(id, k, 1), q = k ? 0.50f * r : 0.0f, rr = r * (k ? 0.36f + 0.22f * Hash01(id, k, 2) : 0.62f);
        const V3 c = foot + V3(q * std::cos(a), tall * (k ? 0.40f + 0.36f * Hash01(id, k, 3) : 0.60f), q * std::sin(a));
        b.Surface(14, 9, [&](float u, float v) { const float t = 2 * kPi * u, f = kPi * v; const V3 d(std::sin(f) * std::cos(t), std::cos(f), std::sin(f) * std::sin(t)); return c + d * V3(rr, 0.42f * tall, rr) * (0.86f + 0.28f * Noise3(d * 2.3f + V3((float)(id % 97), (float)k, 0), 1041)); },
                  [&](float u, float v) { return P2{ u * 6 * r, v * 3 * r }; }, [&](const V3& p) { return p - c; });
    }
    Spike(b, foot - V3(0, 0.5f, 0), foot + V3(0, 0.5f * tall, 0), 0.05f * r, 0.03f * r, 5);
}
inline void BuildFields(Builder& b, const Hall& h)
{
    const float y0 = FieldLevel(h);
    b.mat = Heaven; b.NewPiece();
    b.Surface(48, 24, [&](float u, float v) { const float a = 2 * kPi * u, e = kPi * (v - 0.5f); return V3(6000.0f * std::cos(e) * std::cos(a), 6000.0f * std::sin(e), 6000.0f * std::cos(e) * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p * -1.0f; });
    auto ground = [&](float x, float z) { return y0 + Meadowland(x, z); };
    b.mat = Meadow; b.NewPiece();
    b.Surface(260, 84, [&](float u, float v) { const float a = 2 * kPi * u, r = 1.0f * std::pow(5600.0f, v); const float x = r * std::cos(a), z = r * std::sin(a); return V3(x, ground(x, z), z); }, [&](float u, float v) { const float a = 2 * kPi * u, r = std::pow(5600.0f, v); return P2{ r * std::cos(a), r * std::sin(a) }; }, [&](const V3&) { return V3(0, 1, 0); });
    // Long grass near by.
    for (int k = 0; k < 9000; k++)
    {
        const float r = 5.4f + 30.0f * std::pow(Hash01(k, 1, 1051), 1.6f), a = 0.05f + 2.95f * Hash01(k, 2, 1051);
        const V3 at = Afar(a, r, 0);
        if (at.x > -h.hw - 0.35f) continue;
        const V3 foot(at.x, ground(at.x, at.z) - 0.02f, at.z), lean(Hash01(k, 3, 1051) - 0.5f, 0, Hash01(k, 4, 1051) - 0.5f);
        const V3 side = Norm(V3(-at.z, 0, at.x)) * (0.007f + 0.0006f * r);
        const float tall = 0.16f + 0.26f * Hash01(k, 5, 1051);
        b.mat = Grass; if ((k & 7) == 0) b.NewPiece();
        const V3 n = Norm(V3(-at.x, 1.5f * r, -at.z));
        const uint32_t base = b.Add(foot - side, n, 0, 0);
        b.Add(foot + side, n, 1, 0); b.Add(foot + V3(0, tall, 0) + lean * (0.8f * tall), n, 0.5f, 1);
        for (uint32_t q = 0; q < 3; q++) b.mesh.i.push_back(base + q);
    }
    // The fence, and lavender along it.
    for (int k = 0; k < 13; k++)
    {
        const float z = -7.0f + 1.9f * (float)k, x = -h.hw - 3.4f + 0.10f * std::sin((float)k), xb = -h.hw - 3.4f + 0.10f * std::sin((float)(k + 1));
        const float ya = ground(x, z), yb = ground(xb, z + 1.9f);
        Beam(b, V3(x, ya - 0.2f, z), V3(x + 0.02f, ya + 0.88f, z), 0.11f, 0.11f, V3(1, 0, 0));
        if (k < 12) for (float t : { 0.36f, 0.70f }) Beam(b, V3(x + 0.05f, ya + t, z), V3(xb + 0.05f, yb + t, z + 1.9f), 0.035f, 0.095f);
    }
    for (int k = 0; k < 26; k++)
    {
        const float z = -6.4f + 0.82f * (float)k, x = -h.hw - (k & 1 ? 1.15f : 2.35f) - 0.5f * Hash01(k, 7, 1053);
        LavenderPot(b, V3(x, ground(x, z), z), 1.45f + 0.5f * Hash01(k, 8, 1053), 20, 1060 + k, false);
    }
    // Rolls of hay, 1.5 m across, over the field.
    const P2 rolls[] = { { 1.42f, 19 }, { 1.12f, 30 }, { 0.95f, 47 }, { 0.72f, 33 }, { 1.62f, 42 }, { 1.27f, 64 }, { 0.84f, 78 }, { 0.62f, 60 }, { 1.05f, 104 }, { 1.86f, 27 }, { 2.15f, 48 }, { 1.48f, 96 }, { 0.76f, 130 }, { 0.56f, 105 }, { 1.75f, 84 } };
    uint32_t id = 0;
    for (const P2& p : rolls)
    {
        const V3 at = Afar(p.a, p.b, 0);
        const float r = 0.78f, half = 0.66f, turn = 0.6f + 1.1f * Hash01(id, 1, 1071);
        const V3 c(at.x, ground(at.x, at.z) + 0.93f * r, at.z), ax(std::cos(turn), 0, std::sin(turn)), s(-ax.z, 0, ax.x);
        b.mat = Rolls; b.NewPiece();
        const P2 pr[6] = { { 0.0f, half }, { r * 0.5f, half + 0.015f }, { r * 0.93f, half }, { r, half - 0.06f }, { r, -half + 0.06f }, { r * 0.93f, -half } };
        for (int q = 0; q < 6; q++) { const P2 a = pr[q], e = q < 5 ? pr[q + 1] : P2{ 0.0f, -half };
            b.Surface(30, 1 + 3 * (q == 3), [&](float u, float v) { const float t = 2 * kPi * u, rr = Mix(a.a, e.a, v) * (1 + 0.025f * std::sin(5 * t) + 0.02f * std::sin(11 * t + 1)); return c + ax * Mix(a.b, e.b, v) + s * (rr * std::cos(t)) + V3(0, rr * std::sin(t), 0); }, [&](float u, float v) { return q == 3 ? P2{ u * 4.9f, v * 1.3f } : P2{ Mix(a.a, e.a, v) * 7.0f, u * 3.0f }; },
                      [&](const V3& o) { const V3 w = o - c; return q == 3 ? w - ax * Dot(w, ax) : ax * (q < 3 ? 1.0f : -1.0f); }); }
        id++;
    }
    // Hedgerows and woods.
    for (int k = 0; k < 190; k++)
    {
        const int line = k % 4;
        const float a = 0.0f + 3.1f * Hash01(k, 1, 1081), d = (line == 0 ? 150.0f : line == 1 ? 260.0f : line == 2 ? 420.0f : 700.0f) * (0.94f + 0.14f * std::sin(3 * a + (float)line)) + 18.0f * Hash01(k, 2, 1081);
        if (line == 0 && Hash01(k, 5, 1081) < 0.55f) continue;
        const V3 at = Afar(a, d, 0);
        const float s = 0.75f + 0.6f * Hash01(k, 3, 1081);
        Thicket(b, V3(at.x, ground(at.x, at.z), at.z), 5.0f * s * (1 + d / 900.0f), 8.5f * s, 1090 + k);
    }
}

inline void BuildBarn(Builder& b, const Hall& h)
{
    BuildBarnWalls(b, h);
    BuildFrameOfBarn(b, h);
    BuildFloor(b, h);
    BuildDrapes(b, h);
    BuildStringLights(b, h);
    for (int k = 0; k < std::min(h.bays, 4); k++) BarnLantern(b, HangingLantern(h, k), 1.15f, true);
    // A rug before the screen, and runners up the aisles' foot.
    auto rug = [&](const V3& c, float hx, float hz)
    {
        b.mat = Rug; b.NewPiece();
        b.Surface(44, 34, [&](float u, float v) { return c + V3((2 * u - 1) * hx, 0.009f + 0.003f * Noise3(V3(u * 9, v * 9, 0), 1099), (2 * v - 1) * hz); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 1, 0); });
        for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 60; k++) { const V3 p = c + V3((float)e * hx, 0.007f, (2 * ((float)k + 0.5f) / 60 - 1) * hz); if (k % 12 == 0) b.NewPiece(); b.mat = Knit; Spike(b, p, p + V3((float)e * 0.06f, -0.003f, 0.012f * (Hash01(k, e + 3) - 0.5f)), 0.003f, 0.002f, 4); }
    };
    const float deep = h.Edge(0, 0) - h.zF;
    rug(V3(0, h.floor, h.zF + 0.55f * deep), Min(2.35f, h.hw - 1.7f), 0.34f * deep);
    // Straw at both ends of the screen, with lanterns, candles and flowers.
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side;
        const V3 at = BaleAt(h, side);
        Bale(b, at, V3(0.48f, 0.5f * kBale, 0.27f), sd * 0.10f, 1101 + side);
        Bale(b, at + V3(sd * 0.10f, kBale, -0.03f), V3(0.40f, 0.5f * kBale, 0.25f), sd * -0.12f, 1105 + side);
        Bale(b, at + V3(sd * 0.05f, 0, 0.62f), V3(0.44f, 0.18f, 0.25f), sd * 0.25f, 1109 + side);
        BarnLantern(b, at + V3(sd * 0.12f, 2 * kBale, -0.05f), 1.35f);
        LooseCandle(b, at + V3(sd * -0.12f, 2 * kBale, 0.08f), 1.1f);
        LooseCandle(b, at + V3(sd * -0.10f, 0.36f, 0.60f), 1.2f); LooseCandle(b, at + V3(sd * 0.05f, 0.36f, 0.70f), 0.85f);
        BarnLantern(b, V3(sd * 0.52f * h.open, h.floor, h.zF + 0.42f), 1.15f);
        LavenderPot(b, V3(sd * (h.hw - 0.42f), h.floor, h.zF + 1.62f), 1.25f, 58, 1120 + side);
        LavenderPot(b, V3(sd * (h.open + 0.10f), h.floor, h.zF + 0.34f), 0.85f, 40, 1130 + side);
        for (int r = 0; r < kRows; r++)
        {
            const V3 c = CrateAt(h, r, side), up = c + V3(0, kCrate + 0.013f, 0);
            Crate(b, c, 0.20f, kCrate);
            BarnLantern(b, up + V3(0, -0.013f, 0), 1.25f);
            if (r == 1) Mug(b, up + V3(sd * -0.11f, 0, -0.13f), side > 0 ? 2.6f : 0.5f, Clay);
            else LooseCandle(b, up + V3(sd * 0.12f, 0, -0.13f), 0.8f);
        }
        // At the back: more straw, popcorn, lavender.
        const V3 rear(sd * (h.hw - 0.62f), h.t0 + 2 * h.riser, h.zB - 0.48f);
        Bale(b, rear, V3(0.46f, 0.26f, 0.30f), sd * 0.15f, 1140 + side);
        PopcornBowl(b, rear + V3(sd * -0.16f, 0.52f, 0), 1.15f, Clay);
        LooseCandle(b, rear + V3(sd * 0.10f, 0.52f, -0.12f), 1.0f);
        LavenderPot(b, rear + V3(sd * -0.02f, 0, -0.68f), 1.30f, 58, 1150 + side);
    }
    for (int k = 1; k < h.bays; k++) { const float z = h.zF + ((float)k + 0.42f) * h.bay, x = -h.hw + 0.34f; LavenderPot(b, V3(x, h.FloorAt(x, z), z), 1.15f, 50, 1160 + k); }
    // Vines up the corner posts and along the eaves.
    auto climb = [&](float x, float z, float along, uint32_t id, int count)
    {
        std::vector<V3> p;
        for (int k = 0; k <= 12; k++) p.push_back(V3(x + 0.05f * std::sin(1.1f * (float)k), Mix(h.FloorAt(x, z), h.cornice - 0.15f, (float)k / 12), z + 0.05f * std::cos(1.4f * (float)k)));
        for (int k = 1; k <= 8; k++) p.push_back(V3(x, h.cornice - 0.12f - 0.05f * std::sin((float)k), z + along * (float)k / 8));
        Vines(b, p, 0.21f, count, 0.085f, id);
    };
    climb(-h.hw + 0.16f, h.zF + 0.18f, 1.5f, 1171, 1500);
    climb(-h.hw + 0.16f, h.zF + 2 * h.bay, -0.9f, 1172, 1100);
    climb(-h.hw + 0.16f, h.zB - 0.20f, -1.9f, 1173, 1700);
    climb(h.hw - 0.16f, h.zF + 0.18f, 1.1f, 1174, 900);
    BuildFields(b, h);
}

inline std::vector<Glow> BarnGlows(const Hall& h)
{
    std::vector<Glow> g;
    std::vector<BulbSpot> bulbs;
    HungLines(h, &bulbs);
    // (Three bulbs to a patch: the bake asks each patch for each vertex.)
    for (size_t k = 1; k < bulbs.size(); k += 3) g.push_back({ bulbs[k].p - V3(0, 0.03f, 0), V3(0, 0, 0), 0.0105f, 0.2f, kCandle * 1.15f });
    return g;
}

// ------------------------------------------------------------------- its textures
inline Texel PlankTexel(float u, float v)
{
    // Eight boards to a tile, weathered: the grain runs along u.
    const float w = v * 8; const int board = (int)w & 7;
    const float f = Frac(w), shift = Hash01(board, 1201), butt = std::fabs(Frac(u + shift) - 0.5f);
    const float x = Frac(u + 0.31f * (float)board), y = v;
    const float wander = 0.030f * (TileFbm(x, y, 3, 16, 3, 1203 + board) - 0.5f);
    float grain = TileNoise(x * 5, (y + wander) * 210, 5, 210, 1205) * 0.55f + TileNoise(x * 9, (y + wander) * 460, 9, 460, 1207) * 0.45f;
    // A knot or two.
    float knot = 0;
    for (int k = 0; k < 2; k++) { const float kx = Hash01(board, k, 1209), ky = 0.25f + 0.5f * Hash01(board, k, 1210); float dx = Frac(x - kx + 0.5f) - 0.5f; const float d = std::sqrt(dx * dx * 40 + (f - ky) * (f - ky) * 1.6f); knot = Max(knot, Smooth(0.20f, 0.03f, d)); grain = Mix(grain, 0.5f + 0.5f * std::sin(90 * d), 0.6f * Smooth(0.42f, 0.05f, d)); }
    const float crack = Smooth(0.76f, 0.92f, TileNoise(x * 6, (y + wander) * 130, 6, 130, 1213)) * Smooth(0.45f, 0.7f, TileFbm(x, y, 4, 8, 3, 1215));
    const float gap = 1 - Smooth(0.012f, 0.045f, Min(f, 1 - f)), end = Smooth(0.4965f, 0.4990f, butt), age = TileFbm(u, v, 4, 6, 5, 1217), tone = 0.72f + 0.50f * Hash01(board, 1219);
    V3 c = Mix(V3(0.175f, 0.085f, 0.036f), V3(0.410f, 0.230f, 0.108f), grain) * tone;
    c = Mix(c, V3(0.27f, 0.215f, 0.17f), 0.28f * age);
    c = c * (1 - 0.62f * knot) * (1 - 0.75f * crack) * (1 - 0.88f * Max(gap, end));
    return { c, 0.30f + 0.16f * (1 - grain) - 0.15f * age, 0.62f + 0.16f * grain - 0.30f * crack - 0.60f * Max(gap, end) };
}
inline Texel HayTexel(float u, float v)
{
    // Stalks thrown every way, the last on top.
    V3 c(0.10f, 0.060f, 0.022f); float h = 0;
    for (int layer = 0; layer < 7; layer++)
    {
        const int n = 10 + 2 * layer;
        const float x = u * n, y = v * n; const int ix = (int)std::floor(x), iy = (int)std::floor(y);
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) for (int s = 0; s < 2; s++)
        {
            const int cx = ((ix + i) % n + n) % n, cy = ((iy + j) % n + n) % n;
            const uint32_t id = Hash(cx + 97 * cy, layer * 2 + s, 1221);
            const float px = (float)(ix + i) + Hash01(id, 1) - x, py = (float)(iy + j) + Hash01(id, 2) - y, a = (Hash01(id, 3) - 0.5f) * 2.3f, ca = std::cos(a), sa = std::sin(a);
            const float l = px * ca + py * sa, w = -px * sa + py * ca, wide = 0.050f + 0.030f * Hash01(id, 4);
            if (std::fabs(l) > 1.0f || std::fabs(w) > wide) continue;
            const float round = std::sqrt(1 - w * w / (wide * wide)), up = (float)(layer + 1) / 7 * 0.7f + 0.3f * round * 0.5f;
            if (up < h) continue;
            h = up; c = Mix(V3(0.42f, 0.265f, 0.085f), V3(0.80f, 0.60f, 0.27f), Hash01(id, 5)) * (0.45f + 0.55f * round) * (0.55f + 0.45f * (float)(layer + 1) / 7);
        }
    }
    return { c, 0.28f, h };
}
inline Texel RugTexel(float u, float v)
{
    // A faded Persian: a field of lozenges, a border of flowers, all mirrored.
    const float weave = 0.5f + 0.25f * std::sin(u * 2 * kPi * 330) + 0.25f * std::sin(v * 2 * kPi * 330), wear = TileFbm(u, v, 5, 5, 5, 1231);
    const float x = std::fabs(2 * u - 1), y = std::fabs(2 * v - 1), in = Min(1 - x, (1 - y) * 0.72f);
    const V3 red(0.255f, 0.040f, 0.034f), navy(0.050f, 0.042f, 0.085f), sand(0.520f, 0.385f, 0.235f), rose(0.420f, 0.140f, 0.095f);
    V3 c = red;
    auto star = [](float a, float b, float n, float sharp) { const float r = std::sqrt(a * a + b * b), t = std::atan2(b, a); return r * (1 + sharp * std::cos(n * t)); };
    if (in > 0.27f)
    {
        const float d = x * 1.0f / 0.70f + y / 0.62f, lattice = std::fabs(Frac(x * 5.5f + y * 4.4f) - 0.5f) + std::fabs(Frac(x * 5.5f - y * 4.4f) - 0.5f);
        c = Mix(red, navy, Smooth(0.62f, 0.60f, d)); c = Mix(c, sand, Smooth(0.035f, 0.02f, std::fabs(d - 0.61f)));
        c = Mix(c, sand, Smooth(0.10f, 0.05f, lattice)); c = Mix(c, rose, Smooth(0.80f, 0.86f, lattice));
        const float m = star(x, y * 0.85f, 8, 0.16f); c = Mix(c, rose, Smooth(0.30f, 0.28f, m)); c = Mix(c, sand, Smooth(0.20f, 0.18f, m)); c = Mix(c, navy, Smooth(0.13f, 0.11f, m)); c = Mix(c, rose, Smooth(0.05f, 0.04f, m));
    }
    else
    {
        c = in > 0.225f || in < 0.045f ? navy : sand * 0.62f;
        const float along = x > y * 0.72f + 0.28f ? y * 7 : x * 10, fx = Frac(along) - 0.5f, fy = (in - 0.135f) * 7.5f, f = star(fx, fy, 6, 0.28f);
        if (in > 0.045f && in < 0.225f) { c = Mix(c, red, Smooth(0.42f, 0.38f, f)); c = Mix(c, sand, Smooth(0.25f, 0.22f, f)); c = Mix(c, navy, Smooth(0.13f, 0.10f, f)); }
        else c = Mix(c, rose, Smooth(0.16f, 0.12f, std::fabs(Frac(along * 3) - 0.5f)));
        c = Mix(c, sand, Smooth(0.010f, 0.006f, std::fabs(in - 0.225f)) + Smooth(0.010f, 0.006f, std::fabs(in - 0.045f)));
    }
    c = Mix(c, V3(0.33f, 0.20f, 0.14f), 0.42f * wear);
    return { c * (0.72f + 0.45f * weave), 0.08f, 0.4f * weave + 0.4f * wear };
}
} // namespace lux
