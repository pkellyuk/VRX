#pragma once

// Heaven (XHALLS.md): the halls' rows (room_luxury.h) in a marble basilica above the clouds.
// Open arcades on both sides, gilded capitals, a groined vault round a great open eye, winged
// busts, lilies, and palaces on floating islands at their true size and distance.
// Included at the end of room_luxury.h, after room_next.h (its islands, trees and sky).

namespace lux
{
static const float kEyeIn = 1.62f, kEyeOut = 2.42f;         // the vault's eye: its opening and the ring round it

// ------------------------------------------------------------------- wings
// A wing in its own plane: the shoulder at (0, 0), its tip up and out to +x, about 1 long.
// `at` places (x, y, how far it stands out).
typedef std::function<V3(float, float, float)> WingAt;
inline void Feather(Builder& b, const WingAt& at, P2 root, float angle, float bend, float len, float wide, float lift, int cuts)
{
    b.Surface(4, cuts, [&](float u, float v)
    {
        const float s = 2 * u - 1, a = angle + bend * v, w = wide * (0.35f + 0.65f * Smooth(0.0f, 0.35f, v)) * std::sqrt(Max(1 - std::pow(v, 5.0f), 0.0f));
        const float x = root.a + len * v * std::cos(a) - s * w * std::sin(a), y = root.b + len * v * std::sin(a) + s * w * std::cos(a);
        return at(x, y, lift + 0.020f * (1 - s * s) - 0.010f * v);
    }, [&](float u, float v) { return P2{ u * wide * 2, v * len }; }, [&](const V3&) { return at(0, 0, 1) - at(0, 0, 0); });
}
inline void Wing(Builder& b, const WingAt& at, uint8_t mat, int fine)
{
    b.mat = mat; b.NewPiece();
    // The arm: out and up, then the hand.
    auto arm = [](float t) { return P2{ 0.03f + 0.50f * t, 0.02f + 0.60f * std::sin(1.15f * t) - 0.10f * t * t }; };
    struct Tier { int n; float len, wide, from, to, lift; };
    const Tier tiers[4] = { { 11, 0.62f, 0.046f, -1.30f, 0.42f, 0.000f }, { 10, 0.42f, 0.044f, -1.25f, 0.52f, 0.014f }, { 9, 0.25f, 0.040f, -1.20f, 0.60f, 0.027f }, { 8, 0.135f, 0.036f, -1.10f, 0.70f, 0.038f } };
    for (const Tier& t : tiers) for (int k = 0; k < t.n; k++)
    {
        const float q = (float)k / (float)(t.n - 1), a = Mix(t.from, t.to, std::pow(q, 1.35f));
        Feather(b, at, arm(q * 0.97f), a, 0.20f, t.len * (0.62f + 0.46f * std::sin(0.35f + 1.6f * q)), t.wide, t.lift + 0.0012f * (float)k, 3 + 2 * fine);
    }
    const int n = 10;
    for (int k = 0; k < n; k++)
    {
        const P2 p = arm((float)k / n), q = arm((float)(k + 1) / n);
        const float r0 = 0.040f - 0.022f * (float)k / n, r1 = 0.040f - 0.022f * (float)(k + 1) / n;
        b.Surface(1, 6, [&](float u, float v) { const float t = kPi * v, r = Mix(r0, r1, u); return at(Mix(p.a, q.a, u) - 0.5f * r * std::cos(t), Mix(p.b, q.b, u) + r * std::cos(t), 0.044f + 0.6f * r * std::sin(t)); },
                  [&](float u, float v) { return P2{ u, v }; }, [&](const V3&) { return at(0, 0, 1) - at(0, 0, 0); });
    }
}

// ------------------------------------------------------------------- a bust
// A young head on draped shoulders, facing +z; its crown at y 0.62, its foot at 0.
inline Blob AngelBust(float cell)
{
    auto f = [](const V3& q)
    {
        const V3 p(q.x, q.y, q.z);
        const float ax = std::fabs(p.x);
        const V3 m(ax, p.y, p.z);
        // Head and jaw.
        float d = Egg(p, V3(0, 0.475f, -0.012f), V3(0.092f, 0.118f, 0.112f));
        d = Join(d, Egg(p, V3(0, 0.405f, 0.030f), V3(0.062f, 0.078f, 0.066f)), 0.045f);
        d = Join(d, Egg(p, V3(0, 0.350f, 0.078f), V3(0.020f, 0.015f, 0.016f)), 0.030f);                    // chin
        d = Join(d, Egg(m, V3(0.044f, 0.418f, 0.060f), V3(0.024f, 0.028f, 0.020f)), 0.030f);               // cheek
        d = Join(d, Limb(m, V3(0.010f, 0.474f, 0.098f), V3(0.052f, 0.476f, 0.078f), 0.008f, 0.007f), 0.018f);     // brow
        d = Carve(d, Egg(m, V3(0.034f, 0.454f, 0.104f), V3(0.022f, 0.012f, 0.014f)), 0.014f);
        d = Join(d, Egg(m, V3(0.033f, 0.453f, 0.084f), V3(0.016f, 0.0115f, 0.013f)), 0.004f);              // eyes
        d = Join(d, Limb(m, V3(0.018f, 0.4565f, 0.0965f), V3(0.048f, 0.4555f, 0.086f), 0.0032f, 0.0026f), 0.004f);
        d = Join(d, Limb(p, V3(0, 0.468f, 0.098f), V3(0, 0.422f, 0.123f), 0.0085f, 0.0105f), 0.012f);      // nose
        d = Join(d, Egg(m, V3(0.010f, 0.4175f, 0.112f), V3(0.0085f, 0.007f, 0.010f)), 0.006f);
        d = Join(d, Limb(m, V3(0.0f, 0.3955f, 0.1035f), V3(0.022f, 0.3930f, 0.090f), 0.0058f, 0.0030f), 0.006f);  // lips
        d = Join(d, Limb(m, V3(0.0f, 0.3835f, 0.1015f), V3(0.018f, 0.3870f, 0.090f), 0.0068f, 0.0030f), 0.006f);
        d = Carve(d, Limb(m, V3(0.0f, 0.3896f, 0.1100f), V3(0.024f, 0.3900f, 0.0960f), 0.0016f, 0.0014f), 0.003f);
        // Hair: thick locks swept back, a wave at the brow, a knot behind.
        const float wave = 0.0085f * std::sin(58.0f * p.y + 7.0f * std::sin(21.0f * p.z) + 26.0f * ax) + 0.005f * std::sin(120.0f * p.z + 50.0f * p.y);
        float hair = Egg(p, V3(0, 0.497f, -0.026f), V3(0.107f, 0.122f, 0.124f)) - wave;
        hair = Carve(hair, Egg(p, V3(0, 0.420f, 0.108f), V3(0.074f, 0.092f, 0.080f)), 0.016f);
        for (int k = 0; k < 6; k++)
        {
            const float a = 0.25f + 0.42f * (float)k;
            hair = Join(hair, Egg(m, V3(0.030f + 0.068f * std::sin(a), 0.475f + 0.082f * std::cos(a), 0.080f - 0.026f * (float)k), V3(0.022f, 0.019f, 0.022f)) - 0.4f * wave, 0.010f);
        }
        hair = Join(hair, Egg(p, V3(0, 0.452f, -0.140f), V3(0.052f, 0.046f, 0.044f)) - wave, 0.020f);
        for (int k = 0; k < 3; k++) hair = Join(hair, Egg(m, V3(0.088f - 0.008f * (float)k, 0.395f - 0.040f * (float)k, -0.020f - 0.012f * (float)k), V3(0.017f, 0.026f, 0.020f)) - 0.4f * wave, 0.012f);
        d = Min(d, hair);
        // Neck, shoulders and breast, cut to a curve below.
        d = Join(d, Limb(p, V3(0, 0.385f, -0.012f), V3(0, 0.245f, -0.022f), 0.048f, 0.058f), 0.026f);
        float body = Limb(m, V3(0.0f, 0.205f, -0.020f), V3(0.150f, 0.176f, -0.030f), 0.078f, 0.066f);
        body = Join(body, Egg(p, V3(0, 0.125f, 0.004f), V3(0.150f, 0.125f, 0.092f)), 0.05f);
        // Drapery: folds that fall from the left shoulder across.
        const float across = p.y + 0.55f * p.x, fold = 0.0075f * std::sin(95.0f * across + 9.0f * std::sin(9.0f * p.x)) * Smooth(0.225f, 0.165f, across);
        body = body - fold - 0.010f * Smooth(0.205f, 0.190f, across);
        body = Max(body, 0.058f - p.y + 0.9f * p.x * p.x * -2.2f);
        d = Join(d, body, 0.030f);
        // The foot: a waisted plinth.
        const float r = std::sqrt(p.x * p.x + p.z * p.z), waist = 0.052f + 0.028f * Smooth(0.045f, 0.0f, p.y) + 0.022f * Smooth(0.05f, 0.10f, p.y);
        d = Join(d, Max(Max(r - waist, -p.y), p.y - 0.13f), 0.014f);
        return d;
    };
    return Net(V3(-0.27f, -0.02f, -0.22f), V3(0.27f, 0.66f, 0.16f), cell, f);
}
inline void Laurel(Builder& b, const Placed& at)
{
    b.mat = Gilt; b.NewPiece();
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 13; k++) for (int pair = 0; pair < 2; pair++)
    {
        const float a = 0.10f + 2.45f * (float)k / 13;
        const V3 p((float)side * 0.112f * std::sin(a), 0.532f - 0.030f * std::cos(a) + 0.004f, -0.020f + 0.122f * std::cos(a));
        const V3 along = Norm(V3((float)side * -std::cos(a), pair ? 0.75f : -0.25f, std::sin(a) * 1.0f) * -1.0f + V3(0, pair ? 0.9f : 0.1f, 0)), up = Norm(V3((float)side * std::sin(a), 0.35f, std::cos(a)));
        const V3 s = Norm(Cross(along, up));
        b.Surface(2, 4, [&](float u, float v) { const float q = 2 * u - 1, w = 0.0105f * std::sin(kPi * std::pow(v, 0.8f)); return at.P(p + along * (0.044f * v) + s * (q * w) + up * (0.004f * (1 - q * q) + 0.010f * v)); }, [&](float u, float v) { return P2{ u * 0.02f, v * 0.04f }; },
                  [&](const V3&) { return at.N(up); });
    }
}

// Turned about an axis of its own.
inline void LatheOn(Builder& b, const V3& c, const V3& axis, const std::vector<P2>& profile, int sides)
{
    const V3 n = Norm(axis), s = Norm(Cross(n, std::fabs(n.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), t = Cross(n, s);
    for (size_t q = 0; q + 1 < profile.size(); q++)
    {
        const P2 a = profile[q], e = profile[q + 1];
        b.Surface(sides, 1, [&](float u, float v) { const float an = 2 * kPi * u, r = Mix(a.a, e.a, v); return c + s * (r * std::cos(an)) + t * (r * std::sin(an)) + n * Mix(a.b, e.b, v); }, [&](float u, float v) { return P2{ u * 6.28f * Max(a.a, e.a), Mix(a.a + a.b, e.a + e.b, v) }; },
                  [&](const V3& p) { const V3 o = p - c, r = o - n * Dot(o, n); return Norm(r) * Max(a.b - e.b, 0.0f) + n * std::fabs(a.a - e.a) + r * 0.01f; });
    }
}
inline void Stud(Builder& b, const V3& c, const V3& n, float r) { LatheOn(b, c, n, { { 0.0f, r * 0.75f }, { r * 0.55f, r * 0.60f }, { r * 0.92f, r * 0.25f }, { r, 0.0f } }, 8); }
// ------------------------------------------------------------------- columns
inline void Capital(Builder& b, const V3& c, float r, float tall)
{
    b.mat = Gilt; b.NewPiece();
    b.Lathe(c, { { r * 1.42f, tall * 0.84f }, { r * 1.10f, tall * 0.62f }, { r * 0.98f, tall * 0.20f }, { r * 1.13f, tall * 0.11f }, { r * 1.13f, tall * 0.03f }, { r * 0.98f, 0.0f } }, 24);
    Block(b, c + V3(0, tall * 0.92f, 0), V3(r * 1.62f, tall * 0.08f, r * 1.62f), 0.010f, 2);
    // Two rows of acanthus, and a volute at each corner.
    for (int row = 0; row < 2; row++) for (int k = 0; k < 8; k++)
    {
        const float a = 2 * kPi * ((float)k + 0.5f * (float)row) / 8, h0 = tall * (0.12f + 0.24f * (float)row), hh = tall * 0.40f;
        const V3 out(std::cos(a), 0, std::sin(a)), s(-out.z, 0, out.x);
        b.Surface(4, 6, [&](float u, float v)
        {
            const float q = 2 * u - 1, lobes = 0.80f + 0.20f * std::fabs(std::sin(3.5f * kPi * v)), w = r * 0.42f * std::sqrt(Max(1 - std::pow(v, 3.0f), 0.0f)) * lobes, curl = std::pow(v, 3.0f);
            return c + out * (r * (1.02f + 0.10f * v + 0.48f * curl) - 0.012f * q * q + 0.004f) + s * (q * w) + V3(0, h0 + hh * (v - 0.22f * curl), 0);
        }, [&](float u, float v) { return P2{ u * 0.1f, v * 0.1f }; }, [&](const V3&) { return out; });
    }
    for (int k = 0; k < 4; k++)
    {
        const float a = 0.25f * kPi + 0.5f * kPi * (float)k;
        const V3 out(std::cos(a), 0, std::sin(a));
        std::vector<V3> curl;
        for (int q = 0; q <= 14; q++) { const float t = 4.4f * (float)q / 14, rr = r * 0.32f * (1 - 0.17f * t); curl.push_back(c + out * (r * 1.62f + rr * std::cos(t - 1.4f)) + V3(0, tall * 0.74f + rr * std::sin(t - 1.4f), 0)); }
        b.Tube(curl, false, r * 0.095f, 6);
    }
}
inline void FlutedShaft(Builder& b, const V3& foot, float r, float tall, int flutes)
{
    b.mat = Marble; b.NewPiece();
    b.Surface(flutes * 4, 7, [&](float u, float v)
    {
        const float a = 2 * kPi * u, q = Frac(u * (float)flutes), cut = std::pow(Max(std::sin(kPi * q), 0.0f), 0.8f) * Smooth(0.0f, 0.03f, v) * Smooth(1.0f, 0.97f, v), rr = r * (1.0f - 0.13f * v * v) - 0.10f * r * cut;
        return foot + V3(rr * std::cos(a), tall * v, rr * std::sin(a));
    }, [&](float u, float v) { return P2{ u * 6.28f * r, v * tall }; }, [&](const V3& p) { return V3(p.x - foot.x, 0, p.z - foot.z); });
}
// A whole column from `foot` to a capital whose top is at y1.
inline void Column(Builder& b, const V3& foot, float r, float y1)
{
    const float cap = r * 2.7f, base = r * 1.25f;
    b.mat = Marble; b.NewPiece();
    Block(b, foot + V3(0, base * 0.22f, 0), V3(r * 1.42f, base * 0.22f, r * 1.42f), 0.008f, 2);
    b.mat = Gilt; b.NewPiece();
    b.Lathe(foot + V3(0, base * 0.44f, 0), { { r * 1.04f, base * 0.56f }, { r * 1.16f, base * 0.49f }, { r * 1.18f, base * 0.42f }, { r * 1.06f, base * 0.36f }, { r * 1.06f, base * 0.28f }, { r * 1.30f, base * 0.20f }, { r * 1.36f, base * 0.10f }, { r * 1.30f, 0.0f } }, 24);
    FlutedShaft(b, foot + V3(0, base, 0), r, y1 - cap - foot.y - base, 14);
    Capital(b, V3(foot.x, y1 - cap, foot.z), r * 0.90f, cap);
}

// ------------------------------------------------------------------- flowers
inline void Lily(Builder& b, const V3& c, const V3& face, float r, uint32_t id)
{
    const V3 s = Norm(Cross(face, std::fabs(face.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), t = Cross(face, s);
    b.mat = Blossom; b.NewPiece();
    for (int k = 0; k < 6; k++)
    {
        const float a = kPi * (float)k / 3 + 0.5f * Hash01(id, k), wide = (k & 1) ? 0.20f : 0.27f;
        const V3 out = s * std::cos(a) + t * std::sin(a), side = Cross(face, out);
        b.Surface(4, 7, [&](float u, float v)
        {
            const float q = 2 * u - 1, w = wide * r * std::pow(Max(std::sin(kPi * Sat(0.10f + 0.90f * std::pow(v, 0.75f))), 0.0f), 0.75f), reach = r * (0.16f + 0.86f * v * v * 0.35f + 0.62f * v);
            return c + out * reach + side * (q * w) + face * (r * (0.95f * std::sin(1.75f * v) - 0.42f * v * v * v - 0.62f) + 0.10f * r * q * q);
        }, [&](float u, float v) { return P2{ v, std::fabs(2 * u - 1) }; }, [&](const V3& p) { return face * 1.0f - (p - c) * (0.6f / r); });
    }
    b.mat = Popcorn; b.NewPiece();
    for (int k = 0; k < 6; k++) { const float a = kPi * ((float)k + 0.5f) / 3; const V3 out = s * std::cos(a) + t * std::sin(a); Spike(b, c - face * (0.4f * r), c + face * (0.42f * r) + out * (0.22f * r), 0.010f * r, 0.030f * r, 4); }
}
inline void Blade(Builder& b, const V3& from, const V3& dir, float len, float wide, float droop)
{
    const V3 flat = Norm(V3(dir.x, 0, dir.z) + V3(1e-4f, 0, 0)), s(-flat.z, 0, flat.x);
    b.Surface(2, 6, [&](float u, float v) { const float q = 2 * u - 1, w = wide * std::sin(kPi * Sat(0.12f + 0.88f * v)); return from + dir * (len * v) + s * (q * w) + V3(0, -droop * len * v * v + 0.25f * w * q * q, 0); }, [&](float u, float v) { return P2{ v, std::fabs(2 * u - 1) }; },
              [&](const V3&) { return V3(0, 1, 0) - flat * 0.3f; });
}
inline void LilyUrn(Builder& b, const V3& at, float k, uint32_t id, int lilies)
{
    b.mat = Gilt; b.NewPiece();
    b.Lathe(at, { { 0.150f * k, 0.40f * k }, { 0.178f * k, 0.405f * k }, { 0.182f * k, 0.390f * k }, { 0.150f * k, 0.355f * k }, { 0.158f * k, 0.30f * k }, { 0.150f * k, 0.235f * k }, { 0.095f * k, 0.165f * k }, { 0.048f * k, 0.135f * k },
                  { 0.064f * k, 0.120f * k }, { 0.048f * k, 0.105f * k }, { 0.056f * k, 0.060f * k }, { 0.100f * k, 0.040f * k }, { 0.108f * k, 0.022f * k }, { 0.108f * k, 0.0f } }, 36);
    b.Surface(56, 6, [&](float u, float v) { const float a = 2 * kPi * u, r = k * (Mix(0.098f, 0.154f, std::pow(v, 0.7f)) + 0.008f * std::fabs(std::sin(14 * kPi * u))); return at + V3(r * std::cos(a), k * Mix(0.168f, 0.262f, v), r * std::sin(a)); }, [&](float u, float v) { return P2{ u, v * 0.1f }; },
              [&](const V3& p) { return V3(p.x - at.x, 0, p.z - at.z); });
    b.mat = Bark; b.Lathe(at, { { 0.002f, 0.38f * k }, { 0.155f * k, 0.38f * k } }, 20);
    b.mat = Leaf;
    for (int q = 0; q < 46; q++)
    {
        if (q % 6 == 0) b.NewPiece();
        const float a = 2.4f * (float)q, up = 0.5f + 1.5f * Hash01(id, q, 1);
        Blade(b, at + V3(0.07f * k * std::cos(a), 0.38f * k, 0.07f * k * std::sin(a)), Norm(V3(std::cos(a), up, std::sin(a))), k * (0.26f + 0.22f * Hash01(id, q, 2)), 0.017f * k, 0.55f);
    }
    for (int q = 0; q < lilies; q++)
    {
        const float a = 2.4f * (float)q + 0.7f, rr = 0.24f * std::sqrt(((float)q + 0.5f) / (float)lilies);
        const V3 c = at + V3(rr * std::cos(a), 0.80f - 0.95f * rr + 0.06f * Hash01(id, q, 5), rr * std::sin(a)) * k;
        b.mat = Leaf; b.NewPiece(); Spike(b, at + V3(0, 0.38f * k, 0), c, 0.006f * k, 0.004f * k, 5, 3);
        Lily(b, c, Norm(V3(std::cos(a), 0.55f, std::sin(a)) + V3(0, 1.4f * (0.24f - rr) / 0.24f, 0)), 0.095f * k * (0.85f + 0.3f * Hash01(id, q, 6)), Hash(id, q, 7));
    }
}

// A climbing garland along `path`: white flowers and leaves.
inline void Garland(Builder& b, const std::vector<V3>& path, float spread, int count, uint32_t id)
{
    b.mat = Bark; b.NewPiece(); b.Tube(path, false, 0.009f, 5);
    for (int k = 0; k < count; k++)
    {
        const float q = Hash01(id, k, 1) * (float)(path.size() - 1.001f);
        const size_t i = (size_t)q;
        const V3 off = Norm(V3(Hash01(id, k, 2) - 0.5f, Hash01(id, k, 3) - 0.5f, Hash01(id, k, 4) - 0.5f)), c = Mix(path[i], path[i + 1], q - (float)i) + off * (spread * std::sqrt(Hash01(id, k, 5)));
        if ((k & 7) == 0) b.NewPiece();
        if (k % 5 == 0) { b.mat = Blossom; Flower(b, c + off * 0.02f, off, 0.030f + 0.020f * Hash01(id, k, 6), 6.28f * Hash01(id, k, 7)); }
        else { b.mat = Leaf; OneLeaf(b, c, Norm(off + V3(0, -0.5f, 0)), Norm(off * 0.5f + V3(0, 1, 0)), 0.050f + 0.030f * Hash01(id, k, 8)); }
    }
}

// ------------------------------------------------------------------- the layout
inline float RingLevel(const Hall& h)
{
    const V3 c = RingMiddle(h);
    float y = 1e9f;
    for (int k = 0; k < 48; k++) { const float a = 2 * kPi * (float)k / 48; y = Min(y, h.Ceiling(kEyeOut * std::cos(a), c.z + kEyeOut * std::sin(a))); }
    return y - 0.10f;
}
inline V3 WallLight(const Hall& h, int side, int k) { return V3((float)side * (h.hw - 0.47f), h.spring - 0.98f + 0.5f * Max(SillAt(h, h.zF + (float)k * h.bay) - SillAt(h, h.zF), 0.0f), h.zF + (float)k * h.bay); }
inline void HeavenLayout(Hall& h)
{
    h.lamps.clear(); h.coves.clear();
    const V3 c = RingMiddle(h);
    const float y = RingLevel(h);
    for (int k = 0; k < 6; k++) { const float a = 2 * kPi * ((float)k + 0.5f) / 6; h.lamps.push_back({ V3(1.98f * std::cos(a), y - 0.20f, c.z + 1.98f * std::sin(a)), 0.20f }); }
    for (int side = -1; side <= 1; side += 2) for (int k = 1; k < h.bays && h.lamps.size() < 15; k++) h.lamps.push_back({ WallLight(h, side, k), 0.10f });
}

// ------------------------------------------------------------------- the architecture
inline void BuildArcade(Builder& b, const Hall& h)
{
    const float r = h.arch, thick = 0.34f;
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side, x0 = sd * h.hw;
        auto top = [&](float z) { return h.Ceiling(x0 * 0.9999f, Min(Max(z, h.zF + 0.002f), h.zB - 0.002f)) + 0.02f; };
        auto inward = [&](const V3&) { return V3(-sd, 0, 0); };
        for (int k = 0; k < h.bays; k++)
        {
            const float za = h.zF + (float)k * h.bay, zb = za + h.bay, zc = 0.5f * (za + zb);
            b.mat = Marble; b.NewPiece();
            for (int e = 0; e < 2; e++)
            {
                const float p0 = e ? zc + r : za, p1 = e ? zb : zc - r;
                b.Surface(5, 34, [&](float u, float v) { const float z = Mix(p0, p1, u); return V3(x0, Mix(h.floor, top(z), v), z); }, [&](float u, float v) { const float z = Mix(p0, p1, u); return P2{ z, Mix(h.floor, top(z), v) }; }, inward);
            }
            // Over the arch.
            b.Surface(24, 5, [&](float u, float v) { const float a = kPi * (1 - u), z = zc + r * std::cos(a), y = h.spring + r * std::sin(a); return V3(x0, Mix(y, Max(top(z), y), v), z); },
                      [&](float u, float v) { const float a = kPi * (1 - u); return P2{ zc + r * std::cos(a), h.spring + r * std::sin(a) + v * 0.3f }; }, inward);
            // The jambs and the soffit.
            auto line = [&](float u) { const float s = h.spring - h.floor, all = 2 * s + kPi * r, q = u * all; if (q < s) return P2{ -r, h.floor + q }; if (q > all - s) return P2{ r, h.floor + all - q }; const float a = kPi - (q - s) / r; return P2{ r * std::cos(a), h.spring + r * std::sin(a) }; };
            b.NewPiece();
            b.Surface(72, 3, [&](float u, float v) { const P2 q = line(u); return V3(x0 + sd * thick * v, q.b, zc + q.a); }, [&](float u, float v) { return P2{ v * thick, u * 8 }; }, [&](const V3& p) { return V3(0, p.y > h.spring ? h.spring - p.y : 0.0f, zc - p.z); });
            // Round it: a marble roll between two gold beads.
            auto arc = [&](float rr, float out, uint8_t mat, float thickness) { std::vector<V3> p; for (int q = 0; q <= 30; q++) { const float a = kPi * (float)q / 30; p.push_back(V3(x0 - sd * out, h.spring + rr * std::sin(a), zc + rr * std::cos(a))); } b.mat = mat; b.NewPiece(); b.Tube(p, false, thickness, 8); };
            arc(r + 0.018f, 0.004f, Gilt, 0.017f); arc(r + 0.085f, -0.006f, Marble, 0.052f); arc(r + 0.150f, 0.002f, Gilt, 0.012f);
            // The keystone.
            b.mat = Gilt; b.NewPiece();
            b.Cushion(V3(0.045f, 0.105f, 0.060f), 0.020f, 0.01f, 3, [&](const V3& p) { return V3(x0 - sd * (0.03f + p.x), h.spring + r + 0.085f + p.y, zc + p.z * (1 + 1.8f * p.y)); });
            // The parapet: a marble dado to the sill, and gilt balusters over it.
            b.mat = Marble; b.NewPiece();
            const float in = 0.10f;
            b.Surface(16, 8, [&](float u, float v) { const float z = Mix(zc - r, zc + r, u); return V3(x0 + sd * in, Mix(h.floor, SillAt(h, z), v), z); }, [&](float u, float v) { const float z = Mix(zc - r, zc + r, u); return P2{ z, Mix(h.floor, SillAt(h, z), v) }; }, inward);
            b.Surface(16, 3, [&](float u, float v) { const float z = Mix(zc - r, zc + r, u); return V3(x0 + sd * Mix(in, thick, v), SillAt(h, z), z); }, [&](float u, float v) { return P2{ v * 0.3f, u * 2 }; }, [&](const V3&) { return V3(0, 1, 0); });
            std::vector<V3> rail, foot;
            for (int q = 0; q <= 14; q++) { const float z = Mix(zc - r, zc + r, (float)q / 14); rail.push_back(V3(x0 + sd * 0.20f, SillAt(h, z) + 0.34f, z)); foot.push_back(V3(x0 + sd * 0.20f, SillAt(h, z) + 0.03f, z)); }
            b.mat = Gilt; b.NewPiece(); b.Tube(rail, false, 0.022f, 8); b.Tube(foot, false, 0.012f, 6);
            const int posts = 9;
            for (int q = 0; q < posts; q++)
            {
                const float z = Mix(zc - r, zc + r, ((float)q + 0.5f) / posts);
                b.Lathe(V3(x0 + sd * 0.20f, SillAt(h, z) + 0.03f, z), { { 0.010f, 0.31f }, { 0.011f, 0.21f }, { 0.023f, 0.13f }, { 0.024f, 0.09f }, { 0.011f, 0.045f }, { 0.017f, 0.02f }, { 0.017f, 0.0f } }, 9);
            }
        }
        // Paired columns at every pier, their entablature, and a lantern between them.
        for (int k = 0; k <= h.bays; k++)
        {
            const float z = h.zF + (float)k * h.bay, x = sd * (h.hw - 0.20f);
            const float one[1] = { k == 0 ? 0.17f : -0.17f }, two[2] = { -0.17f, 0.17f };
            const bool end = k == 0 || k == h.bays;
            for (int q = 0; q < (end ? 1 : 2); q++)
            {
                const float zz = z + (end ? one[0] : two[q]);
                Column(b, V3(x, h.FloorAt(x, zz), zz), 0.108f, h.spring);
            }
            const float zm = end ? z + one[0] : z;
            b.mat = Marble; b.NewPiece(); Block(b, V3(sd * (h.hw - 0.17f), h.spring + 0.055f, zm), V3(0.23f, 0.055f, end ? 0.19f : 0.36f), 0.012f, 3);
            b.mat = Gilt; b.NewPiece(); Block(b, V3(sd * (h.hw - 0.17f), h.spring + 0.122f, zm), V3(0.25f, 0.014f, end ? 0.21f : 0.38f), 0.008f, 2);
            if (end) continue;
            const V3 at = WallLight(h, side, k);
            b.mat = Gilt; b.NewPiece();
            b.Lathe(at, { { 0.002f, 0.215f }, { 0.012f, 0.185f }, { 0.030f, 0.165f }, { 0.072f, 0.125f }, { 0.080f, 0.110f }, { 0.066f, 0.104f } }, 6);
            b.Lathe(at, { { 0.060f, -0.100f }, { 0.070f, -0.108f }, { 0.050f, -0.135f }, { 0.016f, -0.160f }, { 0.002f, -0.200f } }, 6);
            for (int q = 0; q < 6; q++) { const float a = kPi * (float)q / 3; Spike(b, at + V3(0.060f * std::cos(a), -0.105f, 0.060f * std::sin(a)), at + V3(0.070f * std::cos(a), 0.108f, 0.070f * std::sin(a)), 0.0055f, 0.0055f, 5); }
            std::vector<V3> arm;
            for (int q = 0; q <= 10; q++) { const float t = kPi * (float)q / 10; arm.push_back(V3(at.x + sd * 0.17f * (1 - std::cos(t)) * 0.5f, at.y - 0.18f - 0.075f * std::sin(t), at.z)); }
            b.Tube(arm, false, 0.010f, 6);
            b.mat = Shade; b.NewPiece(); b.Lathe(at, { { 0.058f, 0.105f }, { 0.050f, -0.100f } }, 6);
        }
    }
}

inline void BuildHeavenVault(Builder& b, const Hall& h)
{
    const V3 c = RingMiddle(h);
    const float ring = RingLevel(h);
    // The vault, less its eye.
    b.mat = Marble; b.NewPiece();
    const int nx = 96, nz = std::max(40, (int)((h.zB - h.zF) / 0.085f));
    const uint32_t base = (uint32_t)b.mesh.v.size();
    auto y = [&](float x, float z) { return h.Ceiling(Min(Max(x, -h.hw * 0.9999f), h.hw * 0.9999f), Min(Max(z, h.zF + 0.001f), h.zB - 0.001f)); };
    auto across = [&](int i) { const float s = 2.0f * (float)i / nx - 1; return h.hw * std::sin(0.5f * kPi * s) * 0.35f + h.hw * s * 0.65f; };
    for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++)
    {
        const float x = across(i), z = Mix(h.zF, h.zB, (float)j / nz), e = 0.004f;
        const V3 n = Norm(V3(y(x + e, z) - y(x - e, z), -2 * e, y(x, z + e) - y(x, z - e)));
        b.Add(V3(x, y(x, z), z), n, x, z);
    }
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++)
    {
        const V3 m = (b.mesh.v[base + j * (nx + 1) + i].p + b.mesh.v[base + (j + 1) * (nx + 1) + i + 1].p) * 0.5f;
        if ((m.x - c.x) * (m.x - c.x) + (m.z - c.z) * (m.z - c.z) < (kEyeOut - 0.16f) * (kEyeOut - 0.16f)) continue;
        const uint32_t k = base + (uint32_t)(j * (nx + 1) + i);
        b.Quad(k, k + 1, k + nx + 2, k + nx + 1);
    }
    // Gold on its groins and its transverse ribs, light behind the ribs.
    auto clear = [&](const V3& p) { return (p.x - c.x) * (p.x - c.x) + (p.z - c.z) * (p.z - c.z) > (kEyeOut + 0.02f) * (kEyeOut + 0.02f); };
    auto rib = [&](const std::vector<V3>& line, float r, uint8_t mat)
    {
        std::vector<V3> run;
        for (size_t k = 0; k <= line.size(); k++)
        {
            if (k < line.size() && clear(line[k])) { run.push_back(line[k]); continue; }
            if (run.size() > 2) { b.mat = mat; b.NewPiece(); b.Tube(run, false, r, 7); }
            run.clear();
        }
    };
    for (int k = 0; k <= h.bays; k++) for (int q = -1; q <= 1; q++)
    {
        const float z = Min(Max(h.zF + (float)k * h.bay + 0.062f * (float)q, h.zF + 0.03f), h.zB - 0.03f);
        std::vector<V3> line;
        for (int i = 0; i <= 90; i++) { const float x = Mix(-h.hw + 0.03f, h.hw - 0.03f, (float)i / 90); line.push_back(V3(x, y(x, z) - (q == 0 ? 0.012f : 0.002f), z)); }
        rib(line, q == 0 ? 0.024f : 0.010f, q == 0 ? Warmth : Gilt);
    }
    for (int k = 0; k < h.bays; k++) for (int side = -1; side <= 1; side += 2) for (int e = -1; e <= 1; e += 2)
    {
        const float zc = h.zF + ((float)k + 0.5f) * h.bay;
        std::vector<V3> line;
        for (int i = 0; i <= 40; i++)
        {
            const float a = Mix(0.999f, 0.02f, (float)i / 40), barrel = h.cornice + (h.apex - h.cornice) * std::pow(Max(1 - std::pow(a, 2.3f), 0.0f), 0.62f), up = barrel - 0.10f * (1 - a) - h.spring;
            if (up >= h.vaultR) break;
            const float z = zc + (float)e * std::sqrt(Max(h.vaultR * h.vaultR - up * up, 0.0f)), x = (float)side * a * h.hw;
            line.push_back(V3(x, y(x, z) - 0.022f, z));
        }
        rib(line, 0.024f, Gilt);
    }
    // On the webs between the ribs: a panel in two gilt mouldings, a palmette at its middle.
    for (int k = 0; k < h.bays; k++) for (int side = -1; side <= 1; side += 2)
    {
        const float zc = h.zF + ((float)k + 0.5f) * h.bay, xc = 0.575f * h.hw;
        auto on = [&](float s, float t, float out) { const float x = (float)side * (xc + s); return V3(x, y(x, zc + t) - out, zc + t); };
        for (int two = 0; two < 2; two++)
        {
            const float S = two ? 0.34f : 0.42f, T = 0.36f * h.bay - (two ? 0.08f : 0.0f), r = two ? 0.07f : 0.13f;
            std::vector<V3> line;
            const P2 c[4] = { { S - r, T - r }, { -S + r, T - r }, { -S + r, -T + r }, { S - r, -T + r } };
            for (int q = 0; q <= 4; q++)
            {
                const P2 o = c[q & 3], p = c[(q + 1) & 3];
                for (int e = 0; e <= 6 && q < 4; e++) { const float a = 0.5f * kPi * ((float)q + (float)e / 6); line.push_back(on(o.a + r * std::cos(a), o.b + r * std::sin(a), 0.012f)); }
                const float a = 0.5f * kPi * (float)(q + 1);
                for (int e = 1; e < 8 && q < 4; e++) line.push_back(on(Mix(o.a, p.a, (float)e / 8) + r * std::cos(a), Mix(o.b, p.b, (float)e / 8) + r * std::sin(a), 0.012f));
            }
            line.push_back(line[0]);
            rib(line, two ? 0.007f : 0.017f, Gilt);
        }
        if (!clear(on(-0.30f, 0, 0))) continue;
        for (int q = -3; q <= 3; q++)
        {
            const float a = 0.36f * (float)q, l = 0.17f * std::cos(0.8f * a);
            b.mat = Gilt; if (q == -3) b.NewPiece();
            b.Surface(3, 6, [&](float u, float v) { const float f = 2 * u - 1, w = 0.024f * std::sin(kPi * std::pow(Min(v, 0.999f), 0.75f)) * f, d = 0.02f + l * v; return on(-0.02f - d * std::cos(a) + w * std::sin(a), d * std::sin(a) + w * std::cos(a), 0.010f + 0.016f * (1 - f * f)); }, [&](float u, float v) { return P2{ u * 0.05f, v * l }; }, [&](const V3&) { return V3(0, -1, 0); });
        }
    }
    // The ring round the eye: mouldings, two lines of light, a frieze.
    auto part = [&](uint8_t mat, const std::vector<P2>& p, int sides = 96) { b.mat = mat; b.NewPiece(); b.Lathe(V3(c.x, ring, c.z), p, sides); };
    const float up = h.apex - ring + 0.12f;
    part(Marble, { { kEyeOut, up }, { kEyeOut, 0.06f }, { kEyeOut - 0.02f, 0.02f } });
    part(Gilt, { { kEyeOut - 0.02f, 0.02f }, { kEyeOut - 0.04f, -0.02f }, { kEyeOut - 0.09f, -0.03f }, { kEyeOut - 0.11f, 0.0f } });
    part(Warmth, { { kEyeOut - 0.11f, 0.0f }, { kEyeOut - 0.16f, 0.004f } });
    part(Marble, { { kEyeOut - 0.16f, 0.0f }, { kEyeOut - 0.18f, -0.045f }, { kEyeOut - 0.26f, -0.085f }, { kEyeOut - 0.40f, -0.095f }, { kEyeOut - 0.50f, -0.070f }, { kEyeOut - 0.53f, -0.03f } });
    part(Gilt, { { kEyeOut - 0.53f, -0.03f }, { kEyeOut - 0.555f, -0.05f }, { kEyeOut - 0.59f, -0.045f }, { kEyeOut - 0.605f, -0.015f } });
    part(Warmth, { { kEyeOut - 0.605f, -0.015f }, { kEyeOut - 0.65f, -0.012f } });
    part(Gilt, { { kEyeOut - 0.65f, -0.015f }, { kEyeOut - 0.665f, -0.055f }, { kEyeOut - 0.71f, -0.060f }, { kEyeOut - 0.74f, -0.03f } });
    part(Marble, { { kEyeOut - 0.74f, -0.03f }, { kEyeIn, 0.0f }, { kEyeIn, 0.34f }, { kEyeIn - 0.03f, 0.37f }, { kEyeIn - 0.03f, up + 0.05f }, { kEyeIn + 0.06f, up + 0.08f } });
    part(Gilt, { { kEyeIn + 0.002f, 0.10f }, { kEyeIn - 0.018f, 0.085f }, { kEyeIn - 0.018f, 0.055f }, { kEyeIn + 0.002f, 0.04f } });
    // Dentils inside the frieze.
    b.mat = Gilt;
    for (int k = 0; k < 72; k++)
    {
        const float a = 2 * kPi * (float)k / 72; const V3 out(std::cos(a), 0, std::sin(a)), s(-out.z, 0, out.x);
        if (k % 8 == 0) b.NewPiece();
        b.Cushion(V3(0.016f, 0.020f, 0.038f), 0.007f, 0, 1, [&](const V3& p) { return V3(c.x, ring - 0.100f, c.z) + out * (kEyeOut - 0.33f + p.z) + s * p.x + V3(0, p.y, 0); });
    }
    // The dome of gilt bars over the opening.
    const float foot = ring + up + 0.06f, rise = 0.62f, R = (kEyeIn * kEyeIn + rise * rise) / (2 * rise);
    auto dome = [&](float r, float a) { return V3(c.x + r * std::cos(a), foot + std::sqrt(Max(R * R - r * r, 0.0f)) - (R - rise), c.z + r * std::sin(a)); };
    b.mat = Gilt;
    for (int k = 0; k < 12; k++) { std::vector<V3> p; for (int q = 0; q <= 14; q++) p.push_back(dome(Mix(0.16f, kEyeIn, (float)q / 14), 2 * kPi * (float)k / 12)); b.NewPiece(); b.Tube(p, false, 0.017f, 6); }
    for (float r : { 0.16f, 0.72f, 1.22f }) { std::vector<V3> p; for (int q = 0; q < 60; q++) p.push_back(dome(r, 2 * kPi * (float)q / 60)); b.NewPiece(); b.Tube(p, true, 0.013f, 6); }
}

inline void BuildHeavenEnds(Builder& b, const Hall& h)
{
    // The screen's surround: nested mouldings of gold and marble.
    Bezel z(h, 0.46f);
    const float ox = z.hx + z.mx, ot = z.top + z.mt, ob = z.bottom - z.mb;
    auto ring = [&](uint8_t mat, const std::vector<P2>& pr, int cuts, bool inward = false) { FrameRing(b, h, z, mat, pr, cuts, inward, 0.03f, 0.05f); };
    b.mat = Black; b.NewPiece();
    b.Panel(Frame{ V3(0, 0, -0.07f), V3(1, 0, 0), V3(0, 0, 1) }, -z.hx - 0.3f, z.hx + 0.3f, z.bottom - 0.25f, z.top + 0.3f, 0, false, 0.35f);
    ScreenSurface(b, h);
    ring(Black, { { 0.0f, -h.zF - 0.09f }, { 0.0f, 0.03f }, { 0.16f, 0.06f } }, 3, true);
    ring(Gilt, { { 0.16f, 0.06f }, { 0.17f, 0.10f }, { 0.22f, 0.115f }, { 0.27f, 0.10f }, { 0.29f, 0.07f } }, 1);
    ring(Warmth, { { 0.29f, 0.070f }, { 0.325f, 0.070f } }, 1);
    ring(Marble, { { 0.325f, 0.07f }, { 0.36f, 0.09f }, { 0.52f, 0.13f }, { 0.66f, 0.13f } }, 2);
    ring(Gilt, { { 0.66f, 0.13f }, { 0.68f, 0.165f }, { 0.76f, 0.180f }, { 0.84f, 0.160f }, { 0.87f, 0.12f }, { 0.93f, 0.105f }, { 1.0f, 0.0f } }, 1);
    // Beads along the gold.
    b.mat = Gilt;
    const int beads = (int)(z.Length() / 0.075f);
    for (int k = 0; k < beads; k++) { const P2 at = z.At((float)k / beads, 0.76f, 0.04f); if (k % 10 == 0) b.NewPiece(); Stud(b, V3(at.a, at.b, h.zF + 0.178f), V3(0, 0, 1), 0.017f); }
    // The walls.
    auto wall = [&](float xa, float xb, bool back, const std::function<float(float)>& lo, const std::function<float(float)>& hi)
    {
        const float zz = back ? h.zB : h.zF, dir = back ? -1.0f : 1.0f;
        b.mat = Marble; b.NewPiece();
        b.Surface(std::max(2, (int)((xb - xa) / 0.09f)), 34, [&](float u, float v) { const float x = Mix(xa, xb, u); return V3(x, Mix(lo(x), Max(hi(x), lo(x)), v), zz); }, [&](float u, float v) { const float x = Mix(xa, xb, u); return P2{ x, Mix(lo(x), hi(x), v) }; }, [&](const V3&) { return V3(0, 0, dir); });
    };
    auto ground = [&](float) { return h.floor - 0.02f; };
    auto roof = [&](float x) { return h.Ceiling(x * 0.9999f, h.zF + 0.002f) + 0.02f; };
    wall(-h.hw, -ox + 0.01f, false, ground, roof); wall(ox - 0.01f, h.hw, false, ground, roof);
    wall(-ox, ox, false, [&](float) { return ot - 0.01f; }, roof);
    if (ob > h.floor + 0.005f) wall(-ox, ox, false, ground, [&](float) { return ob + 0.01f; });
    wall(-h.hw, h.hw, true, ground, [&](float x) { return h.Ceiling(x * 0.9999f, h.zB - 0.002f) + 0.02f; });

    // Over the screen: a tympanum with a cross in glory, and a pair of wings.
    const float y0 = ot + 0.10f, room = h.apex - 0.16f - y0, half = Min(1.35f, 0.72f * h.hw), z0 = h.zF;
    auto ell = [&](float k, float out) { std::vector<V3> p; for (int q = 0; q <= 44; q++) { const float a = kPi * (float)q / 44; p.push_back(V3(k * half * std::cos(a), y0 + k * room * std::sin(a), z0 + out)); } return p; };
    b.mat = Gilt; b.NewPiece(); b.Tube(ell(1.0f, 0.020f), false, 0.030f, 8); b.Tube(ell(0.93f, 0.012f), false, 0.011f, 6);
    b.Tube({ V3(-half, y0, z0 + 0.02f), V3(0, y0, z0 + 0.02f), V3(half, y0, z0 + 0.02f) }, false, 0.026f, 8);
    const V3 heart(0, y0 + 0.48f * room, z0);
    const float R = 0.36f * room;
    b.mat = Gilt; b.NewPiece();
    LatheOn(b, heart + V3(0, 0, 0.02f), V3(0, 0, 1), { { 0.002f, 0.012f }, { 0.12f * R, 0.012f }, { 0.35f * R, 0.011f }, { 0.60f * R, 0.009f }, { 0.85f * R, 0.006f }, { R, 0.004f } }, 48);
    for (int k = 0; k < 48; k++)
    {
        const float a = 2 * kPi * (float)k / 48, l = R * (k % 2 ? 0.96f : 0.72f); const V3 d(std::cos(a), std::sin(a), 0);
        b.mat = Gilt; if (k % 8 == 0) b.NewPiece();
        Spike(b, heart + d * (0.24f * R) + V3(0, 0, 0.028f), heart + d * l + V3(0, 0, 0.026f), 0.007f, 0.001f, 4);
    }
    std::vector<V3> halo;
    for (int k = 0; k < 48; k++) { const float a = 2 * kPi * (float)k / 48; halo.push_back(heart + V3(R * std::cos(a), R * std::sin(a), 0.030f)); }
    b.mat = Gilt; b.NewPiece(); b.Tube(halo, true, 0.017f, 7);
    b.mat = Warmth; b.NewPiece();
    Block(b, heart + V3(0, 0.0f, 0.055f), V3(0.020f, 0.86f * R, 0.018f), 0.008f, 3); Block(b, heart + V3(0, 0.24f * R, 0.055f), V3(0.50f * R, 0.020f, 0.017f), 0.008f, 3);
    const float ws = Min(0.80f * half, 1.15f * room);
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side;
        Wing(b, [&](float x, float y, float d) { return V3(sd * (1.02f * R + 0.62f * ws * x * 1.35f), y0 + 0.40f * room + 0.62f * ws * (y * 0.62f - 0.22f * x), z0 + 0.018f + 0.62f * ws * d); }, Gilt, 1);
        // And larger ones on the wall beside it.
        const float space = h.hw - ox, s = Min(1.05f * space + 0.42f, 1.35f);
        Wing(b, [&](float x, float y, float d) { return V3(sd * (h.hw - 0.40f - s * 0.95f + s * x * 0.95f), ot + 0.20f + s * (y * 0.72f), z0 + 0.022f + 1.5f * s * d); }, Relief, 1);
        // Slender columns frame the screen.
        if (space > 0.62f) Column(b, V3(sd * (ox + 0.17f), h.floor, z0 + 0.15f), 0.085f, h.spring);
    }
    // The back wall: a great blind arch with a gold rim, and two niches of light.
    const float by = h.t0 + 2 * h.riser;
    for (int k = -1; k <= 1; k++)
    {
        const float rr = k ? 0.50f : 0.78f, x = (float)k * 2.35f, sp = k ? h.spring - 0.10f : h.spring + 0.18f;
        std::vector<V3> p{ V3(x - rr, by + 0.10f, h.zB - 0.015f) };
        for (int q = 0; q <= 26; q++) { const float a = kPi * (1 - (float)q / 26); p.push_back(V3(x + rr * std::cos(a), sp + rr * std::sin(a), h.zB - 0.015f)); }
        p.push_back(V3(x + rr, by + 0.10f, h.zB - 0.015f));
        b.mat = Gilt; b.NewPiece(); b.Tube(p, false, 0.024f, 7);
        std::vector<V3> in; for (V3 q : p) { q.x = x + (q.x - x) * (1 - 0.07f / rr); if (q.y > sp) q.y = sp + (q.y - sp) * (1 - 0.07f / rr); in.push_back(q); }
        b.mat = Warmth; b.NewPiece(); b.Tube(in, false, 0.009f, 5);
        if (k) continue;
        for (int side = -1; side <= 1; side += 2) Wing(b, [&](float u, float y, float d) { return V3((float)side * (0.10f + 0.62f * u), sp - 0.32f + 0.62f * y, h.zB - 0.018f - 0.62f * d); }, Gilt, 1);
    }
}

// ------------------------------------------------------------------- what stands in it
inline void BuildPedestal(Builder& b, const Blob& bust, const V3& foot, const V3& face, float scale)
{
    const float r = 0.200f, tall = 0.86f;
    b.mat = Gilt; b.NewPiece(); b.Lathe(foot, { { r * 1.30f, 0.050f }, { r * 1.42f, 0.040f }, { r * 1.42f, 0.0f } }, 40);
    b.mat = Marble; b.NewPiece(); b.Lathe(foot, { { r * 1.02f, 0.145f }, { r * 1.12f, 0.130f }, { r * 1.16f, 0.105f }, { r * 1.10f, 0.085f }, { r * 1.28f, 0.070f }, { r * 1.30f, 0.050f } }, 40);
    FlutedShaft(b, foot + V3(0, 0.14f, 0), r, tall - 0.22f, 20);
    b.mat = Gilt; b.NewPiece(); b.Lathe(foot, { { r * 0.90f, tall - 0.045f }, { r * 1.02f, tall - 0.055f }, { r * 1.02f, tall - 0.075f }, { r * 0.88f, tall - 0.085f } }, 40);
    b.mat = Marble; b.NewPiece(); Block(b, foot + V3(0, tall - 0.02f, 0), V3(r * 1.22f, 0.028f, r * 1.22f), 0.010f, 3);
    b.mat = Gilt; b.NewPiece(); b.Lathe(foot + V3(0, tall + 0.008f, 0), { { 0.100f * scale, 0.055f }, { 0.118f * scale, 0.045f }, { 0.112f * scale, 0.030f }, { 0.135f * scale, 0.018f }, { 0.135f * scale, 0.0f } }, 32);
    const Placed at = Facing(foot + V3(0, tall + 0.055f, 0), face, scale);
    b.mat = Statue; b.NewPiece(); Stamp(b, bust, at);
    Laurel(b, at);
    // Its wings, folded back from the shoulders.
    for (int side = -1; side <= 1; side += 2)
        Wing(b, [&](float x, float y, float d) { const float s = 0.70f; return at.P(V3((float)side * (0.085f + 0.24f * s * x + 0.10f * y * s - 0.62f * d * s), 0.225f + s * (y * 0.92f - 0.10f * x), -0.085f - s * x * 0.62f - 0.45f * s * d)); }, Statue, 1);
}

// The gilding of a recliner: a band down the back's flank, wings on the arms at a row's end.
inline void BuildHeavenSeat(Builder& b, int col, const std::function<V3(const V3&)>& place, const std::function<V3(const V3&)>& back)
{
    const float w = 0.5f * (kSeatPitch - 0.23f);
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side;
        std::vector<V3> band;
        for (int k = 0; k <= 12; k++) band.push_back(back(V3(sd * (w + 0.030f), Mix(0.06f, 0.655f, (float)k / 12), 0.062f)));
        b.mat = Gilt; b.NewPiece(); b.Tube(band, false, 0.0115f, 6);
        if ((side < 0 && col != 0) || (side > 0 && col != kSeatsPerRow - 1)) continue;
        const float ax = sd * (0.5f * kSeatPitch + 0.112f);
        Wing(b, [&](float x, float y, float d) { return place(V3(ax + sd * (0.40f * d), 0.235f + 0.40f * (y * 0.86f + 0.10f * x), 0.20f - 0.50f * x)); }, Gilt, 1);
        std::vector<V3> edge;
        const float z0 = -0.405f, z1 = 0.335f, y0 = 0.095f, y1 = 0.505f, r = 0.07f;
        const P2 c[4] = { { z0 + r, y0 + r }, { z1 - r, y0 + r }, { z1 - r, y1 - r }, { z0 + r, y1 - r } };
        for (int k = 0; k < 4; k++) for (int s = 0; s <= 5; s++) { const float a = kPi + 0.5f * kPi * ((float)k + (float)s / 5); edge.push_back(place(V3(ax - sd * 0.002f, c[k].b + r * std::sin(a), c[k].a + r * std::cos(a)))); }
        b.mat = Gilt; b.NewPiece(); b.Tube(edge, true, 0.0065f, 5);
    }
}

inline void BuildHeavenFloor(Builder& b, const Hall& h)
{
    BuildFloor(b, h);
    // Gold let into the marble: along every tread, and two arcs with an eagle before the screen.
    auto strip = [&](const std::function<V3(float)>& at, const V3& half, int cuts) { b.mat = Gilt; b.NewPiece(); b.Surface(cuts, 1, [&](float u, float v) { return at(u) + half * (2 * v - 1); }, [&](float u, float v) { return P2{ u, v * 0.02f }; }, [&](const V3&) { return V3(0, 1, 0); }); };
    for (int k = 0; k < kRows; k++) for (float in : { 0.075f, 0.115f })
        strip([&](float u) { const float x = Mix(-h.hw, h.hw, u); return V3(x, h.t0 + (float)k * h.riser + 0.002f, h.Edge(k, x) + in); }, V3(0, 0, in < 0.1f ? 0.010f : 0.004f), 84);
    const V3 c(0, h.floor + 0.002f, Mix(h.zF, h.Edge(0, 0), 0.47f));
    const float depth = 0.5f * (h.Edge(0, 0) - h.zF);
    for (float k : { 0.90f, 0.80f, 0.77f })
        b.mat = Gilt, b.NewPiece(), b.Surface(110, 1, [&](float u, float v) { const float a = 2 * kPi * u, r = 1 + (k > 0.85f ? 0.020f : 0.007f) * (2 * v - 1); return c + V3(2.55f * k * r * std::cos(a), 0, depth * k * r * std::sin(a)); }, [&](float u, float v) { return P2{ u * 9, v * 0.05f }; }, [&](const V3&) { return V3(0, 1, 0); });
    for (int side = -1; side <= 1; side += 2) Wing(b, [&](float x, float y, float d) { return c + V3((float)side * (0.045f + 0.62f * x), 0.002f + 0.22f * d, -(0.62f * (y * 0.62f - 0.12f))); }, Gilt, 1);
    b.mat = Gilt; b.NewPiece();
    b.Cushion(V3(0.060f, 0.012f, 0.150f), 0.010f, 0, 5, [&](const V3& p) { const float t = p.z / 0.15f; return c + V3(p.x * (1 - 0.55f * t * t) * (t > 0.5f ? 1 + 1.6f * (t - 0.5f) : 1.0f), 0.012f + p.y, p.z + 0.03f); });
}

inline void BuildHeavenOutside(Builder& b)
{
    b.mat = Heaven; b.NewPiece();
    b.Surface(48, 24, [&](float u, float v) { const float a = 2 * kPi * u, e = kPi * (v - 0.5f); return V3(6000.0f * std::cos(e) * std::cos(a), 6000.0f * std::sin(e), 6000.0f * std::cos(e) * std::sin(a)); }, [&](float u, float v) { return P2{ u, v }; }, [&](const V3& p) { return p * -1.0f; });
    struct Place { float az, d, y, R, depth, tall; int towers; };
    const Place all[] = { { 0.93f, 620, -46, 135, 80, 205, 46 }, { 1.42f, 900, -30, 150, 90, 215, 44 }, { 0.70f, 1700, -20, 170, 100, 250, 36 }, { 1.95f, 760, -40, 120, 80, 165, 34 }, { 1.17f, 2300, 40, 200, 130, 260, 30 }, { 2.45f, 1500, -10, 170, 110, 220, 30 },
                          { -0.98f, 700, -44, 140, 80, 210, 46 }, { -1.50f, 1050, -30, 160, 90, 220, 40 }, { -0.74f, 1900, 0, 160, 100, 240, 30 }, { -2.00f, 860, -36, 130, 80, 180, 34 }, { -1.22f, 2600, 40, 190, 120, 250, 26 } };
    uint32_t id = 61;
    for (const Place& p : all)
    {
        const V3 c = Afar(p.az, p.d, p.y);
        Island(b, c, p.R, p.depth, p.tall, p.towers, false, id, true);
        const V3 to = Norm(V3(-c.x, 0, -c.z)), across(to.z, 0, -to.x);
        b.mat = Falls;
        for (int k = 0; k < (p.d < 1200 ? 4 : 2); k++)
        {
            const float mid = p.R * (-0.42f + 0.27f * (float)k + 0.08f * Hash01(id, k, 9)), w = p.R * (0.035f + 0.05f * Hash01(id, k, 8)), edge = std::sqrt(Max(p.R * p.R * 0.86f - mid * mid, 1.0f));
            b.NewPiece();
            b.Surface(8, 14, [&](float u, float v) { const float s = (2 * u - 1) * w * (1 + 0.3f * v); return c + to * (edge + 0.10f * p.R * std::sqrt(v)) + across * (mid + s) + V3(0, 2.0f - (p.depth + 70.0f) * (0.25f * v + 0.75f * v * v), 0); }, [&](float u, float v) { return P2{ (2 * u - 1) * w, v * 160.0f }; }, [&](const V3&) { return to; });
        }
        id += 7;
    }
}

inline void BuildHeaven(Builder& b, const Hall& h)
{
    BuildArcade(b, h);
    BuildHeavenVault(b, h);
    BuildHeavenEnds(b, h);
    BuildHeavenFloor(b, h);
    static const Blob bust = AngelBust(0.0075f);
    const float zs = h.zF + 1.02f, xs = h.hw - 0.78f;
    for (int side = -1; side <= 1; side += 2)
    {
        const float sd = (float)side;
        BuildPedestal(b, bust, V3(sd * xs, h.floor, zs), V3(-sd, 0, 0.55f), 1.22f);
        const float xb = sd * (h.hw - 0.80f), zb = h.zB - 0.62f;
        BuildPedestal(b, bust, V3(xb, h.t0 + 2 * h.riser, zb), V3(-sd * 0.62f, 0, -1), 1.22f);
        LilyUrn(b, V3(sd * (h.hw - 0.66f), h.floor, h.zF + 1.95f), 1.05f, 500 + side, 9);
        LilyUrn(b, V3(sd * (h.open + 0.62f), h.floor, h.zF + 0.42f), 0.90f, 510 + side, 8);
        const float xu = sd * (h.hw - 0.62f), zu = h.z0 + 1.0f * h.pitch - 0.10f;
        LilyUrn(b, V3(xu, h.FloorAt(xu, zu), zu), 1.05f, 520 + side, 9);
        // Garlands on the first arch and the third.
        for (int k = 0; k < h.bays; k += 2)
        {
            const float zc = h.zF + ((float)k + 0.5f) * h.bay, r = h.arch + 0.06f, x = sd * (h.hw - 0.10f);
            std::vector<V3> p;
            for (int q = 0; q <= 12; q++) p.push_back(V3(x + 0.03f * std::sin(q * 1.3f), Mix(SillAt(h, zc) + 0.1f, h.spring, (float)q / 12), zc + r + 0.02f + 0.03f * std::cos(q * 1.7f)));
            for (int q = 1; q <= 14; q++) { const float a = 2.0f * (float)q / 14; p.push_back(V3(x, h.spring + r * std::sin(a), zc + r * std::cos(a))); }
            Garland(b, p, 0.105f, 620, 540 + k * 3 + side);
        }
    }
    BuildHeavenOutside(b);
}

inline std::vector<Glow> HeavenGlows(const Hall& h)
{
    std::vector<Glow> g;
    const V3 c = RingMiddle(h), warm(1.0f, 0.74f, 0.42f);
    const float ring = RingLevel(h);
    for (int k = 0; k < 20; k++)
    {
        const float a = 2 * kPi * (float)k / 20;
        g.push_back({ V3((kEyeOut - 0.135f) * std::cos(a), ring - 0.06f, c.z + (kEyeOut - 0.135f) * std::sin(a)), V3(0, -1, 0), 0.030f, 0, warm * 0.55f });
        g.push_back({ V3((kEyeOut - 0.63f) * std::cos(a), ring - 0.08f, c.z + (kEyeOut - 0.63f) * std::sin(a)), V3(0, -1, 0), 0.022f, 0, warm * 0.55f });
    }
    for (int k = 1; k < h.bays; k++) for (int side = -1; side <= 1; side += 2) for (float x : { 0.68f, 0.82f, 0.94f })
    {
        const float z = h.zF + (float)k * h.bay;
        g.push_back({ V3((float)side * x * h.hw, h.Ceiling(x * h.hw, z) - 0.06f, z), V3(0, 0, 0), 0.016f, 0, warm * 0.45f });
    }
    const Bezel z(h, 0.46f);
    for (int k = 0; k < 24; k++) { const P2 p = z.At(((float)k + 0.5f) / 24, 0.31f, 0.04f); g.push_back({ V3(p.a, p.b, h.zF + 0.12f), V3(0, 0, 1), 0.016f, 0, warm * 0.45f }); }
    g.push_back({ V3(0, h.top + 0.46f + 0.10f + 0.48f * (h.apex - h.top - 0.72f), h.zF + 0.20f), V3(0, 0, 0), 0.03f, 0, warm * 0.14f });
    return g;
}

// ------------------------------------------------------------------- its textures
inline float Vein(float u, float v, int n, uint32_t seed, float thin)
{
    const float w = TileFbm(u, v, n, n, 6, seed) + 0.35f * TileFbm(u, v, n * 3, n * 3, 4, seed + 40);
    return std::pow(1 - Sat(std::fabs(w - 0.675f) * thin), 3.0f);
}
inline Texel MarbleTexel(float u, float v)
{
    const float cloud = TileFbm(u, v, 3, 3, 6, 951), v1 = Vein(u, v, 2, 953, 17.0f), v2 = Vein(u, v, 5, 957, 21.0f), gold = Vein(u, v, 3, 961, 34.0f) * Smooth(0.45f, 0.65f, cloud);
    V3 c = Mix(V3(0.790f, 0.755f, 0.715f), V3(0.870f, 0.845f, 0.815f), Smooth(0.25f, 0.75f, cloud));
    c = Mix(c, V3(0.470f, 0.420f, 0.390f), 0.30f * v1 + 0.15f * v2);
    c = Mix(c, V3(0.62f, 0.41f, 0.17f), 0.50f * gold);
    return { c, 0.72f - 0.12f * v1, 0.5f };
}
inline Texel PavingTexel(float u, float v)
{
    // Polished slabs, two by two, each turned its own way.
    const int ix = (int)(u * 2) & 1, iy = (int)(v * 2) & 1;
    const float a = Frac(u * 2), b = Frac(v * 2), edge = Min(Min(a, 1 - a), Min(b, 1 - b)) * 0.5f, joint = 1 - Smooth(0.0010f, 0.0024f, edge);
    const uint32_t who = Hash(ix, iy, 971);
    Texel t = MarbleTexel(Frac(u + 0.37f * (float)(who & 3)), Frac((who & 4 ? v : u + v) + 0.21f * (float)((who >> 3) & 3)));
    t.colour = t.colour * (0.92f + 0.12f * (float)(who >> 8 & 255) / 255.0f);
    t.colour = Mix(t.colour, V3(0.50f, 0.36f, 0.18f), 0.7f * joint);
    t.gloss = 0.90f - 0.4f * joint; t.height = 0.5f - 0.2f * joint;
    return t;
}
inline Texel GiltTexel(float u, float v)
{
    const float leaf = TileFbm(u, v, 6, 6, 5, 981), fine = TileNoise(u * 160, v * 160, 160, 160, 983);
    return { V3(0.86f, 0.60f, 0.245f) * (0.80f + 0.32f * leaf), 0.70f + 0.16f * (leaf - 0.5f) + 0.05f * fine, 0.5f * leaf + 0.12f * fine };
}
} // namespace lux
