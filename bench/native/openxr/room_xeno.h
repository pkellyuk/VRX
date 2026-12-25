#pragma once

// The xeno cinema (XHALLS.md): the halls' rows (room_luxury.h) inside something that was grown,
// not built. Walls of cable and sinew, great ribs of bronze bone that climb to a ring in the roof
// with a creature asleep in its pod above it, specimens in lit jars, guardians half machine, a floor
// of steel grating, and recliners with a spine down their backs. Included at the end of
// room_luxury.h, after room_neon.h.

namespace lux
{
static const V3 kEmber(1.0f, 0.57f, 0.24f);

// ------------------------------------------------------------------- the layout
struct Eye { V3 c; float a, b; };               // the ring in the roof: its middle, half its width and its depth
inline Eye XenoEye(const Hall& h) { return { V3(0, h.apex - 0.52f, Mix(h.zF, h.zB, 0.43f)), Min(1.55f, 0.36f * h.hw), 1.02f }; }
inline V3 XenoPod(const Hall& h) { const Eye e = XenoEye(h); return e.c + V3(0.10f, 0.52f, 0.0f); }
struct XenoStand { int side; V3 p; bool jar; };  // what stands between the ribs, on the floor
inline std::vector<XenoStand> XenoStands(const Hall& h)
{
    std::vector<XenoStand> v;
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < h.bays; k++)
    {
        const float x = (float)side * (h.hw - (((k + (side > 0)) & 1) ? 0.44f : 0.40f)), z = h.zF + ((float)k + (k == 0 ? 0.62f : 0.5f)) * h.bay;
        v.push_back({ side, V3(x, Max(h.FloorAt(x, z - 0.25f), h.FloorAt(x, z + 0.25f)), z), side < 0 ? (k & 1) == 0 : (k & 1) == 1 });
    }
    return v;
}
static const float kJarFoot = 1.02f, kJarTall = 0.60f, kJarR = 0.165f;
inline float RibZ(const Hall& h, int k) { return h.zF + (k == 0 ? 0.40f : (float)k * h.bay); }
// Half the room's width at a height: the shell leans in as it climbs (BuildXenoShell).
inline float XenoWide(const Hall& h, float y)
{
    const float base = h.floor - 0.45f, s = std::pow(Sat((y - base) / (h.apex + 0.10f - base)), 1.0f / 0.62f);
    return (h.hw + 0.15f) * std::pow(Max(1 - s * s, 0.0f), 0.23f) - 0.13f * Smooth(0.0f, 0.4f, s) - 0.06f;
}
inline V3 RibFoot(const Hall& h, int side, int k) { const float x = (float)side * (h.hw - 0.34f), z = RibZ(h, k); return V3(x, h.FloorAt(x, z + 0.28f), z); }

inline void XenoLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear();
    const Eye e = XenoEye(h);
    h.lamps.push_back({ e.c + V3(-0.95f, 0.22f, 0.10f), -4.6f });
    for (const XenoStand& s : XenoStands(h)) if (s.jar) h.lamps.push_back({ s.p + V3(0, kJarFoot + 0.5f * kJarTall, 0), 0.34f });
}

// ------------------------------------------------------------------- grown things
// A smooth line through points.
inline std::vector<V3> Through(const std::vector<V3>& c, float step)
{
    std::vector<V3> out;
    const int n = (int)c.size();
    for (int k = 0; k + 1 < n; k++)
    {
        const V3 a = c[(size_t)std::max(k - 1, 0)], p = c[(size_t)k], q = c[(size_t)k + 1], d = c[(size_t)std::min(k + 2, n - 1)];
        const int cuts = std::max(1, (int)std::lround(Len(q - p) * 1.06f / step));
        for (int i = 0; i < cuts; i++)
        {
            const float t = (float)i / cuts, t2 = t * t, t3 = t2 * t;
            out.push_back((p * 2.0f + (q - a) * t + (a * 2.0f - p * 5.0f + q * 4.0f - d) * t2 + (p * 3.0f - a - q * 3.0f + d) * t3) * 0.5f);
        }
    }
    out.push_back(c.back());
    return out;
}
// A round body along a line: rad(s, length, angle) is its radius s metres along it.
template <typename R>
inline void Limbed(Builder& b, const std::vector<V3>& path, int sides, R rad, bool closed = false)
{
    const int n = (int)path.size();
    if (n < 2) return;
    std::vector<float> s((size_t)n, 0.0f);
    for (int k = 1; k < n; k++) s[(size_t)k] = s[(size_t)k - 1] + Len(path[(size_t)k] - path[(size_t)k - 1]);
    const float total = s.back() + (closed ? Len(path[0] - path.back()) : 0.0f);
    auto dir = [&](int k) { const V3 d = closed ? path[(size_t)((k + 1) % n)] - path[(size_t)((k + n - 1) % n)] : path[(size_t)std::min(k + 1, n - 1)] - path[(size_t)std::max(k - 1, 0)]; return Norm(d); };
    V3 t = dir(0), x = Norm(Cross(t, std::fabs(t.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0)));
    const uint32_t base = (uint32_t)b.mesh.v.size();
    const int rings = closed ? n + 1 : n;
    const float girth = 2 * kPi * rad(0.5f * total, total, 0.0f), wide = girth < 0.45f ? 0.35f : 0.62f * Max(std::round(girth / 0.62f), 1.0f);
    for (int k = 0; k < rings; k++)
    {
        const int q = k % n;
        t = dir(q); x = Norm(x - t * Dot(x, t));
        const V3 y = Cross(t, x);
        const float at = k == n ? total : s[(size_t)q];
        for (int j = 0; j <= sides; j++)
        {
            const float a = 2 * kPi * (float)(j % sides) / sides, e = 0.002f, da = 0.02f;
            const V3 out = x * std::cos(a) + y * std::sin(a), round = y * std::cos(a) - x * std::sin(a);
            const float r = rad(at, total, a), ds = (rad(at + e, total, a) - rad(at - e, total, a)) / (2 * e), dt = (rad(at, total, a + da) - rad(at, total, a - da)) / (2 * da);
            b.Add(path[(size_t)q] + out * r, Norm(out - t * ds - round * (dt / Max(r, 0.004f))), (float)j / sides * wide, at);
        }
    }
    for (int k = 0; k + 1 < rings; k++) for (int j = 0; j < sides; j++) { const uint32_t a = base + (uint32_t)(k * (sides + 1) + j); b.Quad(a, a + 1, a + (uint32_t)sides + 2, a + (uint32_t)sides + 1); }
}
// A ribbed hose.
inline void Hose(Builder& b, const std::vector<V3>& ctrl, float r, float pitch, int sides = 9, bool closed = false)
{
    b.mat = XenoHose; b.NewPiece();
    std::vector<V3> p = closed ? ctrl : Through(ctrl, pitch / 3);
    Limbed(b, p, sides, [&](float s, float, float) { return r * (0.86f + 0.20f * std::pow(std::fabs(std::sin(kPi * s / pitch)), 0.7f)); }, closed);
}
// Bone: knuckled where it is jointed, fluted along, thin between.
inline void BoneLimb(Builder& b, const std::vector<V3>& ctrl, float r0, float r1, float r2, float knuckle, int sides, float step, uint8_t mat = XenoBone)
{
    b.mat = mat; b.NewPiece();
    const float phase = 6.28f * (float)b.seed / 255.0f;
    Limbed(b, Through(ctrl, step), sides, [&](float s, float total, float a)
    {
        const float t = s / total, r = t < 0.5f ? Mix(r0, r1, Smooth(0.0f, 0.5f, t)) : Mix(r1, r2, Smooth(0.5f, 1.0f, t));
        const float q = s / knuckle, joint = std::exp(-std::pow((q - std::floor(q) - 0.5f) / 0.20f, 2.0f)), groove = std::exp(-std::pow((q - std::floor(q) - 0.02f) / 0.05f, 2.0f)) + std::exp(-std::pow((q - std::floor(q) - 1.02f) / 0.05f, 2.0f));
        return r * (1 + 0.07f * joint - 0.09f * groove + 0.075f * std::sin(3 * a + phase + 1.3f * s) + 0.035f * std::sin(7 * a - 2.1f * s));
    });
}
// A small lamp let into something: an ember behind a dark frame.
inline void EmberLamp(Builder& b, const V3& c, const V3& n, float w, float t)
{
    const V3 up = Norm(V3(0, 1, 0) - n * n.y), s = Cross(up, n);
    b.mat = Case; b.NewPiece(); b.Cushion(V3(w + 0.020f, t + 0.020f, 0.018f), 0.012f, 0.004f, 3, [&](const V3& p) { return c + s * p.x + up * p.y + n * p.z; });
    b.mat = XenoEmber; b.NewPiece(); b.Cushion(V3(w, t, 0.008f), 0.007f, 0.004f, 3, [&](const V3& p) { return c + s * p.x + up * p.y + n * (p.z + 0.018f); });
}

// ------------------------------------------------------------------- sculpture (room_hell.h Net)
// One vertebra: a drum, a spine behind (+z), a wing each side; one unit high.
inline float VertebraDistance(const V3& p)
{
    const float r = std::hypot(p.x, p.z * 1.15f), drum = Max(r - (0.36f + 0.10f * std::cos(2 * kPi * p.y)*-1.0f), std::fabs(p.y) - 0.40f);
    float d = drum;
    const V3 q(std::fabs(p.x), p.y, p.z);
    d = Join(d, Limb(q, V3(0.25f, 0.05f, 0.10f), V3(0.82f, -0.10f, 0.02f), 0.17f, 0.075f), 0.16f);
    d = Join(d, Limb(q, V3(0.0f, 0.02f, 0.30f), V3(0.0f, -0.22f, 0.74f), 0.17f, 0.080f), 0.16f);
    d = Join(d, Limb(q, V3(0.18f, 0.30f, 0.28f), V3(0.24f, 0.62f, 0.30f), 0.10f, 0.06f), 0.10f);
    return d;
}
inline Blob Vertebra(float cell) { return Net(V3(-1.0f, -0.62f, -0.6f), V3(1.0f, 0.78f, 0.95f), cell, VertebraDistance); }

// A sleeper: a long smooth skull bowed over a curled spine and tail. About one unit across, facing -x.
inline Blob Sleeper(float cell)
{
    std::vector<V3> spine;
    for (int k = 0; k <= 14; k++) { const float t = (float)k / 14, a = Mix(1.30f, -2.75f, t), r = Mix(0.40f, 0.21f, t); spine.push_back(V3(0.02f + r * std::cos(a), -0.06f + r * std::sin(a), 0.10f * t * std::sin(3.0f * t))); }
    auto f = [spine](const V3& p)
    {
        float d = Join(Egg(p, V3(-0.16f, 0.30f, 0), V3(0.21f, 0.155f, 0.145f)), Egg(p, V3(0.06f, 0.36f, 0), V3(0.25f, 0.125f, 0.115f)), 0.10f);      // the skull, drawn out behind
        const V3 m(p.x, p.y, std::fabs(p.z));
        d = Join(d, Egg(m, V3(-0.29f, 0.19f, 0), V3(0.085f, 0.065f, 0.070f)), 0.07f);
        d = Carve(d, Egg(m, V3(-0.325f, 0.285f, 0.085f), V3(0.045f, 0.030f, 0.040f)), 0.035f);
        d = Join(d, Egg(m, V3(-0.300f, 0.280f, 0.078f), V3(0.034f, 0.026f, 0.034f)), 0.010f);
        for (size_t k = 0; k + 1 < spine.size(); k++) { const float t = (float)k / 14, w = Mix(0.135f, 0.022f, std::pow(t, 0.8f)); d = Join(d, Limb(p, spine[k], spine[k + 1], w, w * 0.93f), 0.05f); }
        for (size_t k = 1; k < spine.size() - 2; k++) { const V3 o = Norm(spine[k] - V3(0.02f, -0.06f, 0)); d = Join(d, Egg(p, spine[k] + o * Mix(0.125f, 0.03f, (float)k / 14), V3(0.022f, 0.022f, 0.016f)), 0.03f); }
        d = Join(d, Egg(m, V3(0.15f, 0.02f, 0), V3(0.17f, 0.19f, 0.135f)), 0.07f);
        // Arms folded under the jaw, legs drawn up.
        d = Join(d, Limb(m, V3(0.10f, 0.12f, 0.12f), V3(-0.10f, -0.02f, 0.16f), 0.040f, 0.030f), 0.03f);
        d = Join(d, Limb(m, V3(-0.10f, -0.02f, 0.16f), V3(-0.22f, 0.10f, 0.08f), 0.028f, 0.018f), 0.02f);
        d = Join(d, Limb(m, V3(0.16f, -0.18f, 0.10f), V3(-0.13f, -0.12f, 0.17f), 0.062f, 0.042f), 0.04f);
        d = Join(d, Limb(m, V3(-0.13f, -0.12f, 0.17f), V3(-0.02f, -0.34f, 0.11f), 0.038f, 0.022f), 0.03f);
        return d;
    };
    return Net(V3(-0.52f, -0.56f, -0.32f), V3(0.58f, 0.58f, 0.32f), cell, f);
}

// A guardian: armoured bone and cable in the shape of a tall figure, 1.80 m, facing +z.
inline Blob Guardian(float cell)
{
    auto f = [](const V3& p)
    {
        const V3 m(std::fabs(p.x), p.y, p.z);
        // The skull: smooth, drawn back, no eyes.
        float d = Join(Egg(m, V3(0, 1.635f, 0.015f), V3(0.074f, 0.098f, 0.090f)), Egg(m, V3(0, 1.685f, -0.085f), V3(0.066f, 0.070f, 0.150f)), 0.05f);
        d = Join(d, Egg(m, V3(0, 1.555f, 0.050f), V3(0.044f, 0.040f, 0.048f)), 0.035f);
        d = Carve(d, Egg(m, V3(0.034f, 1.628f, 0.100f), V3(0.021f, 0.013f, 0.030f)), 0.018f);
        d = Carve(d, Limb(m, V3(0, 1.552f, 0.105f), V3(0.030f, 1.556f, 0.090f), 0.005f, 0.003f), 0.008f);
        // Neck: cables round a column.
        d = Join(d, Limb(p, V3(0, 1.40f, -0.030f), V3(0, 1.57f, -0.005f), 0.036f, 0.034f), 0.02f);
        d = Join(d, Limb(m, V3(0.060f, 1.395f, 0.02f), V3(0.040f, 1.56f, -0.02f), 0.013f, 0.012f), 0.012f);
        // The breastplate: a keel with ribs that wrap to it.
        float chest = Egg(m, V3(0, 1.245f, -0.010f), V3(0.150f, 0.185f, 0.112f));
        const float wave = std::sin((p.y + 0.55f * m.x - 0.18f * p.z) * 2 * kPi / 0.052f);
        chest += 0.0085f * wave * Smooth(1.37f, 1.32f, p.y);
        d = Join(d, chest, 0.03f);
        d = Join(d, Limb(p, V3(0, 1.36f, 0.090f), V3(0, 1.10f, 0.098f), 0.017f, 0.011f), 0.02f);
        d = Join(d, Limb(m, V3(0.015f, 1.385f, 0.062f), V3(0.185f, 1.410f, -0.02f), 0.017f, 0.021f), 0.02f);
        // The waist is a spine and hoses; the pelvis a plate.
        d = Join(d, Limb(p, V3(0, 1.10f, -0.015f), V3(0, 0.90f, -0.010f), 0.046f, 0.050f) + 0.006f * std::sin(p.y * 2 * kPi / 0.034f), 0.03f);
        d = Join(d, Limb(m, V3(0.095f, 1.10f, 0.02f), V3(0.075f, 0.92f, 0.03f), 0.016f, 0.017f) + 0.003f * std::sin(p.y * 2 * kPi / 0.018f), 0.014f);
        d = Join(d, Egg(m, V3(0.055f, 0.885f, 0), V3(0.100f, 0.078f, 0.088f)), 0.04f);
        d = Join(d, Limb(p, V3(0, 0.92f, 0.082f), V3(0, 0.80f, 0.060f), 0.030f, 0.020f), 0.03f);
        // Legs: long bones, knuckled knees, cables behind.
        d = Join(d, Limb(m, V3(0.092f, 0.86f, 0), V3(0.088f, 0.50f, 0.012f), 0.072f, 0.042f) - 0.005f * std::sin(m.x * 190.0f), 0.03f);
        d = Join(d, Egg(m, V3(0.088f, 0.475f, 0.022f), V3(0.045f, 0.055f, 0.048f)), 0.02f);
        d = Join(d, Limb(m, V3(0.088f, 0.45f, 0), V3(0.085f, 0.09f, -0.02f), 0.047f, 0.026f), 0.03f);
        d = Join(d, Limb(m, V3(0.088f, 0.40f, -0.045f), V3(0.085f, 0.12f, -0.045f), 0.020f, 0.012f) + 0.003f * std::sin(p.y * 2 * kPi / 0.020f), 0.012f);
        d = Join(d, Limb(m, V3(0.085f, 0.055f, -0.03f), V3(0.098f, 0.025f, 0.120f), 0.036f, 0.022f), 0.03f);
        // Shoulders and arms.
        d = Join(d, Egg(m, V3(0.205f, 1.375f, -0.015f), V3(0.058f, 0.062f, 0.062f)), 0.03f);
        d = Join(d, Limb(m, V3(0.215f, 1.35f, -0.015f), V3(0.245f, 1.08f, -0.030f), 0.037f, 0.028f), 0.02f);
        d = Join(d, Egg(m, V3(0.247f, 1.065f, -0.032f), V3(0.033f, 0.040f, 0.036f)), 0.015f);
        d = Join(d, Limb(m, V3(0.247f, 1.05f, -0.03f), V3(0.240f, 0.80f, 0.035f), 0.031f, 0.020f) + 0.003f * std::sin(p.y * 2 * kPi / 0.024f), 0.02f);
        for (int k = 0; k < 4; k++) { const float z = 0.010f + 0.018f * (float)k; d = Join(d, Limb(m, V3(0.240f, 0.80f, 0.02f + 0.5f * (z - 0.02f)), V3(0.236f - 0.004f * (float)k, 0.640f + 0.012f * (float)std::abs(k - 1), z + 0.03f), 0.011f, 0.006f), 0.008f); }
        // Pipes from its back.
        d = Join(d, Limb(m, V3(0.07f, 1.33f, -0.09f), V3(0.10f, 1.50f, -0.17f), 0.024f, 0.020f), 0.02f);
        return d;
    };
    return Net(V3(-0.32f, -0.03f, -0.27f), V3(0.32f, 1.79f, 0.17f), cell, f);
}

// ------------------------------------------------------------------- the shell
inline float Sinew(const V3& p, float along, uint32_t seed)
{
    // Bundles of cable of two sizes that run `along` ... , pressed together.
    const float warp = 0.30f * (Fbm3(p * 0.75f, 3, seed) - 0.5f), broad = std::pow(std::fabs(std::sin(kPi * (along + 1.6f * warp) / 0.36f)), 0.55f), fine = std::pow(std::fabs(std::sin(kPi * (along + 2.3f * warp) / 0.145f)), 0.6f);
    const float which = Smooth(0.42f, 0.56f, Noise3(p * 1.15f, seed + 9));
    return Mix(0.125f * broad, 0.050f * fine + 0.02f, which) + 0.028f * Crag(p * 1.5f, seed + 5);
}
inline void BuildXenoShell(Builder& b, const Hall& h)
{
    const float base = h.floor - 0.45f, crown = h.apex + 0.10f, X = h.hw + 0.15f, z0 = h.zF - 0.30f, z1 = h.zB + 0.30f, girth = 2.0f * (crown - base) + 1.7f * X;
    const Eye eye = XenoEye(h);
    b.mat = XenoWall; b.NewPiece(); b.seed = 0;
    const int nz = (int)((z1 - z0) / 0.040f), na = (int)(girth / 0.070f);
    std::vector<V3> grid((size_t)(nz + 1) * (na + 1));
    ParallelFor(na + 1, 4, [&](int j)
    {
        const float v = (float)j / na, c = std::cos(kPi * v), s = std::sin(kPi * v), sx = -std::copysign(std::pow(std::fabs(c), 0.46f), c), sy = std::pow(Max(s, 0.0f), 0.62f), up = Smooth(0.60f, 0.97f, sy);
        const V3 in = Norm(V3(-sx * (1.0f - up), -0.10f - up, 0));
        for (int i = 0; i <= nz; i++) { const V3 p(sx * X, base + (crown - base) * sy, Mix(z0, z1, (float)i / nz)); grid[(size_t)j * (nz + 1) + i] = p + in * Sinew(p, p.z, 4101); }
    });
    auto lay = [&](const std::vector<V3>& g, int nu, int nv, const std::function<V3(const V3&)>& to, const std::function<bool(const V3&)>& cut, float ku, float kv)
    {
        const uint32_t first = (uint32_t)b.mesh.v.size();
        for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++)
        {
            auto at = [&](int x, int y) { return g[(size_t)std::min(std::max(y, 0), nv) * (nu + 1) + (size_t)std::min(std::max(x, 0), nu)]; };
            V3 n = Cross(at(i + 1, j) - at(i - 1, j), at(i, j + 1) - at(i, j - 1));
            const V3 p = at(i, j), want = to(p);
            n = Len(n) > 1e-12f ? Norm(n) : Norm(want);
            b.Add(p, Dot(n, want) < 0 ? n * -1.0f : n, (float)i / nu * ku, (float)j / nv * kv);
        }
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++)
        {
            const uint32_t a = (uint32_t)(j * (nu + 1) + i), q[4] = { a, a + 1, a + (uint32_t)nu + 2, a + (uint32_t)nu + 1 };
            if (cut && cut(g[q[0]]) && cut(g[q[1]]) && cut(g[q[2]]) && cut(g[q[3]])) continue;
            b.Quad(first + q[0], first + q[1], first + q[2], first + q[3]);
        }
    };
    lay(grid, nz, na, [&](const V3& p) { return V3(-p.x, -0.5f * (p.y - 0.3f * crown), 0); },
        [&](const V3& p) { return p.y > eye.c.y && std::hypot((p.x - eye.c.x) / (eye.a + 0.10f), (p.z - eye.c.z) / (eye.b + 0.10f)) < 1; }, z1 - z0, girth);
    // The ends: the front one open round the screen.
    const float ex = h.hw + 0.45f, ya = base, yb = crown + 0.25f, margin = 0.36f, m = Min(margin, Min(h.bottom - h.floor - 0.10f, Max(h.apex - h.top - 0.5f, 0.12f)));
    for (int end = 0; end < 2; end++)
    {
        const int nx = (int)(2 * ex / 0.042f), ny = (int)((yb - ya) / 0.075f);
        std::vector<V3> g((size_t)(nx + 1) * (ny + 1));
        ParallelFor(ny + 1, 4, [&](int j) { for (int i = 0; i <= nx; i++) { const V3 p(Mix(-ex, ex, (float)i / nx), Mix(ya, yb, (float)j / ny), end ? 50.0f : 20.0f); const float d = Sinew(p, p.x, 4102 + end); g[(size_t)j * (nx + 1) + i] = V3(p.x, p.y, end ? h.zB + 0.06f - d : h.zF - 0.13f + d); } });
        b.NewPiece(); b.seed = 0;
        lay(g, nx, ny, [&](const V3&) { return V3(0, 0, end ? -1.0f : 1.0f); }, end ? std::function<bool(const V3&)>() : [&](const V3& p) { return std::fabs(p.x) < h.open + m && p.y > h.bottom - m && p.y < h.top + m; }, 2 * ex, yb - ya);
    }
    // The screen in its black surround.
    const Frame front{ V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) };
    b.mat = Black; b.NewPiece();
    b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, -h.open - 0.5f, h.open + 0.5f, h.bottom - 0.5f, h.top + 0.5f, 0, false, 0.35f);
    ScreenSurface(b, h);
    const std::vector<P2> open{ { -h.open, h.bottom }, { h.open, h.bottom }, { h.open, h.top }, { -h.open, h.top } };
    b.NewPiece(); b.mat = Black; b.Sweep(front, open, true, Outwards({ { 0.0f, -h.zF - 0.09f }, { 0.0f, 0.030f }, { m, 0.045f }, { m + 0.07f, 0.02f } }), 0.2f);
    b.mat = Case; b.NewPiece(); b.Sweep(front, open, true, Outwards({ { m - 0.01f, 0.03f }, { m, 0.075f }, { m + 0.035f, 0.090f }, { m + 0.075f, 0.07f }, { m + 0.10f, -0.03f } }), 0.14f);
}

// The ring in the roof, the chamber above it and who sleeps there.
inline void BuildXenoEye(Builder& b, const Hall& h, const Blob& sleeper)
{
    const Eye e = XenoEye(h);
    auto ring = [&](float grow, float y, int n) { std::vector<V3> p; for (int k = 0; k < n; k++) { const float a = 2 * kPi * (float)k / n; p.push_back(e.c + V3((e.a + grow) * std::cos(a), y, (e.b + grow) * std::sin(a))); } return p; };
    // Its lips: bone, then hoses one inside the other.
    b.mat = XenoBone; b.NewPiece();
    Limbed(b, ring(0.21f, 0.02f, 300), 20, [](float s, float total, float a) { const float q = s / total * 22, j = q - std::floor(q); return 0.150f * (1 + 0.16f * std::exp(-std::pow((j - 0.5f) / 0.12f, 2.0f)) + 0.05f * std::sin(4 * a)); }, true);
    Hose(b, ring(0.045f, -0.035f, 660), 0.062f, 0.050f, 12, true);
    Hose(b, ring(0.40f, 0.10f, 560), 0.075f, 0.075f, 11, true);
    Hose(b, ring(-0.040f, 0.06f, 600), 0.040f, 0.050f, 10, true);
    // The chamber: a drum ribbed with cable, and a dome of pale light.
    b.mat = XenoWall; b.NewPiece(); b.seed = 0;
    const float tall = 0.62f, dome = 0.85f;
    b.Surface(220, 10, [&](float u, float v) { const float a = 2 * kPi * u, q = 0.03f * std::pow(std::fabs(std::sin(36 * a)), 0.6f); return e.c + V3((e.a + 0.09f - q) * std::cos(a), tall * v, (e.b + 0.09f - q) * std::sin(a)); }, [&](float u, float v) { return P2{ u * 8, v * tall }; }, [&](const V3& p) { return V3(e.c.x - p.x, 0, e.c.z - p.z); });
    b.mat = XenoVoid; b.NewPiece();
    b.Surface(96, 20, [&](float u, float v) { const float a = 2 * kPi * u, t = 0.5f * kPi * v; return e.c + V3((e.a + 0.10f) * std::cos(a) * std::cos(t), tall - 0.01f + dome * std::sin(t), (e.b + 0.10f) * std::sin(a) * std::cos(t)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return e.c - p; });
    for (int k = 0; k < 13; k++)
    {
        const float a = 2 * kPi * ((float)k + 0.3f * Hash01(k, 41)) / 13, w = a + 0.9f * (Hash01(k, 42) - 0.5f);
        const V3 p0 = e.c + V3((e.a + 0.02f) * std::cos(a), 0.10f, (e.b + 0.02f) * std::sin(a)), p1 = e.c + V3(e.a * 0.93f * std::cos(a), 0.60f, e.b * 0.93f * std::sin(a)), p2 = e.c + V3(e.a * 0.62f * std::cos(w), 1.16f, e.b * 0.62f * std::sin(w)), p3 = e.c + V3(0.2f * std::cos(w), 1.36f, 0.2f * std::sin(w));
        if (k % 3 == 0) BoneLimb(b, { p0, p1, p2, p3 }, 0.055f, 0.042f, 0.030f, 0.17f, 11, 0.025f); else Hose(b, { p0, p1, p2, p3 }, 0.024f + 0.014f * Hash01(k, 43), 0.036f, 8);
    }
    // The pod.
    const V3 c = XenoPod(h), r(0.86f, 0.44f, 0.56f);
    auto egg = [&](float grow, float u, float v) { const float a = 2 * kPi * u, t = kPi * (v - 0.5f); return c + V3((r.x + grow) * std::cos(t) * std::cos(a), (r.y + grow) * std::sin(t), (r.z + grow) * std::cos(t) * std::sin(a)); };
    b.mat = XenoGlass; b.NewPiece(); b.seed = 1;
    b.Surface(64, 32, [&](float u, float v) { return egg(0, u, v); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p - c; });
    b.mat = XenoFlesh; b.NewPiece();
    Stamp(b, sleeper, Facing(c + V3(0.02f, -0.02f, 0), V3(0.10f, -0.62f, 0.78f), 0.78f));
    b.mat = XenoEmber; b.NewPiece(); b.Lathe(c + V3(0.46f, 0.02f, 0.08f), { { 0.001f, 0.055f }, { 0.040f, 0.040f }, { 0.055f, 0.0f }, { 0.040f, -0.040f }, { 0.001f, -0.055f } }, 18);
    for (int k = 0; k < 4; k++) { const float a = 1.6f * (float)k + 0.5f; Hose(b, { c + V3(0.46f, 0.02f, 0.08f), c + V3(0.40f + 0.12f * std::cos(a), 0.14f * std::sin(a), 0.14f), c + V3(0.20f, 0.10f * std::sin(a) - 0.08f, 0.10f * std::cos(a)) }, 0.012f, 0.018f, 7); }
    // Straps that hold it, over its shoulders.
    for (int k = -1; k <= 1; k++)
    {
        std::vector<V3> p; const float x = 0.42f * (float)k, q = std::sqrt(1 - x * x / (r.x * r.x));
        for (int i = 0; i <= 12; i++) { const float t = Mix(0.12f, kPi - 0.12f, (float)i / 12); p.push_back(c + V3(x, (r.y * q + 0.012f) * std::sin(t), (r.z * q + 0.012f) * std::cos(t))); }
        BoneLimb(b, p, 0.026f, 0.020f, 0.026f, 0.10f, 9, 0.02f);
        Hose(b, { p[6], p[6] + V3(0.04f, 0.18f, 0), p[6] + V3(0.10f, 0.42f, 0.05f) }, 0.026f, 0.036f, 8);
    }
    // The lens under it all.
    b.mat = Pane; b.NewPiece();
    b.Surface(60, 8, [&](float u, float v) { const float a = 2 * kPi * u; return e.c + V3(e.a * v * std::cos(a), 0.03f - 0.09f * (1 - v * v), e.b * v * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, -1, 0); });
}

// The great ribs: from their feet by the walls up to the ring.
inline std::vector<V3> RibLine(const Hall& h, int side, int k)
{
    const Eye e = XenoEye(h);
    const V3 f = RibFoot(h, side, k);
    const float sd = (float)side, a = std::atan2((f.z - e.c.z) * 0.62f, sd * 2.2f);
    const V3 on = e.c + V3((e.a + 0.27f) * std::cos(a), 0.10f, (e.b + 0.27f) * std::sin(a));
    const float y3 = h.apex - 1.65f, y4 = Max(h.apex - 0.82f, SightLine(h, f.z) + 0.25f), y2 = Mix(f.y + 0.55f, y3, 0.55f);
    return { f - V3(0, 0.05f, 0), f + V3(-sd * 0.03f, 0.55f, 0), V3(sd * (XenoWide(h, y2) - 0.10f), y2, f.z + 0.02f), V3(sd * (XenoWide(h, y3) - 0.15f), y3, f.z), V3(sd * (XenoWide(h, y4) - 0.20f), y4, Mix(f.z, on.z, 0.16f)), V3(Mix(sd * h.hw, on.x, 0.68f), h.apex - 0.46f, Mix(f.z, on.z, 0.58f)), on };
}
inline void BuildXenoRibs(Builder& b, const Hall& h)
{
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k <= h.bays; k++)
    {
        if (k == h.bays) continue;
        const float sd = (float)side;
        const uint32_t id = Hash((uint32_t)k, (uint32_t)(side + 2), 4201);
        const std::vector<V3> line = RibLine(h, side, k);
        BoneLimb(b, line, 0.190f, 0.130f, 0.165f, 0.27f, 22, 0.030f);
        // Its foot: a flared claw on a plinth, with an ember let in.
        const V3 f = RibFoot(h, side, k);
        b.mat = Case; b.NewPiece(); Block(b, f + V3(0, 0.10f, 0), V3(0.24f, 0.10f, 0.25f), 0.03f, 5);
        b.mat = XenoBone; b.NewPiece(); b.Lathe(f + V3(0, 0.20f, 0), { { 0.165f, 0.30f }, { 0.185f, 0.18f }, { 0.215f, 0.08f }, { 0.235f, 0.03f }, { 0.235f, 0.0f } }, 28);
        EmberLamp(b, f + V3(-sd * 0.222f, 0.30f, 0), Norm(V3(-sd, 0.18f, 0)), 0.038f, 0.066f);
        for (int q = -1; q <= 1; q += 2) BoneLimb(b, { f + V3(-sd * 0.10f, 0.05f, 0.20f * (float)q), f + V3(-sd * 0.13f, 0.32f, 0.17f * (float)q), f + V3(-sd * 0.02f, 0.75f, 0.10f * (float)q), f + V3(sd * 0.06f, 1.15f, 0.03f * (float)q) }, 0.060f, 0.045f, 0.018f, 0.19f, 11, 0.024f);
        // Sinews from the rib to the wall and the roof, like the web of a wing.
        const std::vector<V3> fine = Through(line, 0.1f);
        for (int q = 0; q < 8; q++)
        {
            const float t = Mix(0.16f, 0.93f, ((float)q + 0.5f * Hash01(id, q, 1)) / 8);
            const V3 p = fine[(size_t)(t * (float)(fine.size() - 1))];
            const bool roof = p.y > h.apex - 1.1f;
            for (int w = -1; w <= 1; w += 2)
            {
                const float reach = 0.30f + 0.34f * Hash01(id, q, w + 3);
                const V3 to = roof ? V3(p.x + 0.15f * (Hash01(id, q, w + 5) - 0.5f), h.apex + 0.05f, p.z + (float)w * reach) : V3(sd * (XenoWide(h, p.y) + 0.10f), p.y + 0.45f + 0.45f * Hash01(id, q, w + 7), p.z + (float)w * (0.6f * reach));
                BoneLimb(b, { p, Mix(p, to, 0.45f) + V3(-sd * 0.02f, roof ? 0.03f : 0.05f, 0), to }, 0.075f, 0.020f, 0.045f, 0.4f, 7, 0.10f, XenoWeb);
            }
        }
        // Hoses that climb with it.
        for (int q = 0; q < 3; q++)
        {
            const float off = (q == 0 ? -0.24f : q == 1 ? 0.23f : 0.33f), out = q == 2 ? 0.02f : 0.10f;
            std::vector<V3> p;
            for (size_t i = 0; i < line.size(); i++) { const float lift = i > 3 ? 0.10f : 0.0f; p.push_back(line[i] + V3(i < 4 ? sd * out : 0, lift - (i == 0 ? 0.0f : 0.0f), off * (i + 1 == line.size() ? 0.5f : 1.0f) + 0.05f * std::sin((float)i * 2.1f + (float)q))); }
            Hose(b, p, q == 2 ? 0.036f : 0.056f, q == 2 ? 0.060f : 0.080f, 9);
        }
    }
    // Lesser ribs overhead, from rib to rib, and hoses along the roof.
    const Eye e = XenoEye(h);
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side;
        for (int q = 0; q < 5; q++)
        {
            std::vector<V3> p;
            for (int k = 0; k <= 9; k++)
            {
                const float z = Mix(h.zF - 0.02f, h.zB + 0.02f, (float)k / 9), x = h.hw - (0.55f + 0.36f * (float)q) + 0.13f * std::sin(1.7f * (float)k + (float)q);
                const float a = Min(x / (h.hw + 0.15f), 0.999f), roof = h.floor - 0.45f + (h.apex + 0.55f - h.floor) * std::pow(1 - std::pow(a, 2 / 0.46f), 0.5f * 0.62f);
                p.push_back(V3(sd * x, Min(roof, h.apex + 0.1f) - 0.15f - 0.05f * std::sin((float)(k * 2 + q)), z));
            }
            Hose(b, p, q % 2 ? 0.068f : 0.042f, q % 2 ? 0.090f : 0.070f, q % 2 ? 10 : 7);
        }
    }
    // Across the roof, before and behind the ring.
    for (int q = 0; q < 7; q++)
    {
        const float z = q < 3 ? h.zF + 0.35f + 0.48f * (float)q : e.c.z + e.b + 0.75f + ((float)(q - 3) + 0.2f) * (h.zB - e.c.z - e.b - 0.9f) / 4;
        std::vector<V3> p;
        for (int k = 0; k <= 8; k++) { const float t = (float)k / 8 * 2 - 1; p.push_back(V3(t * (h.hw - 0.75f), h.apex - 0.02f - 0.30f * t * t + 0.05f * std::sin((float)(k * 3 + q)), z + 0.16f * std::sin(2.2f * t + (float)q))); }
        if (q & 1) BoneLimb(b, p, 0.070f, 0.095f, 0.070f, 0.36f, 13, 0.045f); else Hose(b, p, 0.055f, 0.066f, 9);
    }
}

// Hoses down the walls, between everything that stands there.
inline void BuildXenoHoses(Builder& b, const Hall& h)
{
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side;
        const int n = (int)((h.zB - h.zF) / 0.200f);
        for (int k = 0; k < n; k++)
        {
            const uint32_t id = Hash((uint32_t)k, (uint32_t)(side + 2), 4301);
            const float z = h.zF + ((float)k + 0.5f + 0.7f * (Hash01(id, 1) - 0.5f)) * (h.zB - h.zF) / (float)n, y0 = h.FloorAt(sd * h.hw, z), top = h.apex - 1.0f + 0.3f * Hash01(id, 2), r = 0.022f + 0.058f * Hash01(id, 3) * Hash01(id, 4);
            std::vector<V3> p{ V3(sd * (h.hw - 0.10f - 0.10f * Hash01(id, 5)), y0 - 0.03f, z) };
            for (int q = 1; q <= 5; q++) p.push_back(V3(sd * (XenoWide(h, Mix(y0, top, (float)q / 5)) + 0.02f - 0.09f * Hash01(id, 10 + q)), Mix(y0, top, (float)q / 5), z + 0.26f * (Hash01(id, 20 + q) - 0.5f)));
            p.push_back(V3(sd * (XenoWide(h, h.apex - 0.42f) - 0.02f), h.apex - 0.42f, z + 0.2f * (Hash01(id, 30) - 0.5f)));
            Hose(b, p, r, 0.042f + 0.75f * r, r > 0.045f ? 9 : 6);
        }
        // Ladders of short rungs, as if the wall had been stitched.
        for (int k = 0; k < h.bays; k++) for (int q = 0; q < 15; q++) { const float z = h.zF + ((float)k + 0.80f) * h.bay, y = h.FloorAt(sd * h.hw, z) + 0.55f + 0.15f * (float)q; if (y < h.apex - 0.9f) { b.mat = XenoWeb; b.NewPiece(); b.Tube({ V3(sd * XenoWide(h, y), y, z - 0.10f), V3(sd * (XenoWide(h, y) - 0.08f), y + 0.008f, z), V3(sd * XenoWide(h, y), y, z + 0.10f) }, false, 0.016f, 7); } }
    }
    // Coils on the floor before the screen, from the columns.
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 4; k++)
    {
        const float sd = (float)side, x = h.open + 0.62f + 0.20f * (float)k, y = h.floor + 0.05f;
        if (x > h.hw - 0.25f) continue;
        Hose(b, { V3(sd * x, y + 0.62f, h.zF + 0.12f), V3(sd * (x + 0.02f), y + 0.16f, h.zF + 0.22f), V3(sd * (x - 0.14f), y, h.zF + 0.42f + 0.05f * (float)k), V3(sd * (x - 0.62f), y - 0.005f, h.zF + 0.36f + 0.09f * (float)k), V3(sd * (x - 1.25f), y - 0.01f, h.zF + 0.24f + 0.06f * (float)k), V3(sd * (x - 1.9f), y - 0.02f, h.zF + 0.06f) }, 0.052f - 0.006f * (float)k, 0.062f, 10);
    }
    // Over the screen: cables that hang in swags from the columns, and others down the wall behind them.
    const float over = h.top + 0.62f, high = h.apex - 0.30f, reachX = h.open + 0.72f;
    for (int q = 0; q < 6 && high - over > 0.4f; q++)
    {
        const float y = Mix(over + 0.10f, high, ((float)q + 0.5f) / 6), sag = 0.16f + 0.10f * Hash01(q, 61); std::vector<V3> p;
        for (int k = 0; k <= 8; k++) { const float t = 2 * (float)k / 8 - 1; p.push_back(V3(t * reachX, y - (0.32f + sag) * t * t + 0.10f + 0.03f * std::sin((float)(3 * k + q)), h.zF + 0.10f + 0.05f * (float)(q % 3))); }
        if (q % 3 == 1) BoneLimb(b, p, 0.065f, 0.095f, 0.065f, 0.20f, 13, 0.035f); else Hose(b, p, 0.045f + 0.030f * Hash01(q, 62), 0.080f, 10);
    }
    for (int k = 0; k < (int)(2 * h.hw / 0.24f); k++)
    {
        const uint32_t id = Hash((uint32_t)k, 9, 4303);
        const float x = -h.hw + 0.12f + 0.24f * ((float)k + Hash01(id, 1)), y0 = std::fabs(x) < h.open + 0.50f ? h.top + 0.30f : h.floor, y1 = h.apex - 0.15f; std::vector<V3> p;
        for (int q = 0; q <= 4; q++) p.push_back(V3(x + 0.16f * (Hash01(id, 10 + q) - 0.5f), Mix(y0, y1, (float)q / 4), h.zF + (q ? 0.02f + 0.06f * Hash01(id, 20 + q) : -0.03f)));
        Hose(b, p, 0.022f + 0.024f * Hash01(id, 3), 0.070f, 6);
    }
    // Along the skirting of the front wall.
    for (int q = 0; q < 3; q++) { std::vector<V3> p; for (int k = 0; k <= 12; k++) { const float t = 2 * (float)k / 12 - 1; p.push_back(V3(t * h.hw, h.floor + 0.05f + 0.075f * (float)q + 0.02f * std::sin((float)(3 * k + q)), h.zF + 0.10f - 0.02f * (float)q)); } Hose(b, p, 0.042f, 0.052f, 9); }
}

inline void BuildXenoStand(Builder& b, const Hall& h, const XenoStand& s, const Blob& guardian, const Blob& sleeper)
{
    const float sd = (float)s.side;
    const V3 in = Norm(V3(-sd, 0, s.p.z > h.z0 ? -0.35f : 0.35f)), z(0, 0, 1);
    if (s.jar)
    {
        // The pedestal: a waisted bone drum with claws, an ember low down.
        b.mat = XenoBone; b.NewPiece();
        b.Lathe(s.p, { { 0.10f, kJarFoot - 0.06f }, { 0.205f, kJarFoot - 0.065f }, { 0.225f, kJarFoot - 0.09f }, { 0.205f, kJarFoot - 0.13f }, { 0.150f, kJarFoot - 0.20f }, { 0.115f, kJarFoot - 0.36f }, { 0.110f, 0.42f }, { 0.140f, 0.26f }, { 0.20f, 0.13f }, { 0.23f, 0.05f }, { 0.23f, 0.0f } }, 36);
        for (int k = 0; k < 7; k++) { const float a = 2 * kPi * (float)k / 7; const V3 d(std::cos(a), 0, std::sin(a)); if (Dot(d, in) > 0.93f) continue; BoneLimb(b, { s.p + d * 0.24f, s.p + d * 0.21f + V3(0, 0.22f, 0), s.p + d * 0.145f + V3(0, 0.52f, 0), s.p + d * 0.20f + V3(0, kJarFoot - 0.12f, 0) }, 0.030f, 0.021f, 0.030f, 0.15f, 9, 0.024f); }
        EmberLamp(b, s.p + in * 0.225f + V3(0, 0.20f, 0), Norm(in + V3(0, 0.25f, 0)), 0.032f, 0.058f);
        // The jar: its base, its cap, the glass and the one inside.
        const V3 o = s.p + V3(0, kJarFoot, 0);
        const float R = kJarR, T = kJarTall;
        b.mat = Case; b.NewPiece();
        b.Lathe(o, { { 0.001f, 0.012f }, { R - 0.012f, 0.012f }, { R + 0.012f, 0.030f }, { R + 0.022f, 0.018f }, { R + 0.022f, -0.02f }, { R + 0.035f, -0.03f }, { R + 0.035f, -0.065f } }, 40);
        b.Lathe(o + V3(0, T, 0), { { 0.001f, 0.215f }, { 0.022f, 0.205f }, { 0.030f, 0.180f }, { 0.018f, 0.155f }, { 0.050f, 0.135f }, { 0.060f, 0.110f }, { 0.075f, 0.095f }, { 0.120f, 0.070f }, { 0.150f, 0.035f }, { R + 0.012f, 0.015f }, { R + 0.016f, -0.022f }, { R - 0.010f, -0.024f }, { 0.001f, -0.018f } }, 40);
        for (float y : { 0.036f, T - 0.030f }) { b.mat = XenoBone; std::vector<V3> p; for (int k = 0; k < 36; k++) { const float a = 2 * kPi * (float)k / 36; p.push_back(o + V3((R + 0.010f) * std::cos(a), y, (R + 0.010f) * std::sin(a))); } b.Tube(p, true, 0.009f, 7); }
        b.mat = XenoGlass; b.NewPiece(); b.seed = 0;
        b.Lathe(o, { { R - 0.025f, T - 0.020f }, { R, T - 0.075f }, { R, 0.5f * T }, { R, 0.075f }, { R - 0.02f, 0.025f } }, 48);
        b.mat = XenoFlesh; b.NewPiece(); Stamp(b, sleeper, Facing(o + V3(0, 0.58f * T, 0), Norm(Cross(V3(0, 1, 0), in) * 0.35f + in), 0.245f));
        Hose(b, { o + V3(0.02f, 0.50f * T, 0), o + V3(0.05f, 0.33f * T, 0.02f), o + V3(-0.02f, 0.2f * T, -0.01f), o + V3(0, 0.02f, 0) }, 0.008f, 0.012f, 7);
        b.mat = XenoEmber; b.NewPiece(); b.Lathe(o, { { 0.001f, 0.034f }, { 0.045f, 0.030f }, { 0.060f, 0.014f } }, 24);
        // A cowl of bone over it, reaching out of the wall.
        const V3 w(sd * (h.hw + 0.05f), 0, s.p.z), top = o + V3(0, T + 0.30f, 0);
        for (int k = -3; k <= 3; k++) { const float q = (float)k / 3; BoneLimb(b, { V3(w.x, top.y - 0.62f + 0.18f * std::fabs(q), w.z + 0.46f * q), V3(Mix(w.x, top.x, 0.42f), top.y + 0.10f - 0.12f * q * q, w.z + 0.40f * q), top + in * 0.13f + z * (0.27f * q) + V3(0, 0.07f - 0.05f * q * q, 0), top + in * 0.29f + z * (0.17f * q) + V3(0, -0.10f - 0.07f * (1 - std::fabs(q)), 0) }, 0.066f, 0.060f, 0.014f, 0.23f, 11, 0.026f); }
        for (int e = -1; e <= 1; e += 2) BoneLimb(b, { V3(w.x - sd * 0.05f, s.p.y, s.p.z + 0.44f * (float)e), V3(w.x - sd * 0.13f, s.p.y + 0.8f, s.p.z + 0.38f * (float)e), V3(w.x - sd * 0.10f, o.y + 0.35f, s.p.z + 0.40f * (float)e), V3(w.x - sd * 0.16f, top.y - 0.02f, s.p.z + 0.30f * (float)e), V3(w.x - sd * 0.22f, top.y + 0.10f, s.p.z) }, 0.075f, 0.050f, 0.045f, 0.28f, 12, 0.03f);
        return;
    }
    // A guardian on a low plinth, cabled to the wall.
    b.mat = Case; b.NewPiece(); Block(b, s.p + V3(0, 0.07f, 0), V3(0.23f, 0.07f, 0.27f), 0.025f, 4);
    EmberLamp(b, s.p + in * 0.262f + V3(0, 0.085f, 0.0f), in, 0.060f, 0.026f);
    b.mat = XenoBone; b.NewPiece(); b.seed = 200; Stamp(b, guardian, Facing(s.p + V3(sd * 0.03f, 0.14f, 0), in, 1.0f));
    for (int k = 0; k < 6; k++) { const float q = (float)(k % 3 - 1), y = 1.52f - 0.24f * (float)(k / 3); const V3 from = s.p + V3(sd * 0.13f, y, 0.06f * q); Hose(b, { from, from + V3(sd * 0.10f, 0.12f, 0.14f * q), V3(sd * (h.hw + 0.05f), s.p.y + y + 0.30f, s.p.z + 0.34f * q + 0.04f) }, 0.020f, 0.028f, 8); }
}

// Columns of vertebrae either side of the screen.
inline void BuildXenoColumns(Builder& b, const Hall& h, const Blob& bone)
{
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side, x = Min(h.open + 0.72f, h.hw - 0.95f), y0 = h.floor, y1 = h.apex - 0.55f;
        const int n = (int)((y1 - y0) / 0.170f);
        for (int k = 0; k < n; k++)
        {
            const float t = ((float)k + 0.5f) / n, wide = 0.200f + 0.055f * std::cos(kPi * 2 * t);
            const V3 up = Norm(V3(sd * 0.10f * std::cos(3.0f * t), 1, 0.10f)), f(0, 0, 1), xx = Norm(Cross(up, f)), zz = Cross(xx, up);
            b.mat = XenoBone; b.NewPiece(); b.seed = (uint8_t)(120 + 9 * (k % 8));
            Stamp(b, bone, { V3(sd * (x + 0.05f * std::sin(3.0f * t)), Mix(y0, y1, t), h.zF + 0.15f + 0.06f * std::sin(kPi * t)), xx * wide, up * 0.178f, zz * (0.9f * wide) });
        }
        for (int e = -1; e <= 1; e += 2) { std::vector<V3> p; for (int k = 0; k <= 6; k++) { const float t = (float)k / 6; p.push_back(V3(sd * (x + 0.05f * std::sin(3 * t)) + (float)e * (0.21f + 0.04f * std::sin(5 * t)), Mix(y0, y1 + 0.3f, t), h.zF + 0.12f)); } Hose(b, p, 0.040f, 0.052f, 9); }
    }
    // And one behind the last row, in the middle of the back wall.
    const float y0 = h.t0 + 2 * h.riser, y1 = h.apex - 0.25f; const int n = (int)((y1 - y0) / 0.19f);
    for (int k = 0; k < n; k++) { const float t = ((float)k + 0.5f) / n; b.mat = XenoBone; b.NewPiece(); b.seed = (uint8_t)(120 + 9 * (k % 8)); Stamp(b, bone, { V3(0, Mix(y0, y1, t), h.zB - 0.16f), V3(-0.30f, 0, 0), V3(0, 0.195f, 0), V3(0, 0, -0.24f) }); }
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 7; k++)
    {
        // Ribs from it, round the back of the room.
        const float sd = (float)e, y = Mix(y0 + 0.75f, y1 - 0.25f, (float)k / 6), out = Min(2.5f, h.hw - 1.3f) * (0.72f + 0.28f * std::sin(kPi * ((float)k + 0.8f) / 7.5f));
        BoneLimb(b, { V3(sd * 0.12f, y, h.zB - 0.16f), V3(sd * 0.40f * out, y + 0.14f, h.zB - 0.24f), V3(sd * 0.80f * out, y - 0.05f, h.zB - 0.20f), V3(sd * out, y - 0.42f, h.zB - 0.04f) }, 0.058f, 0.050f, 0.022f, 0.34f, 11, 0.034f);
    }
}

// What the xeno cinema adds to a recliner: a spine and ribs on its back, hoses at its sides, embers low down.
inline void BuildXenoSeat(Builder& b, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back)
{
    static const Blob bone = Vertebra(0.14f);
    const float w = 0.5f * (kSeatPitch - 0.23f);
    const V3 o = back(V3(0, 0, 0)), ax = back(V3(1, 0, 0)) - o, ay = back(V3(0, 1, 0)) - o, az = back(V3(0, 0, 1)) - o;
    auto on = [&](float x, float y, float lift) { const float a = x / (w + 0.03f), c = (y - 0.33f) / 0.36f; return back(V3(x, y, 0.174f + 0.022f * std::sqrt(Sat((1 - a * a) * (1 - c * c))) + lift)); };
    for (int k = 0; k < 11; k++)
    {
        const float y = 0.035f + 0.0605f * (float)k, s = 0.052f + 0.012f * (float)k / 10;
        b.mat = XenoBone; b.NewPiece(); b.seed = (uint8_t)(100 + 11 * (k % 5));
        Stamp(b, bone, { on(0, y, 0.004f), ax * s, ay * 0.062f, az * 0.040f });
    }
    // Ribs in rings round its foot, each from the spine out and down.
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 7; k++)
    {
        const float r = 0.135f + 0.078f * (float)k; std::vector<V3> p;
        for (int q = 0; q <= 12; q++) { const float t = Mix(1.50f, 0.10f, (float)q / 12), x = r * 0.86f * std::cos(t), y = r * std::sin(t); if (x > w - 0.012f || y < 0.02f) break; p.push_back(on((float)side * x, y, 0.004f)); }
        if (p.size() < 3) continue;
        b.mat = XenoBone; b.NewPiece(); Limbed(b, p, 7, [](float s, float total, float) { const float t = s / total; return 0.0150f * (1 - 0.50f * t) * (1 + 0.10f * std::sin(s * 210)); });
    }
    // The shoulders' roll, clasped to the spine.
    for (int side = -1; side <= 1; side += 2) { std::vector<V3> p; for (int q = 0; q <= 8; q++) { const float t = (float)q / 8; p.push_back(back(V3((float)side * Mix(0.05f, w - 0.01f, t), 0.668f - 0.030f * t * t * t, 0.158f - 0.02f * t))); } b.mat = Leather; b.NewPiece(); Limbed(b, p, 12, [](float s, float total, float) { const float t = s / total; return 0.036f * std::sqrt(Max(1 - std::pow(std::fabs(2 * t - 1), 6.0f), 0.0f)) + 0.002f; }); }
    // The skirt: half rings round an ember.
    EmberLamp(b, place(V3(0, 0.150f, 0.352f)), Norm(place(V3(0, 0.1f, 1)) - place(V3(0, 0, 0))), 0.030f, 0.036f);
    for (int k = 0; k < 4; k++) { std::vector<V3> p; const float r = 0.105f + 0.062f * (float)k; for (int q = 0; q <= 16; q++) { const float t = kPi * (float)q / 16, x = r * 1.12f * std::cos(t), y = 0.085f + r * std::sin(t); p.push_back(place(V3(x, Min(y, 0.385f), 0.355f - 0.10f * Max(y - 0.36f, 0.0f)))); } b.mat = XenoHose; b.NewPiece(); Limbed(b, p, 7, [](float s, float, float) { return 0.0105f * (1 + 0.15f * std::sin(s * 260)); }); }
    for (int side = -1; side <= 1; side += 2)
    {
        if (side > 0 && col != kSeatsPerRow - 1) continue;
        const float x = (float)side * 0.5f * kSeatPitch;
        // A fat hose curls behind the arm to the floor; bones along its top edges.
        Hose(b, { place(V3(x, 0.585f, 0.330f)), place(V3(x, 0.555f, 0.420f)), place(V3(x, 0.420f, 0.462f)), place(V3(x, 0.230f, 0.468f)), place(V3(x, 0.060f, 0.420f)) }, 0.058f, 0.036f, 13);
        for (int e = -1; e <= 1; e += 2) { std::vector<V3> p; for (int q = 0; q <= 8; q++) { const float t = (float)q / 8; p.push_back(place(V3(x + (float)e * 0.112f, 0.578f + 0.012f * std::sin(kPi * t), Mix(-0.43f, 0.33f, t)))); } BoneLimb(b, p, 0.013f, 0.010f, 0.013f, 0.085f, 7, 0.014f); }
        const bool outer = side > 0 || col == 0;
        if (outer)
        {
            const V3 n = Norm(place(V3((float)side, 0, 0)) - place(V3(0, 0, 0)));
            EmberLamp(b, place(V3(x + (float)side * 0.114f, 0.215f, 0.170f)), n, 0.036f, 0.060f);
            for (int k = 0; k < 4; k++) { std::vector<V3> p; const float r = 0.120f + 0.055f * (float)k; for (int q = 0; q <= 14; q++) { const float t = kPi * (float)q / 14; p.push_back(place(V3(x + (float)side * 0.112f, 0.10f + 1.25f * r * std::sin(t) * Min(1.0f, 0.36f / (1.25f * r)), 0.03f + 1.15f * r * std::cos(t)))); } b.mat = XenoHose; b.NewPiece(); Limbed(b, p, 7, [](float s, float, float) { return 0.0125f * (1 + 0.16f * std::sin(s * 230)); }); }
        }
    }
}

inline void BuildXeno(Builder& b, const Hall& h)
{
    static const Blob guardian = Guardian(0.0145f), sleeper = Sleeper(0.026f), bone = Vertebra(0.075f);
    BuildXenoShell(b, h);
    BuildXenoEye(b, h, sleeper);
    BuildXenoRibs(b, h);
    BuildXenoHoses(b, h);
    BuildXenoColumns(b, h, bone);
    BuildFloor(b, h);
    for (const XenoStand& s : XenoStands(h)) BuildXenoStand(b, h, s, guardian, sleeper);
   
}

inline std::vector<Glow> XenoGlows(const Hall& h)
{
    std::vector<Glow> g;
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < h.bays; k++) { const V3 f = RibFoot(h, side, k), n = Norm(V3(-(float)side, 0.35f, 0)); g.push_back({ f + V3(-(float)side * 0.32f, 0.32f, 0), V3(0, 0, 0), 0.030f, 0, kEmber * 0.95f }); g.push_back({ f + n * 0.30f + V3(0, 0.30f, 0), n, 0.030f, 0, kEmber * 0.95f }); }
    for (const XenoStand& s : XenoStands(h))
    {
        const V3 in = Norm(V3(-(float)s.side, 0, s.p.z > h.z0 ? -0.35f : 0.35f));
        g.push_back({ s.p + in * 0.32f + V3(0, s.jar ? 0.22f : 0.11f, 0), V3(0, 0, 0), 0.018f, 0, kEmber * 0.95f });
        if (s.jar) for (float y : { 0.07f, 0.92f }) g.push_back({ s.p + in * 0.07f + V3(0, kJarFoot + y * kJarTall, 0), V3(0, 0, 0), 0.014f, 0, kEmber * 1.2f });
    }
    // The pod's heart, and the pale light over it.
    const V3 c = XenoPod(h); const Eye e = XenoEye(h);
    g.push_back({ c + V3(0.40f, -0.06f, 0.30f), V3(0, 0, 0), 0.05f, 0.1f, kEmber * 1.6f }); g.push_back({ c + V3(-0.42f, -0.20f, 0.34f), V3(0, 0, 0), 0.04f, 0.1f, kEmber * 1.4f });
    for (int k = 0; k < 6; k++) { const float a = 2 * kPi * (float)k / 6; g.push_back({ e.c + V3(0.72f * e.a * std::cos(a), 0.12f, 0.72f * e.b * std::sin(a)), V3(0, -1, 0), 0.16f, 0.3f, V3(0.78f, 0.86f, 1.0f) * 1.15f }); }
    // Under the seats' backs, and at the ends of the rows.
    for (int row = 0; row < kRows; row++) for (int col = 0; col < kSeatsPerRow; col++)
    {
        const float an = (float)(col - kSeatsPerRow / 2) * kSeatPitch / kRowRadius, ca = std::cos(an), sa = std::sin(an);
        const V3 s(h.cx + kRowRadius * sa, h.t0 + (float)row * h.riser, h.z0 + (float)row * h.pitch - kRowRadius * (1 - ca)), n(sa, 0, ca), x(ca, 0, -sa);
        g.push_back({ s + n * 0.43f + V3(0, 0.16f, 0), V3(0, 0, 0), 0.0105f, 0, kEmber * 0.95f });
        for (int side = -1; side <= 1; side += 2) if (col == (side < 0 ? 0 : kSeatsPerRow - 1)) g.push_back({ s + x * ((float)side * (0.5f * kSeatPitch + 0.17f)) + n * 0.17f + V3(0, 0.215f, 0), V3(0, 0, 0), 0.016f, 0, kEmber * 0.95f });
    }
    return g;
}

// ------------------------------------------------------------------- its textures
inline Texel SinewTexel(float u, float v)
{
    // Wet cable and gristle: cords up the tile, each ringed like a windpipe, sunk in something darker.
    const float bend = TileFbm(u, v, 3, 3, 4, 4401) - 0.5f, x = u * 9 + 1.7f * bend, i = std::floor(x), a = x - i;
    const uint32_t who = Hash((uint32_t)(((int)i % 9 + 9) % 9), 3, 4403);
    const float cord = std::sqrt(Max(1 - std::pow(std::fabs(2 * a - 1), 2.0f), 0.0f)), n = 18.0f + 6.0f * (float)(who % 4), ring = std::pow(std::fabs(std::sin(kPi * v * n)), 0.6f);
    const float bone = Hash01(who, 7) > 0.62f ? 1.0f : 0.0f, grain = TileFbm(u, v, 40, 40, 4, 4405), pit = Smooth(0.60f, 0.80f, TileNoise(u * 70, v * 70, 70, 70, 4407)), gunk = 0.6f * Smooth(0.52f, 0.80f, TileFbm(u, v, 5, 5, 5, 4409));
    float height = cord * (0.72f + 0.28f * Mix(ring, 0.8f, bone)) - 0.05f * pit; height = Mix(height, 0.30f + 0.10f * grain, 0.75f * gunk);
    const V3 c = Mix(Mix(V3(0.034f, 0.030f, 0.028f), V3(0.064f, 0.054f, 0.045f), bone), V3(0.022f, 0.019f, 0.018f), gunk);
    return { c * ((0.30f + 0.80f * height) * (0.75f + 0.5f * grain)), 0.62f + 0.20f * gunk - 0.22f * pit * (1 - gunk) - 0.12f * grain, height };
}
inline Texel OldBoneTexel(float u, float v)
{
    // Bronze gone the colour of bone: long scratches, pits, dark in the hollows.
    const float wide = TileFbm(u, v, 4, 4, 5, 4411), fine = TileFbm(u, v, 40, 14, 3, 4413), pit = Smooth(0.74f, 0.90f, TileNoise(u * 44, v * 44, 44, 44, 4415)), crack = 1 - Smooth(0.0f, 0.045f, std::fabs(TileFbm(u, v, 6, 6, 5, 4417) - 0.5f)), stain = 0.75f * Smooth(0.36f, 0.72f, wide);
    const V3 c = Mix(V3(0.190f, 0.166f, 0.142f), V3(0.092f, 0.079f, 0.068f), stain);
    return { c * ((0.82f + 0.36f * fine) * (1 - 0.22f * pit) * (1 - 0.35f * crack)), 0.74f - 0.18f * stain - 0.12f * pit + 0.10f * (fine - 0.5f), 0.70f + 0.10f * fine - 0.14f * pit - 0.22f * crack - 0.08f * stain };
}
inline Texel GratingTexel(float u, float v)
{
    // Steel bars on edge, crossed by thinner ones; nothing below but dark.
    const float a = Frac(u * 8) - 0.5f, c = Frac(v * 14) - 0.5f, wear = TileFbm(u, v, 5, 5, 5, 4421), bar = Smooth(0.17f, 0.12f, std::fabs(a)), rung = Smooth(0.20f, 0.13f, std::fabs(c)), solid = Max(bar, 0.92f * rung);
    return { Mix(V3(0.0035f, 0.0028f, 0.0025f), V3(0.150f, 0.128f, 0.108f) * (0.45f + 0.9f * wear), solid), Mix(0.08f, 0.70f - 0.25f * wear, solid), Mix(0.05f, bar >= 0.92f * rung ? 0.92f : 0.78f, solid) };
}
} // namespace lux
