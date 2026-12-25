#pragma once

// Hell: the infernal cinema (XHALLS.md). The luxury theatre's hall, rows and recliners
// (room_luxury.h), in a cavern: a rock shell with stalactites, lava falls behind stone arches,
// a stream of lava down each side, a carved arch round the screen under a horned skull, braziers,
// gargoyles, banners, a bookcase of skulls, chains, and lanterns on the recliners' arms.
// Included at the end of room_luxury.h; no graphics API here. All of it is made by code.

namespace lux
{
// ------------------------------------------------------------------- noise
inline float Noise3(const V3& p, uint32_t seed)
{
    const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    float a = p.x - fx, b = p.y - fy, c = p.z - fz;
    a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c);
    const int i = (int)fx, j = (int)fy, k = (int)fz;
    auto at = [&](int x, int y, int z) { return Hash01((uint32_t)(i + x) * 73856093u ^ (uint32_t)(j + y) * 19349663u, (uint32_t)(k + z), seed); };
    return Mix(Mix(Mix(at(0, 0, 0), at(1, 0, 0), a), Mix(at(0, 1, 0), at(1, 1, 0), a), b), Mix(Mix(at(0, 0, 1), at(1, 0, 1), a), Mix(at(0, 1, 1), at(1, 1, 1), a), b), c);
}
inline float Fbm3(V3 p, int octaves, uint32_t seed)
{
    float s = 0, w = 0.5f, total = 0;
    for (int o = 0; o < octaves; o++) { s += w * Noise3(p, seed + (uint32_t)o); total += w; w *= 0.5f; p = p * 2.03f; }
    return s / total;
}
// Broken rock: flat-topped lumps with sharp clefts between them, 0 in a cleft to 1.
inline float Crag(const V3& p, uint32_t seed)
{
    const int i = (int)std::floor(p.x), j = (int)std::floor(p.y), k = (int)std::floor(p.z);
    float f1 = 9, f2 = 9, tone = 0;
    for (int c = -1; c <= 1; c++) for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++)
    {
        const uint32_t h = Hash((uint32_t)(i + a) * 73856093u ^ (uint32_t)(j + b) * 19349663u, (uint32_t)(k + c), seed);
        const V3 q((float)(i + a) + (float)(h & 1023) / 1023.0f, (float)(j + b) + (float)((h >> 10) & 1023) / 1023.0f, (float)(k + c) + (float)((h >> 20) & 1023) / 1023.0f);
        const V3 d = q - p;
        const float l = Dot(d, d);
        // Each lump is tilted its own way: a facet, not a dome.
        if (l < f1) { f2 = f1; f1 = l; tone = (float)((h >> 5) & 255) / 255.0f + 0.55f * (d.x * ((float)((h >> 3) & 15) / 7.5f - 1.0f) + d.y * ((float)((h >> 13) & 15) / 7.5f - 1.0f) + d.z * ((float)((h >> 23) & 15) / 7.5f - 1.0f)); }
        else f2 = Min(f2, l);
    }
    const float edge = Sat((std::sqrt(f2) - std::sqrt(f1)) * 3.2f);
    return Sat(edge * (0.45f + 0.55f * tone));
}

// ------------------------------------------------------------------- sculpture
// Shapes given as distances and meshed once (surface nets), then stamped where they are wanted.
struct Blob { std::vector<V3> p, n; std::vector<uint32_t> i; };
struct Placed
{
    V3 o, x, y, z;
    V3 P(const V3& p) const { return o + x * p.x + y * p.y + z * p.z; }
    V3 N(const V3& n) const { return Norm(x * n.x + y * n.y + z * n.z); }
};
inline Placed Facing(const V3& o, const V3& front, float scale, const V3& up = V3(0, 1, 0))
{
    const V3 z = Norm(front), x = Norm(Cross(up, z)), y = Cross(z, x);
    return { o, x * scale, y * scale, z * scale };
}
inline void Stamp(Builder& b, const Blob& s, const Placed& at)
{
    const uint32_t base = (uint32_t)b.mesh.v.size();
    for (size_t k = 0; k < s.p.size(); k++)
    {
        const V3 p = at.P(s.p[k]);
        b.Add(p, at.N(s.n[k]), p.x + 0.6f * p.z, p.y + 0.35f * p.z);
    }
    for (uint32_t k : s.i) b.mesh.i.push_back(base + k);
}

template <typename F>
inline Blob Net(const V3& lo, const V3& hi, float cell, F f)
{
    const int nx = (int)((hi.x - lo.x) / cell) + 2, ny = (int)((hi.y - lo.y) / cell) + 2, nz = (int)((hi.z - lo.z) / cell) + 2;
    std::vector<float> d((size_t)nx * ny * nz);
    auto at = [&](int i, int j, int k) -> size_t { return ((size_t)k * ny + j) * nx + i; };
    ParallelFor(nz, 2, [&](int k)
    {
        for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) d[at(i, j, k)] = f(V3(lo.x + i * cell, lo.y + j * cell, lo.z + k * cell));
    });
    Blob out;
    std::vector<uint32_t> id(d.size(), 0xFFFFFFFFu);
    for (int k = 0; k + 1 < nz; k++) for (int j = 0; j + 1 < ny; j++) for (int i = 0; i + 1 < nx; i++)
    {
        float v[8];
        int inside = 0;
        for (int c = 0; c < 8; c++) { v[c] = d[at(i + (c & 1), j + ((c >> 1) & 1), k + (c >> 2))]; inside += v[c] < 0; }
        if (inside == 0 || inside == 8) continue;
        V3 sum; int count = 0;
        for (int a = 0; a < 8; a++) for (int bit = 1; bit < 8; bit <<= 1)
        {
            const int e = a | bit;
            if (e == a || (v[a] < 0) == (v[e] < 0)) continue;
            const float t = v[a] / (v[a] - v[e]);
            const V3 pa((float)(a & 1), (float)((a >> 1) & 1), (float)(a >> 2)), pe((float)(e & 1), (float)((e >> 1) & 1), (float)(e >> 2));
            sum += Mix(pa, pe, t); count++;
        }
        const V3 c = sum * (1.0f / (float)count);
        id[at(i, j, k)] = (uint32_t)out.p.size();
        out.p.push_back(V3(lo.x + ((float)i + c.x) * cell, lo.y + ((float)j + c.y) * cell, lo.z + ((float)k + c.z) * cell));
    }
    out.n.resize(out.p.size());
    ParallelFor((int)out.p.size(), 512, [&](int q)
    {
        const float e = 0.35f * cell;
        auto grad = [&](const V3& p) { return V3(f(p + V3(e, 0, 0)) - f(p - V3(e, 0, 0)), f(p + V3(0, e, 0)) - f(p - V3(0, e, 0)), f(p + V3(0, 0, e)) - f(p - V3(0, 0, e))) * (0.5f / e); };
        V3& p = out.p[q];
        const V3 g = grad(p);
        const float move = f(p) / Max(Len(g), 0.3f);
        p = p - Norm(g) * Min(Max(move, -0.6f * cell), 0.6f * cell);      // back onto the surface
        out.n[q] = Norm(grad(p));
    });
    auto quad = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t e) { if (a != 0xFFFFFFFFu && b != 0xFFFFFFFFu && c != 0xFFFFFFFFu && e != 0xFFFFFFFFu) for (uint32_t x : { a, b, c, a, c, e }) out.i.push_back(x); };
    for (int k = 1; k + 1 < nz; k++) for (int j = 1; j + 1 < ny; j++) for (int i = 1; i + 1 < nx; i++)
    {
        const bool s = d[at(i, j, k)] < 0;
        if (s != (d[at(i + 1, j, k)] < 0)) quad(id[at(i, j - 1, k - 1)], id[at(i, j, k - 1)], id[at(i, j, k)], id[at(i, j - 1, k)]);
        if (s != (d[at(i, j + 1, k)] < 0)) quad(id[at(i - 1, j, k - 1)], id[at(i, j, k - 1)], id[at(i, j, k)], id[at(i - 1, j, k)]);
        if (s != (d[at(i, j, k + 1)] < 0)) quad(id[at(i - 1, j - 1, k)], id[at(i, j - 1, k)], id[at(i, j, k)], id[at(i - 1, j, k)]);
    }
    return out;
}

inline float Join(float a, float b, float k) { const float h = Max(k - std::fabs(a - b), 0.0f) / k; return Min(a, b) - h * h * k * 0.25f; }
inline float Carve(float a, float b, float k) { return -Join(-a, b, k); }                 // b taken out of a
inline float Egg(const V3& p, const V3& c, const V3& r) { const V3 q((p.x - c.x) / r.x, (p.y - c.y) / r.y, (p.z - c.z) / r.z); return (Len(q) - 1.0f) * Min(r.x, Min(r.y, r.z)); }
inline float Limb(const V3& p, const V3& a, const V3& b, float ra, float rb)
{
    const V3 pa = p - a, ba = b - a;
    const float t = Sat(Dot(pa, ba) / Max(Dot(ba, ba), 1e-9f));
    return Len(pa - ba * t) - Mix(ra, rb, t);
}
inline float Sheet(const V3& p, const V3& a, const V3& b, const V3& c)                     // the distance to a triangle
{
    const V3 ba = b - a, pa = p - a, cb = c - b, pb = p - b, ac = a - c, pc = p - c, n = Cross(ba, ac);
    auto side = [&](const V3& e, const V3& q) { return Dot(Cross(e, n), q) >= 0; };
    if (side(ba, pa) && side(cb, pb) && side(ac, pc)) return std::fabs(Dot(n, pa)) / Max(Len(n), 1e-9f);
    auto edge = [](const V3& e, const V3& q) { return Len(e * Sat(Dot(e, q) / Max(Dot(e, e), 1e-9f)) - q); };
    return Min(edge(ba, pa), Min(edge(cb, pb), edge(ac, pc)));
}

// The horned skull over the screen and on every recliner's back: it faces +z, its horns about
// 2.3 across, its fangs down to y = -0.75.
inline Blob DemonSkull(float cell)
{
    return Net(V3(-1.32f, -0.92f, -0.36f), V3(1.32f, 1.12f, 0.72f), cell, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z);
        float d = Egg(p, V3(0, 0.36f, 0.02f), V3(0.40f, 0.36f, 0.32f));
        d = Join(d, Limb(p, V3(0, 0.20f, 0.20f), V3(0, -0.34f, 0.34f), 0.235f, 0.135f), 0.12f);
        d = Join(d, Limb(p, V3(0.05f, 0.27f, 0.36f), V3(0.36f, 0.45f, 0.20f), 0.075f, 0.085f), 0.06f);     // the scowling brow
        d = Join(d, Limb(p, V3(0.35f, 0.10f, 0.14f), V3(0.17f, -0.14f, 0.32f), 0.085f, 0.070f), 0.07f);    // the cheekbone
        d = Join(d, Limb(p, V3(0, 0.62f, 0.22f), V3(0, 0.12f, 0.45f), 0.035f, 0.045f), 0.10f);             // the ridge down its nose
        d = Carve(d, Egg(p, V3(0.195f, 0.165f, 0.40f), V3(0.125f, 0.085f, 0.17f)), 0.04f);
        d = Carve(d, Egg(p, V3(0.055f, -0.13f, 0.52f), V3(0.038f, 0.095f, 0.12f)), 0.025f);
        d = Carve(d, Egg(p, V3(0.33f, -0.12f, 0.12f), V3(0.10f, 0.13f, 0.22f)), 0.05f);                    // hollow cheeks
        // The jaw, open, and the teeth.
        float jaw = Limb(p, V3(0.29f, -0.04f, 0.06f), V3(0.20f, -0.50f, 0.17f), 0.060f, 0.055f);
        jaw = Join(jaw, Limb(p, V3(0.20f, -0.50f, 0.17f), V3(0.0f, -0.66f, 0.33f), 0.055f, 0.070f), 0.05f);
        d = Join(d, jaw, 0.03f);
        for (int k = 0; k < 4; k++)
        {
            const float x = 0.026f + 0.047f * (float)k, z = 0.43f - 0.55f * x * x * 4.0f, l = k == 2 ? 0.23f : 0.115f - 0.012f * (float)k;
            d = Min(d, Limb(p, V3(x, -0.40f + 0.25f * x, z), V3(x * 1.03f, -0.40f - l, z + 0.015f), 0.026f, 0.004f));
            d = Min(d, Limb(p, V3(x, -0.63f + 0.7f * x, 0.36f - 0.7f * x), V3(x, -0.63f + 0.7f * x + 0.8f * (k == 3 ? 0.17f : 0.10f), 0.38f - 0.7f * x), 0.022f, 0.004f));
        }
        // The horns: out, forward and up, ringed.
        V3 last(0.30f, 0.46f, 0.02f);
        float horn = 9;
        for (int k = 1; k <= 9; k++)
        {
            const float t = (float)k / 9, a = 2.35f * t;
            const V3 at(0.30f + 0.86f * std::sin(Min(a, 1.75f)) - 0.12f * Smooth(0.75f, 1.0f, t), 0.46f + 0.10f * std::sin(3.0f * t) * (1 - t) - 0.08f * t + 0.68f * t * t, 0.02f + 0.20f * std::sin(kPi * t));
            horn = Min(horn, Limb(p, last, at, 0.145f * std::pow(1.0f - (t - 1.0f / 9), 0.72f) + 0.004f, 0.145f * std::pow(1.0f - t, 0.72f) + 0.004f));
            last = at;
        }
        horn += 0.009f * std::sin(52.0f * p.x + 14.0f * p.y) * Smooth(1.15f, 0.6f, p.x);
        d = Join(d, horn, 0.05f);
        d = Min(d, Limb(p, V3(0.40f, 0.20f, -0.02f), V3(0.60f, 0.12f, 0.02f), 0.045f, 0.004f));               // a spur by the temple
        return d + 0.006f * (Noise3(q * 16.0f, 900) - 0.5f);
    });
}

// A man's skull, about 1 high, facing +z, its teeth at y = 0.
inline Blob ManSkull(float cell)
{
    return Net(V3(-0.52f, -0.24f, -0.62f), V3(0.52f, 1.06f, 0.56f), cell, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z);
        float d = Egg(p, V3(0, 0.62f, -0.08f), V3(0.375f, 0.37f, 0.46f));
        d = Join(d, Limb(p, V3(0.04f, 0.50f, 0.28f), V3(0.27f, 0.50f, 0.20f), 0.075f, 0.065f), 0.06f);
        d = Join(d, Limb(p, V3(0, 0.36f, 0.22f), V3(0, 0.10f, 0.25f), 0.17f, 0.15f), 0.10f);
        d = Join(d, Limb(p, V3(0.29f, 0.33f, 0.12f), V3(0.17f, 0.25f, 0.29f), 0.055f, 0.060f), 0.05f);
        d = Carve(d, Egg(p, V3(0.155f, 0.40f, 0.36f), V3(0.105f, 0.095f, 0.17f)), 0.03f);
        d = Carve(d, Limb(p, V3(0.012f, 0.29f, 0.42f), V3(0.042f, 0.20f, 0.44f), 0.022f, 0.040f), 0.02f);
        d = Join(d, Limb(p, V3(0.27f, 0.22f, 0.0f), V3(0.19f, -0.07f, 0.14f), 0.050f, 0.060f), 0.03f);
        d = Join(d, Limb(p, V3(0.19f, -0.07f, 0.14f), V3(0.0f, -0.11f, 0.29f), 0.060f, 0.080f), 0.04f);
        d = Carve(d, Egg(p, V3(0, 0.022f, 0.42f), V3(0.17f, 0.014f, 0.12f)), 0.01f);
        for (int k = 0; k < 4; k++)
        {
            const float x = 0.024f + 0.046f * (float)k, z = 0.385f - 1.5f * x * x;
            d = Min(d, Limb(p, V3(x, 0.10f, z), V3(x, 0.045f, z + 0.005f), 0.021f, 0.018f));
            d = Min(d, Limb(p, V3(x, -0.045f, z - 0.01f), V3(x, 0.0f, z), 0.020f, 0.017f));
        }
        return d + 0.005f * (Noise3(q * 14.0f, 910) - 0.5f);
    });
}

// A gargoyle crouching on (0, 0, 0), facing +z, about 1.2 high.
inline Blob Gargoyle(float cell)
{
    return Net(V3(-0.62f, -0.08f, -0.66f), V3(0.62f, 1.36f, 0.62f), cell, [](const V3& q)
    {
        const V3 p(std::fabs(q.x), q.y, q.z);
        // The body: haunches, a ribbed belly, a deep chest, heavy shoulders.
        float d = Egg(p, V3(0, 0.23f, -0.15f), V3(0.20f, 0.16f, 0.18f));
        d = Join(d, Limb(p, V3(0, 0.30f, -0.13f), V3(0, 0.60f, 0.02f), 0.145f, 0.185f), 0.10f);
        d = Join(d, Egg(p, V3(0.095f, 0.60f, 0.13f), V3(0.115f, 0.085f, 0.075f)), 0.05f);
        d += 0.012f * std::sin(46.0f * p.y) * Smooth(0.03f, 0.10f, p.z) * Smooth(0.56f, 0.46f, p.y) * Smooth(0.26f, 0.32f, p.y);
        d = Join(d, Egg(p, V3(0.215f, 0.67f, 0.0f), V3(0.115f, 0.105f, 0.11f)), 0.07f);
        // The arms, down between the feet.
        d = Join(d, Limb(p, V3(0.255f, 0.65f, 0.02f), V3(0.335f, 0.41f, 0.05f), 0.078f, 0.058f), 0.04f);
        d = Join(d, Limb(p, V3(0.335f, 0.41f, 0.05f), V3(0.165f, 0.09f, 0.33f), 0.066f, 0.038f), 0.03f);
        for (int k = 0; k < 3; k++) d = Join(d, Limb(p, V3(0.165f, 0.075f, 0.33f), V3(0.115f + 0.052f * (float)k, 0.012f, 0.455f - 0.015f * (float)(k * k)), 0.027f, 0.008f), 0.02f);
        // The legs, folded.
        d = Join(d, Limb(p, V3(0.13f, 0.21f, -0.13f), V3(0.285f, 0.43f, 0.20f), 0.135f, 0.088f), 0.05f);
        d = Join(d, Limb(p, V3(0.285f, 0.43f, 0.20f), V3(0.265f, 0.08f, 0.05f), 0.082f, 0.045f), 0.03f);
        d = Join(d, Limb(p, V3(0.265f, 0.055f, 0.05f), V3(0.300f, 0.040f, 0.22f), 0.052f, 0.040f), 0.03f);
        for (int k = 0; k < 3; k++) d = Join(d, Limb(p, V3(0.300f, 0.040f, 0.20f), V3(0.250f + 0.052f * (float)k, 0.008f, 0.335f - 0.012f * (float)k), 0.028f, 0.006f), 0.02f);
        // The head, thrust forward and down.
        d = Join(d, Limb(p, V3(0, 0.70f, 0.04f), V3(0, 0.86f, 0.17f), 0.120f, 0.085f), 0.06f);
        float head = Egg(p, V3(0, 0.93f, 0.21f), V3(0.118f, 0.115f, 0.145f));
        head = Join(head, Limb(p, V3(0, 0.885f, 0.29f), V3(0, 0.860f, 0.385f), 0.080f, 0.052f), 0.05f);
        head = Join(head, Limb(p, V3(0.02f, 0.965f, 0.335f), V3(0.105f, 1.005f, 0.265f), 0.024f, 0.026f), 0.025f);
        head = Carve(head, Egg(p, V3(0.062f, 0.940f, 0.350f), V3(0.030f, 0.020f, 0.035f)), 0.01f);
        head = Carve(head, Egg(p, V3(0, 0.828f, 0.40f), V3(0.075f, 0.016f, 0.11f)), 0.01f);
        head = Join(head, Limb(p, V3(0.085f, 0.83f, 0.23f), V3(0, 0.785f, 0.365f), 0.042f, 0.034f), 0.02f);
        head = Min(head, Limb(p, V3(0.040f, 0.850f, 0.420f), V3(0.042f, 0.795f, 0.428f), 0.011f, 0.002f));
        head = Join(head, Limb(p, V3(0.105f, 0.930f, 0.17f), V3(0.245f, 1.010f, 0.09f), 0.034f, 0.005f), 0.02f);   // the ear
        head = Join(head, Limb(p, V3(0.065f, 1.010f, 0.19f), V3(0.125f, 1.130f, 0.11f), 0.036f, 0.026f), 0.02f);
        head = Join(head, Limb(p, V3(0.125f, 1.130f, 0.11f), V3(0.105f, 1.250f, 0.15f), 0.026f, 0.003f), 0.01f);
        d = Join(d, head, 0.03f);
        // The wings: an arm, three fingers and the skin between them.
        const V3 root(0.10f, 0.66f, -0.14f), wrist(0.36f, 1.20f, -0.34f), tip[3] = { V3(0.55f, 0.66f, -0.56f), V3(0.42f, 0.34f, -0.50f), V3(0.24f, 0.20f, -0.38f) };
        float wing = Limb(p, root, wrist, 0.046f, 0.030f);
        for (const V3& t : tip) wing = Join(wing, Limb(p, wrist, t, 0.024f, 0.009f), 0.02f);
        float skin = Min(Sheet(p, wrist, tip[0], tip[1]), Min(Sheet(p, wrist, tip[1], tip[2]), Sheet(p, wrist, tip[2], root)));
        wing = Join(wing, skin - 0.0105f, 0.03f);
        wing = Join(wing, Limb(p, wrist, wrist + V3(-0.01f, 0.10f, 0.03f), 0.024f, 0.003f), 0.01f);
        d = Join(d, wing, 0.03f);
        d = Join(d, Limb(p, V3(0, 0.16f, -0.28f), V3(0, 0.03f, -0.50f), 0.050f, 0.022f), 0.05f);
        return d + 0.007f * (Fbm3(q * 11.0f, 2, 920) - 0.5f);
    });
}

// ------------------------------------------------------------------- where things stand
inline float Sill(const Hall& h) { return h.hw - 0.68f; }                                  // the floor ends here and the lava begins
inline float LavaLevel(const Hall& h, float z)
{
    float y = 0;
    for (int k = -4; k <= 4; k++) y += h.FloorAt(Sill(h), Max(z + 0.13f * (float)k, h.zF));
    return y / 9.0f - 0.09f;
}
inline float ArchHalf(const Hall& h) { return h.open + 0.20f; }
static const float kPierWidth = 0.42f, kArchBand = 0.36f;
inline float ArchSpring(const Hall& h) { return h.top - 0.12f; }
inline float ArchCrown(const Hall& h) { return h.top + 0.56f; }
// Nothing may hang lower than this over the middle: the last row's view of the arch and its skull.
inline float SightLine(const Hall& h, float z)
{
    const float eye = h.t0 + (float)(kRows - 1) * h.riser + kRoomSeatedEye, ze = h.z0 + (float)(kRows - 1) * h.pitch;
    const float t = Sat((z - h.zF) / Max(ze - h.zF, 1.0f));
    return Mix(ArchCrown(h) + 0.86f, Max(eye + 0.95f, 0.75f), t);
}

// The hall's own part of MakeHall: what stands along the walls, and every fire. Cheap: it runs
// every frame.
inline void HellLayout(Hall& h)
{
    h.bays = std::max(4, (int)std::lround((h.zB - h.zF) / 1.95f));
    h.bay = (h.zB - h.zF) / (float)h.bays;
    h.lamps.clear(); h.coves.clear(); h.spots.clear(); h.flames.clear();
    auto bayZ = [&](int k) { return h.zF + ((float)k + 0.5f) * h.bay; };
    const int left[5] = { SpotNothing, SpotBooks, SpotFall, SpotBanner, SpotBooks }, right[5] = { SpotBanner, SpotFall, SpotBooks, SpotBanner, SpotFall };
    for (int side = -1; side <= 1; side += 2)
        for (int k = 0; k < h.bays && k < 5; k++)
        {
            const int kind = side < 0 ? left[k] : right[k];
            const float z = bayZ(k);
            if (kind != SpotNothing) h.spots.push_back({ kind, side, V3((float)side * h.hw, h.FloorAt((float)side * Sill(h), z), z), 0 });
        }
    auto fire = [&](const V3& p, float w, float height) { h.flames.push_back({ p, w, height }); };
    // Between the bays: braziers on piers, and gargoyles. By the screen, a low brazier each side.
    struct Post { int side, at, kind; float height; };
    const Post posts[] = { { -1, 0, SpotBrazier, 1.02f }, { -1, 2, SpotBrazier, 1.46f }, { -1, 3, SpotGargoyle, 1.40f }, { -1, 4, SpotBrazier, 1.0f },
                           { 1, 0, SpotBrazier, 1.02f }, { 1, 1, SpotGargoyle, 1.55f }, { 1, 2, SpotBrazier, 1.36f }, { 1, 4, SpotGargoyle, 1.35f } };
    for (const Post& q : posts)
    {
        const float x = (float)q.side * (h.hw - (q.at == 0 ? 0.98f : 1.00f)), z = q.at == 0 ? h.zF + 0.86f : h.zF + (float)q.at * h.bay;
        const float y = h.FloorAt(x, z + 0.27f);
        h.spots.push_back({ q.kind, q.side, V3(x, y, z), q.height });
        if (q.kind != SpotBrazier) continue;
        fire(V3(x, y + q.height + 0.30f, z), 0.46f, 0.74f);
        h.lamps.push_back({ V3(x, y + q.height + 0.60f, z), 0.80f });
    }
    // The falls light what is round them; flames stand where they land and along the streams.
    for (const Spot& s : h.spots)
        if (s.kind == SpotFall)
        {
            const float sd = (float)s.side;
            h.lamps.push_back({ V3(sd * (h.hw + 0.16f), s.p.y + 1.35f, s.p.z), 1.15f });
            fire(V3(sd * (h.hw + 0.02f), s.p.y - 0.10f, s.p.z + 0.42f), 0.40f, 0.62f);
            fire(V3(sd * (h.hw + 0.10f), s.p.y - 0.10f, s.p.z - 0.50f), 0.34f, 0.50f);
        }
    for (int side = -1; side <= 1; side += 2)
        for (int k = 0; k < 5; k++)
        {
            const uint32_t r = Hash((uint32_t)k, (uint32_t)(side + 2), 31);
            const float z = h.zF + 0.45f + ((float)k + 0.7f * (float)(r & 255) / 255.0f) * (h.zB - h.zF - 0.7f) / 5.0f, size = 0.30f + 0.26f * (float)((r >> 8) & 255) / 255.0f;
            fire(V3((float)side * (h.hw - 0.16f), LavaLevel(h, z) - 0.02f, z), size * 0.72f, size);
        }
    // By the piers' feet, and in the two hearths under the screen.
    const float px = ArchHalf(h) + 0.5f * kPierWidth;
    for (int side = -1; side <= 1; side += 2)
    {
        fire(V3((float)side * px, h.bottom + 0.075f, h.zF + 0.335f), 0.13f, 0.24f);
        for (int k = -1; k <= 1; k++) fire(V3((float)side * Hearth(h) + 0.24f * (float)k, h.floor + 0.17f, h.zF + 0.27f), 0.27f, 0.27f + 0.05f * (float)(k == 0));
    }
    // The lanterns: on the arms at the right of every row, and the front row's left.
    const Row rows[4] = { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 0, -1 } };
    for (const Row& r : rows) h.lamps.push_back({ LanternAt(h, r.row, r.side) + V3(0, 0.125f, 0), 0.085f });
}

// ------------------------------------------------------------------- helpers
inline void Spike(Builder& b, const V3& from, const V3& to, float r0, float r1, int sides, int cuts = 1)
{
    const V3 t = Norm(to - from), side = Norm(Cross(t, std::fabs(t.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), up = Cross(side, t);
    b.Surface(sides, cuts, [&](float u, float v) { const float a = 2.0f * kPi * u, r = Mix(r0, r1, v); return Mix(from, to, v) + side * (r * std::cos(a)) + up * (r * std::sin(a)); },
              [&](float u, float v) { return P2{ u * 6.2832f * r0, v * Len(to - from) }; }, [&](const V3& p) { const V3 q = p - from; return q - t * Dot(q, t) + t * (r0 * 0.05f); });
}
// A block with worn edges.
inline void Block(Builder& b, const V3& c, const V3& half, float round = 0.014f, int cuts = 3) { b.Cushion(half, round, 0, cuts, [&](const V3& p) { return c + p; }); }

inline void Chain(Builder& b, const V3& from, const V3& to, float sag)
{
    b.mat = Iron; b.NewPiece();
    const float link = 0.088f;
    std::vector<V3> path;
    float length = 0;
    const int fine = 160;
    V3 last = from;
    std::vector<float> at{ 0 };
    path.push_back(from);
    for (int k = 1; k <= fine; k++) { const float t = (float)k / fine; const V3 p = Mix(from, to, t) - V3(0, sag * 4.0f * t * (1 - t), 0); length += Len(p - last); path.push_back(p); at.push_back(length); last = p; }
    const int links = std::max(2, (int)(length / (link * 0.74f)));
    size_t q = 0;
    for (int k = 0; k < links; k++)
    {
        const float s = length * ((float)k + 0.5f) / (float)links;
        while (q + 2 < path.size() && at[q + 1] < s) q++;
        const V3 c = Mix(path[q], path[q + 1], Sat((s - at[q]) / Max(at[q + 1] - at[q], 1e-6f))), t = Norm(path[q + 1] - path[q]);
        const V3 a = Norm(Cross(t, std::fabs(t.y) < 0.95f ? V3(0, 1, 0) : V3(1, 0, 0))), e = (k & 1) ? a : Cross(t, a);
        std::vector<V3> loop;
        for (int i = 0; i < 12; i++) { const float an = 2.0f * kPi * (float)i / 12, cs = std::cos(an), sn = std::sin(an); loop.push_back(c + t * (0.5f * link * (cs + 0.10f * (cs > 0 ? 1 : -1))) + e * (0.026f * sn)); }
        b.Tube(loop, true, 0.0112f, 6);
    }
}

// ------------------------------------------------------------------- the cavern
inline float Recess(const Hall& h, int side, float y, float z)
{
    float out = 0;
    for (const Spot& s : h.spots)
    {
        if (s.side != side || (s.kind != SpotFall && s.kind != SpotBooks)) continue;
        const bool fall = s.kind == SpotFall;
        const float half = fall ? 0.80f : 0.72f, high = s.p.y + (fall ? 2.75f : 2.25f), deep = fall ? 1.30f : 0.42f;
        const float w = Smooth(half + 0.22f, half - 0.10f, std::fabs(z - s.p.z)) * Smooth(high + 0.35f, high - 0.25f, y);
        out = Max(out, deep * w);
    }
    return out;
}

inline void BuildCave(Builder& b, const Hall& h)
{
    const float base = h.floor - 0.45f, crown = h.apex + 0.12f, X = h.hw + 0.12f;
    auto rough = [](const V3& p) { return 0.52f * Crag(p * 0.85f, 40) + 0.24f * Crag(p * 2.1f, 41) + 0.075f * Crag(p * 5.3f, 42); };
    b.mat = Rock; b.NewPiece();
    const float z0 = h.zF - 0.4f, z1 = h.zB + 0.4f, girth = 2.0f * (crown - base) + 1.7f * X;
    const int nz = (int)((z1 - z0) / 0.052f), na = (int)(girth / 0.052f);
    auto shell = [&](float u, float v)
    {
        const float c = std::cos(kPi * v), s = std::sin(kPi * v), sx = -std::copysign(std::pow(std::fabs(c), 0.42f), c), sy = std::pow(Max(s, 0.0f), 0.60f);
        const V3 p(sx * X, base + (crown - base) * sy, Mix(z0, z1, u));
        const float up = Smooth(0.60f, 0.97f, sy);
        const V3 in = Norm(V3(-sx * (1.0f - up), -0.15f - up, 0));
        const float d = rough(p) * Mix(0.72f, 1.30f, up) - 0.20f;
        const float deep = Recess(h, sx < 0 ? -1 : 1, p.y, p.z);
        return p + in * d + V3((sx < 0 ? -1.0f : 1.0f) * deep, 0, 0);
    };
    b.Surface(nz, na, shell, [&](float u, float v) { return P2{ Mix(z0, z1, u), v * girth }; }, [&](const V3& p) { return V3(-p.x, -0.4f * (p.y - 0.4f * crown), 0); });
    // The end walls; the front one is open for the arch.
    const float ex = h.hw + 1.9f, ya = base, yb = crown + 0.4f;
    for (int end = 0; end < 2; end++)
    {
        b.NewPiece();
        const int nx = (int)(2 * ex / 0.060f), ny = (int)((yb - ya) / 0.060f);
        auto wall = [&](float u, float v)
        {
            const V3 p(Mix(-ex, ex, u), Mix(ya, yb, v), end ? h.zB + 7.3f : 0.0f);
            const float d = rough(p);
            return V3(p.x, p.y, end ? h.zB + 0.10f - 0.55f * d : h.zF - 0.07f + 0.36f * d);
        };
        const uint32_t first = (uint32_t)b.mesh.i.size();
        b.Surface(nx, ny, wall, [&](float u, float v) { return P2{ Mix(-ex, ex, u), Mix(ya, yb, v) }; }, [&](const V3&) { return V3(0, 0, end ? -1.0f : 1.0f); });
        if (end) continue;
        std::vector<uint32_t> kept(b.mesh.i.begin(), b.mesh.i.begin() + first);
        const float A = ArchHalf(h) + 0.17f, S = ArchSpring(h), C = ArchCrown(h) + 0.17f;
        for (size_t t = first; t < b.mesh.i.size(); t += 3)
        {
            const V3 m = (b.mesh.v[b.mesh.i[t]].p + b.mesh.v[b.mesh.i[t + 1]].p + b.mesh.v[b.mesh.i[t + 2]].p) * (1.0f / 3);
            const float q = std::fabs(m.x) / A;
            const bool open = q < 1 && m.y > h.bottom - 0.05f && m.y < S + (C - S) * std::sqrt(1 - q * q);
            if (!open) for (int k = 0; k < 3; k++) kept.push_back(b.mesh.i[t + k]);
        }
        b.mesh.i.swap(kept);
    }
    // Stalactites: thick ones in clusters, thin ones between.
    int made = 0;
    for (int k = 0; k < 900 && made < 120; k++)
    {
        const float x = (Hash01((uint32_t)k, 1, 60) * 2 - 1) * (h.hw - 0.05f), z = Mix(h.zF + 0.25f, h.zB - 0.2f, Hash01((uint32_t)k, 2, 60)), r = Hash01((uint32_t)k, 3, 60);
        const float cluster = Noise3(V3(x * 1.1f, 0, z * 1.1f), 61);
        if (cluster < 0.42f) continue;
        const float edge = Smooth(ArchHalf(h) + 0.3f, h.hw - 0.4f, std::fabs(x));
        const float s = Min(std::fabs(x) / X, 0.999f), roof = base + (crown - base) * std::pow(Max(1 - std::pow(s, 4.76f), 0.0f), 0.30f);
        const float length = Min((0.42f + 1.60f * r * r) * (0.80f + 0.8f * edge), roof - 0.25f - Mix(SightLine(h, z), h.rail + 1.15f, edge));
        if (length < 0.22f) continue;
        made++;
        const float R = (0.11f + 0.19f * length) * (0.8f + 0.5f * Hash01((uint32_t)k, 4, 60)), lx = 0.10f * (Hash01((uint32_t)k, 5, 60) - 0.5f), lz = 0.10f * (Hash01((uint32_t)k, 6, 60) - 0.5f);
        const float top = roof + 0.30f, all = length + 0.55f;
        const V3 axis(x, 0, z);
        b.NewPiece();
        b.Surface(18, std::max(8, (int)(all / 0.055f)), [&](float u, float v)
        {
            const float a = 2 * kPi * (u >= 1 ? 0.0f : u), taper = std::pow(1 - v, 0.86f);
            const V3 d(std::cos(a), 0, std::sin(a));
            const V3 q = axis + d * (R * (1.7f - v)) + V3(0, top - all * v, 0);
            const float rr = R * taper * (1.45f - 0.45f * Smooth(0, 0.35f, v)) * (0.66f + 0.62f * Crag(V3(q.x * 5.2f, q.y * 2.3f, q.z * 5.2f), 63) + 0.16f * Crag(q * 11.0f, 64));
            return V3(x + lx * v + d.x * rr, top - all * v, z + lz * v + d.z * rr);
        }, [&](float u, float v) { return P2{ u * 6.2832f * R, v * all }; }, [&](const V3& p) { return V3(p.x - x, -0.25f * R, p.z - z); });
    }
}

// The streams: lava between the floor's edge and the wall, its kerb of boulders, and the pools
// under the falls.
inline void BuildStreams(Builder& b, const Hall& h)
{
    const float sill = Sill(h);
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side;
        const int nz = (int)((h.zB - h.zF + 0.6f) / 0.10f);
        b.mat = Lava; b.NewPiece();
        b.Surface(nz, 16, [&](float u, float v) { const float z = Mix(h.zF - 0.3f, h.zB + 0.3f, u); return V3(sd * Mix(sill - 0.16f, h.hw + 1.75f, v), LavaLevel(h, z), z); },
                  [&](float u, float v) { return P2{ v * 2.4f, -Mix(h.zF - 0.3f, h.zB + 0.3f, u) }; }, [&](const V3&) { return V3(0, 1, 0); });
        // The floor's cut edge.
        b.mat = Rock; b.NewPiece();
        b.Surface(nz * 2, 5, [&](float u, float v) { const float z = Mix(h.zF - 0.3f, h.zB + 0.3f, u); return V3(sd * (sill - 0.012f), Mix(h.floor - 0.4f, h.FloorAt(sill, z), v), z); },
                  [&](float u, float v) { return P2{ u * 10, v * 0.5f }; }, [&](const V3&) { return V3(sd, 0, 0); });
        // Boulders, one after another along the edge.
        for (float z = h.zF + 0.12f; z < h.zB - 0.05f;)
        {
            const uint32_t r = Hash((uint32_t)std::lround(z * 100), (uint32_t)(side + 2), 70);
            const float size = 0.080f + 0.095f * (float)(r & 255) / 255.0f;
            const float y = 0.5f * (LavaLevel(h, z) + h.FloorAt(sill, z)) + 0.02f;
            const V3 c(sd * (sill + 0.03f + 0.05f * (float)((r >> 8) & 255) / 255.0f), y, z), scale(0.95f, 0.85f + 0.5f * (float)((r >> 16) & 255) / 255.0f, 1.25f);
            b.NewPiece();
            b.Surface(18, 12, [&](float u, float v)
            {
                const float a = 2 * kPi * (u >= 1 ? 0.0f : u), t = kPi * v;
                const V3 d(std::sin(t) * std::cos(a), std::cos(t), std::sin(t) * std::sin(a));
                const float rr = size * (0.70f + 0.62f * Crag(c * 3.0f + d * 1.5f, 71) + 0.10f * Crag(c * 3.0f + d * 4.4f, 72));
                return c + V3(d.x * scale.x, d.y * scale.y, d.z * scale.z) * rr;
            }, [&](float u, float v) { return P2{ u * 6.28f * size, v * 3.14f * size }; }, [&](const V3& p) { return p - c; });
            z += size * 1.62f;
        }
    }
}

// A path up one side of an arch, over it and down: round (rise = r) or pointed.
inline std::vector<P2> GothicPath(float r, float y0, float spring, float rise, bool pointed, int cuts)
{
    std::vector<P2> p{ { r, y0 }, { r, spring } };
    for (int k = 1; k < 2 * cuts; k++)
    {
        const float t = (float)k / (float)(2 * cuts);
        if (!pointed) { p.push_back({ r * std::cos(kPi * t), spring + rise * std::sin(kPi * t) }); continue; }
        // Two arcs, each about a centre beyond the middle, that meet at the point.
        const float R = (r * r + rise * rise) / (2 * r), most = std::atan2(rise, R - r), a = (t <= 0.5f ? 2 * t : 2 - 2 * t) * most;
        const float x = r - R + R * std::cos(a), y = spring + R * std::sin(a);
        p.push_back({ t <= 0.5f ? x : -x, y });
    }
    p.push_back({ -r, spring }); p.push_back({ -r, y0 });
    return p;
}

inline void BuildFall(Builder& b, const Hall& h, const Spot& s)
{
    const float sd = (float)s.side, y0 = s.p.y;
    const Frame f{ V3(s.p.x, 0, s.p.z), V3(0, 0, sd), V3(-sd, 0, 0) };
    // The arch it falls behind, rough-hewn.
    b.mat = Stone; b.NewPiece();
    const std::vector<P2> pr = Outwards({ { 0, -0.30f }, { 0, 0.02f }, { 0.03f, 0.06f }, { 0.11f, 0.06f }, { 0.13f, 0.03f }, { 0.21f, 0.03f }, { 0.23f, 0.09f }, { 0.30f, 0.09f }, { 0.33f, 0.05f }, { 0.33f, -0.30f } });
    b.Sweep(f, GothicPath(0.72f, y0 - 0.45f, y0 + 1.62f, 0.72f, false, 14), false, pr, 0.10f);
    for (int e = -1; e <= 1; e += 2) { Block(b, f.At((float)e * 0.885f, y0 + 1.60f, -0.06f), V3(0.20f, 0.065f, 0.24f), 0.016f); Block(b, f.At((float)e * 0.885f, y0 + 0.06f, -0.06f), V3(0.20f, 0.11f, 0.22f), 0.016f); }
    // The rocks it runs down: a slope from the fall's foot to the stream.
    auto slope = [&](float t) { return Mix(1.02f, -0.08f, Smooth(0.0f, 1.0f, t)); };           // height over the stream, t from the back out
    b.mat = Rock; b.NewPiece();
    b.Surface(34, 30, [&](float u, float v)
    {
        const float a = Mix(-0.95f, 0.95f, u), d = Mix(-1.30f, 0.06f, v);
        const V3 p = f.At(a, 0, d);
        const float bed = std::exp(-std::pow((a - 0.10f * std::sin(5.0f * v)) / 0.20f, 2.0f));
        return f.At(a, y0 - 0.16f + slope(v) * (1.0f + 0.25f * std::fabs(a)) + 0.34f * (Crag(p * 2.6f, 80) - 0.35f) * (1 - 0.8f * bed) + 0.10f * Crag(p * 7.0f, 81) - 0.12f * bed, d);
    }, [&](float u, float v) { return P2{ u * 1.9f, v * 1.7f }; }, [&](const V3&) { return V3(0, 1, 0); });
    // The falls: a broad one and a thread beside it, then the run over the rocks.
    b.mat = LavaFall;
    const float top = y0 + 2.95f, foot = y0 + 0.60f;
    for (int k = 0; k < 2; k++)
    {
        const float mid = k ? 0.47f : -0.08f, half = k ? 0.085f : 0.30f, d = k ? -0.98f : -1.02f;
        b.NewPiece();
        b.Surface(k ? 6 : 14, 40, [&](float u, float v)
        {
            const float y = Mix(top, foot - 0.05f, v), wide = half * (0.80f + 0.34f * v + 0.16f * Noise3(V3(y * 1.7f, (float)k * 9.0f, u > 0.5f ? 3.0f : 0.0f), 82));
            const float a = mid + (2 * u - 1) * wide;
            return f.At(a, y, d + 0.10f * std::sqrt(Max(1 - (2 * u - 1) * (2 * u - 1), 0.0f)) + 0.035f * Noise3(V3(a * 9, y * 1.3f, 0), 83) + 0.16f * v * v);
        }, [&](float u, float v) { return P2{ (float)(k * 4) + (2 * u - 1) * 0.32f, v * (top - foot) }; }, [&](const V3&) { return V3(-sd, 0.1f, 0); });
    }
    b.NewPiece();
    b.Surface(12, 30, [&](float u, float v)
    {
        const float c = -0.08f * (1 - v) + 0.10f * std::sin(5.0f * v), half = Mix(0.29f, 0.36f, v) * (0.85f + 0.3f * Noise3(V3(v * 6, u > 0.5f ? 4.0f : 0.0f, s.p.z), 84));
        return f.At(c + (2 * u - 1) * half, y0 - 0.13f + slope(v) * 1.02f + 0.045f * Noise3(V3(u * 3, v * 7, 1), 85) - 0.09f * (2 * u - 1) * (2 * u - 1), Mix(-1.05f, 0.10f, v));
    }, [&](float u, float v) { return P2{ (2 * u - 1) * 0.32f, 2.2f + v * 1.6f }; }, [&](const V3&) { return V3(-0.3f * sd, 1, 0); });
}

inline void BuildBooks(Builder& b, const Hall& h, const Spot& s, const Blob& skull)
{
    const float sd = (float)s.side, y0 = s.p.y - 0.02f;
    const Frame f{ V3(sd * (h.hw - 0.42f), 0, s.p.z), V3(0, 0, sd), V3(-sd, 0, 0) };
    const float r = 0.52f, spring = y0 + 1.46f, rise = 0.62f, deep = -0.30f;
    // A plinth, the pointed frame, its posts and caps.
    b.mat = Stone; b.NewPiece();
    Block(b, f.At(0, y0 + 0.10f, -0.10f), V3(0.24f, 0.14f, 0.80f), 0.02f, 5);
    const std::vector<P2> pr = Outwards({ { 0, deep }, { 0, 0.03f }, { 0.02f, 0.06f }, { 0.06f, 0.06f }, { 0.075f, 0.035f }, { 0.12f, 0.035f }, { 0.135f, 0.075f }, { 0.17f, 0.075f }, { 0.185f, 0.04f }, { 0.185f, deep } });
    b.Sweep(f, GothicPath(r, y0 + 0.22f, spring, rise, true, 9), false, pr, 0.11f);
    for (int e = -1; e <= 1; e += 2)
    {
        Block(b, f.At((float)e * (r + 0.09f), spring, -0.09f), V3(0.20f, 0.045f, 0.125f), 0.012f);
        b.mat = Bone;
        for (int k = 0; k < 3; k++) { const float t = 0.25f + 0.28f * (float)k; Spike(b, f.At((float)e * (r + 0.17f - 0.40f * t), spring + 0.16f + 0.62f * t, 0.0f), f.At((float)e * (r + 0.33f - 0.36f * t), spring + 0.36f + 0.70f * t, 0.05f), 0.030f, 0.003f, 8, 3); }
        b.mat = Stone;
    }
    // The back, the shelves, the books.
    b.mat = Black; b.NewPiece();
    b.Panel(f, -r - 0.05f, r + 0.05f, y0 + 0.2f, spring + rise + 0.05f, deep + 0.012f, false, 0.12f);
    const float shelf[3] = { y0 + 0.36f, y0 + 0.86f, y0 + 1.36f };
    for (int k = 0; k < 3; k++)
    {
        b.mat = Wood; b.NewPiece();
        b.Box(f, -r, r, shelf[k] - 0.035f, shelf[k], deep, 0.0f);
        if (k == 2) break;
        b.mat = Book;
        for (float a = -r + 0.03f; a < r - 0.05f;)
        {
            const uint32_t q = Hash((uint32_t)std::lround((a + 2) * 1000), (uint32_t)k, 90 + (uint32_t)s.p.z);
            const float w = 0.026f + 0.034f * (float)(q & 255) / 255.0f, tall = 0.25f + 0.13f * (float)((q >> 8) & 255) / 255.0f, out = -0.045f - 0.03f * (float)((q >> 16) & 255) / 255.0f;
            if ((q >> 24) > 232) { a += 0.09f; continue; }
            b.NewPiece();
            const float lean = (q >> 24) < 26 ? 0.10f : 0.0f;
            const Frame g{ f.At(a, shelf[k], 0), Norm(f.s + V3(0, -lean, 0)), f.n };
            b.Box(g, 0, w, 0, tall, deep + 0.03f, out, 0.2f);
            a += w + 0.003f + lean * 0.3f;
        }
    }
    b.mat = Bone;
    auto put = [&](float a, float y, float d, float size, float turn) { b.NewPiece(); Stamp(b, skull, Facing(f.At(a, y + 0.19f * size, d), f.n + f.s * turn, size)); };
    put(0.0f, shelf[2], -0.13f, 0.30f, -0.10f); put(-0.29f, shelf[2], -0.13f, 0.22f, 0.25f); put(0.30f, shelf[2], -0.12f, 0.21f, -0.35f);
    put(0.0f, spring + rise + 0.17f, -0.07f, 0.33f, -0.15f); put(-0.47f, spring + 0.52f, -0.08f, 0.23f, 0.2f);
}

inline void BuildBanner(Builder& b, const V3& top, const V3& facing, float half, float length)
{
    const V3 n = Norm(facing), s = Norm(Cross(V3(0, 1, 0), n));
    b.mat = Banner; b.NewPiece();
    const float phase = 6.28f * Hash01((uint32_t)std::lround(top.x * 100), (uint32_t)std::lround(top.z * 100), 95);
    // Swallow-tailed: a long point in the middle, torn at its edges.
    auto end = [&](float a) { const float q = std::fabs(a) / half; return length * (0.70f + 0.30f * std::pow(Max(1 - q * 1.35f, 0.0f), 1.2f) + 0.12f * Smooth(0.74f, 1.0f, q)) + 0.028f * (Noise3(V3(a * 70, phase, 0), 96) - 0.5f); };
    auto point = [&](float u, float v)
    {
        const float a = (2 * u - 1) * half, y = v * end(a);
        const float fold = 0.022f * std::sin(a * 19.0f + phase + 0.8f * std::sin(1.6f * y)) * (0.35f + 0.65f * Sat(y / 0.7f)) + 0.012f * std::sin(3.1f * y + phase);
        return top + s * a + V3(0, -y, 0) + n * fold;
    };
    b.Surface(34, 46, point, [&](float u, float v) { const float a = (2 * u - 1) * half; return P2{ a, v * end(a) }; }, [&](const V3&) { return n; });
    b.mat = Iron; b.NewPiece();
    const V3 bar = top + V3(0, 0.018f, 0);
    b.Tube({ bar - s * (half + 0.075f), bar, bar + s * (half + 0.075f) }, false, 0.012f, 8);
    for (int e = -1; e <= 1; e += 2) Spike(b, bar + s * ((float)e * (half + 0.065f)), bar + s * ((float)e * (half + 0.150f)), 0.026f, 0.002f, 8);
    for (int e = -1; e <= 1; e += 2) b.Tube({ bar + s * ((float)e * half * 0.8f), bar + s * ((float)e * half * 0.8f) + V3(0, 0.10f, 0) - n * 0.42f }, false, 0.007f, 6);
}

// A square stone post standing on `foot`, `height` to its top.
inline void BuildPost(Builder& b, const V3& foot, float half, float height)
{
    b.mat = Stone; b.NewPiece();
    Block(b, foot + V3(0, 0.05f, 0), V3(half + 0.075f, 0.09f, half + 0.075f), 0.018f, 4);
    Block(b, foot + V3(0, 0.17f, 0), V3(half + 0.035f, 0.05f, half + 0.035f), 0.018f, 4);
    Block(b, foot + V3(0, 0.5f * height, 0), V3(half, 0.5f * height - 0.06f, half), 0.016f, 4);
    Block(b, foot + V3(0, height - 0.13f, 0), V3(half + 0.030f, 0.032f, half + 0.030f), 0.014f, 4);
    Block(b, foot + V3(0, height - 0.05f, 0), V3(half + 0.070f, 0.05f, half + 0.070f), 0.016f, 4);
    // A sunk panel with a sigil on every face.
    for (int k = 0; k < 4; k++)
    {
        const float a = 0.5f * kPi * (float)k;
        const V3 n(std::sin(a), 0, std::cos(a)), s(std::cos(a), 0, -std::sin(a));
        const Frame f{ foot + n * half, s, n };
        const float w = half - 0.045f, y0 = 0.27f, y1 = height - 0.21f;
        if (y1 - y0 < 0.2f) continue;
        b.mat = Stone;
        b.Sweep(f, { { -w, y0 }, { w, y0 }, { w, y1 }, { -w, y1 } }, true, { { 0, 0 }, { 0.004f, 0.013f }, { 0.020f, 0.013f }, { 0.028f, 0.002f } }, 0.12f);
        b.mat = Sigil;
        const uint32_t base = (uint32_t)b.mesh.v.size();
        const int cuts = std::max(3, (int)((y1 - y0) / 0.12f));
        for (int j = 0; j <= cuts; j++) for (int i = 0; i <= 3; i++) { const float u = Mix(-w + 0.026f, w - 0.026f, (float)i / 3), y = Mix(y0 + 0.026f, y1 - 0.026f, (float)j / cuts); b.Add(f.At(u, y, 0.0025f), n, u, y - 0.5f * (y0 + y1)); }
        for (int j = 0; j < cuts; j++) for (int i = 0; i < 3; i++) { const uint32_t q = base + j * 4 + i; b.Quad(q, q + 1, q + 5, q + 4); }
    }
}

inline void BuildBrazier(Builder& b, const V3& at, float R)
{
    // An iron bowl on a stem, its rim set with thorns, full of embers.
    b.mat = Iron; b.NewPiece();
    b.Lathe(at, { { R * 1.02f, 0.26f }, { R * 1.06f, 0.25f }, { R * 1.05f, 0.225f }, { R * 0.98f, 0.215f }, { R * 0.93f, 0.17f }, { R * 0.76f, 0.115f }, { R * 0.48f, 0.075f }, { R * 0.24f, 0.058f }, { R * 0.20f, 0.035f }, { R * 0.34f, 0.022f }, { R * 0.52f, 0.012f }, { R * 0.55f, 0.0f } }, 30);
    b.Lathe(at, { { R * 0.90f, 0.20f }, { R * 1.0f, 0.258f }, { R * 1.02f, 0.26f } }, 30);
    for (int k = 0; k < 12; k++)
    {
        const float a = 2 * kPi * ((float)k + 0.5f) / 12;
        const V3 d(std::cos(a), 0, std::sin(a));
        Spike(b, at + d * (R * 1.03f) + V3(0, 0.235f, 0), at + d * (R * 1.17f) + V3(0, 0.355f, 0), 0.015f, 0.002f, 6, 2);
    }
    b.mat = Coal; b.NewPiece();
    b.Surface(26, 8, [&](float u, float v) { const float a = 2 * kPi * (u >= 1 ? 0.0f : u), r = R * 0.95f * v; const V3 q(std::cos(a) * r, 0, std::sin(a) * r); return at + q + V3(0, 0.215f + 0.045f * (1 - v * v) + 0.045f * (Crag((at + q) * 17.0f, 97) - 0.4f), 0); },
              [&](float u, float v) { const float a = 2 * kPi * u; return P2{ R * v * std::cos(a), R * v * std::sin(a) }; }, [&](const V3&) { return V3(0, 1, 0); });
}

// The arch round the screen: its rune-cut piers, the band with iron thorns, a red valance, the
// black masking, the skull, and the stage with its two hearths.
inline void BuildHellFront(Builder& b, const Hall& h, const Blob& skull)
{
    const Frame f{ V3(0, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) };
    const float A = ArchHalf(h), S = ArchSpring(h), C = ArchCrown(h), pw = kPierWidth, wide = A + pw + 0.16f;
    b.mat = Black; b.NewPiece();
    b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, -A - 0.3f, A + 0.3f, h.bottom - 0.3f, C + 0.3f, 0, false, 0.35f);
    b.mat = Screen;
    b.Surface(h.cyl.curved ? 96 : 1, 1, [&](float u, float v)
    {
        const float y = (0.5f - v) * h.H;
        if (!h.cyl.curved) return V3((u - 0.5f) * h.W, y, 0);
        const float phi = (2.0f * u - 1.0f) * h.cyl.halfWrap;
        return V3(h.cyl.radius * std::sin(phi), y, h.cyl.radius * (1.0f - std::cos(phi)));
    }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return V3(0, 0, 1); });
    std::vector<P2> arc;
    arc.push_back({ A, h.bottom - 0.02f });
    for (int k = 0; k <= 40; k++) { const float t = kPi * (float)k / 40; arc.push_back({ A * std::cos(t), S + (C - S) * std::sin(t) }); }
    arc.push_back({ -A, h.bottom - 0.02f });
    b.mat = Black; b.NewPiece();
    b.Sweep(f, arc, false, Outwards({ { 0.0f, -h.zF - 0.09f }, { 0.0f, -0.02f }, { 0.02f, 0.03f } }), 0.16f);
    // The valance.
    b.mat = Curtain; b.NewPiece();
    b.Surface(150, 14, [&](float u, float v)
    {
        const float x = Mix(-A, A, u) * 0.998f, q = x / A, roof = S + (C - S) * std::sqrt(Max(1 - q * q, 0.0f)) + 0.02f;
        const float swag = 0.055f * std::fabs(std::sin(kPi * u * 7.0f)), y = Mix(Min(h.top + 0.115f - swag, roof), roof, v);
        return V3(x, y, h.zF - 0.075f + 0.026f * std::sin(x * 34.0f + 1.4f * std::sin(x * 7.0f)));
    }, [&](float u, float v) { return P2{ u * 4, v * 0.6f }; }, [&](const V3&) { return V3(0, 0, 1); });
    // The band and its thorns.
    b.mat = Stone; b.NewPiece();
    std::vector<P2> over(arc.begin() + 1, arc.end() - 1);
    b.Sweep(f, over, false, Outwards({ { -0.005f, -0.12f }, { -0.005f, 0.155f }, { 0.018f, 0.185f }, { 0.070f, 0.185f }, { 0.088f, 0.150f }, { 0.250f, 0.150f }, { 0.268f, 0.200f }, { 0.335f, 0.200f }, { kArchBand, 0.165f }, { kArchBand, -0.12f } }), 0.09f);
    for (int k = 1; k < 24; k++)
    {
        if (std::abs(k - 12) < 3) continue;
        const float t = kPi * (float)k / 24, rx = A + 0.17f, ry = C - S + 0.17f;
        const V3 n = Norm(V3(std::cos(t) / rx, std::sin(t) / ry, 0)), c(rx * std::cos(t), S + ry * std::sin(t), h.zF + 0.15f);
        b.mat = Iron; b.NewPiece();
        Spike(b, c - n * 0.10f + V3(0, 0, 0.035f), c + n * 0.27f + V3(0, 0, 0.06f), 0.016f, 0.002f, 7, 3);
        // Cut joints between its stones.
        b.mat = Black;
        const V3 along = Norm(Cross(V3(0, 0, 1), n));
        for (float o : { 0.075f, -0.078f }) b.Tube({ c + along * o - n * 0.075f + V3(0, 0, 0.0005f), c + along * o + n * 0.075f + V3(0, 0, 0.0005f) }, false, 0.0035f, 5);
    }
    // The piers.
    for (int side = -1; side <= 1; side += 2)
    {
        const float mid = (float)side * (A + 0.5f * pw), half = 0.5f * pw;
        const Frame c{ V3(mid, 0, h.zF), V3(1, 0, 0), V3(0, 0, 1) };
        b.mat = Stone; b.NewPiece();
        const float y0 = h.bottom, y1 = S;
        auto slab = [&](float ya, float yb, float more, float round) { Block(b, V3(mid, 0.5f * (ya + yb), h.zF + 0.5f * (0.17f + more) - 0.06f), V3(half + more, 0.5f * (yb - ya), 0.5f * (0.17f + more) + 0.06f), round, 4); };
        slab(y0 - 0.02f, y0 + 0.10f, 0.055f, 0.016f); slab(y0 + 0.08f, y0 + 0.15f, 0.025f, 0.014f);
        slab(y0 + 0.10f, y1 - 0.05f, 0.0f, 0.014f);
        slab(y1 - 0.15f, y1 - 0.09f, 0.025f, 0.014f); slab(y1 - 0.09f, y1 + 0.01f, 0.065f, 0.018f);
        const float w = half - 0.060f, ya = y0 + 0.21f, yb = y1 - 0.21f;
        b.Sweep(c, { { -w, ya }, { w, ya }, { w, yb }, { -w, yb } }, true, { { 0, 0.17f }, { 0.004f, 0.186f }, { 0.022f, 0.186f }, { 0.032f, 0.172f } }, 0.12f);
        b.mat = Rune; b.NewPiece();
        const uint32_t base = (uint32_t)b.mesh.v.size();
        const int cuts = std::max(4, (int)((yb - ya) / 0.10f));
        for (int j = 0; j <= cuts; j++) for (int i = 0; i <= 3; i++) { const float u = Mix(-w + 0.03f, w - 0.03f, (float)i / 3), y = Mix(ya + 0.03f, yb - 0.03f, (float)j / cuts); b.Add(c.At(u, y, 0.1735f), V3(0, 0, 1), u, y - ya - 0.03f); }
        for (int j = 0; j < cuts; j++) for (int i = 0; i < 3; i++) { const uint32_t q = base + j * 4 + i; b.Quad(q, q + 1, q + 5, q + 4); }
        // The little fire at its foot.
        b.mat = Iron;
        const V3 cup(mid, h.bottom, h.zF + 0.335f);
        b.Lathe(cup, { { 0.078f, 0.072f }, { 0.080f, 0.055f }, { 0.062f, 0.028f }, { 0.040f, 0.016f }, { 0.052f, 0.0f } }, 18);
        b.mat = Coal;
        b.Surface(14, 3, [&](float u, float v) { const float a = 2 * kPi * u; return cup + V3(0.074f * v * std::cos(a), 0.064f, 0.074f * v * std::sin(a)); }, [&](float u, float v) { return P2{ 0.07f * v * std::cos(6.2832f * u), 0.07f * v * std::sin(6.2832f * u) }; }, [&](const V3&) { return V3(0, 1, 0); });
    }
    // The stage: a slab over panelled stone, a hearth on either side.
    b.mat = Stone; b.NewPiece();
    const float front = 0.42f, hx = Hearth(h), hh = 0.44f, ha = h.floor + 0.12f, hb = Min(h.floor + 0.50f, h.bottom - 0.12f);
    b.Slab(f, -wide - 0.05f, wide + 0.05f, -0.52f, front + 0.05f, h.bottom, 1, 0.10f);
    b.Slab(f, -wide - 0.05f, wide + 0.05f, front - 0.02f, front + 0.05f, h.bottom - 0.075f, -1, 0.10f);
    b.Panel(f, -wide - 0.05f, wide + 0.05f, h.bottom - 0.075f, h.bottom, front + 0.05f, true, 0.10f);
    for (int e = -1; e <= 1; e += 2)
    {
        const Frame side{ V3((float)e * wide, 0, h.zF), V3(0, 0, 1), V3((float)e, 0, 0) };
        b.Panel(side, -0.4f, front, h.floor - 0.02f, h.bottom, 0, false, 0.10f);
        b.Panel(side, front - 0.1f, front + 0.05f, h.bottom - 0.075f, h.bottom, 0.05f, false, 0.10f);
    }
    const float cut[6] = { -wide, -hx - hh, -hx + hh, hx - hh, hx + hh, wide };
    for (int k = 0; k < 5; k++)
    {
        const bool hearth = k == 1 || k == 3;
        if (!hearth) { b.Panel(f, cut[k], cut[k + 1], h.floor - 0.02f, h.bottom - 0.07f, front, false, 0.08f); continue; }
        b.Panel(f, cut[k], cut[k + 1], h.floor - 0.02f, ha, front, false, 0.08f);
        b.Panel(f, cut[k], cut[k + 1], hb, h.bottom - 0.07f, front, false, 0.08f);
        b.mat = Stone; b.NewPiece();
        b.Slab(f, cut[k], cut[k + 1], 0.02f, front, ha, 1, 0.07f); b.Slab(f, cut[k], cut[k + 1], 0.02f, front, hb, -1, 0.07f);
        b.Panel(f, cut[k], cut[k + 1], ha, hb, 0.02f, false, 0.07f);
        for (int e = 0; e < 2; e++) b.Panel(Frame{ V3(cut[k + e], 0, h.zF), V3(0, 0, 1), V3(e ? -1.0f : 1.0f, 0, 0) }, 0.02f, front, ha, hb, 0, false, 0.07f);
        b.Sweep(f, { { cut[k], ha }, { cut[k + 1], ha }, { cut[k + 1], hb }, { cut[k], hb } }, true, Outwards({ { 0, front - 0.02f }, { 0.0f, front + 0.022f }, { 0.040f, front + 0.022f }, { 0.050f, front } }), 0.12f);
        b.mat = Coal; b.NewPiece();
        b.Surface(26, 8, [&](float u, float v) { const float x = Mix(cut[k] + 0.03f, cut[k + 1] - 0.03f, u), d = Mix(0.04f, front - 0.07f, v); return f.At(x, ha + 0.015f + 0.075f * Crag(V3(x * 13, 0, d * 13), 98) * Smooth(0, 0.15f, Min(u, 1 - u)), d); },
                  [&](float u, float v) { return P2{ u * 0.8f, v * 0.3f }; }, [&](const V3&) { return V3(0, 1, 0); });
        b.mat = Stone; b.NewPiece();
    }
    // Moulded frames on the panels between them.
    auto frame = [&](float a, float c) { const float y0 = h.floor + 0.13f, y1 = h.bottom - 0.17f; if (c - a > 0.25f && y1 - y0 > 0.15f) { b.NewPiece(); b.Sweep(f, { { a, y0 }, { c, y0 }, { c, y1 }, { a, y1 } }, true, { { 0, front }, { 0.004f, front + 0.018f }, { 0.026f, front + 0.018f }, { 0.036f, front + 0.002f } }, 0.13f); } };
    const int middle = std::max(1, (int)std::lround((cut[3] - cut[2]) / 0.75f));
    for (int k = 0; k < middle; k++) frame(Mix(cut[2], cut[3], (float)k / middle) + 0.07f, Mix(cut[2], cut[3], (float)(k + 1) / middle) - 0.07f);
    frame(cut[0] + 0.07f, cut[1] - 0.09f); frame(cut[4] + 0.09f, cut[5] - 0.07f);
    // The skull at the crown, its eyes alight.
    const float size = 0.60f;
    const V3 at(0, C + 0.46f, h.zF + 0.20f);
    const Placed p = Facing(at, V3(0, -0.22f, 1), size);
    b.mat = Trophy; b.NewPiece();
    Stamp(b, skull, p);
    b.mat = Ember; b.NewPiece();
    for (int e = -1; e <= 1; e += 2) { std::vector<P2> ball; for (int k = 8; k >= 0; k--) { const float t = kPi * (float)k / 8; ball.push_back({ 0.030f * std::sin(t), -0.026f * std::cos(t) }); } b.Lathe(p.P(V3((float)e * 0.185f, 0.160f, 0.262f)), ball, 14); }
}

// What Hell adds to a recliner: a bronze skull on its back, plates on its arms, and a lantern.
inline void BuildHellSeat(Builder& b, const Hall& h, int row, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back)
{
    static const Blob skull = DemonSkull(0.052f);
    auto axes = [](const std::function<V3(const V3&)>& f, const V3& at, float scale) { const V3 o = f(at); return Placed{ o, (f(at + V3(1, 0, 0)) - o) * scale, (f(at + V3(0, 1, 0)) - o) * scale, (f(at + V3(0, 0, 1)) - o) * scale }; };
    b.mat = Trophy; b.NewPiece();
    const Placed p = axes(back, V3(0, 0.405f, 0.158f), 0.235f);
    Stamp(b, skull, p);
    b.mat = Ember;
    for (int e = -1; e <= 1; e += 2) { std::vector<P2> ball; for (int k = 5; k >= 0; k--) { const float t = kPi * (float)k / 5; ball.push_back({ 0.0085f * std::sin(t), -0.0085f * std::cos(t) }); } b.Lathe(p.P(V3((float)e * 0.190f, 0.165f, 0.285f)), ball, 8); }
    for (int side = -1; side <= 1; side += 2)
    {
        if (side > 0 && col != kSeatsPerRow - 1) continue;
        const float ax = (float)side * 0.5f * kSeatPitch;
        // Carved bronze plates before and behind, with a raised rim.
        for (int e = -1; e <= 1; e += 2)
        {
            const float z = e > 0 ? 0.394f : -0.464f;
            const Placed q = axes(place, V3(ax, 0.30f, z), 1.0f);
            const Frame f{ q.o, q.x * (float)e, q.z * (float)e };
            b.mat = Plate; b.NewPiece();
            const uint32_t base = (uint32_t)b.mesh.v.size();
            for (int j = 0; j <= 4; j++) for (int i = 0; i <= 2; i++) { const float u = Mix(-0.072f, 0.072f, (float)i / 2), y = Mix(-0.17f, 0.17f, (float)j / 4); b.Add(f.At(u, y, 0.002f), f.n, u, y); }
            for (int j = 0; j < 4; j++) for (int i = 0; i < 2; i++) { const uint32_t t = base + j * 3 + i; b.Quad(t, t + 1, t + 4, t + 3); }
            b.mat = Trophy;
            b.Sweep(f, { { -0.075f, -0.173f }, { 0.075f, -0.173f }, { 0.075f, 0.173f }, { -0.075f, 0.173f } }, true, { { -0.008f, -0.02f }, { -0.006f, 0.006f }, { 0.001f, 0.010f }, { 0.008f, 0.006f }, { 0.010f, 0.0f } }, 0.2f);
        }
        const bool lantern = side > 0 ? col == kSeatsPerRow - 1 : (row == 0 && col == 0);
        if (!lantern) continue;
        const V3 o = LanternAt(h, row, side);
        b.mat = Trophy; b.NewPiece();
        b.Lathe(o, { { 0.050f, 0.034f }, { 0.056f, 0.028f }, { 0.056f, 0.020f }, { 0.066f, 0.014f }, { 0.070f, 0.0f } }, 24);
        b.Lathe(o, { { 0.003f, 0.310f }, { 0.007f, 0.298f }, { 0.012f, 0.288f }, { 0.006f, 0.276f }, { 0.010f, 0.268f }, { 0.026f, 0.255f }, { 0.043f, 0.235f }, { 0.055f, 0.208f }, { 0.062f, 0.204f }, { 0.062f, 0.194f }, { 0.052f, 0.190f } }, 24);
        for (int k = 0; k < 8; k++) { const float a = 2 * kPi * ((float)k + 0.5f) / 8; const V3 d(std::cos(a), 0, std::sin(a)); b.Tube({ o + d * 0.051f + V3(0, 0.026f, 0), o + d * 0.055f + V3(0, 0.11f, 0), o + d * 0.051f + V3(0, 0.198f, 0) }, false, 0.0036f, 5); Spike(b, o + d * 0.058f + V3(0, 0.200f, 0), o + d * 0.066f + V3(0, 0.226f, 0), 0.006f, 0.001f, 5); }
        b.mat = Lantern; b.NewPiece();
        b.Surface(32, 8, [&](float u, float v) { const float a = 2 * kPi * (u >= 1 ? 0.0f : u), r = 0.0485f + 0.004f * std::sin(kPi * v); return o + V3(r * std::cos(a), Mix(0.030f, 0.194f, v), r * std::sin(a)); },
                  [&](float u, float v) { return P2{ u, v }; }, [&](const V3& q) { return V3(q.x - o.x, 0, q.z - o.z); });
    }
}

// The glowing line let into every step near its edge: what shows from the seats behind.
inline void BuildInlays(Builder& b, const Hall& h)
{
    b.mat = StepLight; b.NewPiece();
    const float sill = Sill(h);
    for (int k = 0; k < kRows; k++)
    {
        const float y = h.t0 + (float)k * h.riser + 0.0025f;
        b.Surface(84, 1, [&](float u, float v) { const float x = Mix(-sill + 0.10f, sill - 0.10f, u); return V3(x, y, h.Edge(k, x) + kInlay + 0.020f * (2 * v - 1)); },
                  [&](float u, float v) { return P2{ Mix(-sill, sill, u), 0.04f * v }; }, [&](const V3&) { return V3(0, 1, 0); });
    }
}

inline void BuildHell(Builder& b, const Hall& h)
{
    static const Blob great = DemonSkull(0.018f), man = ManSkull(0.036f), beast = Gargoyle(0.0145f);
    BuildCave(b, h);
    BuildStreams(b, h);
    BuildHellFront(b, h, great);
    BuildFloor(b, h);
    BuildInlays(b, h);
    for (const Spot& s : h.spots)
    {
        const float sd = (float)s.side;
        if (s.kind == SpotFall) BuildFall(b, h, s);
        else if (s.kind == SpotBooks) BuildBooks(b, h, s, man);
        else if (s.kind == SpotBanner)
        {
            const float top = Min(s.p.y + 3.0f, h.apex - 0.55f);
            // Turned a little towards the seats.
            BuildBanner(b, V3(sd * (h.hw - 0.40f), top, s.p.z), V3(-sd, 0, 0.55f), 0.31f, Min(1.95f, top - s.p.y - 0.85f));
        }
        else if (s.kind == SpotBrazier) { BuildPost(b, s.p, 0.150f, s.height); BuildBrazier(b, s.p + V3(0, s.height, 0), 0.25f); }
        else if (s.kind == SpotGargoyle)
        {
            BuildPost(b, s.p, 0.235f, s.height);
            b.mat = Gargoyles; b.NewPiece();
            Stamp(b, beast, Facing(s.p + V3(sd * 0.03f, s.height, 0), V3(-sd, 0, 0.35f), 0.80f));
        }
    }
    // A banner on the front wall, either side of the arch.
    const float free0 = ArchHalf(h) + kPierWidth + 0.10f, room = h.hw - 0.12f - free0;
    for (int side = -1; side <= 1; side += 2)
        if (room > 0.45f) BuildBanner(b, V3((float)side * (free0 + 0.46f * room), Min(h.top + 0.62f, h.apex - 0.6f), h.zF + 0.37f), V3(0, 0, 1), Min(0.27f, 0.40f * room), 1.62f);
    // Chains slung under the roof, clear of the view, and two hanging free.
    const float A = ArchHalf(h);
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side, high = h.apex - 0.12f;
        auto sling = [&](float xa, float za, float xb, float zb, float sag) { const float low = Max(SightLine(h, 0.5f * (za + zb)) + 0.05f, 0.0f); Chain(b, V3(sd * xa, high, za), V3(sd * xb, high - 0.30f, zb), Min(sag, Max(high - 0.15f - low, 0.10f))); };
        sling(0.45f * A, h.zF + 1.0f, A + 0.75f, h.zF + 0.75f, 0.55f);
        sling(A + 0.55f, h.zF + 1.5f, h.hw - 0.45f, h.zF + 2.9f, 0.75f);
        sling(A + 0.2f, h.zF + 3.6f, h.hw - 0.5f, h.zF + 5.3f, 0.6f);
        Chain(b, V3(sd * (h.hw - 0.72f), high, h.zF + 1.5f * h.bay), V3(sd * (h.hw - 0.70f), h.rail + 0.75f, h.zF + 1.5f * h.bay), 0);
    }
}

// ------------------------------------------------------------------- the light and the textures
// The streams and hearths as light: patches the bake takes one by one.
inline std::vector<Glow> HellGlows(const Hall& h)
{
    std::vector<Glow> g;
    const V3 lava(0.200f, 0.0260f, 0.0028f);
    for (int side = -1; side <= 1; side += 2)
    {
        const int n = std::max(4, (int)((h.zB - h.zF) / 0.55f));
        for (int k = 0; k < n; k++) { const float dz = (h.zB - h.zF) / (float)n, z = h.zF + ((float)k + 0.5f) * dz; g.push_back({ V3((float)side * (h.hw - 0.28f), LavaLevel(h, z) + 0.03f, z), V3(0, 1, 0), 0.62f * dz, dz, lava }); }
        g.push_back({ V3((float)side * Hearth(h), h.floor + 0.27f, h.zF + 0.34f), V3(0, 0.3f, 0.95f), 0.20f, 0.5f, lava * 1.3f });
        g.push_back({ V3((float)side * (ArchHalf(h) + 0.5f * kPierWidth), h.bottom + 0.17f, h.zF + 0.335f), V3(0, 0, 0), 0.012f, 0.05f, lava * 6.0f });
    }
    return g;
}

// The borders of a tiling of jittered cells: the distance between the two nearest, and the nearest's own number.
inline float TileCells(float u, float v, int n, uint32_t seed, float jitter, uint32_t& who)
{
    const float x = u * n, y = v * n;
    const int i = (int)std::floor(x), j = (int)std::floor(y);
    float f1 = 9, f2 = 9;
    for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++)
    {
        const uint32_t wa = (uint32_t)((i + a + n) % n), wb = (uint32_t)((j + b + n) % n);
        const float px = (float)(i + a) + 0.5f + jitter * (Hash01(wa, wb, seed) - 0.5f), py = (float)(j + b) + 0.5f + jitter * (Hash01(wa, wb, seed + 1) - 0.5f), d = std::hypot(px - x, py - y);
        if (d < f1) { f2 = f1; f1 = d; who = Hash(wa, wb, seed + 2); } else f2 = Min(f2, d);
    }
    return f2 - f1;
}

inline Texel RockTexel(float u, float v)
{
    const float wu = u + 0.05f * (TileFbm(u, v, 4, 4, 4, 600) - 0.5f), wv = v + 0.05f * (TileFbm(u, v, 4, 4, 4, 610) - 0.5f);
    uint32_t a = 0, c = 0;
    const float big = TileCells(Frac(wu + 1), Frac(wv + 1), 7, 620, 0.95f, a), little = TileCells(Frac(wu + 1), Frac(wv + 1), 23, 630, 0.95f, c);
    const float grain = TileFbm(u, v, 24, 24, 5, 640), veil = TileFbm(u, v, 3, 3, 4, 650);
    const float mask = Smooth(0.40f, 0.62f, TileFbm(u, v, 5, 5, 3, 660)), cleft = (1 - Smooth(0.0f, 0.07f, big)) * mask, chip = (1 - Smooth(0.0f, 0.12f, little)) * (1 - mask) * 0.7f;
    const float tone = 0.72f + 0.16f * (float)(a & 255) / 255.0f + 0.14f * (float)(c & 255) / 255.0f;
    V3 col = Mix(V3(0.120f, 0.062f, 0.046f), V3(0.215f, 0.092f, 0.058f), veil) * (tone * (0.55f + 0.85f * grain)) * (1 - 0.65f * cleft) * (1 - 0.35f * chip);
    return { col, 0.34f + 0.22f * grain - 0.2f * cleft, Sat(0.10f * (float)(a & 255) / 255.0f + 0.07f * (float)(c & 255) / 255.0f + 0.75f * grain + 0.35f * (veil - 0.5f) + 0.12f - 0.30f * cleft - 0.10f * chip) };
}
inline Texel StoneTexel(float u, float v)
{
    const float grain = TileFbm(u, v, 40, 40, 4, 700), stain = TileFbm(u, v, 5, 5, 5, 710), pits = TileFbm(u, v, 90, 90, 2, 720);
    uint32_t a = 0;
    const float wu = u + 0.09f * (TileFbm(u, v, 5, 5, 4, 730) - 0.5f), wv = v + 0.09f * (TileFbm(u, v, 5, 5, 4, 740) - 0.5f);
    const float crack = (1 - Smooth(0.0f, 0.022f, TileCells(Frac(wu + 1), Frac(wv + 1), 4, 750, 0.9f, a))) * Smooth(0.42f, 0.60f, TileFbm(u, v, 4, 4, 2, 760));
    const float pit = 0.45f * Smooth(0.70f, 0.84f, pits);
    const V3 col = Mix(V3(0.110f, 0.080f, 0.066f), V3(0.205f, 0.140f, 0.105f), stain) * (0.62f + 0.62f * grain) * (1 - 0.70f * crack) * (1 - 0.35f * pit);
    return { col, 0.40f + 0.18f * grain - 0.25f * crack, 0.62f + 0.40f * (grain - 0.5f) + 0.30f * (stain - 0.5f) - 0.45f * crack - 0.20f * pit };
}
inline Texel FlagTexel(float u, float v)
{
    // Worn flagstones, no two alike, polished by feet.
    const float wu = u + 0.018f * (TileFbm(u, v, 9, 9, 3, 800) - 0.5f), wv = v + 0.018f * (TileFbm(u, v, 9, 9, 3, 810) - 0.5f);
    uint32_t a = 0, c = 0;
    const float joint = 1 - Smooth(0.030f, 0.085f, TileCells(Frac(wu + 1), Frac(wv + 1), 5, 820, 0.72f, a));
    const float crack = (1 - Smooth(0.0f, 0.03f, TileCells(Frac(wu + 1), Frac(wv + 1), 11, 830, 0.95f, c))) * ((a >> 9 & 3) == 0 ? 1.0f : 0.0f);
    const float grain = TileFbm(u, v, 32, 32, 5, 840), wear = TileFbm(u, v, 6, 6, 4, 850), tone = 0.70f + 0.55f * (float)(a & 255) / 255.0f;
    const V3 col = Mix(V3(0.066f, 0.045f, 0.038f), V3(0.118f, 0.070f, 0.052f), wear) * (tone * (0.62f + 0.6f * grain)) * (1 - 0.80f * joint) * (1 - 0.5f * crack);
    return { col, Sat(0.70f + 0.16f * wear - 0.22f * grain) * (1 - 0.75f * joint), 0.62f + 0.16f * (grain - 0.5f) + 0.22f * ((float)(a >> 12 & 255) / 255.0f - 0.5f) - 0.55f * joint - 0.18f * crack };
}
inline Texel LavaTexel(float u, float v)
{
    // Heat, in the red: plates of crust with the fire between them. The green has finer flow.
    const float wu = u + 0.10f * (TileFbm(u, v, 3, 3, 4, 860) - 0.5f), wv = v + 0.10f * (TileFbm(u, v, 3, 3, 4, 870) - 0.5f);
    uint32_t a = 0, c = 0;
    const float big = TileCells(Frac(wu + 1), Frac(wv + 1), 6, 880, 0.95f, a), little = TileCells(Frac(wu + 1), Frac(wv + 1), 17, 890, 0.95f, c);
    const float f = TileFbm(u, v, 6, 6, 5, 895);
    const float heat = Sat(0.95f * std::exp(-7.0f * big) + 0.45f * std::exp(-7.0f * little) + 0.9f * (f - 0.42f));
    return { V3(heat * heat, TileFbm(u, v, 14, 5, 5, 899), Sat(f)), 0.35f, 0.5f - 0.3f * heat };
}
} // namespace lux
