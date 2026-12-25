// The "please wait" panel shown in VR while the luxury theatre is being built: two lines of
// text and a progress bar, drawn on the CPU. No graphics API here: Compose writes RGBA8 pixels
// (sRGB, alpha premultiplied in linear light) that xrapp5.cpp puts on a quad layer.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

class LoadingPanel
{
public:
    static constexpr int W = 1024, H = 288;

    // Draws the words; false if Windows cannot (then there is no panel).
    bool Prepare(const std::wstring& title, const std::wstring& wait)
    {
        std::vector<uint8_t> a, b;
        if (!Words(title, 50, 58, FW_SEMIBOLD, a) || !Words(wait, 132, 38, FW_NORMAL, b)) return false;
        base_.assign((size_t)W * H, Pixel{});
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
        {
            const float edge = Box(x + 0.5f, y + 0.5f, W * 0.5f, H * 0.5f, W * 0.5f - 2, H * 0.5f - 2, 34);
            float c[3] = { 24, 17, 14 };
            Over(c, 176, 128, 66, Cover(std::fabs(edge + 2.0f) - 1.5f));        // a thin gold line
            Over(c, 250, 240, 222, a[(size_t)y * W + x] / 255.0f);
            Over(c, 214, 190, 158, b[(size_t)y * W + x] / 255.0f);
            Pixel& p = base_[(size_t)y * W + x];
            for (int k = 0; k < 3; k++) p.c[k] = (uint8_t)std::lround(c[k]);
            p.a = (uint8_t)std::lround(Cover(edge) * 238.0f);
        }
        for (int v = 0; v < 256; v++) for (int al = 0; al < 256; al++) table_[al][v] = (uint8_t)std::lround(Encode(Decode(v / 255.0f) * al / 255.0f) * 255.0f);
        return true;
    }
    bool Ready() const { return !base_.empty(); }

    // The panel now: `progress` 0..1, `seconds` moves the glint (so it is never still), `fade` 0..1.
    void Compose(float progress, double seconds, float fade, uint8_t* out, size_t pitch) const
    {
        if (base_.empty() || !out) return;
        const float x0 = 112, x1 = W - 112, yc = 222, r = 9;
        const float end = x0 + 2 * r + (x1 - x0 - 2 * r) * std::clamp(progress, 0.0f, 1.0f);
        const float glint = x0 - 120 + (float)std::fmod(seconds / 1.6, 1.0) * (x1 - x0 + 240);
        const int f = (int)std::lround(std::clamp(fade, 0.0f, 1.0f) * 256);
        for (int y = 0; y < H; y++)
        {
            uint8_t* row = out + pitch * y;
            const bool bar = std::fabs(y + 0.5f - yc) < r + 2;
            for (int x = 0; x < W; x++)
            {
                const Pixel& p = base_[(size_t)y * W + x];
                uint8_t c[3] = { p.c[0], p.c[1], p.c[2] };
                if (bar && x > x0 - 3 && x < x1 + 3)
                {
                    float q[3] = { (float)c[0], (float)c[1], (float)c[2] };
                    const float px = x + 0.5f, py = y + 0.5f, g = std::exp(-(px - glint) * (px - glint) / (2 * 38.0f * 38.0f));
                    Over(q, 62 + 26 * g, 46 + 20 * g, 34 + 14 * g, Cover(Box(px, py, 0.5f * (x0 + x1), yc, 0.5f * (x1 - x0), r, r)));
                    Over(q, 214 + 41 * g, 158 + 72 * g, 78 + 112 * g, Cover(Box(px, py, 0.5f * (x0 + end), yc, 0.5f * (end - x0), r, r)));
                    for (int k = 0; k < 3; k++) c[k] = (uint8_t)std::lround(q[k]);
                }
                const int a = (p.a * f) >> 8;
                for (int k = 0; k < 3; k++) row[4 * x + k] = table_[a][c[k]];
                row[4 * x + 3] = (uint8_t)a;
            }
        }
    }

private:
    struct Pixel { uint8_t c[3] = {}, a = 0; };
    static float Decode(float v) { return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }
    static float Encode(float v) { return v <= 0.0031308f ? 12.92f * v : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f; }
    static float Cover(float distance) { return std::clamp(0.5f - distance, 0.0f, 1.0f); }
    // The distance to a rounded box's edge (negative inside).
    static float Box(float x, float y, float cx, float cy, float hx, float hy, float r)
    {
        const float dx = std::fabs(x - cx) - hx + r, dy = std::fabs(y - cy) - hy + r;
        return std::hypot((std::max)(dx, 0.0f), (std::max)(dy, 0.0f)) + (std::min)((std::max)(dx, dy), 0.0f) - r;
    }
    static void Over(float c[3], float r, float g, float b, float a) { c[0] += (r - c[0]) * a; c[1] += (g - c[1]) * a; c[2] += (b - c[2]) * a; }
    // One centred line as coverage, made smaller until it fits.
    static bool Words(const std::wstring& text, int top, int height, int weight, std::vector<uint8_t>& cover)
    {
        HDC dc = CreateCompatibleDC(nullptr);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = W; info.bmiHeader.biHeight = -H; info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        HBITMAP bitmap = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
        bool ok = bitmap && bits;
        if (ok)
        {
            HGDIOBJ wasBitmap = SelectObject(dc, bitmap);
            SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT);
            for (int size = height; ; size -= 3)
            {
                HFONT font = CreateFontW(-size, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
                if (!font) { ok = false; break; }
                HGDIOBJ wasFont = SelectObject(dc, font);
                SIZE extent{};
                const bool fits = GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &extent) && extent.cx <= W - 100;
                if (fits || size <= 16)
                {
                    RECT rect{ 50, top, W - 50, top + height + height / 2 };
                    ok = DrawTextW(dc, text.c_str(), (int)text.size(), &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS) != 0;
                    size = 0;
                }
                SelectObject(dc, wasFont);
                DeleteObject(font);
                if (size == 0) break;
            }
            GdiFlush();
            cover.resize((size_t)W * H);
            for (size_t i = 0; i < cover.size(); i++) cover[i] = ((const uint8_t*)bits)[4 * i + 1];
            SelectObject(dc, wasBitmap);
        }
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
        return ok;
    }
    std::vector<Pixel> base_;
    uint8_t table_[256][256] = {};
};
