#pragma once

// What Heaven and the Future Room look out on (XHALLS.md): nothing but sky and a sea of cloud,
// marched once on the CPU through a volume of billows into a picture of the whole sphere
// (DrawVista). The shader's own sky and sun stand behind it, let through by its alpha, so the sun
// keeps its brightness. Included at the end of room_luxury.h, after the halls.

namespace lux
{
static const int kVistaW = 6144, kVistaH = 2048, kVistaMips = 12;
static const float kVistaRange = 1.6f;                      // the picture's 1 is this bright
inline bool HasVista(int theme) { return theme == ThemeNext || theme == ThemeHeaven || theme == ThemeNeon; }

// Round billows that repeat after 1: about -0.5 between them to 0.5 on their crowns.
struct Billows
{
    static const int N = 128;
    std::vector<float> v;
    Billows() : v((size_t)N * N * N)
    {
        ParallelFor(N, 1, [this](int k)
        {
            for (int j = 0; j < N; j++) for (int i = 0; i < N; i++)
            {
                float sum = 0, w = 0.62f;
                for (int f = 4; f <= 16; f *= 2, w *= 0.45f)
                {
                    const float x = ((float)i + 0.5f) * f / N, y = ((float)j + 0.5f) * f / N, z = ((float)k + 0.5f) * f / N;
                    const int cx = (int)x, cy = (int)y, cz = (int)z;
                    float near2 = 9;
                    for (int c = -1; c <= 1; c++) for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++)
                    {
                        const uint32_t id = (uint32_t)(((cz + c + f) % f * f + (cy + b + f) % f) * f + (cx + a + f) % f);
                        const float dx = (float)(cx + a) + Hash01(id, f, 1) - x, dy = (float)(cy + b) + Hash01(id, f, 2) - y, dz = (float)(cz + c) + Hash01(id, f, 3) - z;
                        near2 = Min(near2, dx * dx + dy * dy + dz * dz);
                    }
                    sum += w * (0.52f - std::sqrt(near2));
                }
                v[((size_t)k * N + j) * N + i] = sum;
            }
        });
    }
    float At(float x, float y, float z) const
    {
        x *= N; y *= N; z *= N;
        const float fx = std::floor(x), fy = std::floor(y), fz = std::floor(z), a = x - fx, b = y - fy, c = z - fz;
        const int m = N - 1, i = (int)fx & m, j = (int)fy & m, k = (int)fz & m, i1 = (i + 1) & m, j1 = (j + 1) & m, k1 = (k + 1) & m;
        const float* p = v.data();
        const size_t r00 = ((size_t)k * N + j) * N, r10 = ((size_t)k * N + j1) * N, r01 = ((size_t)k1 * N + j) * N, r11 = ((size_t)k1 * N + j1) * N;
        const float q0 = Mix(Mix(p[r00 + i], p[r00 + i1], a), Mix(p[r10 + i], p[r10 + i1], a), b), q1 = Mix(Mix(p[r01 + i], p[r01 + i1], a), Mix(p[r11 + i], p[r11 + i1], a), b);
        return Mix(q0, q1, c);
    }
};

struct VistaLook
{
    V3 sun, high, low;      // the sun's light on a cloud; the sky's on its crown and in its folds
    float haze;             // metres until the air has taken most of it
    float deck, swell, heads;   // metres: the sea's top under the viewer's feet, its swell, its tallest heads
};
inline const VistaLook& VistaOf(int theme)
{
    static const VistaLook heaven{ V3(1.55f, 1.16f, 0.80f), V3(0.40f, 0.47f, 0.74f), V3(0.30f, 0.30f, 0.50f), 42000.0f, -430.0f, 260.0f, 2300.0f };
    static const VistaLook dusk{ V3(2.10f, 0.80f, 0.36f), V3(0.150f, 0.125f, 0.330f), V3(0.062f, 0.050f, 0.170f), 36000.0f, -470.0f, 280.0f, 1900.0f };
    static const VistaLook night{ V3(0.230f, 0.430f, 0.700f), V3(0.016f, 0.032f, 0.072f), V3(0.0030f, 0.0065f, 0.018f), 60000.0f, -430.0f, 300.0f, 3000.0f };
    return theme == ThemeHeaven ? heaven : theme == ThemeNeon ? night : dusk;
}

class CloudField
{
public:
    CloudField(int theme) : look_(VistaOf(theme)), air_(AirOf(theme)), map_((size_t)M * M)
    {
        ParallelFor(M, 8, [this](int j)
        {
            for (int i = 0; i < M; i++)
            {
                const float u = ((float)i + 0.5f) / M, v = ((float)j + 0.5f) / M;
                const float swell = TileFbm(u, v, 14, 14, 4, 1501) - 0.5f, head = TileFbm(u + 0.37f, v + 0.11f, 9, 9, 5, 1511);
                map_[(size_t)j * M + i] = { swell * 2, Smooth(0.50f, 0.76f, head) };
            }
        });
    }
    // The sea's top at x, z, before its billows.
    float Top(float x, float z) const
    {
        const float r2 = x * x + z * z, r = std::sqrt(r2), u = (x / kSide + 0.5f) * M, v = (z / kSide + 0.5f) * M, fu = std::floor(u), fv = std::floor(v), a = u - fu, b = v - fv;
        const int i = (int)fu & (M - 1), j = (int)fv & (M - 1), i1 = (i + 1) & (M - 1), j1 = (j + 1) & (M - 1);
        const P2 &p = map_[(size_t)j * M + i], &q = map_[(size_t)j * M + i1], &s = map_[(size_t)j1 * M + i], &t = map_[(size_t)j1 * M + i1];
        const float swell = Mix(Mix(p.a, q.a, a), Mix(s.a, t.a, a), b), head = Mix(Mix(p.b, q.b, a), Mix(s.b, t.b, a), b);
        // The great heads stand well off, and leave the sun a wide gate.
        float az = std::atan2(-x, -z) - air_.az;
        if (az > kPi) az -= 2 * kPi; else if (az < -kPi) az += 2 * kPi;
        const float gate = 1 - 0.90f * std::exp(-az * az / 0.10f);
        return look_.deck + look_.swell * swell + look_.heads * head * Smooth(2600.0f, 9000.0f, r) * gate - 160.0f * std::exp(-r2 / 1.2e6f);
    }
    // Metres inside the cloud, or outside (negative), about.
    float Inside(const V3& p, float t, int fine) const
    {
        const float gap = Top(p.x, p.z) - p.y;
        if (gap < -760.0f) return gap + 430.0f;
        float s = gap + 620.0f * bill_.At(p.x / 3600, p.y / 3000, p.z / 3600);
        if (s < -330.0f || s > 420.0f) return s;
        if (fine > 0) s += 215.0f * bill_.At(p.x / 1150 + 0.3f, p.y / 1000, p.z / 1150 + 0.7f);
        if (fine > 1 && t < 40000) s += 84.0f * bill_.At(p.x / 410 + 0.1f, p.y / 380, p.z / 410);
        if (fine > 2 && t < 15000) s += 33.0f * bill_.At(p.x / 148, p.y / 140 + 0.4f, p.z / 148);
        if (fine > 3 && t < 5000) s += 13.0f * bill_.At(p.x / 55, p.y / 52, p.z / 55);
        return s;
    }
    // Along d from the middle of the room: the cloud's light, and what it lets through.
    V3 March(const V3& d, float jitter, float& through) const
    {
        const V3 sun = SunOf(air_);
        V3 light, c;
        int since = 9;
        through = 1;
        const float cs = Dot(d, sun), ahead = 0.16f + 1.9f * std::pow(Max(cs, 0.0f), 14.0f), round_ = 0.62f + 0.25f * cs * cs;
        // The air before a far cloud is the sky's colour low down in that direction.
        const V3 air = SkyOf(air_, Norm(V3(d.x, Max(d.y, 0.0f) * 0.5f + 0.015f, d.z)));
        float t = 260.0f + 40.0f * jitter;
        for (int step = 0; step < 420 && t < 120000.0f && through > 0.012f; step++)
        {
            const V3 p = d * t;
            if (d.y > 0 && p.y > 2700.0f) break;
            const float s = Inside(p, t, 4), wide = 30.0f + 0.0030f * t;
            if (s <= 0) { since = 9; t += Min(Max(-s * 0.55f, 9.0f + 0.0016f * t), 2500.0f); continue; }
            const float ds = 13.0f + 0.0022f * t, dens = Min(s / wide, 1.0f) * 0.050f, take = 1 - std::exp(-dens * ds);
            // (The light changes slowly along the ray: worked out anew at every third step inside.)
            if (++since > 2)
            {
            since = 0;
            float depth = 0, far1 = 0;
            for (float next : { 26.0f, 74.0f, 170.0f, 370.0f, 800.0f, 1700.0f }) { const float in = Inside(p + sun * (0.5f * (far1 + next)), t, next < 200 ? 3 : 1); depth += Sat(in / wide) * 0.050f * (next - far1); far1 = next; }
            const float open = std::exp(-Max(Inside(p + V3(0, 85.0f, 0), t, 2), 0.0f) / 95.0f);
            c = look_.sun * (round_ * std::exp(-0.42f * depth) + ahead * std::exp(-0.85f * depth) + 0.30f * std::exp(-0.07f * depth)) + Mix(look_.low, look_.high, open);
            }
            light += Mix(c, air, 1 - std::exp(-t / look_.haze)) * (through * take);
            through *= 1 - take;
            t += ds;
        }
        if (through <= 0.012f) through = 0;
        return light;
    }
private:
    static const int M = 1024;
    static constexpr float kSide = 96000.0f;
    const VistaLook& look_;
    const Air& air_;
    std::vector<P2> map_;
    Billows bill_;
};

// The picture: across, the azimuth, its seam behind the viewer; down, the elevation, finest at the
// horizon (Vista in room_sky_shader.h reads it back). Every level, largest first.
inline bool DrawVista(std::vector<std::vector<uint8_t>>& out, int theme, const std::atomic<bool>* cancel)
{
    out.clear();
    const CloudField field(theme);
    struct Texel4 { V3 c; float a; };
    std::vector<Texel4> level((size_t)kVistaW * kVistaH);
    ParallelFor(kVistaH, 4, [&](int y)
    {
        const float q = 1 - 2 * ((float)y + 0.5f) / kVistaH, el = std::copysign(q * q * 0.5f * kPi, q), up = std::sin(el), flat = std::cos(el);
        for (int x = 0; x < kVistaW; x++)
        {
            const float az = 2 * kPi * (((float)x + 0.5f) / kVistaW - 0.5f);
            Texel4& o = level[(size_t)y * kVistaW + x];
            if (theme == ThemeNext && (az < -0.02f || az > kPi - 0.01f)) { o = { V3(), 1 }; continue; }     // (its windows are all on the left)
            if (theme == ThemeNeon && (az > 0.02f || az < 0.01f - kPi)) { o = { V3(), 1 }; continue; }       // (and its one on the right)
            o.c = field.March(V3(-flat * std::sin(az), up, -flat * std::cos(az)), Hash01(x, y, 1531), o.a);
        }
    }, cancel);
    if (cancel && cancel->load()) return false;
    int w = kVistaW, h = kVistaH;
    for (int m = 0; m < kVistaMips; m++)
    {
        std::vector<uint8_t> bytes((size_t)w * h * 4);
        ParallelFor(h, 16, [&](int y) { for (int x = 0; x < w; x++) { const Texel4& t = level[(size_t)y * w + x]; uint8_t* b = &bytes[((size_t)y * w + x) * 4]; b[0] = ToByte(EncodeSrgb(t.c.x / kVistaRange)); b[1] = ToByte(EncodeSrgb(t.c.y / kVistaRange)); b[2] = ToByte(EncodeSrgb(t.c.z / kVistaRange)); b[3] = ToByte(t.a); } });
        out.push_back(std::move(bytes));
        if (m + 1 == kVistaMips) break;
        const int w2 = w / 2, h2 = h / 2;
        std::vector<Texel4> half((size_t)w2 * h2);
        for (int y = 0; y < h2; y++) for (int x = 0; x < w2; x++)
        {
            Texel4 s{ V3(), 0 };
            for (int k = 0; k < 4; k++) { const Texel4& t = level[(size_t)(2 * y + (k >> 1)) * w + 2 * x + (k & 1)]; s.c += t.c * 0.25f; s.a += 0.25f * t.a; }
            half[(size_t)y * w2 + x] = s;
        }
        level.swap(half); w = w2; h = h2;
    }
    return true;
}
} // namespace lux
