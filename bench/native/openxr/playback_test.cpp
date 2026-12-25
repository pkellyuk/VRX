#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "capture_scaler.h"
#include "xr_frame_guard.h"
#include "screen_anchor.h"
#include "capture_window.h"
#include "desktop_control.h"
#include "foreground_refinement.h"
#include "gpu_choice.h"
#include "depth_fusion.h"
#include "depth_edges.h"
#include "thin_parts.h"
#include "depth_refine.h"
#include "back_layer.h"
#include "frame_timing.h"
#include "screen_curve.h"
#include "ambilight.h"
#include "srgb.h"
#include "room.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

static void Check(bool ok, const char* message)
{
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", message); std::abort(); }
}
static void Hr(HRESULT hr) { Check(SUCCEEDED(hr), "D3D11 operation"); }

static int acquired = 0, waited = 0, released = 0;
static XrResult acquireResult = XR_SUCCESS, waitResult = XR_SUCCESS, releaseResult = XR_SUCCESS;
static XrResult XRAPI_CALL Acquire(XrSwapchain, const XrSwapchainImageAcquireInfo*, uint32_t* index)
{ ++acquired; *index = 7; return acquireResult; }
static XrResult XRAPI_CALL Wait(XrSwapchain, const XrSwapchainImageWaitInfo*)
{ ++waited; return waitResult; }
static XrResult XRAPI_CALL Release(XrSwapchain, const XrSwapchainImageReleaseInfo*)
{ ++released; return releaseResult; }

static void TestTrackingAndSwapchains()
{
    const auto flags = XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_VALID_BIT;
    Check(ValidStereoViews(XR_SUCCESS, 2, flags), "valid stereo tracking");
    Check(!ValidStereoViews(XR_ERROR_RUNTIME_FAILURE, 2, flags), "failed locate");
    Check(!ValidStereoViews(XR_SUCCESS, 1, flags), "missing eye");
    Check(!ValidStereoViews(XR_SUCCESS, 2, XR_VIEW_STATE_POSITION_VALID_BIT), "invalid orientation");
    Check(!ValidStereoViews(XR_SUCCESS, 2, XR_VIEW_STATE_ORIENTATION_VALID_BIT), "invalid position");
    Check(ValidStereoViews(XR_SUCCESS, 2, flags), "tracking can recover");
    XrReadyImage image;
    Check(image.Acquire(XR_NULL_HANDLE, Acquire, Wait) && image.index == 7, "acquire and wait");
    Check(image.Release(Release), "release ready image");
    Check(image.Release(Release) && released == 1, "release exactly once");
    acquireResult = XR_ERROR_RUNTIME_FAILURE;
    XrReadyImage failedAcquire;
    Check(!failedAcquire.Acquire(XR_NULL_HANDLE, Acquire, Wait), "acquire failure");
    failedAcquire.Release(Release);
    Check(waited == 1 && released == 1, "failed acquire must not wait or release");
    acquireResult = XR_SUCCESS;
    for (auto result : { XR_TIMEOUT_EXPIRED, XR_ERROR_RUNTIME_FAILURE })
    {
        waitResult = result;
        XrReadyImage failedWait;
        Check(!failedWait.Acquire(XR_NULL_HANDLE, Acquire, Wait), "timeout/error is not ready");
        failedWait.Release(Release);
        Check(released == 1, "unwaited image must not be released");
    }
    waitResult = XR_SUCCESS; releaseResult = XR_ERROR_RUNTIME_FAILURE;
    XrReadyImage failedRelease;
    Check(failedRelease.Acquire(XR_NULL_HANDLE, Acquire, Wait), "ready before release error");
    Check(!failedRelease.Release(Release), "release failure must propagate");
}

// Horizontal depth edges made into steps (depth_edges.h).
static void TestDepthEdges()
{
    const int w = 9, h = 16;
    auto column = [&](const std::vector<float>& rows)
    {
        std::vector<float> m((size_t)w * h);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) m[(size_t)y * w + x] = rows[y];
        return m;
    };
    auto rowsOf = [&](const std::vector<float>& m, int x) { std::vector<float> r(h); for (int y = 0; y < h; y++) r[y] = m[(size_t)y * w + x]; return r; };
    std::vector<uint8_t> barrier;

    // A soft edge like a window's top: far, a three-row ramp, near.
    const std::vector<float> soft = { .05f, .05f, .05f, .05f, .05f, .07f, .36f, .61f, .68f, .70f, .70f, .70f, .70f, .70f, .70f, .70f };
    std::vector<float> m = column(soft);
    size_t steps = edges::SnapRowEdges(m, nullptr, w, h, barrier);
    std::vector<float> r = rowsOf(m, 4);
    Check(steps == (size_t)w, "one step for each column's edge");
    Check(r[4] == .05f && r[5] == .07f && r[6] == .07f && r[7] == .68f && r[8] == .68f && r[9] == .70f, "a short ramp becomes a step at its middle");
    Check(barrier[(size_t)6 * w + 4] == 1 && barrier[(size_t)5 * w + 4] == 0 && barrier[(size_t)7 * w + 4] == 0, "the step is marked between its two rows");
    int marks = 0; for (uint8_t b : barrier) marks += b;
    Check(marks == w, "nothing else is marked");

    // The picture's own edge two rows higher: the step moves onto it.
    std::vector<float> luma((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) luma[(size_t)y * w + x] = y <= 4 ? 20.0f : 60.0f;
    m = column(soft);
    edges::SnapRowEdges(m, luma.data(), w, h, barrier);
    r = rowsOf(m, 4);
    Check(r[4] == .05f && r[5] == .68f && r[6] == .68f && r[8] == .68f && barrier[(size_t)4 * w + 4] == 1, "the step sits on the picture's edge when one is near");
    // ...and one row lower than the ramp's end.
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) luma[(size_t)y * w + x] = y <= 7 ? 20.0f : 60.0f;
    m = column(soft);
    edges::SnapRowEdges(m, luma.data(), w, h, barrier);
    r = rowsOf(m, 4);
    Check(r[5] == .07f && r[6] == .07f && r[7] == .07f && r[8] == .68f && barrier[(size_t)7 * w + 4] == 1, "also when it is below the ramp's middle");
    // A flat picture, or an edge too far away, leaves the step at the middle.
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) luma[(size_t)y * w + x] = y <= 1 ? 20.0f : 60.0f;
    m = column(soft);
    edges::SnapRowEdges(m, luma.data(), w, h, barrier);
    Check(barrier[(size_t)6 * w + 4] == 1 && barrier[(size_t)1 * w + 4] == 0, "a picture edge far from the ramp is ignored");

    // Near above, far below (the bottom edge of something near).
    std::vector<float> falling(soft.rbegin(), soft.rend());
    m = column(falling);
    steps = edges::SnapRowEdges(m, nullptr, w, h, barrier);
    r = rowsOf(m, 4);
    Check(steps == (size_t)w && r[7] == .68f && r[8] == .68f && r[9] == .07f && r[10] == .07f && barrier[(size_t)8 * w + 4] == 1, "a falling edge becomes a step too");

    // A slope (longer than ROW_EDGE_MAX rows) and a small change are left alone.
    std::vector<float> slope(h), slight(h);
    for (int y = 0; y < h; y++) { slope[y] = 0.05f + 0.05f * y; slight[y] = y < 8 ? 0.40f : 0.48f; }
    m = column(slope);
    Check(edges::SnapRowEdges(m, nullptr, w, h, barrier) == 0 && m == column(slope), "a long ramp is a slope and is left alone");
    m = column(slight);
    Check(edges::SnapRowEdges(m, nullptr, w, h, barrier) == 0 && m == column(slight), "a small change is left alone");
    // The least change is a setting: the 0.61 edge is a step at 0.60 and left alone at 0.70.
    m = column(soft);
    Check(edges::SnapRowEdges(m, nullptr, w, h, barrier, 0.60f) == (size_t)w, "an edge above the least change is made a step");
    m = column(soft);
    Check(edges::SnapRowEdges(m, nullptr, w, h, barrier, 0.70f) == 0 && m == column(soft), "an edge below the least change keeps its ramp");
    m = column(std::vector<float>(h, 0.3f));
    Check(edges::SnapRowEdges(m, nullptr, w, h, barrier) == 0, "a flat map has no steps");
    std::vector<float> wrong(5);
    Check(edges::SnapRowEdges(wrong, nullptr, w, h, barrier) == 0 && barrier.size() == (size_t)w * h, "a map of the wrong size is left alone");

    // Widening the near side does not cross a step, and without marks it is the plain running max.
    m = column(soft);
    edges::SnapRowEdges(m, nullptr, w, h, barrier);
    std::vector<float> stepped = m;
    edges::DilateNearRows(m, w, h, 3, barrier);
    r = rowsOf(m, 4);
    Check(r[6] == .07f && r[5] == .07f && r[4] == .07f && r[3] == .07f && r[2] == .07f && r[1] == .05f && r[7] == .70f, "depth is not carried across a step");
    std::vector<uint8_t> none((size_t)w * h, 0);
    m = stepped;
    edges::DilateNearRows(m, w, h, 3, none);
    r = rowsOf(m, 4);
    Check(r[6] == .70f && r[5] == .68f && r[4] == .68f && r[3] == .07f, "without a mark the near side is widened as before");

    // A mark spreads sideways with the horizontal widening.
    std::vector<uint8_t> one((size_t)w * h, 0);
    one[(size_t)5 * w + 4] = 1;
    edges::SpreadBarrier(one, w, h, 2);
    Check(one[(size_t)5 * w + 2] == 1 && one[(size_t)5 * w + 6] == 1 && one[(size_t)5 * w + 1] == 0 && one[(size_t)5 * w + 7] == 0 && one[(size_t)4 * w + 4] == 0,
        "a step's mark spreads as far as the near side is widened");
    std::printf("PASS: depth edges\n");
}

// Depth sharpened by the picture (depth_refine.h).
static void TestDepthRefine()
{
    const int dw = 60, dh = 40, cw = 240, ch = 160;
    std::vector<unsigned char> picture((size_t)cw * ch * 4, 255);
    std::vector<float> nearMap((size_t)dw * dh);
    auto paint = [&](auto colourAt, auto nearAt)
    {
        for (int y = 0; y < ch; y++)
            for (int x = 0; x < cw; x++)
            {
                const int v = colourAt(x, y);
                unsigned char* p = picture.data() + ((size_t)y * cw + x) * 4;
                p[0] = (unsigned char)v; p[1] = (unsigned char)(v * 9 / 10); p[2] = (unsigned char)(v * 8 / 10);
            }
        for (int y = 0; y < dh; y++) for (int x = 0; x < dw; x++) nearMap[(size_t)y * dw + x] = nearAt(x, y);
    };
    auto refined = [&]()
    {
        std::vector<uint32_t> guide = refine::BoxGuide(picture.data(), cw, ch, dw, dh);
        refine::MarkFlat(guide, nearMap.data(), dw, dh);
        return refine::RefineDepth(nearMap.data(), guide.data(), dw, dh, picture.data(), cw, ch);
    };
    auto plain = [&](int x, int y) { return thin::NearAt(nearMap.data(), dw, dh, (float)x, (float)y, cw, ch); };
    const int row = 80;

    // 1: an object's edge at picture x 118. The model's edge is soft (4 depth pixels) and
    // sits 2 depth pixels (8 of the picture's) to the right of it.
    paint([](int x, int) { return x < 118 ? 60 : 200; },
          [](int x, int) { const float t = std::clamp(((float)x - 29.0f) / 4.0f, 0.0f, 1.0f); return 0.2f + 0.6f * t * t * (3.0f - 2.0f * t); });
    std::vector<float> r = refined();
    Check(r.size() == (size_t)cw * ch, "one depth for every pixel of the picture");
    const float* rr = r.data() + (size_t)row * cw;
    Check(rr[100] < 0.21f && rr[117] < 0.21f, "what is left of the picture's edge keeps the far depth right up to it");
    Check(rr[118] - rr[117] > 0.15f && plain(118, row) - plain(117, row) < 0.02f, "the depth steps at the picture's edge, where the plain blend has no edge at all");
    Check(rr[126] > 0.65f && plain(126, row) < 0.55f && std::fabs(rr[140] - 0.8f) < 0.01f, "and the object reaches its own depth sooner than the model's ramp does");

    // 2: busy texture on a smoothly receding surface: nothing to sharpen.
    paint([](int x, int y) { return 128 + (int)(((unsigned)(x * 7919 + y * 104729) * 2654435761u) >> 25) - 64; },
          [&](int x, int) { return 0.2f + 0.6f * (float)x / (float)(dw - 1); });
    r = refined();
    float worst = 0;
    for (int y = 16; y < ch - 16; y++) for (int x = 16; x < cw - 16; x++) worst = std::max(worst, std::fabs(r[(size_t)y * cw + x] - plain(x, y)));
    Check(worst < 0.01f, "a busy surface with smooth depth keeps the plain blend");

    // 3: a bar 6 px wide (1.5 depth pixels) that the model half-sees: a low, wide bump.
    paint([](int x, int) { return (x >= 60 && x < 66) ? 210 : 50; },
          [](int x, int) { const int d = std::abs(x - 15); return d == 0 ? 0.6f : d == 1 ? 0.45f : d == 2 ? 0.28f : 0.2f; });
    r = refined();
    rr = r.data() + (size_t)row * cw;
    Check(*std::max_element(rr + 60, rr + 66) - *std::min_element(rr + 60, rr + 66) < 0.03f && rr[63] > 0.57f, "a thin bar has one depth across it, the model's peak");
    Check(rr[59] < 0.3f && plain(59, row) > 0.45f && rr[54] < 0.23f, "and what is beside it is not dragged along");
    std::printf("PASS: depth refine\n");
}

// The background layer behind near objects (back_layer.h).
static void TestBackLayer()
{
    const int dw = 64, dh = 32;
    auto rgb = [](int r, int g, int b) { return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | 0xFF000000u; };
    std::vector<uint32_t> picture((size_t)dw * dh);
    std::vector<float> nearMap((size_t)dw * dh, 0.1f);
    // Two backgrounds side by side, and a red near object in front of where they meet.
    for (int y = 0; y < dh; y++)
        for (int x = 0; x < dw; x++)
        {
            const bool object = x >= 24 && x < 40 && y >= 8 && y < 24;
            picture[(size_t)y * dw + x] = object ? rgb(255, 0, 0) : x < 32 ? rgb(50, 60, 70) : rgb(200, 180, 160);
            if (object) nearMap[(size_t)y * dw + x] = 0.9f;
        }
    const std::vector<uint32_t> layer = back::BuildBackLayer(nearMap.data(), picture.data(), dw, dh);
    Check(layer.size() == picture.size(), "one layer sample for every depth sample");
    auto at = [&](int x, int y) { return layer[(size_t)y * dw + x]; };
    auto green = [&](int x, int y) { return (int)((at(x, y) >> 8) & 255); };
    Check(at(5, 16) == rgb(50, 60, 70) && at(60, 4) == rgb(200, 180, 160), "away from near objects the layer is the picture, marked as its own");
    bool noObject = true;
    for (int y = 8; y < 24; y++) for (int x = 24; x < 40; x++) noObject = noObject && (at(x, y) >> 24) == 0 && green(x, y) >= 55 && green(x, y) <= 185;
    Check(noObject, "behind the object it is filled in from the backgrounds, with none of the object's colour");
    Check(green(25, 16) < 100 && green(38, 16) > 140 && green(25, 16) <= green(31, 16) && green(31, 16) <= green(38, 16), "each side takes after the background on its side, running smoothly between");
    Check((at(23, 16) >> 24) == 0 && (at(21, 16) >> 24) == 255, "the samples next to the object are a mix and are filled in too");
    // A floor that comes nearer down the picture is no near object: the farthest thing is looked for along the row.
    for (int y = 0; y < dh; y++) for (int x = 0; x < dw; x++) nearMap[(size_t)y * dw + x] = 0.03f * (float)y;
    bool allOwn = true;
    for (uint32_t v : back::BuildBackLayer(nearMap.data(), picture.data(), dw, dh)) allOwn = allOwn && (v >> 24) == 255;
    Check(allOwn, "a surface that comes nearer down the picture is all background");
    Check(back::BuildBackLayer(nullptr, picture.data(), dw, dh).empty() && back::BuildBackLayer(nearMap.data(), nullptr, dw, dh).empty(), "no depth or no picture, no layer");
    std::printf("PASS: back layer\n");
}

// Thin parts that lean (thin_parts.h): found in the picture, measured in the depth.
static void TestThinParts()
{
    const int w = 240, h = 200, dw = 120, dh = 100;
    std::vector<float> luma((size_t)w * h, 40.0f), nearMap((size_t)dw * dh, 0.2f);
    auto bar = [&](int x0, int width, int y0, int y1, float value, float slope)
    {
        for (int y = y0; y <= y1; y++)
            for (int x = 0; x < width; x++) luma[(size_t)y * w + x0 + (int)std::lround(slope * (y - y0)) + x] = value;
    };
    auto nearBox = [&](int x0, int x1, int y0, int y1, float top, float bottom)      // picture px; fades down the rows
    {
        for (int y = y0 / 2; y <= y1 / 2; y++)
            for (int x = x0 / 2; x <= x1 / 2; x++)
                nearMap[(size_t)y * dw + x] = top + (bottom - top) * (float)(y - y0 / 2) / (float)std::max(1, y1 / 2 - y0 / 2);
    };
    // 1: a bright spike on a bright roof. The roof is near; the spike has the roof's
    // depth at its foot and fades to the background's at its tip.
    bar(50, 3, 20, 160, 200.0f, 0.0f);      // 3 px: the widest that is thin in a picture this small
    nearBox(44, 60, 20, 160, 0.2f, 0.8f);
    for (int y = 161; y <= 190; y++) for (int x = 30; x < 74; x++) luma[(size_t)y * w + x] = 200.0f;
    nearBox(30, 74, 162, 190, 0.8f, 0.8f);
    // 2: a dark slanted pole on a pale wall that the depth tilts: the pole's depth changes
    // along it, but with the wall's, so it does not lean.
    for (int y = 20; y <= 160; y++) for (int x = 100; x < 140; x++) luma[(size_t)y * w + x] = 180.0f;
    bar(110, 3, 30, 150, 30.0f, 0.1f);
    nearBox(90, 150, 16, 164, 0.3f, 0.9f);
    // 3: text-like strokes (parts too, but on one flat depth), strokes too short to be
    // parts, and a plain edge between two areas (not a bar).
    for (int k = 0; k < 6; k++) bar(170 + 6 * k, 2, 40, 52, 220.0f, 0.0f);
    for (int k = 0; k < 6; k++) bar(170 + 6 * k, 2, 70, 74, 220.0f, 0.0f);
    for (int y = 100; y <= 180; y++) for (int x = 200; x < w; x++) luma[(size_t)y * w + x] = 150.0f;

    const float pxPerNear = 20.0f;
    std::vector<thin::Part> parts = thin::FindThinParts(luma.data(), w, h, nearMap.data(), dw, dh, pxPerNear);
    Check(parts.size() == 8, "a spike, a pole and six text strokes are parts; shorter strokes and a plain edge are not");
    if (parts.size() == 8)
    {
        const thin::Part& spike = parts[0];     // sorted by lean, the most first
        const thin::Part& pole = *std::find_if(parts.begin(), parts.end(), [](const thin::Part& p) { return !p.bright; });   // the only dark part
        Check(spike.bright && spike.top() == 20 && spike.bottom() == 160 && std::fabs(spike.points[70].x - 52.0f) <= 1.0f, "the spike is followed from tip to base");
        Check(spike.leaning && std::fabs(spike.lean - 0.6f * pxPerNear) < 1.5f, "its lean is the change of shift along it (about 12 px)");
        Check(spike.leanFrom < 0.1f && spike.leanTo > 0.5f, "from the depth beside it at the tip to well above it at the base");
        Check(!pole.bright && pole.length() >= 115 && std::fabs(pole.points.back().x - pole.points.front().x - 12.0f) <= 2.0f, "the slanted pole is followed along its slope");
        Check(!pole.leaning && pole.lean < 0.5f && pole.spread > 8.0f, "a part whose depth changes with the surface it lies on does not lean");
        const std::vector<unsigned char> marked = thin::MarkThinParts(luma.data(), w, h, parts);
        const unsigned char* onSpike = marked.data() + ((size_t)90 * w + 52) * 4;
        const unsigned char* onPole = marked.data() + ((size_t)90 * w + 117) * 4;
        const unsigned char* elsewhere = marked.data() + ((size_t)90 * w + 20) * 4;
        Check(marked.size() == (size_t)w * h * 4 && onSpike[0] == 255 && onSpike[2] == 0, "a leaning part is marked red");
        Check(onPole[0] == 0 && onPole[1] == 200, "a steady part is marked green");
        Check(elsewhere[0] == 20 && elsewhere[1] == 20 && elsewhere[2] == 20, "the rest is the picture in grey");
        for (size_t i = 1; i < parts.size(); i++)
            if (parts[i].bright) Check(!parts[i].leaning && parts[i].length() == 13, "text strokes are parts that do not lean");

        // The fix: the spike takes its roof's depth all along it; nothing else changes.
        std::vector<float> fixed = nearMap;
        Check(thin::CarryDepthAlongParts(fixed, dw, dh, parts, w, h) == 1, "only the spike is given the depth of what it is attached to");
        Check(parts[0].carried && parts[0].attachedBelow && std::fabs(parts[0].target - 0.8f) < 1e-6f, "from the roof below it");
        for (size_t i = 1; i < parts.size(); i++) Check(!parts[i].carried, "the pole on its wall and the text are left alone");
        Check(fixed[(size_t)15 * dw + 25] == 0.8f && fixed[(size_t)45 * dw + 26] == 0.8f && fixed[(size_t)78 * dw + 25] == 0.8f, "the spike has one depth from tip to foot");
        Check(fixed[(size_t)45 * dw + 20] == nearMap[(size_t)45 * dw + 20] && fixed[(size_t)45 * dw + 31] == nearMap[(size_t)45 * dw + 31], "what is beside it keeps its depth");
        size_t changed = 0, lowered = 0;
        for (size_t i = 0; i < fixed.size(); i++) { changed += fixed[i] != nearMap[i]; lowered += fixed[i] < nearMap[i]; }
        Check(changed > 0 && changed < 400 && lowered == 0, "depth is only brought nearer, and only along the spike");
        // A part with nothing nearer at either end is not carried, however much it leans.
        std::vector<float> noRoof = nearMap;
        for (int y = 81; y < dh; y++) for (int x = 0; x < 60; x++) noRoof[(size_t)y * dw + x] = 0.2f;
        std::vector<thin::Part> again = thin::FindThinParts(luma.data(), w, h, noRoof.data(), dw, dh, pxPerNear);
        std::vector<float> untouched = noRoof;
        Check(thin::CarryDepthAlongParts(untouched, dw, dh, again, w, h) == 0 && untouched == noRoof, "a part attached to nothing nearer is left alone");
    }
    Check(thin::FindThinParts(nullptr, w, h, nearMap.data(), dw, dh, pxPerNear).empty(), "no picture, no parts");
    std::printf("PASS: thin parts\n");
}

static void TestDepthPolicy()
{
    Check(UsableDepth(true, 1, 5000, 1, 1), "unchanged source does not expire");
    Check(UsableDepth(true, 10, 2.1, 9, 2.0), "short source lag may reuse depth");
    Check(!UsableDepth(true, 10, 2.5, 9, 2.0), "changing source with stale depth falls back");
    Check(!UsableDepth(false, 1, 1, 1, 1), "worker failure overrides even static pairing");
    Check(!UsableDepth(true, 1, 1, 0, 0), "missing depth falls back");
    Check(!UsableDepth(true, 2, std::numeric_limits<double>::quiet_NaN(), 1, 1), "invalid timestamp");
    Check(UsableDepth(true, 20, 3.0, 20, 3.0), "fresh depth restores stereo");

    // After a quiet gap: depth that was up to date stays usable while the worker
    // catches up with the new frame, for maxLag and no longer.
    {
        DepthGrace g;
        Check(UsableDepthAfterQuiet(g, 10.0, true, 5, 10.0, 5, 10.0), "depth of the frame shown is usable");
        Check(UsableDepthAfterQuiet(g, 11.00, true, 6, 11.0, 5, 10.0), "a new frame after a quiet gap keeps the previous depth");
        Check(UsableDepthAfterQuiet(g, 11.02, true, 7, 11.02, 5, 10.0), "so does a second frame arriving before its depth");
        Check(UsableDepthAfterQuiet(g, 11.20, true, 7, 11.02, 5, 10.0), "the grace lasts while the worker catches up");
        Check(!UsableDepthAfterQuiet(g, 11.30, true, 8, 11.30, 5, 10.0), "a worker that never catches up falls back after maxLag");
        Check(!UsableDepthAfterQuiet(g, 11.40, true, 9, 11.40, 5, 10.0), "and stays flat: new frames do not renew the grace");
        Check(UsableDepthAfterQuiet(g, 11.50, true, 9, 11.40, 9, 11.40), "depth catching up restores stereo");
        Check(UsableDepthAfterQuiet(g, 12.50, true, 10, 12.50, 9, 11.40), "and the next quiet gap has its grace again");
        Check(!UsableDepthAfterQuiet(g, 12.51, false, 10, 12.50, 9, 11.40), "worker failure ends the grace at once");
        Check(!UsableDepthAfterQuiet(g, 12.52, true, 10, 12.50, 9, 11.40), "and it does not come back without fresh depth");
        DepthGrace none;
        Check(!UsableDepthAfterQuiet(none, 1.0, true, 10, 2.5, 9, 2.0), "depth that was never up to date has no grace");
    }
    Check(FitCapture(0, 0, 64, 48).width == 0, "minimized source has no valid rectangle");
}

static void TestCaptureResizePixels()
{
    using Microsoft::WRL::ComPtr;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    Hr(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context));
    CaptureScaler scaler;
    Hr(scaler.Init(device.Get()));
    D3D11_TEXTURE2D_DESC td{};
    td.Width = 64; td.Height = 48; td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> target, readback;
    ComPtr<ID3D11RenderTargetView> rtv;
    Hr(device->CreateTexture2D(&td, nullptr, &target));
    Hr(device->CreateRenderTargetView(target.Get(), nullptr, &rtv));
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    Hr(device->CreateTexture2D(&td, nullptr, &readback));
    const uint32_t colors[4] = { 0xFF0000FF, 0xFF00FF00, 0xFFFF0000, 0xFFFFFFFF };
    struct Size { int w, h; };
    // Reuse one output across shrink/grow/aspect changes to expose stale pixels.
    for (auto size : { Size{64,48}, Size{32,24}, Size{96,24}, Size{12,48}, Size{96,72}, Size{64,48} })
    {
        std::vector<uint32_t> pixels(size_t(size.w) * size.h);
        for (int y = 0; y < size.h; ++y)
            for (int x = 0; x < size.w; ++x)
                pixels[size_t(y) * size.w + x] = colors[(y >= size.h / 2 ? 2 : 0) + (x >= size.w / 2 ? 1 : 0)];
        D3D11_TEXTURE2D_DESC sd = td;
        sd.Width = UINT(size.w); sd.Height = UINT(size.h);
        sd.Usage = D3D11_USAGE_DEFAULT; sd.CPUAccessFlags = 0;
        D3D11_SUBRESOURCE_DATA data{ pixels.data(), UINT(size.w * 4), 0 };
        ComPtr<ID3D11Texture2D> input;
        Hr(device->CreateTexture2D(&sd, &data, &input));
        Hr(scaler.Copy(device.Get(), context.Get(), input.Get(), size.w, size.h,
            target.Get(), rtv.Get(), 64, 48));
        context->CopyResource(readback.Get(), target.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        Hr(context->Map(readback.Get(), 0, D3D11_MAP_READ, 0, &mapped));
        auto pixel = [&](int x, int y) { return reinterpret_cast<const uint32_t*>(
            static_cast<const unsigned char*>(mapped.pData) + y * mapped.RowPitch)[x]; };
        auto rect = FitCapture(size.w, size.h, 64, 48);
        for (int q = 0; q < 4; ++q)
        {
            int x = int(rect.x + rect.width * (q % 2 ? 0.75f : 0.25f));
            int y = int(rect.y + rect.height * (q / 2 ? 0.75f : 0.25f));
            Check(pixel(x, y) == colors[q], "resized capture must retain all quadrants and orientation");
        }
        if (rect.x > 1) Check(pixel(0, 24) == 0xFF000000 && pixel(63, 24) == 0xFF000000, "side bars cleared");
        if (rect.y > 1) Check(pixel(32, 0) == 0xFF000000 && pixel(32, 47) == 0xFF000000, "top/bottom bars cleared");
        context->Unmap(readback.Get(), 0);
        Check(scaler.Copy(device.Get(), context.Get(), input.Get(), size.w + 1, size.h,
            target.Get(), rtv.Get(), 64, 48) == E_INVALIDARG, "reject clipped frame after pool resize");
    }
}

static void TestClientCrop()
{
    RECT crop{ -1, -1, -1, -1 };
    // Windowed game at 150%: 2880x1620 client inside a 2882x1668 frame
    // (1 px border each side, 47 px title bar + top border).
    RECT bounds{ 100, 200, 100 + 2882, 200 + 1668 };
    Check(ClientCropInFrame(bounds, POINT{ 101, 247 }, SIZE{ 2880, 1620 }, 2882, 1668, crop) &&
        crop.left == 1 && crop.top == 47 && crop.right == 2881 && crop.bottom == 1667, "windowed: frame and title bar cropped");
    // Borderless / fullscreen: client == frame, nothing cropped.
    RECT full{ 0, 0, 1920, 1080 };
    Check(ClientCropInFrame(full, POINT{ 0, 0 }, SIZE{ 1920, 1080 }, 1920, 1080, crop) &&
        crop.left == 0 && crop.top == 0 && crop.right == 1920 && crop.bottom == 1080, "borderless: whole frame");
    // Negative desktop coordinates (monitor left of the primary).
    RECT left{ -2000, -50, -2000 + 802, -50 + 632 };
    Check(ClientCropInFrame(left, POINT{ -1999, -19 }, SIZE{ 800, 600 }, 802, 632, crop) &&
        crop.left == 1 && crop.top == 31 && crop.right == 801 && crop.bottom == 631, "negative desktop coordinates");
    // Frame size disagrees with the bounds (resize or DPI change in flight): no crop.
    RECT before = crop;
    Check(!ClientCropInFrame(bounds, POINT{ 101, 247 }, SIZE{ 2880, 1620 }, 1920, 1080, crop) &&
        crop.left == before.left && crop.bottom == before.bottom, "inconsistent frame: whole frame, crop untouched");
    // Scaled (DPI-virtualised) coordinates would put the client mostly outside: rejected.
    // (origin 2600,1600 in a frame ending at 2982,1868: only 382x268 of 1920x1080 visible)
    Check(!ClientCropInFrame(bounds, POINT{ 2600, 1600 }, SIZE{ 1920, 1080 }, 2882, 1668, crop), "mostly off-frame client rejected");
    Check(!ClientCropInFrame(bounds, POINT{ 101, 247 }, SIZE{ 0, 0 }, 2882, 1668, crop), "empty client rejected");
    // DPI-unaware game stretched 150% by Windows: 1 px inset trims the blended edge ring.
    Check(ClientCropInFrame(bounds, POINT{ 101, 247 }, SIZE{ 2880, 1620 }, 2882, 1668, crop, 1) &&
        crop.left == 2 && crop.top == 48 && crop.right == 2880 && crop.bottom == 1666, "stretched window: edge ring trimmed");
    Check(ScaledWindowInset(144, 144) == 0 && ScaledWindowInset(96, 96) == 0, "DPI-aware window: no inset");
    Check(ScaledWindowInset(96, 144) == 1 && ScaledWindowInset(96, 192) == 1, "150% / 200% stretch: 1 px");
    Check(ScaledWindowInset(96, 240) == 2 && ScaledWindowInset(96, 480) == 3 && ScaledWindowInset(0, 144) == 0, "larger stretch, clamped");
    // Client slightly larger than the frame (rounding): clamped, still valid.
    Check(ClientCropInFrame(full, POINT{ 0, 0 }, SIZE{ 1921, 1081 }, 1920, 1080, crop) &&
        crop.right == 1920 && crop.bottom == 1080, "client clamped to frame");
}

// A captured window with a grey 1 px frame and title bar around a four-colour
// picture: cropping to the client region must leave no frame pixels in the
// output, on both the exact-size copy and the scaled path.
static void TestCaptureClientRegion()
{
    using Microsoft::WRL::ComPtr;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    Hr(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context));
    CaptureScaler scaler;
    Hr(scaler.Init(device.Get()));
    D3D11_TEXTURE2D_DESC td{};
    td.Width = 64; td.Height = 48; td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> target, readback;
    ComPtr<ID3D11RenderTargetView> rtv;
    Hr(device->CreateTexture2D(&td, nullptr, &target));
    Hr(device->CreateRenderTargetView(target.Get(), nullptr, &rtv));
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    Hr(device->CreateTexture2D(&td, nullptr, &readback));
    const uint32_t frameColour = 0xFF808080;
    const uint32_t colors[4] = { 0xFF0000FF, 0xFF00FF00, 0xFFFF0000, 0xFFFFFF00 };
    struct Case { int cw, ch; const char* name; };
    for (auto c : { Case{ 64, 48, "exact-size client" }, Case{ 32, 24, "scaled client" } })
    {
        const int border = 1, title = 9;
        const int fw = c.cw + 2 * border, fh = c.ch + border + title + border;
        std::vector<uint32_t> pixels(size_t(fw) * fh, frameColour);
        for (int y = 0; y < c.ch; ++y)
            for (int x = 0; x < c.cw; ++x)
                pixels[size_t(y + border + title) * fw + x + border] = colors[(y >= c.ch / 2 ? 2 : 0) + (x >= c.cw / 2 ? 1 : 0)];
        D3D11_TEXTURE2D_DESC sd = td;
        sd.Width = UINT(fw); sd.Height = UINT(fh);
        sd.Usage = D3D11_USAGE_DEFAULT; sd.CPUAccessFlags = 0;
        D3D11_SUBRESOURCE_DATA data{ pixels.data(), UINT(fw * 4), 0 };
        ComPtr<ID3D11Texture2D> input;
        Hr(device->CreateTexture2D(&sd, &data, &input));

        const RECT region{ border, border + title, border + c.cw, border + title + c.ch };
        Hr(scaler.Copy(device.Get(), context.Get(), input.Get(), fw, fh, target.Get(), rtv.Get(), 64, 48, &region));
        context->CopyResource(readback.Get(), target.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        Hr(context->Map(readback.Get(), 0, D3D11_MAP_READ, 0, &mapped));
        auto pixel = [&](int x, int y) { return reinterpret_cast<const uint32_t*>(
            static_cast<const unsigned char*>(mapped.pData) + y * mapped.RowPitch)[x]; };
        int framePixels = 0;
        for (int y = 0; y < 48; ++y)
            for (int x = 0; x < 64; ++x)
                if (pixel(x, y) == frameColour) ++framePixels;
        Check(framePixels == 0, "client crop leaves no window-frame pixels");
        Check(pixel(0, 0) == colors[0] && pixel(63, 0) == colors[1] && pixel(0, 47) == colors[2] && pixel(63, 47) == colors[3],
            "client crop keeps every corner of the game picture");
        context->Unmap(readback.Get(), 0);
        printf("  client region (%s): %dx%d frame -> 64x48, 0 frame pixels\n", c.name, fw, fh);
    }
    const RECT outside{ 0, 0, 200, 200 };
    Check(scaler.Copy(device.Get(), context.Get(), target.Get(), 64, 48, target.Get(), rtv.Get(), 64, 48, &outside) == E_INVALIDARG,
        "region outside the frame rejected");
}

// The capture thread's model-size box filter vs a CPU reference of the same math
// (taps x taps bilinear samples per output pixel, clamped edges). GPU bilinear
// weights are fixed point, so allow 2 levels in 255 per channel.
static void TestCaptureDownscale()
{
    using Microsoft::WRL::ComPtr;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    Hr(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context));
    CaptureScaler scaler;
    Hr(scaler.Init(device.Get()));

    const int sw = 700, sh = 400, dw = 160, dh = 96;          // taps = ceil(700/160) = 5 -> clamped to 4
    std::vector<uint32_t> src(size_t(sw) * sh);
    uint32_t seed = 12345;
    for (auto& p : src) { seed = seed * 1664525u + 1013904223u; p = 0xFF000000u | (seed >> 8); }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = sw; td.Height = sh; td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA data{ src.data(), UINT(sw * 4), 0 };
    ComPtr<ID3D11Texture2D> input, output, readback;
    ComPtr<ID3D11ShaderResourceView> srv;
    ComPtr<ID3D11RenderTargetView> rtv;
    Hr(device->CreateTexture2D(&td, &data, &input));
    Hr(device->CreateShaderResourceView(input.Get(), nullptr, &srv));
    td.Width = dw; td.Height = dh; td.BindFlags = D3D11_BIND_RENDER_TARGET;
    Hr(device->CreateTexture2D(&td, nullptr, &output));
    Hr(device->CreateRenderTargetView(output.Get(), nullptr, &rtv));
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    Hr(device->CreateTexture2D(&td, nullptr, &readback));

    Hr(scaler.Downscale(context.Get(), srv.Get(), sw, rtv.Get(), dw, dh));
    context->CopyResource(readback.Get(), output.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    Hr(context->Map(readback.Get(), 0, D3D11_MAP_READ, 0, &mapped));

    auto channel = [&](int x, int y, int c) { return float((src[size_t(y) * sw + x] >> (8 * c)) & 0xFF); };
    auto bilinear = [&](float u, float v, int c) {
        const float fx = std::min(std::max(u * sw - .5f, 0.f), float(sw - 1));
        const float fy = std::min(std::max(v * sh - .5f, 0.f), float(sh - 1));
        const int x0 = int(fx), y0 = int(fy), x1 = std::min(x0 + 1, sw - 1), y1 = std::min(y0 + 1, sh - 1);
        const float a = fx - x0, b = fy - y0;
        return (channel(x0, y0, c) * (1 - a) + channel(x1, y0, c) * a) * (1 - b) + (channel(x0, y1, c) * (1 - a) + channel(x1, y1, c) * a) * b;
    };
    const int taps = 4;
    int worst = 0;
    for (int y = 0; y < dh; ++y)
        for (int x = 0; x < dw; ++x)
        {
            const uint32_t got = reinterpret_cast<const uint32_t*>(static_cast<const unsigned char*>(mapped.pData) + y * mapped.RowPitch)[x];
            for (int c = 0; c < 3; ++c)
            {
                float sum = 0;
                for (int j = 0; j < taps; ++j)
                    for (int i = 0; i < taps; ++i)
                        sum += bilinear((x + (i + .5f) / taps) / dw, (y + (j + .5f) / taps) / dh, c);
                const int ref = int(sum / (taps * taps) + .5f);
                worst = std::max(worst, std::abs(int((got >> (8 * c)) & 0xFF) - ref));
            }
        }
    context->Unmap(readback.Get(), 0);
    printf("  capture downscale %dx%d -> %dx%d (4x4 taps): worst channel error %d/255\n", sw, sh, dw, dh, worst);
    Check(worst <= 2, "capture box-filter downscale matches the CPU reference");
    Check(scaler.Downscale(context.Get(), nullptr, sw, rtv.Get(), dw, dh) == E_INVALIDARG, "downscale rejects a missing picture");
}

static void TestGpuChoice()
{
    // RTX 3090 renders the headset; two identical 3060s; a software adapter.
    const std::vector<GpuEntry> gpus = {
        { L"NVIDIA GeForce RTX 3090", 24325, false, true },
        { L"NVIDIA GeForce RTX 3060", 12115, false, false },
        { L"NVIDIA GeForce RTX 3060", 12115, false, false },
        { L"Microsoft Basic Render Driver", 0, true, false },
    };
    GpuRequest r;
    std::wstring why;
    Check(ParseGpuRequest(L"same", r) && ChooseDepthAdapter(gpus, r, why) == -1, "same: headset GPU");
    Check(ParseGpuRequest(L"auto", r) && ChooseDepthAdapter(gpus, r, why) == 1, "auto: first largest other GPU");
    Check(ParseGpuRequest(L"name:NVIDIA GeForce RTX 3060#0", r) && ChooseDepthAdapter(gpus, r, why) == 1, "first of two identical cards");
    Check(ParseGpuRequest(L"name:NVIDIA GeForce RTX 3060#1", r) && ChooseDepthAdapter(gpus, r, why) == 2, "second of two identical cards");
    Check(ParseGpuRequest(L"name:nvidia geforce rtx 3060 #1", r) && ChooseDepthAdapter(gpus, r, why) == 2, "names match case- and space-insensitively");
    Check(ParseGpuRequest(L"name:NVIDIA GeForce RTX 3060#2", r) && ChooseDepthAdapter(gpus, r, why) == -1, "missing third card falls back");
    Check(ParseGpuRequest(L"name:NVIDIA GeForce RTX 3090#0", r) && ChooseDepthAdapter(gpus, r, why) == -1, "choosing the headset GPU means no offload");
    Check(ParseGpuRequest(L"name:Microsoft Basic Render Driver#0", r) && ChooseDepthAdapter(gpus, r, why) == -1, "software adapter refused");
    Check(ParseGpuRequest(L"name:AMD Radeon RX 7900 XTX#0", r) && ChooseDepthAdapter(gpus, r, why) == -1, "card no longer present falls back");
    Check(ParseGpuRequest(L"2", r) && ChooseDepthAdapter(gpus, r, why) == 2, "index for diagnostics");
    Check(ParseGpuRequest(L"0", r) && ChooseDepthAdapter(gpus, r, why) == -1, "index of headset GPU: no offload");
    Check(!ParseGpuRequest(L"name:#0", r) && !ParseGpuRequest(L"name:RTX", r) && !ParseGpuRequest(L"name:RTX#x", r) &&
        !ParseGpuRequest(L"third", r) && !ParseGpuRequest(L"", r), "malformed requests rejected");
    Check(NthOfName(gpus, 1) == 0 && NthOfName(gpus, 2) == 1 && NthOfName(gpus, 0) == 0, "identical cards are numbered in order");
    const std::vector<GpuEntry> single = { { L"NVIDIA GeForce RTX 3090", 24325, false, true } };
    Check(ParseGpuRequest(L"auto", r) && ChooseDepthAdapter(single, r, why) == -1, "auto with one GPU stays on it");
}

static void TestScreenAnchor()
{
    ScreenAnchor screen;
    XrPosef left{{0,0,0,1}, {-.032f,1.6f,0}}, right = left;
    right.position.x = .032f;
    Check(screen.Place(left, right, left.orientation, 1, .5625f), "first valid view places screen");
    Check(std::abs(screen.pose.position.z + 3) < .0001f && screen.pose.position.x == 0,
        "screen centered three metres ahead of eye midpoint");
    Check(screen.size.width == 6 && screen.size.height == 3.375f, "screen aspect and angular size");
    left.position.x += 1; right.position.x += 1;
    XrQuaternionf turn{0, std::sqrt(.5f), 0, std::sqrt(.5f)};
    Check(!screen.Place(left, right, turn, .5f, 1), "movement does not reposition or resize screen");
    Check(screen.pose.position.x == 0 && screen.size.width == 6, "anchor persists");
    screen.Key(true);
    Check(screen.pending, "recenter waits until valid tracking is supplied");
    Check(screen.Place(left, right, turn, 1, .5625f), "key recenters");
    Check(std::abs(screen.pose.position.x + 2) < .0001f && std::abs(screen.pose.position.z) < .0001f,
        "recenter follows rotated forward direction and translated head");
    screen.Key(true);
    Check(!screen.pending, "held key does not repeatedly recenter");
    screen.Key(false); screen.Key(true);
    Check(screen.pending, "released then pressed key recenters again");
    // Texture warp plus the physical quad must reproduce the original central
    // viewing disparity at strength 1, without counting the screen plane twice.
    for (float z : {1.2f, 3.f, 12.f})
    {
        const float plane = 362.f * .064f / ScreenAnchor::distance;
        const float warp = 362.f * .064f * (1/z - 1/ScreenAnchor::distance);
        Check(std::abs(plane + warp - 362.f * .064f / z) < .00001f, "stereo plane compensation");
    }
}

static void TestCaptureSelection()
{
    CaptureWindow window;
    window.pid = 42;
    window.executable = L"helldivers2.exe";
    window.title = L"HELLDIVERS 2";
    window.windowClass = L"GameWindow";
    Check(MatchesCaptureWindow(window, L"", L"HELLDIVERS2.EXE", 7), "executable match ignores case");
    Check(!MatchesCaptureWindow(window, L"", L"helldivers.exe", 7), "executable name must match exactly");
    Check(!MatchesCaptureWindow(window, L"", L"helldivers2.exe", 42), "exclude our own process");
    Check(!MatchesCaptureWindow(window, L"wrong title", L"helldivers2.exe", 7), "both filters must match");
    window.title.clear();
    Check(MatchesCaptureWindow(window, L"", L"helldivers2.exe", 7), "executable selection works without title");
    window.title = L"cmd.exe - xrapp5 1800 --window=HELLDIVERS";
    window.executable = L"conhost.exe";
    window.windowClass = L"ConsoleWindowClass";
    Check(!MatchesCaptureWindow(window, L"HELLDIVERS", L"", 7), "command line title cannot select console");
    window.executable.clear(); // Limited process query can fail; class still excludes the console.
    Check(!MatchesCaptureWindow(window, L"HELLDIVERS", L"", 7), "console excluded even without process query");
    window.executable = L"WindowsTerminal.exe";
    window.windowClass = L"CASCADIA_HOSTING_WINDOW_CLASS";
    Check(!MatchesCaptureWindow(window, L"HELLDIVERS", L"", 7), "exclude Windows Terminal");
    window.executable = L"some-launcher.exe"; window.windowClass = L"OtherWindow";
    Check(!MatchesCaptureWindow(window, L"", L"helldivers2.exe", 7), "title spoof cannot pass executable filter");
}

static void TestDesktopControl()
{
    DesktopSettings settings;
    Check(ParseDesktopSettings("VRX 1 6.25 3.5 0.2 0.4 0.8 0 1 1 187 120 4 7 0", settings), "valid complete desktop snapshot");
    Check(settings.width == 6.25f && settings.recenter == 4 && settings.menu == 7, "snapshot values and command sequence");
    Check(!ParseDesktopSettings("VRX 1 6.25 3.5", settings), "partial snapshot rejected");
    Check(!ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 0 0 0 1 0 0 0 0 0 1", settings), "unknown version rejected");
    Check(settings.foreground == 0, "v1 keeps foreground refinement off");
    Check(ParseDesktopSettings("VRX 2 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1", settings) && settings.foreground == 1, "v2 enables foreground refinement");
    Check(ParseDesktopSettings("VRX 2 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 0", settings) && settings.foreground == 0, "v2 disables foreground refinement");
    Check(!ParseDesktopSettings("VRX 2 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0", settings), "v2 missing feature flag rejected");
    Check(!ParseDesktopSettings("VRX 2 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 2", settings), "v2 invalid feature flag rejected");
    Check(settings.paired == 0, "older snapshots leave frame matching off");
    Check(ParseDesktopSettings("VRX 3 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 1", settings) && settings.paired == 1, "v3 enables matching");
    Check(!ParseDesktopSettings("VRX 3 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1", settings) && settings.paired == 1, "partial v3 rejected without changing settings");
    Check(ParseDesktopSettings("VRX 3 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0", settings) && settings.fastModel == 0, "v3 keeps the default model");
    Check(ParseDesktopSettings("VRX 4 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1", settings) && settings.fastModel == 1, "v4 selects the fast model");
    Check(ParseDesktopSettings("VRX 4 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 0", settings) && settings.fastModel == 0, "v4 selects the default model");
    Check(!ParseDesktopSettings("VRX 4 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0", settings), "v4 missing model flag rejected");
    Check(!ParseDesktopSettings("VRX 4 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 2", settings), "v4 invalid model flag rejected");
    Check(ParseDesktopSettings("VRX 4 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1", settings) && settings.steady == 0 && settings.fuse == 0, "v4 leaves steady/fuse off");
    Check(ParseDesktopSettings("VRX 5 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0", settings) && settings.steady == 1 && settings.fuse == 0, "v5 steady only");
    Check(ParseDesktopSettings("VRX 5 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 0 1", settings) && settings.steady == 0 && settings.fuse == 1, "v5 fuse only");
    Check(ParseDesktopSettings("VRX 5 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 1", settings) && settings.steady == 1 && settings.fuse == 1 && settings.fastModel == 1, "v5 both");
    Check(!ParseDesktopSettings("VRX 5 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1", settings), "v5 missing fuse flag rejected");
    Check(!ParseDesktopSettings("VRX 5 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 2 0", settings), "v5 invalid steady flag rejected");
    Check(!ParseDesktopSettings("VRX 5 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 0 1 0", settings), "v5 trailing value rejected");
    Check(ParseDesktopSettings("VRX 5 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0", settings) && settings.delayed == 0, "v5 leaves delayed timing off");
    Check(ParseDesktopSettings("VRX 6 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1", settings) && settings.delayed == 1 && settings.paired == 0, "v6 delayed timing");
    Check(ParseDesktopSettings("VRX 6 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 1 1 1 0 0", settings) && settings.delayed == 0 && settings.paired == 1, "v6 matched timing");
    Check(!ParseDesktopSettings("VRX 6 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0", settings), "v6 missing timing flag rejected");
    Check(!ParseDesktopSettings("VRX 6 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 2", settings), "v6 invalid timing flag rejected");
    Check(ParseDesktopSettings("VRX 6 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1", settings) && settings.subpixel == 1, "v6 keeps the sub-pixel warp on");
    Check(ParseDesktopSettings("VRX 7 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 0", settings) && settings.subpixel == 0, "v7 turns the sub-pixel warp off");
    Check(ParseDesktopSettings("VRX 7 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1", settings) && settings.subpixel == 1, "v7 sub-pixel warp on");
    Check(!ParseDesktopSettings("VRX 7 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1", settings), "v7 missing warp flag rejected");
    Check(!ParseDesktopSettings("VRX 7 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 2", settings), "v7 invalid warp flag rejected");
    Check(ParseDesktopSettings("VRX 7 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1", settings) && settings.curve == 0 && settings.ambilight == 0,
        "v7 has a flat screen and no glow");
    Check(ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 65 1", settings) && settings.curve == 65 && settings.ambilight == 1,
        "v8 curve percentage and ambilight");
    Check(ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0", settings) && settings.curve == 0 && settings.ambilight == 0,
        "v8 flat with no glow");
    Check(ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 100 0", settings) && settings.curve == 100,
        "v8 fully curved");
    Check(!ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 65", settings), "v8 missing ambilight flag rejected");
    Check(!ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 101 0", settings), "v8 curve over 100 rejected");
    Check(!ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 -1 0", settings), "v8 negative curve rejected");
    Check(!ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 2", settings), "v8 invalid ambilight flag rejected");
    Check(ParseDesktopSettings("VRX 8 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 1", settings) && settings.ambiStrength == 85 &&
        settings.worldColor == 0, "v8 has the default glow strength and a black world");
    Check(ParseDesktopSettings("VRX 9 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 30 1 40 2765889", settings) && settings.curve == 30 &&
        settings.ambilight == 1 && settings.ambiStrength == 40 && settings.worldColor == 0x2A3441, "v9 glow strength and world colour");
    Check(ParseDesktopSettings("VRX 9 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 100 16777215", settings) && settings.ambiStrength == 100 &&
        settings.worldColor == 0xFFFFFF, "v9 extremes");
    Check(!ParseDesktopSettings("VRX 9 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85", settings), "v9 missing world colour rejected");
    Check(!ParseDesktopSettings("VRX 9 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 101 0", settings), "v9 strength over 100 rejected");
    Check(!ParseDesktopSettings("VRX 9 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 16777216", settings), "v9 world colour out of range rejected");
    Check(!ParseDesktopSettings("VRX 9 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 -1", settings), "v9 negative world colour rejected");
    Check(ParseDesktopSettings("VRX 9 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0", settings) && settings.room == 0, "v9 has no room");
    Check(ParseDesktopSettings("VRX 10 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40", settings) && settings.room == 40, "v10 room level");
    Check(ParseDesktopSettings("VRX 10 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 0", settings) && settings.room == 0, "v10 room off");
    Check(ParseDesktopSettings("VRX 10 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 100", settings) && settings.room == 100, "v10 room at most");
    Check(!ParseDesktopSettings("VRX 10 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0", settings), "v10 missing room rejected");
    Check(!ParseDesktopSettings("VRX 10 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 101", settings), "v10 room over 100 rejected");
    Check(!ParseDesktopSettings("VRX 10 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 -1", settings), "v10 negative room rejected");
    Check(!ParseDesktopSettings("VRX 10 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 7", settings), "v10 trailing value rejected");
    Check(ParseDesktopSettings("VRX 10 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40", settings) && settings.roomGlass == 0 &&
          settings.roomReflect == 0 && settings.roomLight == 0 && settings.roomLightColor == 0xFFB46B, "v10 leaves the room glass, reflections and light off");
    Check(ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347", settings) && settings.version == 11 && settings.room == 40 &&
          settings.roomGlass == 60 && settings.roomReflect == 25 && settings.roomLight == 50 && settings.roomLightColor == 0xFFD1A3, "v11 room glass, reflections and light");
    Check(ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 0 0 0 0", settings) && settings.roomLightColor == 0, "v11 black light colour");
    Check(ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 100 100 100 16777215", settings) && settings.roomGlass == 100 && settings.roomLightColor == 0xFFFFFF, "v11 at most");
    Check(!ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50", settings), "v11 missing light colour rejected");
    Check(!ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 101 25 50 16765347", settings), "v11 glass over 100 rejected");
    Check(!ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 -1 50 16765347", settings), "v11 negative reflections rejected");
    Check(!ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 101 16765347", settings), "v11 light over 100 rejected");
    Check(!ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16777216", settings), "v11 light colour over 0xFFFFFF rejected");
    Check(!ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 -1", settings), "v11 negative light colour rejected");
    Check(!ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 7", settings), "v11 trailing value rejected");
    Check(ParseDesktopSettings("VRX 11 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347", settings) && settings.edge == 0, "v11 leaves the edges as the depth has them");
    Check(ParseDesktopSettings("VRX 12 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 9", settings) && settings.version == 12 && settings.edge == 9, "v12 edge flattening");
    Check(ParseDesktopSettings("VRX 12 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 0", settings) && settings.edge == 0, "v12 edge flattening off");
    Check(ParseDesktopSettings("VRX 12 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 15", settings) && settings.edge == 15, "v12 edge flattening at most");
    Check(!ParseDesktopSettings("VRX 12 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347", settings), "v12 missing edge flattening rejected");
    Check(!ParseDesktopSettings("VRX 12 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 16", settings), "v12 edge flattening over 15 rejected");
    Check(!ParseDesktopSettings("VRX 12 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 -1", settings), "v12 negative edge flattening rejected");
    Check(!ParseDesktopSettings("VRX 12 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 7", settings), "v12 trailing value rejected");
    Check(ParseDesktopSettings("VRX 12 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4", settings) && settings.edgeSteps == 0 && settings.edgeStepMin == 12 && settings.widen == 100,
        "v12 keeps depth edges slanted, with the model's own widening");
    Check(ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 0 30 200", settings) && settings.version == 13 && settings.edgeSteps == 0 &&
        settings.edgeStepMin == 30 && settings.widen == 200, "v13 edge steps, their least change and the widening");
    Check(ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 5 0", settings) && settings.edgeStepMin == 5 && settings.widen == 0, "v13 at least");
    Check(ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 60 300", settings) && settings.edgeStepMin == 60 && settings.widen == 300, "v13 at most");
    Check(!ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12", settings), "v13 missing widening rejected");
    Check(!ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 2 12 100", settings), "v13 invalid edge steps flag rejected");
    Check(!ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 4 100", settings), "v13 least change under 5 rejected");
    Check(!ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 61 100", settings), "v13 least change over 60 rejected");
    Check(!ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 301", settings), "v13 widening over 300 rejected");
    Check(!ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 -1", settings), "v13 negative widening rejected");
    Check(!ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 7", settings), "v13 trailing value rejected");
    Check(ParseDesktopSettings("VRX 13 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100", settings) && settings.thin == 0, "v13 leaves thin parts as they are");
    Check(ParseDesktopSettings("VRX 14 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1", settings) && settings.version == 14 && settings.thin == 1, "v14 thin parts on");
    Check(ParseDesktopSettings("VRX 14 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 0", settings) && settings.thin == 0, "v14 thin parts off");
    Check(!ParseDesktopSettings("VRX 14 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100", settings), "v14 missing thin parts flag rejected");
    Check(!ParseDesktopSettings("VRX 14 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 2", settings), "v14 invalid thin parts flag rejected");
    Check(!ParseDesktopSettings("VRX 14 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 7", settings), "v14 trailing value rejected");
    Check(ParseDesktopSettings("VRX 15 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1", settings) && settings.version == 15 && settings.refine == 1 && settings.thin == 1, "v15 sharpened depth edges on");
    Check(ParseDesktopSettings("VRX 15 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 0", settings) && settings.refine == 0, "v15 sharpened depth edges off");
    Check(ParseDesktopSettings("VRX 14 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1", settings) && settings.version == 14 && settings.refine == 0, "a v14 snapshot has them off");
    Check(!ParseDesktopSettings("VRX 15 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1", settings), "v15 missing sharpened edges flag rejected");
    Check(!ParseDesktopSettings("VRX 15 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 2", settings), "v15 invalid sharpened edges flag rejected");
    Check(!ParseDesktopSettings("VRX 15 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 7", settings), "v15 trailing value rejected");
    Check(ParseDesktopSettings("VRX 16 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1", settings) && settings.version == 16 && settings.showDepthMap == 1 && settings.refine == 1, "v16 depth map shown");
    Check(ParseDesktopSettings("VRX 16 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 0", settings) && settings.showDepthMap == 0, "v16 depth map not shown");
    Check(ParseDesktopSettings("VRX 15 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1", settings) && settings.version == 15 && settings.showDepthMap == 0, "a v15 snapshot shows the picture");
    Check(!ParseDesktopSettings("VRX 16 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1", settings), "v16 missing depth map flag rejected");
    Check(!ParseDesktopSettings("VRX 16 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 2", settings), "v16 invalid depth map flag rejected");
    Check(!ParseDesktopSettings("VRX 16 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 -1", settings), "v16 negative depth map flag rejected");
    Check(!ParseDesktopSettings("VRX 16 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 0", settings), "v16 trailing value rejected");
    Check(ParseDesktopSettings("VRX 17 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1", settings) && settings.version == 17 && settings.layer == 1 && settings.showDepthMap == 1, "v17 background layer on");
    Check(ParseDesktopSettings("VRX 17 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 0", settings) && settings.layer == 0, "v17 background layer off");
    Check(ParseDesktopSettings("VRX 16 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1", settings) && settings.version == 16 && settings.layer == 0, "a v16 snapshot has it off");
    Check(!ParseDesktopSettings("VRX 17 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1", settings), "v17 missing background layer flag rejected");
    Check(!ParseDesktopSettings("VRX 17 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 2", settings), "v17 invalid background layer flag rejected");
    Check(!ParseDesktopSettings("VRX 17 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 0", settings), "v17 trailing value rejected");
    Check(ParseDesktopSettings("VRX 18 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 1", settings) && settings.version == 18 && settings.env == 1 && settings.layer == 1, "v18 cinema");
    Check(ParseDesktopSettings("VRX 18 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 3", settings) && settings.env == 3, "v18 lounge");
    Check(ParseDesktopSettings("VRX 17 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1", settings) && settings.env == 0, "a v17 snapshot has the room");
    Check(!ParseDesktopSettings("VRX 18 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1", settings), "v18 missing environment rejected");
    Check(!ParseDesktopSettings("VRX 18 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4", settings), "v18 unknown environment rejected");
    Check(!ParseDesktopSettings("VRX 18 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 -1", settings), "v18 negative environment rejected");
    Check(!ParseDesktopSettings("VRX 18 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 1 0", settings), "v18 trailing value rejected");
    Check(!ParseDesktopSettings("VRX 18 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4", settings), "v18 has no theatre");
    Check(ParseDesktopSettings("VRX 18 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 1", settings) && settings.seat == 1,
          "a v18 snapshot has the middle seat");
    Check(ParseDesktopSettings("VRX 19 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4 2", settings) && settings.version == 19 &&
          settings.env == 4 && settings.seat == 2, "v19 theatre, rear seat");
    Check(ParseDesktopSettings("VRX 19 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4 0", settings) && settings.seat == 0,
          "v19 front seat");
    Check(!ParseDesktopSettings("VRX 19 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4", settings), "v19 missing seat rejected");
    Check(!ParseDesktopSettings("VRX 19 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4 3", settings), "v19 unknown seat rejected");
    for (int environment : {5,6,7,8})
        Check(ParseDesktopSettings("VRX 19 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 " + std::to_string(environment) + " 1", settings) && settings.env == environment,
              "v19 dungeon and hell are transported live");
    Check(!ParseDesktopSettings("VRX 19 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 9 1", settings), "v19 unknown environment rejected");
    Check(!ParseDesktopSettings("VRX 19 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4 1 0", settings), "v19 trailing value rejected");
    const std::string lifePrefix="VRX 20 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4 1 ";
    Check(ParseDesktopSettings(lifePrefix+"63 11 165 24 175 90",settings) && settings.lifeFlags==63 && settings.lifePreset==11 && settings.lifeSpecies==165 && settings.lifeCount==24 && settings.lifeGain==175 && settings.lifeDensity==90,"v20 all room life values");
    for(const char* bad : {"64 0 255 12 100 40", "0 12 255 12 100 40", "0 0 256 12 100 40", "0 0 255 25 100 40", "0 0 255 12 201 40", "0 0 255 12 100 101", "0 0 255 12 100", "0 0 255 12 100 40 1"})
        Check(!ParseDesktopSettings(lifePrefix+bad,settings),"invalid or incomplete v20 snapshot rejected");
    std::string layersPrefix=lifePrefix;layersPrefix.replace(0,6,"VRX 21");
    Check(ParseDesktopSettings(layersPrefix+"63 11 165 24 175 90 4095 275 1 1",settings) && settings.lifeLayers==4095 && settings.lifeReactivity==275 && settings.beamReactions==1 && settings.vrex==1,"v21 layers, reactivity, beam reactions and Vrex");
    const std::string futurePrefix = "VRX 21 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 ";
    Check(ParseDesktopSettings(futurePrefix + "9 1 0 0 255 12 100 40 1 100 1 0", settings) && settings.env == kRoomEnvFuture,
          "v21 transports Future Room through live desktop settings");
    Check(ParseDesktopSettings(futurePrefix + "10 2 0 0 255 12 100 40 1 100 1 0", settings) && settings.env == kRoomEnvLuxury && settings.seat == 2,
          "v21 carries the luxury theatre and its seat");
    Check(!ParseDesktopSettings(futurePrefix + "11 1 0 0 255 12 100 40 1 100 1 0", settings), "v21 rejects unknown environment");
    for(const char* bad : {"4096 100 1 0", "1 301 1 0", "1 100 2 0", "1 100 1 2", "1 100 1", "1 100 1 0 1"})
        Check(!ParseDesktopSettings(layersPrefix+"0 0 255 12 100 40 "+bad,settings),"invalid v21 settings rejected");
    Check(!ParseDesktopSettings("VRX 20 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0 1 1 0 1 1 0 0 85 0 40 60 25 50 16765347 4 1 12 100 1 1 1 1 4 1", settings), "v20 missing room life values rejected");
    Check(!ParseDesktopSettings("VRX 3 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 2", settings), "invalid matching flag rejected");
    Check(ParseDesktopSettings("VRX 3 6.25 3.5 0 0 1 0 1 1 187 120 4 7 0 1 0", settings) && settings.paired == 0, "v3 disables matching");
    Check(!ParseDesktopSettings("VRX 1 6.25 0 0 0 1 0 1 1 187 120 0 0 0", settings), "zero distance rejected");
    Check(!ParseDesktopSettings("VRX 1 6.25 3 0 0 1 0 1 1 120 120 0 0 0", settings), "conflicting shortcuts rejected");
    Check(!ParseDesktopSettings("VRX 1 nan 3 0 0 1 0 1 1 187 120 0 0 0", settings), "nonfinite value rejected");
    ScreenAnchor screen;
    XrPosef left{{0,0,0,1},{-.03f,1.6f,0}}, right{{0,0,0,1},{.03f,1.6f,0}};
    screen.Place(left, right, left.orientation, 1, .5f);
    screen.Adjust(4, 5, .5f, 1, .5f);
    Check(screen.pose.position.x == 1 && std::abs(screen.pose.position.y - 2.1f) < .00001f && screen.pose.position.z == -5,
        "live offsets use recentered origin");
    left.position.x = 8; right.position.x = 8;
    screen.Place(left, right, left.orientation, 1, .5f);
    screen.Adjust(6, 4, 0, 0, .5f);
    Check(screen.pose.position.x == 0 && screen.size.width == 6 && screen.size.height == 3, "slider preserves stationary origin after player movement");
}

// The fusion maths (depth_fusion.h); bench/native/xmmodel/fusion_golden checks it
// against the Python reference on real frames, these check its defining properties.
static void TestDepthFusion()
{
    const int w = 96, h = 64;
    fusion::Image z(w, h), ramp(w, h), luma(w, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            z.at(x, y) = 0.2f + 0.6f * (float)x / (w - 1);
            ramp.at(x, y) = (float)x;
            luma.at(x, y) = std::fmod(x * 37.0f + y * 91.0f, 256.0f);
        }

    // Blur keeps a constant image constant and preserves the mean of a ramp's middle.
    fusion::Image flat(w, h, 0.37f);
    const fusion::Image blurred = fusion::Blur(flat, 4.0f);
    Check(std::fabs(blurred.at(10, 10) - 0.37f) < 1e-5f && std::fabs(blurred.at(0, 0) - 0.37f) < 1e-5f, "blur keeps a constant");
    Check(std::fabs(fusion::Blur(ramp, 2.0f).at(48, 30) - 48.0f) < 1e-3f, "blur keeps a linear ramp in the middle");
    Check(fusion::GaussianKernel(4.0f).size() == 33 && fusion::GaussianKernel(16.0f).size() == 129, "kernel size as OpenCV (8 sigma + 1, odd)");

    // Global fit recovers an exact affine relation.
    fusion::Image d(w, h);
    for (size_t i = 0; i < d.v.size(); i++) d.v[i] = 0.7f * z.v[i] + 0.05f;
    float a = 0, b = 0;
    fusion::GlobalFit(z, d, a, b);
    Check(std::fabs(a - 0.7f) < 1e-4f && std::fabs(b - 0.05f) < 1e-4f, "global fit recovers the affine map");

    // The guided fit reproduces a target that is an affine map of the guide.
    const fusion::Image fitted = fusion::GuidedFit(z, d, 16.0f);
    float worst = 0;
    for (size_t i = 0; i < d.v.size(); i++) worst = std::max(worst, std::fabs(fitted.v[i] - d.v[i]));
    Check(worst < 1e-3f, "guided fit reproduces an affine target");

    // Zero motion vectors: identity maps, remap returns the image, trust is full.
    std::vector<int16_t> zero((size_t)((w + 7) / 8) * ((h + 7) / 8) * 2, 0);
    const fusion::Motion still = fusion::MotionFromVectors(zero.data(), (w + 7) / 8, (h + 7) / 8, w, h);
    Check(still.valid() && still.mapX.at(5, 7) == 5.0f && still.mapY.at(5, 7) == 7.0f, "zero vectors give identity maps");
    Check(fusion::Remap(ramp, still).at(40, 20) == 40.0f, "identity remap");
    float mean = 0;
    const fusion::Image full = fusion::MotionTrust(luma, luma, still, &mean);
    Check(full.valid() && mean > 0.999f && full.at(3, 3) == 1.0f, "identical pictures are fully trusted");

    // Uniform vectors of (-8, 0) quarter pels = 2 px: the moved ramp reads x - 2.
    std::vector<int16_t> left(zero.size());
    for (size_t i = 0; i < left.size(); i += 2) { left[i] = -8; left[i + 1] = 0; }
    const fusion::Motion shift = fusion::MotionFromVectors(left.data(), (w + 7) / 8, (h + 7) / 8, w, h);
    Check(std::fabs(fusion::Remap(ramp, shift).at(40, 20) - 38.0f) < 1e-4f, "vectors move content by quarter pels");

    // Pictures that do not match: trust collapses to zero everywhere (whole-frame cut).
    fusion::Image other(w, h);
    for (size_t i = 0; i < other.v.size(); i++) other.v[i] = 255.0f - luma.v[i];
    const fusion::Image none = fusion::MotionTrust(luma, other, still, &mean);
    Check(none.valid() && none.at(40, 20) == 0.0f && mean < fusion::VERIFY_CUT, "mismatched pictures are not trusted");

    // Fusion with no trust follows the fast model mapped globally; with full trust and
    // an anchor that is an affine map of the fast model, it reproduces the anchor.
    const fusion::Image noTrust = fusion::Fuse(z, fusion::Image(w, h, 0.9f), fusion::Image(w, h, 0.0f), 0.7f, 0.05f);
    worst = 0;
    for (size_t i = 0; i < z.v.size(); i++) worst = std::max(worst, std::fabs(noTrust.v[i] - d.v[i]));
    Check(worst < 1e-3f, "untrusted fusion falls back to the global mapping");
    const fusion::Image trusted = fusion::Fuse(z, d, fusion::Image(), 1.0f, 0.0f);
    worst = 0;
    for (size_t i = 0; i < z.v.size(); i++) worst = std::max(worst, std::fabs(trusted.v[i] - d.v[i]));
    Check(worst < 1e-3f, "trusted fusion follows the anchor");

    // Steadying: no trust leaves the frame alone; full trust blends by alpha.
    const fusion::Image prev(w, h, 0.8f), cur(w, h, 0.4f);
    Check(fusion::Steady(cur, prev, fusion::Image(w, h, 0.0f)).at(9, 9) == 0.4f, "untrusted steadying leaves the frame");
    Check(std::fabs(fusion::Steady(cur, prev, fusion::Image(w, h, 1.0f)).at(9, 9) - (0.4f + fusion::STEADY_ALPHA * 0.4f)) < 1e-6f, "trusted steadying blends by alpha");
    Check(fusion::Steady(cur, fusion::Image(), fusion::Image()).at(9, 9) == 0.4f, "steadying without history is a no-op");

    // Stillness: an unchanged picture is still everywhere; one changed pixel unsettles
    // its neighbourhood fully (not diluted) and nothing far from it.
    const fusion::Image allStill = fusion::Stillness(luma, luma);
    Check(allStill.valid() && allStill.at(0, 0) == 1.0f && allStill.at(40, 20) == 1.0f, "an unchanged picture is still");
    fusion::Image poked = luma;
    poked.at(40, 20) += 40.0f;
    const fusion::Image pokedStill = fusion::Stillness(poked, luma);
    Check(pokedStill.at(40, 20) == 0.0f && pokedStill.at(40 + fusion::STILL_REACH, 20 - fusion::STILL_REACH) == 0.0f, "one changed pixel is not still, nor are its neighbours");
    Check(pokedStill.at(40 + fusion::STILL_REACH + 1, 20) > 0.0f && pokedStill.at(40 + fusion::STILL_REACH + 1, 20) < 1.0f, "the edge of a change is softened");
    Check(pokedStill.at(10, 5) == 1.0f && pokedStill.at(60, 30) == 1.0f, "a change leaves far pixels still");
    fusion::Image noisy = luma;
    for (size_t i = 0; i < noisy.v.size(); i++) noisy.v[i] += (i % 2) ? 2.0f : -2.0f;
    Check(fusion::Stillness(noisy, luma).at(40, 20) == 1.0f, "a 2-level flicker still counts as still");

    // Steadying with a stillness map: still pixels hold the previous output by STILL_HOLD
    // (in place, whatever the motion says); changed ones follow the plain blend.
    const fusion::Image moved(w, h, 0.6f);
    const fusion::Image held = fusion::Steady(cur, moved, fusion::Image(w, h, 1.0f), prev, fusion::Image(w, h, 1.0f));
    Check(std::fabs(held.at(9, 9) - (0.4f + fusion::STILL_HOLD * 0.4f)) < 1e-6f, "still pixels hold the previous output");
    const fusion::Image fresh = fusion::Steady(cur, moved, fusion::Image(w, h, 1.0f), prev, fusion::Image(w, h, 0.0f));
    Check(std::fabs(fresh.at(9, 9) - (0.4f + fusion::STEADY_ALPHA * 0.2f)) < 1e-6f, "changed pixels blend the moved output");
    const fusion::Image noMotion = fusion::Steady(cur, fusion::Image(), fusion::Image(), prev, fusion::Image(w, h, 0.0f));
    Check(noMotion.at(9, 9) == 0.4f, "changed pixels without motion keep the new estimate");
    const fusion::Image noStill = fusion::Steady(cur, moved, fusion::Image(w, h, 1.0f), fusion::Image(), fusion::Image());
    Check(std::fabs(noStill.at(9, 9) - (0.4f + fusion::STEADY_ALPHA * 0.2f)) < 1e-6f, "no stillness map is plain steadying");

    // Noise on a still picture: repeated passes of independent noise settle far closer
    // to the truth than STEADY_ALPHA alone does.
    {
        const fusion::Image one(1, 1, 1.0f);
        float plainOut = 0.5f, heldOut = 0.5f;
        double plainVar = 0, heldVar = 0;
        unsigned seed = 12345;
        const int passes = 4000;
        for (int k = 0; k < passes; k++)
        {
            seed = seed * 1664525u + 1013904223u;
            const float raw = 0.5f + (((seed >> 8) & 0xFFFF) / 65535.0f - 0.5f) * 0.2f;
            const fusion::Image c(1, 1, raw);
            plainOut = fusion::Steady(c, fusion::Image(1, 1, plainOut), one).v[0];
            heldOut = fusion::Steady(c, fusion::Image(1, 1, heldOut), one, fusion::Image(1, 1, heldOut), one).v[0];
            if (k >= 100) { plainVar += (plainOut - 0.5) * (plainOut - 0.5); heldVar += (heldOut - 0.5) * (heldOut - 0.5); }
        }
        const double ratio = std::sqrt(heldVar / plainVar);
        std::printf("  still-picture depth noise: held %.2f of plain steadying\n", ratio);
        Check(ratio < 0.5, "holding still parts cuts the noise by more than half");
    }

    // Luma: BT.601 from packed RGBA (R in the low byte).
    const uint32_t px[2] = { 0xFF0000FFu, 0xFF00FF00u };
    const fusion::Image l = fusion::LumaFromRgba(px, 2, 1);
    Check(l.at(0, 0) == std::round(0.299f * 255) && l.at(1, 0) == std::round(0.587f * 255), "luma weights and channel order");
    std::printf("PASS: depth fusion maths\n");
}

// "Delayed to depth" frame choice (frame_timing.h).
static void TestFrameTiming()
{
    // 60 fps frames at t = 0.000, 0.0167, ... 0.1
    std::vector<TimedFrame> h;
    for (int i = 0; i <= 6; i++) h.push_back({ (uint64_t)(100 + i), i / 60.0 });
    const double now = 0.1;
    Check(PickDelayedFrame({}, now, 0.05) == -1, "no history, no frame");
    Check(PickDelayedFrame(h, now, 0.0) == 6, "no delay shows the newest frame");
    Check(PickDelayedFrame(h, now, 0.05) == 3, "50 ms delay shows the newest frame at or before now - 50 ms");
    Check(PickDelayedFrame(h, now, 0.5) == 0, "a delay longer than the history shows the oldest kept frame");
    Check(PickDelayedFrame(h, now, -1.0) == 6, "negative delay is treated as none");

    // History keeps exactly one frame at or before the target, and never exceeds maxKeep.
    Check(DelayedHistoryExcess(h, now, 0.05, 10) == 3, "frames older than the shown one are dropped");
    Check(DelayedHistoryExcess(h, now, 0.0, 10) == 6, "no delay keeps only the newest frame");
    Check(DelayedHistoryExcess(h, now, 0.5, 4) == 3, "at most maxKeep frames are kept");
    Check(DelayedHistoryExcess({ { 1, 0.0 } }, now, 0.0, 4) == 0, "a single frame is never dropped");

    DepthDelayEstimate d;
    d.Update(0.060);
    Check(d.have && std::fabs(d.value - 0.060) < 1e-9, "first delay sample taken as is");
    d.Update(0.160);
    Check(std::fabs(d.value - 0.080) < 1e-9, "delay estimate is smoothed");
    d.Update(-1.0); d.Update(5.0);
    Check(std::fabs(d.value - 0.080) < 1e-9, "invalid delay samples are ignored");
    Check(std::string(FrameTimingName(FrameTiming::Delayed)) == "delayed to depth", "timing names");
    std::printf("PASS: game frame timing\n");
}

static void TestForegroundRefinement()
{
    constexpr int w=196, h=112;
    std::vector<float> depth(w*h,.1f);
    for (int y=35; y<80; ++y) for (int x=50; x<88; ++x) depth[y*w+x]=.85f;
    ForegroundTracker tracker; DepthCrop crop;
    Check(!tracker.Update(depth,w,h,1,crop), "foreground requires persistence");
    Check(!tracker.Update(depth,w,h,1.15,crop), "foreground not acquired early");
    Check(tracker.Update(depth,w,h,1.3,crop), "persistent foreground gets crop");
    Check(crop.size<1 && crop.x>=0 && crop.y>=0 && crop.x+crop.size<=1 && crop.y+crop.size<=1, "crop is magnified and bounded");
    auto blank=std::vector<float>(w*h,.1f);
    Check(!tracker.Update(blank,w,h,1.4,crop), "disappearance clears foreground");
    Check(!tracker.Update(depth,w,h,1.5,crop), "reappearance must reacquire");
    Check(!tracker.Update(std::vector<float>(w*h,.9f),w,h,1.6,crop), "full screen near field is not a useful crop");
    tracker.Reset();
    Check(!tracker.Update(depth,w,h,2,crop), "explicit reset clears persistence");
    tracker.Update(depth,w,h,2.15,crop);
    Check(!tracker.Update(depth,w,h,3,crop), "long capture gap clears persistence");
    ForegroundBudget budget;
    Check(budget.CanRun(1,50,50) && !budget.CanRun(1,150,50), "crop budget rejects predicted stale result");
    budget.Complete(1,.050*1000);
    Check(!budget.CanRun(1.1,20,50) && budget.CanRun(1.3,20,50), "crop budget bounds extra inference frequency");
    budget.Complete(2,100);
    Check(!budget.CanRun(2.3,20,50) && budget.CanRun(2.5,20,50), "costlier crops have longer cooldown");
    const DepthCrop testCrop{.1f,.1f,.7f};
    std::vector<float> base(w*h), local(w*h);
    for (int y=0; y<h; ++y) for (int x=0; x<w; ++x)
    {
        base[y*w+x]=.1f+.8f*(x+.5f)/w;
        local[y*w+x]=3.f*(.1f+.8f*(testCrop.x+(x+.5f)/w*testCrop.size))+2.f;
    }
    const auto original=base;
    Check(FuseForeground(base,local,w,h,testCrop), "relative crop scale/offset aligns to global depth");
    for (size_t i=0;i<base.size();++i) Check(std::abs(base[i]-original[i])<.001f, "scale alignment preserves an agreeing scene");
    for (int y=45;y<55;++y) for (int x=135;x<145;++x) local[y*w+x]+=.2f;
    Check(FuseForeground(base,local,w,h,testCrop), "consistent crop may add localized detail");
    bool changed=false;
    for (size_t i=0;i<base.size();++i)
    {
        changed |= std::abs(base[i]-original[i])>.001f;
        Check(std::isfinite(base[i]) && base[i]>=0 && base[i]<=1 && std::abs(base[i]-original[i])<=.098f, "refinement changes bounded");
        if (original[i]<.35f) Check(base[i]==original[i], "far background remains unchanged");
    }
    Check(changed, "extra pass actually changes foreground detail");
    base=original;
    Check(!FuseForeground(base,std::vector<float>(w*h,1),w,h,testCrop) && base==original, "flat unalignable crop keeps base depth");
    local[0]=std::numeric_limits<float>::quiet_NaN();
    Check(!FuseForeground(base,local,w,h,testCrop) && base==original, "invalid crop does not corrupt base depth");
}

// Curved screen geometry (screen_curve.h): the cylinder and the ray casts that the
// curve shader and its CPU reference (CurvedPixel) share.
static void TestScreenCurve()
{
    Cylinder flat;
    Check(BuildCylinder(5.7f, 3.2f, 3.0f, 0.0f, flat) && !flat.curved, "no curve is a flat screen");
    Cylinder bad;
    Check(!BuildCylinder(0.0f, 3.2f, 3.0f, 1.0f, bad), "a screen with no width is rejected");
    Check(!BuildCylinder(5.7f, 0.0f, 3.0f, 1.0f, bad), "a screen with no height is rejected");
    Check(!BuildCylinder(5.7f, 3.2f, 0.0f, 1.0f, bad), "a screen at no distance is rejected");
    Check(!BuildCylinder(5.7f, 3.2f, 3.0f, -0.5f, bad), "a negative curve is rejected");
    Check(!BuildCylinder(std::numeric_limits<float>::quiet_NaN(), 3.2f, 3.0f, 1.0f, bad), "an invalid width is rejected");

    const float width = 5.7f, height = 3.2f, distance = 3.0f;
    Cylinder cyl;
    Check(BuildCylinder(width, height, distance, 1.0f, cyl) && cyl.curved, "a full curve builds");
    Check(std::fabs(cyl.halfWrap * 2 - kCurveMaxWrap) < 1e-5f, "a full curve uses the maximum wrap");
    Check(std::fabs(cyl.radius * cyl.halfWrap * 2 - width) < 1e-4f, "the arc keeps the width the player chose");

    const float viewer[3] = { 0, 0, distance };
    float tu = 0, tv = 0;
    const float ahead[3] = { 0, 0, -1 };
    Check(CylinderHit(cyl, viewer, ahead, &tu, &tv) && std::fabs(tu - 0.5f) < 1e-5f && std::fabs(tv - 0.5f) < 1e-5f,
        "straight ahead is the middle of the picture");
    Check(!CylinderHit(flat, viewer, ahead, &tu, &tv), "a flat screen is not ray-cast");
    Check(!CylinderHit(cyl, nullptr, ahead, &tu, &tv) && !CylinderHit(cyl, viewer, nullptr, &tu, &tv), "missing rays are rejected");

    // The real edge of the screen: where the arc ends, and nearer than the middle.
    const float edge[3] = { cyl.radius * std::sin(cyl.halfWrap * 0.999f), 0, cyl.radius * (1 - std::cos(cyl.halfWrap * 0.999f)) };
    Check(edge[2] > 0.5f, "the edges come well towards the viewer");
    const float toEdge[3] = { edge[0] - viewer[0], edge[1] - viewer[1], edge[2] - viewer[2] };
    Check(CylinderHit(cyl, viewer, toEdge, &tu, &tv) && std::fabs(tu - 0.9995f) < 1e-3f && std::fabs(tv - 0.5f) < 1e-4f,
        "aiming at the right-hand edge lands on the right-hand edge of the picture");
    const float pastEdge[3] = { cyl.radius * std::sin(cyl.halfWrap * 1.01f) - viewer[0], 0,
                                cyl.radius * (1 - std::cos(cyl.halfWrap * 1.01f)) - viewer[2] };
    Check(!CylinderHit(cyl, viewer, pastEdge, &tu, &tv), "just past the edge misses the screen");
    // Where a flat screen's edge was, a curved one still has picture: it wraps round.
    const float flatEdge[3] = { width * 0.5f, 0, -distance };
    Check(CylinderHit(cyl, viewer, flatEdge, &tu, &tv) && tu < 0.97f, "the curved screen reaches further round than the flat one");
    const float top[3] = { 0, height * 0.5f * 0.999f, -distance };
    Check(CylinderHit(cyl, viewer, top, &tu, &tv) && tv < 0.001f && tv >= 0, "aiming at the top of the middle lands on the top row");
    const float above[3] = { 0, height * 0.5f * 1.01f, -distance };
    Check(!CylinderHit(cyl, viewer, above, &tu, &tv), "above the screen misses it");
    // From one eye the middle of the picture is still where it should be.
    const float leftEye[3] = { -0.032f, 0, distance };
    const float toMiddle[3] = { 0.032f, 0, -distance };
    Check(CylinderHit(cyl, leftEye, toMiddle, &tu, &tv) && std::fabs(tu - 0.5f) < 1e-5f, "either eye sees the middle at the middle");

    // A very gentle curve has an enormous radius; the stable quadratic keeps it exact.
    Cylinder gentle;
    Check(BuildCylinder(width, height, distance, 0.01f, gentle) && gentle.curved && gentle.radius > 300, "a gentle curve has a huge radius");
    Check(CylinderHit(gentle, viewer, ahead, &tu, &tv) && std::fabs(tu - 0.5f) < 1e-4f && std::fabs(tv - 0.5f) < 1e-4f,
        "a gentle curve keeps its precision");
    const float nearFlatEdge[3] = { width * 0.5f * 0.99f, 0, -distance };
    Check(CylinderHit(gentle, viewer, nearFlatEdge, &tu, &tv) && std::fabs(tu - 0.995f) < 2e-3f, "a gentle curve is nearly flat");

    // A wide screen very close by would wrap past the viewer's head.
    Cylinder clamped;
    Check(BuildCylinder(10.0f, 5.6f, 1.0f, 1.0f, clamped) && clamped.curved, "a wide close screen still curves");
    Check(clamped.halfWrap * 2 < kCurveMaxWrap, "the wrap is reduced when the edges would come too close");
    Check(CurveSag(10.0f, clamped.halfWrap * 2) <= 1.0f * (1.0f - kCurveMinDepthFraction) + 1e-4f, "the edges stay in front of the viewer");

    // The pass: rays from an eye looking straight at the screen, and the glow behind.
    CurveConstants c{};
    c.ew = 64; c.eh = 48;
    c.radius = cyl.radius; c.halfWrap = cyl.halfWrap; c.halfWidth = cyl.halfWidth; c.halfHeight = cyl.halfHeight;
    c.glowOn = 1; c.glowHalfW = width; c.glowHalfH = height; c.glowRadius = cyl.radius + kAmbiBehind;
    c.world[0] = 0.1f; c.world[1] = 0.2f; c.world[2] = 0.3f;
    for (int e = 0; e < 2; e++)
    {
        CurveEye& v = c.eye[e];
        v.origin[0] = e == 0 ? -0.032f : 0.032f; v.origin[2] = distance;
        v.row0[0] = 1; v.row1[1] = 1; v.row2[2] = 1;
        v.tanL = -1.5f; v.tanR = 1.5f; v.tanU = 1.2f; v.tanD = -1.2f;
    }
    float o[3], d[3];
    CurveRay(c, 0, 32, 24, o, d);
    Check(std::fabs(d[0]) < 1e-6f && std::fabs(d[1]) < 1e-6f && d[2] == -1.0f && o[0] == -0.032f, "the middle pixel looks straight ahead from the eye");
    CurveRay(c, 0, 0, 0, o, d);
    Check(std::fabs(d[0] + 1.5f) < 1e-6f && std::fabs(d[1] - 1.2f) < 1e-6f, "the top-left pixel looks up and to the left");

    // The glow wraps round with the screen: past the screen's edge, on a cylinder just
    // behind it, lined up in the screen's own arc metres.
    float gu = 0, gv = 0;
    const float beyond = cyl.halfWrap + 0.5f * (c.glowHalfW - cyl.halfWidth) / cyl.radius;     // halfway into the glow sideways
    const float glowPoint[3] = { c.glowRadius * std::sin(beyond), 0, cyl.radius - c.glowRadius * std::cos(beyond) };
    const float toGlow[3] = { glowPoint[0] - viewer[0], glowPoint[1] - viewer[1], glowPoint[2] - viewer[2] };
    Check(!CylinderHit(cyl, viewer, toGlow, &tu, &tv), "beside the curved screen is not the screen");
    Check(GlowHit(c, viewer, toGlow, &gu, &gv) && std::fabs(gu - (cyl.radius * beyond / (2 * c.glowHalfW) + 0.5f)) < 1e-4f &&
        std::fabs(gv - 0.5f) < 1e-4f, "beside the curved screen the glow follows the curve");
    Check(glowPoint[2] > 0.5f, "the glow beside the screen curves towards the viewer with it");
    const float straightBack[3] = { 0, 0, -1 };
    Check(GlowHit(c, viewer, straightBack, &gu, &gv) && std::fabs(gu - 0.5f) < 1e-5f, "the glow runs behind the whole screen");
    CurveConstants dark = c;
    dark.glowOn = 0;
    Check(!GlowHit(dark, viewer, toGlow, &gu, &gv), "no glow when the ambilight is off");

    std::vector<unsigned char> picture(8 * 8 * 4, 0), glowPixels(4 * 4 * 4, 0);
    for (size_t i = 0; i < picture.size(); i += 4) { picture[i] = 200; picture[i + 1] = 100; picture[i + 2] = 50; picture[i + 3] = 255; }
    for (size_t i = 0; i < glowPixels.size(); i += 4) { glowPixels[i + 2] = 80; glowPixels[i + 3] = 80; }
    RgbaImage pic{ picture.data(), 8, 8, 32 }, glowImg{ glowPixels.data(), 4, 4, 16 };
    float rgb[3];
    Check(CurvedPixel(c, 0, 32, 24, cyl, pic, &glowImg, rgb) && std::fabs(rgb[0] - 200 / 255.0f) < 1e-5f && std::fabs(rgb[2] - 50 / 255.0f) < 1e-5f,
        "the middle of the eye shows the picture");
    // Pixel (2, 24) looks well beside the screen, into the glow: premultiplied glow
    // over the world colour, blended in linear light as the compositor does.
    const float a80 = 80 / 255.0f;
    Check(CurvedPixel(c, 0, 2, 24, cyl, pic, &glowImg, rgb) &&
        std::fabs(rgb[0] - LinearToSrgb(SrgbToLinear(0.1f) * (1 - a80))) < 1e-5f &&
        std::fabs(rgb[2] - LinearToSrgb(SrgbToLinear(a80) + SrgbToLinear(0.3f) * (1 - a80))) < 1e-5f,
        "beside the screen the glow lies over the world colour, in linear light");
    CurveConstants stored = c;
    stored.linearBlend = 0;
    Check(CurvedPixel(stored, 0, 2, 24, cyl, pic, &glowImg, rgb) && std::fabs(rgb[0] - 0.1f * (1 - a80)) < 1e-5f &&
        std::fabs(rgb[2] - (a80 + 0.3f * (1 - a80))) < 1e-5f, "a plain UNORM swapchain blends the stored values");
    // A glow the colour of the world, premultiplied in linear light, disappears into
    // it - the review's case: premultiplied in encoded values it made a dark ring.
    {
        const float w = 74 / 255.0f, alpha = 128 / 255.0f;
        const unsigned char same = (unsigned char)lroundf(LinearToSrgb(SrgbToLinear(w) * alpha) * 255.0f);
        std::vector<unsigned char> sameGlow(4 * 4 * 4);
        for (size_t i = 0; i < sameGlow.size(); i += 4) { sameGlow[i] = sameGlow[i + 1] = sameGlow[i + 2] = same; sameGlow[i + 3] = 128; }
        RgbaImage sameImg{ sameGlow.data(), 4, 4, 16 };
        CurveConstants grey = c;
        grey.world[0] = grey.world[1] = grey.world[2] = w;
        float over[3];
        Check(CurveSampleColour(grey, 1, 0.5f, 0.5f, pic, &sameImg, over) && std::fabs(over[0] - w) < 2.0f / 255.0f,
            "a glow the colour of the world blends into it without a ring");
    }
    Check(CurvedPixel(c, 0, 32, 0, cyl, pic, &glowImg, rgb) && rgb[0] == 0.1f && rgb[1] == 0.2f && rgb[2] == 0.3f,
        "above the glow is the world colour");
    Check(CurvedPixel(dark, 0, 2, 24, cyl, pic, nullptr, rgb) && rgb[0] == 0.1f && rgb[2] == 0.3f, "with no glow the surround is the world colour");
    Check(!CurvedPixel(c, 2, 0, 0, cyl, pic, &glowImg, rgb) && !CurvedPixel(c, 0, 64, 0, cyl, pic, &glowImg, rgb), "pixels outside the eyes are rejected");
    // Along the middle row, from the picture to the glow, there is an outline pixel
    // that mixes the two - the smooth edge the four samples are for.
    bool mixed = false;
    for (int x = 32; x < 64; x++)
        if (CurvedPixel(c, 0, x, 24, cyl, pic, &glowImg, rgb) && rgb[0] > 0.1f && rgb[0] < 200 / 255.0f - 0.01f) mixed = true;
    Check(mixed, "the screen's outline is smoothed");

    // Ambilight: a picture whose left edge is red at the top and blue at the bottom,
    // and white elsewhere.
    const int sw = 64, sh = 36;
    std::vector<unsigned char> source((size_t)sw * sh * 4, 255);
    for (int y = 0; y < sh; y++)
        for (int x = 0; x < 8; x++)
        {
            unsigned char* q = source.data() + ((size_t)y * sw + x) * 4;
            q[0] = y < sh / 2 ? 255 : 0; q[1] = 0; q[2] = y < sh / 2 ? 0 : 255;
        }
    AmbiConstants a{};
    AmbiRingPoint point;
    float rgba[4] = { 0, 0, 0, 0 };
    Check(!AmbiConstantsUsable(a) && !BuildRingPoint(a, source.data(), sw * 4, 0, point), "the glow needs a size");
    a.gw = 128; a.gh = 96; a.srcW = sw; a.srcH = sh;
    a.screenW = 4.0f; a.screenH = 2.25f; a.marginM = kAmbiMargin * a.screenW;
    a.rectW = a.screenW + 2 * a.marginM; a.rectH = a.screenH + 2 * a.marginM;
    a.intensity = 0.85f; a.soft = kAmbiSoft * a.screenW; a.bezel = kAmbiBezel; a.ringN = kAmbiRing;
    Check(AmbiConstantsUsable(a), "usable glow constants");
    Check(!BuildRingPoint(a, nullptr, sw * 4, 0, point) && !BuildRingPoint(a, source.data(), 4, 0, point) &&
          !BuildRingPoint(a, source.data(), sw * 4, kAmbiRing, point), "bad ring inputs are rejected");
    AmbiConstants tooMany = a;
    tooMany.ringN = kAmbiRingMax + 1;
    Check(!AmbiConstantsUsable(tooMany), "the ring cannot outgrow the shader's shared copy");
    std::vector<AmbiRingPoint> ring(kAmbiRing);
    for (int i = 0; i < kAmbiRing; i++) Check(BuildRingPoint(a, source.data(), sw * 4, (uint32_t)i, ring[i]), "ring point");
    Check(ring[0].y == 0.5f * a.screenH && ring[0].x < -0.5f * a.screenW + 0.1f, "the ring starts at the top-left corner");
    // Ring points on the left edge see red above the middle, blue below.
    bool leftRed = false, leftBlue = false;
    for (const auto& r : ring)
        if (r.x == -0.5f * a.screenW)
        {
            if (r.y > 0.3f && r.rgb[0] > 0.9f && r.rgb[2] < 0.1f) leftRed = true;
            if (r.y < -0.3f && r.rgb[2] > 0.9f && r.rgb[0] < 0.1f) leftBlue = true;
        }
    Check(leftRed && leftBlue, "the ring samples the picture just inside each edge");
    Check(!AmbilightPixel(a, nullptr, 0, 0, rgba) && !AmbilightPixel(a, ring.data(), 128, 0, rgba), "bad glow inputs are rejected");
    Check(AmbilightPixel(a, ring.data(), 64, 48, rgba) && rgba[3] == 0, "behind the screen there is no glow");
    // Left of the screen, above and below the middle: red and blue, and softer (more
    // mixed) further out than close in.
    auto glowAtWith = [&](const AmbiConstants& k, float mx, float my, float out[4])
    {
        const int gx = (int)((mx / k.rectW + 0.5f) * (float)k.gw), gy = (int)((0.5f - my / k.rectH) * (float)k.gh);
        return AmbilightPixel(k, ring.data(), gx, gy, out);
    };
    auto glowAt = [&](float mx, float my, float out[4]) { return glowAtWith(a, mx, my, out); };
    float nearTop[4], farTop[4], nearBottom[4];
    Check(glowAt(-0.5f * a.screenW - 0.15f, 0.7f, nearTop) && glowAt(-0.5f * a.screenW - 0.75f, 0.7f, farTop) &&
          glowAt(-0.5f * a.screenW - 0.15f, -0.7f, nearBottom), "glow beside the screen");
    Check(nearTop[0] > 2 * nearTop[2] && nearBottom[2] > 2 * nearBottom[0], "next to the edge the glow takes the local colour");
    // Colour = the stored value back in linear light, divided by alpha.
    auto hue = [](const float g[4], int ch) { return SrgbToLinear(g[ch]) / g[3]; };
    Check(hue(farTop, 0) < hue(nearTop, 0) && hue(farTop, 2) > hue(nearTop, 2), "further out it blends more of the border: softer");
    Check(nearTop[3] > farTop[3] && nearTop[3] <= 0.85f, "brightness falls off, never above the strength");
    for (int ch = 0; ch < 3; ch++)
        Check(SrgbToLinear(nearTop[ch]) <= nearTop[3] + 1e-6f, "the colour is premultiplied by its own alpha, in linear light");
    AmbiConstants encoded = a;
    encoded.linearBlend = 0;
    float plain[4];
    Check(glowAtWith(encoded, -0.5f * a.screenW - 0.15f, 0.7f, plain) &&
          std::fabs(plain[0] - LinearToSrgb(SrgbToLinear(plain[0] / plain[3]) * plain[3])) > 1e-3f &&
          std::fabs(LinearToSrgb(SrgbToLinear(plain[0] / plain[3]) * plain[3]) - nearTop[0]) < 1e-5f,
        "a plain UNORM swapchain premultiplies the stored colour, an sRGB one premultiplies in linear light");
    // Strength scales brightness only.
    AmbiConstants dim = a;
    dim.intensity = 0.3f;
    float dimTop[4];
    Check(AmbilightPixel(dim, ring.data(), (int)((((-0.5f * a.screenW - 0.15f) / a.rectW) + 0.5f) * (float)a.gw),
                         (int)((0.5f - 0.7f / a.rectH) * (float)a.gh), dimTop) &&
          std::fabs(dimTop[3] / nearTop[3] - 0.3f / 0.85f) < 1e-4f &&
          std::fabs(hue(dimTop, 0) - hue(nearTop, 0)) < 1e-4f, "the strength dims the glow without changing its colour");
    // The bezel: dark right against the screen, bright a little further out.
    float touching[4], clear[4];
    Check(glowAt(-0.5f * a.screenW - 0.01f, 0.0f, touching) && glowAt(-0.5f * a.screenW - 0.2f, 0.0f, clear), "glow either side of the bezel");
    Check(touching[3] < 0.25f * clear[3], "right next to the screen the glow is dark");
    std::vector<unsigned char> texture((size_t)a.gw * a.gh * 4);
    Check(AmbilightReference(a, source.data(), sw * 4, texture.data(), (int)a.gw * 4), "the whole glow");
    Check(!AmbilightReference(a, source.data(), sw * 4, texture.data(), 4), "a short output pitch is rejected");
}


// The form factor (times pi) from (p, n) to a quad, by brute force: the quad cut into
// k x k pieces, each cos cos A / r^2. The exact reference for RoomLambertQuad.
static double BruteG(const float p[3], const float n[3], const float c[4][4], const float nq[3], int k)
{
    double sum = 0;
    for (int a = 0; a < k; a++)
        for (int b = 0; b < k; b++)
        {
            const double fu = (a + 0.5) / k, fv = (b + 0.5) / k;
            double q[3];
            for (int i = 0; i < 3; i++)
                q[i] = c[0][i] + fu * (c[1][i] - c[0][i]) + fv * (c[3][i] - c[0][i]);
            const double v[3] = { q[0] - p[0], q[1] - p[1], q[2] - p[2] };
            const double r2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2], r = std::sqrt(r2);
            const double cp = (n[0] * v[0] + n[1] * v[1] + n[2] * v[2]) / r, cq = -(nq[0] * v[0] + nq[1] * v[1] + nq[2] * v[2]) / r;
            if (cp <= 0 || cq <= 0) continue;
            double e1[3], e2[3];
            for (int i = 0; i < 3; i++) { e1[i] = c[1][i] - c[0][i]; e2[i] = c[3][i] - c[0][i]; }
            const double cx = e1[1] * e2[2] - e1[2] * e2[1], cy = e1[2] * e2[0] - e1[0] * e2[2], cz = e1[0] * e2[1] - e1[1] * e2[0];
            const double dA = std::sqrt(cx * cx + cy * cy + cz * cz) / (k * k);
            sum += cp * cq * dA / r2;
        }
    return sum;
}

static void Quad(RoomEmitter& e, const float c[4][3], const float n[3]) { RoomSetQuad(e, c, n); }

// Point-to-rectangle form factor for a point on the axis of a parallel rectangle
// (closed form), times pi: the golden value for the back wall's middle.
static double ParallelG(double halfW, double halfH, double d)
{
    const double a = halfW / d, b = halfH / d;
    const double F = (2.0 / 3.14159265358979) * (a / std::sqrt(1 + a * a) * std::atan(b / std::sqrt(1 + a * a)) +
                                                  b / std::sqrt(1 + b * b) * std::atan(a / std::sqrt(1 + b * b)));
    return 3.14159265358979 * F;
}

// The GPU self-test's head, turned yawDeg right and then pitched pitchDeg up (xrapp5.cpp
// YawPitch), as the rows of its rotation (QuatRows); the self-test's screen is unrotated.
static void YawPitchRows(float yawDeg, float pitchDeg, CurveEye& v)
{
    const float yaw = -yawDeg * kRoomPi / 180.0f, pitch = pitchDeg * kRoomPi / 180.0f;
    const float sy = std::sin(0.5f * yaw), cy = std::cos(0.5f * yaw), sp = std::sin(0.5f * pitch), cp = std::cos(0.5f * pitch);
    const float x = cy * sp, y = sy * cp, z = -sy * sp, w = cy * cp;
    v.row0[0] = 1 - 2 * (y * y + z * z); v.row0[1] = 2 * (x * y - z * w);     v.row0[2] = 2 * (x * z + y * w);     v.row0[3] = 0;
    v.row1[0] = 2 * (x * y + z * w);     v.row1[1] = 1 - 2 * (x * x + z * z); v.row1[2] = 2 * (y * z - x * w);     v.row1[3] = 0;
    v.row2[0] = 2 * (x * z - y * w);     v.row2[1] = 2 * (y * z + x * w);     v.row2[2] = 1 - 2 * (x * x + y * y); v.row2[3] = 0;
}

static void TestRoom()
{
    // ---- geometry: the default screen, flat
    RoomInputs in;
    in.W = 5.7f; in.H = 5.7f * 9.0f / 16.0f; in.eye[2] = 3.0f;
    Room room;
    Check(BuildRoom(in, room) && room.valid && !room.curved, "the default room builds");
    Check(std::fabs(2 * room.X - 9.35f) < 0.01f && std::fabs(room.yC - room.yF - 4.66f) < 0.01f && std::fabs(room.zB + room.g - 4.52f) < 0.01f,
        "the default room is 9.35 x 4.66 x 4.52 m");
    Check(room.yF <= -0.5f * in.H - kRoomFloorBelowScreen + 1e-5f && room.yC >= 0.5f * in.H + room.margin - 1e-5f,
        "the floor is below the screen and the whole glow fits under the ceiling");
    Check(room.X - 0.5f * in.W >= room.margin, "the whole glow fits between the side walls");
    Check(RoomInside(room, in.eye) && room.X - std::fabs(in.eye[0]) >= kRoomSideClearance, "the viewer is inside, clear of the walls");
    Check(!room.floorTracked, "no tracked floor: the seated guess");
    RoomInputs tracked = in;
    tracked.floorY = -1.2f;
    Room withFloor;
    Check(BuildRoom(tracked, withFloor) && withFloor.floorTracked && withFloor.yF <= -1.2f, "a tracked floor is used, never above the screen's bottom");
    Check(withFloor.floorWanted == -1.2f && withFloor.yF < withFloor.floorWanted - 0.5f,
        "the default screen reaches below a seated floor: the room's floor is lowered, and the floor that was wanted is kept for the log");
    tracked.floorY = -2.0f;
    Check(BuildRoom(tracked, withFloor) && withFloor.floorTracked && withFloor.yF == -2.0f && withFloor.floorWanted == -2.0f,
        "a standing floor below the screen is used as it is");
    tracked.floorY = -1.2f;
    tracked.floorY = -5.0f;
    Check(BuildRoom(tracked, withFloor) && !withFloor.floorTracked, "an implausible tracked floor falls back to the seated guess");
    RoomInputs offset = in;
    offset.eye[0] = 3.0f;
    Room wide;
    Check(BuildRoom(offset, wide) && RoomInside(wide, offset.eye) && wide.X >= 4.0f, "a 3 m sideways offset keeps the viewer inside");
    RoomInputs behind = in;
    behind.eye[2] = -1.0f;
    Room none;
    Check(!BuildRoom(behind, none), "a viewer behind the screen has no room");
    RoomInputs bad = in;
    bad.W = 0;
    Check(!BuildRoom(bad, none), "a screen with no width has no room");

    // ---- geometry: the default screen at 100% curve
    RoomInputs curvedIn = in;
    Check(BuildCylinder(in.W, in.H, 3.0f, 1.0f, curvedIn.cyl), "cylinder");
    Room curved;
    Check(BuildRoom(curvedIn, curved) && curved.curved && !curved.phiReduced, "the curved room builds with the full arc");
    Check(std::fabs(curved.phiA - (0.5f * in.W + curved.margin) / curved.R) < 1e-5f, "the front's arc reaches as far as the glow");
    Check(std::fabs(FrontDepth(curved, 0.0f) + curved.g) < 1e-5f, "the front sits kAmbiBehind behind the screen's middle");
    {
        const float e = 1e-3f;
        const float left = FrontDepth(curved, curved.xa - e), at = FrontDepth(curved, curved.xa), right = FrontDepth(curved, curved.xa + e);
        Check(std::fabs(at - curved.za) < 1e-4f, "the arc ends where the wing starts");
        Check(std::fabs((at - left) / e - (right - at) / e) < 2e-2f, "the arc turns into the wing smoothly (C1)");
    }
    Check(std::fabs(FrontS(curved, curved.xa) - curved.R * curved.phiA) < 1e-3f, "the front's chart is the glow's arc metres");
    {
        float x, z, nx, nz;
        FrontPoint(curved, FrontS(curved, 2.0f), &x, &z, &nx, &nz);
        Check(std::fabs(x - 2.0f) < 1e-3f && std::fabs(z - FrontDepth(curved, 2.0f)) < 1e-3f, "FrontPoint inverts FrontS on the arc");
        FrontPoint(curved, FrontS(curved, 4.5f), &x, &z, &nx, &nz);
        Check(std::fabs(x - 4.5f) < 1e-3f && std::fabs(z - FrontDepth(curved, 4.5f)) < 1e-3f, "FrontPoint inverts FrontS on a wing");
    }
    RoomInputs smallIn;
    smallIn.W = 1.0f; smallIn.H = 0.5625f; smallIn.eye[0] = 3.0f; smallIn.eye[2] = 1.0f;
    Check(BuildCylinder(1.0f, 0.5625f, 1.0f, 1.0f, smallIn.cyl), "small cylinder");
    Room closeRoom;
    Check(BuildRoom(smallIn, closeRoom) && closeRoom.phiReduced && RoomInside(closeRoom, smallIn.eye), "a small, close, curved screen shortens the arc and keeps the viewer inside");
    Check(std::fmax(FrontDepth(closeRoom, 2.5f), FrontDepth(closeRoom, 3.5f)) <= 1.0f - kRoomFrontClearance + 1e-4f, "the curved front stays half a metre in front of the viewer");
    RoomInputs gentleIn = in;
    Check(BuildCylinder(in.W, in.H, 3.0f, 0.01f, gentleIn.cyl), "gentle cylinder");
    Room gentle;
    Check(BuildRoom(gentleIn, gentle) && std::fabs(FrontDepth(gentle, gentle.X) + gentle.g) < 0.05f, "a 1% curve is nearly flat");

    // ---- rays
    RoomHit hit;
    const float ahead[3] = { 0, 0, -1 }, down[3] = { 0, -1, 0 }, up[3] = { 0, 1, 0 }, leftd[3] = { -1, 0, 0 }, rightd[3] = { 1, 0, 0 }, back[3] = { 0, 0, 1 };
    Check(RoomExit(room, in.eye, ahead, hit) && hit.face == kFaceFront && std::fabs(hit.u - 0.5f) < 1e-5f && std::fabs(hit.s) < 1e-5f, "straight ahead is the front wall's middle");
    Check(RoomExit(room, in.eye, down, hit) && hit.face == kFaceFloor, "down is the floor");
    Check(RoomExit(room, in.eye, up, hit) && hit.face == kFaceCeiling, "up is the ceiling");
    Check(RoomExit(room, in.eye, leftd, hit) && hit.face == kFaceLeft, "left is the left wall");
    Check(RoomExit(room, in.eye, rightd, hit) && hit.face == kFaceRight, "right is the right wall");
    Check(RoomExit(room, in.eye, back, hit) && hit.face == kFaceBack && std::fabs(hit.t - (room.zB - in.eye[2])) < 1e-4f, "behind is the back wall");
    const float outside[3] = { 0, 0, 20 };
    Check(!RoomExit(room, outside, ahead, hit), "a ray from outside the room has no exit");
    const float toWing[3] = { 4.5f, 0, curved.za + (4.5f - curved.xa) * curved.sinA / curved.cosA - 3.0f };
    Check(RoomExit(curved, in.eye, toWing, hit) && hit.face == kFaceFront && hit.s > curved.R * curved.phiA, "towards a wing is the front wall, past the arc");
    Check(RoomExit(curved, in.eye, ahead, hit) && hit.face == kFaceFront && std::fabs(hit.s) < 1e-4f, "a curved room's front middle");
    {
        // Seeded random rays: every exit lies on its face and inside the room's box.
        uint32_t seed = 12345;
        auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return (float)((seed >> 8) & 0xFFFF) / 65535.0f * 2.0f - 1.0f; };
        int onFace = 0;
        const Room* rooms[2] = { &room, &curved };
        for (const Room* r : rooms)
            for (int i = 0; i < 1000; i++)
            {
                const float d[3] = { rnd(), rnd(), rnd() };
                if (!RoomExit(*r, in.eye, d, hit)) continue;
                const float q[3] = { in.eye[0] + hit.t * d[0], in.eye[1] + hit.t * d[1], in.eye[2] + hit.t * d[2] };
                float fp[3], fn[3];
                RoomFacePoint(*r, hit.face, hit.u, hit.v, fp, fn);
                const float err = std::fabs(fp[0] - q[0]) + std::fabs(fp[1] - q[1]) + std::fabs(fp[2] - q[2]);
                const float mid[3] = { 0.5f * (in.eye[0] + q[0]), 0.5f * (in.eye[1] + q[1]), 0.5f * (in.eye[2] + q[2]) };
                if (err < 2e-3f && hit.u >= -1e-4f && hit.u <= 1 + 1e-4f && hit.v >= -1e-4f && hit.v <= 1 + 1e-4f && RoomInside(*r, mid)) onFace++;
            }
        Check(onFace == 2000, "2,000 random rays each leave through a face, at its chart coordinates");
    }

    // ---- form factors
    {
        const float c[4][3] = { { -0.5f, 0.5f, 0 }, { 0.5f, 0.5f, 0 }, { 0.5f, -0.5f, 0 }, { -0.5f, -0.5f, 0 } };
        const float nq[3] = { 0, 0, 1 };
        RoomEmitter e;
        Quad(e, c, nq);
        Check(std::fabs(e.c[0][3] - 1.0f) < 1e-6f && std::fabs(e.c[1][3] - 2.0f) < 1e-6f, "a unit quad's area and squared diagonal");
        struct Case { float p[3], n[3]; const char* what; };
        const Case cases[] = {
            { { 0, 0, 1 }, { 0, 0, -1 }, "facing, 1 m" },
            { { 0.3f, -0.2f, 0.4f }, { 0, 0, -1 }, "facing, close and off-centre" },
            { { 0, -0.8f, 0.6f }, { 0, 1, 0 }, "perpendicular (a floor point under a wall)" },
            { { 0.9f, 0.1f, 0.3f }, { -1, 0, 0 }, "perpendicular, beside the corner" },
            { { 0.2f, 0.1f, 0.05f }, { 0, 0, -1 }, "very close" },
        };
        for (const Case& k : cases)
        {
            const double brute = BruteG(k.p, k.n, e.c, nq, 600);
            const float exact = RoomLambertQuad(k.p, k.n, e.c);
            Check(std::fabs(exact - brute) <= 0.005 * brute + 1e-6, k.what);
        }
        const float onAxis[3] = { 0, 0, 2.0f * std::sqrt(2.0f) }, facing[3] = { 0, 0, -1 };
        Check(std::fabs(RoomFormFactor(onAxis, facing, e) - RoomLambertQuad(onAxis, facing, e.c)) < 0.03f * RoomLambertQuad(onAxis, facing, e.c),
            "the disk formula is within 3% of the exact one where it takes over");
        const float behindIt[3] = { 0, 0, -1 }, sideways[3] = { 2, 0, 0 };
        Check(RoomFormFactor(behindIt, nq, e) == 0 && RoomFormFactor(sideways, facing, e) == 0, "nothing from behind, nothing edge-on");
        const float big[4][3] = { { -500, 500, 0 }, { 500, 500, 0 }, { 500, -500, 0 }, { -500, -500, 0 } };
        RoomEmitter huge;
        Quad(huge, big, nq);
        const float nearIt[3] = { 0, 0, 0.01f };
        Check(std::fabs(RoomFormFactor(nearIt, facing, huge) - kRoomPi) < 0.01f * kRoomPi, "a huge emitter gives pi (the whole hemisphere)");
        // Golden: the back wall's middle, 4.5 m from the default screen as one quad.
        const float hw = 2.85f, hh = 1.6031f;
        const float scr[4][3] = { { -hw, hh, 0 }, { hw, hh, 0 }, { hw, -hh, 0 }, { -hw, -hh, 0 } };
        RoomEmitter screen;
        Quad(screen, scr, nq);
        const float wall[3] = { 0, 0, 4.5f };
        Check(std::fabs(RoomLambertQuad(wall, facing, screen.c) - ParallelG(hw, hh, 4.5)) < 1e-4, "the back wall's middle matches the closed form");
        // Reciprocity: A1 G(1->2) = A2 G(2->1) for two small patches.
        const float a2[4][3] = { { 1, -0.8f, 0.6f }, { 1.1f, -0.8f, 0.6f }, { 1.1f, -0.8f, 0.7f }, { 1, -0.8f, 0.7f } };
        const float up2[3] = { 0, 1, 0 };
        RoomEmitter floorPatch;
        Quad(floorPatch, a2, up2);
        // Both small against their distance, so each centre stands for its patch.
        const float tinyQ[4][3] = { { -0.05f, 0.05f, 0 }, { 0.05f, 0.05f, 0 }, { 0.05f, -0.05f, 0 }, { -0.05f, -0.05f, 0 } };
        RoomEmitter tiny;
        Quad(tiny, tinyQ, nq);
        const float pc[3] = { 1.05f, -0.8f, 0.65f }, qc[3] = { 0, 0, 0 };
        const double g12 = floorPatch.c[0][3] * RoomLambertQuad(pc, up2, tiny.c);
        const double g21 = tiny.c[0][3] * RoomLambertQuad(qc, nq, floorPatch.c);
        Check(g12 > 0 && std::fabs(g12 - g21) < 0.03 * g12, "reciprocity");
    }

    // ---- emitters and light, the flat default room
    const int glowW = 256, glowH = 178;
    const float glowHalfW = 0.5f * in.W + room.margin, glowHalfH = 0.5f * in.H + room.margin;
    const RoomEmitterLayout layout = RoomLayout(in.W, in.H, glowW, glowH);
    Check(layout.gridX == 16 && layout.gridY == 9 && layout.count() <= kRoomMaxEmitters, "16 x 9 screen patches and the glow's blocks");
    std::vector<RoomEmitter> em;
    Check(BuildRoomEmitters(room, in.cyl, in.W, in.H, glowHalfW, glowHalfH, layout, em), "emitters build");
    float screenArea = 0;
    int glowActive = 0;
    for (int i = 0; i < layout.gridX * layout.gridY; i++) screenArea += em[i].c[0][3];
    for (size_t i = (size_t)layout.gridX * layout.gridY; i < (size_t)layout.lampIndex(); i++) glowActive += em[i].n[3] != 0;
    Check(std::fabs(screenArea - in.W * in.H) < 1e-2f, "the patches cover the screen exactly");
    Check(glowActive > 200 && glowActive < layout.blocksX * layout.blocksY, "glow blocks inside the screen or the floor are skipped");
    float table[256];
    RoomDecodeTable(table);
    Check(table[0] == 0 && std::fabs(table[255] - 1.0f) < 1e-6f && std::fabs(table[128] - SrgbToLinear(128 / 255.0f)) < 1e-7f, "the decode table");
    {
        float simple[3] = { 0, 0, 0 }, grouped[3];
        for (int k = 0; k < 1000; k++) simple[0] += (float)(k % 7);
        RoomGroupSum(1000, [](int k, float v[3]) { v[0] = (float)(k % 7); v[1] = v[2] = 0; }, grouped);
        Check(std::fabs(grouped[0] - simple[0]) < 1e-3f, "the group sum adds everything once");
    }
    // A white picture, glow off, black world: energy balance and the golden value.
    const int sw = 192, sh = 108;
    std::vector<unsigned char> white((size_t)sw * sh * 4, 255), black((size_t)sw * sh * 4, 0), glowTex((size_t)glowW * glowH * 4, 0);
    for (size_t i = 3; i < black.size(); i += 4) black[i] = 255;
    std::vector<RoomEmitter> lit = em;
    Check(RoomEmitRadiance(layout, white.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 1.0f, table, lit), "emit white");
    Check(std::fabs(lit[0].L[0] - 1.0f) < 1e-6f && lit[layout.gridX * layout.gridY].L[0] == 0, "a white patch is radiance 1; the glow is off");
    RoomShading shade = MakeRoomShading(room, 50, 0, in.W * in.H);
    Check(std::fabs(shade.rhoWall - 0.3f) < 1e-6f && std::fabs(shade.rhoFloor - 0.18f) < 1e-6f && shade.rhoBar > 0 && shade.rhoBar < 0.3f, "albedos at Room 50%");
    RoomShading noBounce = shade;
    noBounce.rhoBar = 0;
    {
        double received = 0, emitted = kRoomPi * in.W * in.H;
        for (int f = 0; f < kRoomFaces; f++)
        {
            const double texelArea = RoomArea(room, f) / (double)(kRoomLightmap * kRoomLightmap);
            for (int j = 0; j < kRoomLightmap; j++)
                for (int i = 0; i < kRoomLightmap; i++)
                {
                    float L[3];
                    RoomTexel(room, noBounce, lit, f, i, j, L);
                    const float rho = f == kFaceFloor ? noBounce.rhoFloor : (f == kFaceCeiling ? noBounce.rhoCeiling : noBounce.rhoWall);
                    received += (double)L[0] * kRoomPi / rho * texelArea;       // E = L pi / rho
                }
        }
        Check(std::fabs(received / emitted - 1.0) < 0.03, "energy: all the screen's light lands on the room (within 3%)");
        // The back wall's middle, on the screen's axis: the 144 patches together
        // against the closed form for the whole screen.
        const float onAxis[3] = { 0, 0, room.zB }, facing[3] = { 0, 0, -1 };
        double sumG = 0;
        for (int i = 0; i < layout.gridX * layout.gridY; i++) sumG += RoomFormFactor(onAxis, facing, lit[i]);
        const double golden = ParallelG(0.5 * in.W, 0.5 * in.H, room.zB);
        Check(std::fabs(sumG - golden) < 0.02 * golden, "the back wall's middle is lit as the closed form says");
    }
    {
        std::vector<RoomEmitter> dark = em;
        RoomEmitRadiance(layout, black.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 1.0f, table, dark);
        float L[3];
        RoomTexel(room, MakeRoomShading(room, 50, 0, in.W * in.H), dark, kFaceFloor, 10, 10, L);
        Check(L[0] == 0 && L[1] == 0 && L[2] == 0, "a black picture and a black world light nothing");
        const RoomShading grey = MakeRoomShading(room, 50, 0x404040, in.W * in.H);
        RoomTexel(room, grey, dark, kFaceFloor, 10, 10, L);
        Check(std::fabs(L[0] - kRoomShadeFloor * SrgbToLinear(64 / 255.0f)) < 1e-6f, "with the screen dark the world colour is the house light");
        float c[3];
        RoomTexel(room, grey, dark, kFaceCeiling, 10, 10, c);
        Check(c[0] < L[0], "the ceiling's house light is dimmer than the floor's");
    }
    {
        // Red on the left half of the picture, blue on the right: the left wall is redder.
        std::vector<unsigned char> split = black;
        for (int y = 0; y < sh; y++)
            for (int x = 0; x < sw; x++) { unsigned char* q = &split[((size_t)y * sw + x) * 4]; q[x < sw / 2 ? 0 : 2] = 255; }
        std::vector<RoomEmitter> rb = em, br = em;
        RoomEmitRadiance(layout, split.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 1.0f, table, rb);
        float leftWall[3], rightWall[3];
        RoomTexel(room, shade, rb, kFaceLeft, 8, 32, leftWall);
        RoomTexel(room, shade, rb, kFaceRight, 8, 32, rightWall);
        Check(leftWall[0] > leftWall[2] && rightWall[2] > rightWall[0], "red on the left lights the left wall red, blue the right");
        // Mirror the picture: the lightmap mirrors (left <-> right, floor flipped).
        std::vector<unsigned char> mirrored = split;
        for (int y = 0; y < sh; y++)
            for (int x = 0; x < sw; x++)
                memcpy(&mirrored[((size_t)y * sw + x) * 4], &split[((size_t)y * sw + (sw - 1 - x)) * 4], 4);
        RoomEmitRadiance(layout, mirrored.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 1.0f, table, br);
        float a[3], b[3], fa[3], fb[3];
        RoomTexel(room, shade, rb, kFaceLeft, 20, 30, a);
        RoomTexel(room, shade, br, kFaceRight, 20, 30, b);
        RoomTexel(room, shade, rb, kFaceFloor, 5, 7, fa);
        RoomTexel(room, shade, br, kFaceFloor, kRoomLightmap - 1 - 5, 7, fb);
        Check(std::fabs(a[0] - b[0]) < 1e-4f * (a[0] + 1e-3f) && std::fabs(a[2] - b[2]) < 1e-4f * (a[2] + 1e-3f) &&
              std::fabs(fa[0] - fb[0]) < 1e-4f * (fa[0] + 1e-3f), "a mirrored picture mirrors the room's light");
    }
    {
        // The glow's light: blocks with glow add light near the screen; with the
        // ambilight off they add none.
        std::vector<unsigned char> glowing((size_t)glowW * glowH * 4, 0);
        for (size_t i = 0; i < glowing.size(); i += 4) { glowing[i] = 200; glowing[i + 3] = 200; }
        std::vector<RoomEmitter> withGlow = em, without = em;
        RoomEmitRadiance(layout, black.data(), sw, sh, sw * 4, glowing.data(), glowW * 4, true, 1.0f, table, withGlow);
        RoomEmitRadiance(layout, black.data(), sw, sh, sw * 4, glowing.data(), glowW * 4, false, 1.0f, table, without);
        float gl[3], none3[3];
        RoomTexel(room, shade, withGlow, kFaceFloor, 32, 2, gl);
        RoomTexel(room, shade, without, kFaceFloor, 32, 2, none3);
        Check(gl[0] > 0 && none3[0] == 0, "the glow lights the floor in front of the screen, and nothing when it is off");
    }
    {
        // Temporal blend: alpha 1 takes the new picture; a smaller alpha moves part way.
        std::vector<RoomEmitter> hist = em;
        RoomEmitRadiance(layout, white.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 1.0f, table, hist);
        RoomEmitRadiance(layout, black.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 0.25f, table, hist);
        Check(std::fabs(hist[0].L[0] - 0.75f) < 1e-6f, "the screen's light blends towards a new picture");
    }

    // ---- the emitter budget: every picture shape fits, the glow's blocks growing as needed
    {
        // With the room light counted: its emitter changes no block size.
        struct Shape { int w, h; const char* what; int emitters, block; };
        const Shape shapes[] = { { 2560, 1080, "21:9", 753, 8 }, { 1920, 1080, "16:9", 881, 8 }, { 1920, 1200, "16:10", 929, 8 },
                                 { 1440, 1080, "4:3", 417, 16 }, { 1280, 1024, "5:4", 433, 16 }, { 1080, 1080, "1:1", 513, 16 },
                                 { 1080, 1920, "9:16", 657, 16 } };
        int fits = 0, expected = 0;
        for (const Shape& k : shapes)
        {
            int gw = 0, gh = 0;
            AmbiSizeFor(k.w, k.h, &gw, &gh);
            const RoomEmitterLayout l = RoomLayout((float)k.w, (float)k.h, gw, gh);
            const bool covers = l.blocksX * l.block >= gw && l.blocksY * l.block >= gh &&
                                (l.blocksX - 1) * l.block < gw && (l.blocksY - 1) * l.block < gh;
            if (l.count() > 0 && l.count() <= kRoomMaxEmitters && l.block >= kRoomGlowBlock && l.block <= kRoomMaxGlowBlock && covers) fits++;
            else std::printf("room layout for %s (glow %dx%d): %d emitters, %d px blocks\n", k.what, gw, gh, l.count(), l.block);
            if (l.count() == k.emitters && l.block == k.block && l.lights == kRoomLights && l.lampIndex() == l.count() - 1) expected++;
            else std::printf("room layout for %s: %d emitters, %d px blocks, lamp at %d (expected %d emitters, %d px blocks)\n", k.what, l.count(),
                             l.block, l.lampIndex(), k.emitters, k.block);
        }
        Check(fits == (int)(sizeof(shapes) / sizeof(shapes[0])), "every picture shape's emitters fit the budget, and its blocks cover the glow exactly");
        Check(expected == (int)(sizeof(shapes) / sizeof(shapes[0])),
            "C1: with the room light every shape keeps its blocks: 753, 881, 929, 417, 433, 513 and 657 emitters, the light last");
        Check(RoomEmitterLayout().count() == 0, "an empty layout has no emitters, not even the room light");
        int gw = 0, gh = 0;
        AmbiSizeFor(1920, 1080, &gw, &gh);
        Check(gw == glowW && gh == glowH, "the tests' 16:9 glow is the real one");
        Check(RoomLayout(16, 9, gw, gh).block == kRoomGlowBlock && RoomLayout(16, 9, gw, gh).count() == 881, "a 16:9 picture keeps 8-texel glow blocks (881 emitters, the room light included)");
        AmbiSizeFor(1440, 1080, &gw, &gh);
        Check(RoomLayout(4, 3, gw, gh).block == 16, "a 4:3 picture's glow blocks grow to 16 texels (at 8 they passed the budget)");
        Check(RoomLayout(16, 9, glowW, glowH, 16).block == 16, "larger blocks can be asked for");
        Check(RoomLayout(16, 9, 256, 100000).count() == 0, "a glow too tall for any block size has no layout");

        // 16-texel blocks, the partial ones at the edges too, average exactly their own texels.
        RoomInputs tallIn;
        tallIn.W = 4.0f; tallIn.H = 3.0f; tallIn.eye[2] = 3.0f;
        Room tallRoom;
        const RoomEmitterLayout tl = RoomLayout(tallIn.W, tallIn.H, gw, gh);
        std::vector<RoomEmitter> tem;
        Check(BuildRoom(tallIn, tallRoom) && BuildRoomEmitters(tallRoom, tallIn.cyl, tallIn.W, tallIn.H, 0.5f * tallIn.W + tallRoom.margin,
              0.5f * tallIn.H + tallRoom.margin, tl, tem) && (int)tem.size() == tl.count(), "a 4:3 picture's room and emitters build");
        std::vector<unsigned char> ramp((size_t)gw * gh * 4, 0), dark((size_t)64 * 48 * 4, 0);
        for (int y = 0; y < gh; y++)
            for (int x = 0; x < gw; x++)
            {
                unsigned char* q = &ramp[((size_t)y * gw + x) * 4];
                q[0] = (unsigned char)x; q[1] = (unsigned char)(y & 255); q[3] = 255;
            }
        for (size_t i = 3; i < dark.size(); i += 4) dark[i] = 255;
        Check(RoomEmitRadiance(tl, dark.data(), 64, 48, 64 * 4, ramp.data(), gw * 4, true, 1.0f, table, tem), "emit a 4:3 picture");
        int active = 0, right = 0;
        for (int by = 0; by < tl.blocksY; by++)
            for (int bx = 0; bx < tl.blocksX; bx++)
            {
                const RoomEmitter& e = tem[(size_t)tl.gridX * tl.gridY + (size_t)by * tl.blocksX + bx];
                if (e.n[3] == 0) continue;
                active++;
                double sx = 0, sy = 0;
                int count = 0;
                for (int y = by * tl.block; y < std::min((by + 1) * tl.block, gh); y++)
                    for (int x = bx * tl.block; x < std::min((bx + 1) * tl.block, gw); x++) { sx += table[x]; sy += table[y & 255]; count++; }
                if (std::fabs(e.L[0] - sx / count) < 1e-5 && std::fabs(e.L[1] - sy / count) < 1e-5) right++;
            }
        Check(active > 0 && right == active, "16-texel glow blocks, the edge ones too, take the mean of their own texels");
    }

    // ---- the curved room: its floor area, and no seam where the floor meets the front
    {
        const float fullArea = 2.0f * curved.X * (curved.zB + curved.g);
        double stripArea = 0;
        const int n = 2000;
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++)
            {
                const float x = -curved.X + ((float)i + 0.5f) * 2.0f * curved.X / n, z = -curved.g + ((float)j + 0.5f) * (curved.zB + curved.g) / n;
                if (z < FrontDepth(curved, x)) stripArea += 1;
            }
        stripArea *= (double)fullArea / ((double)n * n);
        Check(curved.frontFloorArea > 0 && std::fabs(curved.frontFloorArea - stripArea) < 0.01 * stripArea,
            "the floor between the screen's plane and a curved front is measured (within 1%)");
        Check(std::fabs(RoomArea(curved, kFaceFloor) - (fullArea - curved.frontFloorArea)) < 1e-4f &&
              std::fabs(RoomArea(curved, kFaceCeiling) - RoomArea(curved, kFaceFloor)) < 1e-6f && room.frontFloorArea == 0 &&
              std::fabs(RoomArea(room, kFaceFloor) - 2.0f * room.X * (room.zB + room.g)) < 1e-4f,
            "a curved room's floor and ceiling leave that strip out; a flat room's are whole");

        // Every lightmap texel is lit from inside the room.
        int outsideRoom = 0, nudged = 0;
        for (int f = 0; f < kRoomFaces; f++)
            for (int j = 0; j < kRoomLightmap; j++)
                for (int i = 0; i < kRoomLightmap; i++)
                {
                    float p[3], nn[3], raw[3];
                    RoomLightPoint(curved, f, i, j, p, nn);
                    RoomFacePoint(curved, f, ((float)i + 0.5f) / kRoomLightmap, ((float)j + 0.5f) / kRoomLightmap, raw, nn);
                    if (p[2] < FrontDepth(curved, p[0]) - 1e-4f) outsideRoom++;
                    if (p[2] != raw[2]) nudged++;
                }
        Check(outsideRoom == 0 && nudged > 0, "every curved-room lightmap texel is lit from inside the room");

        // The glow on the front wall lights the floor at its base. A texel behind the wall
        // was lit from out there - from behind the glow, so black - and bilinear sampling
        // blended it into the base of the wall as a dark sawtooth.
        const float cHalfW = 0.5f * in.W + curved.margin, cHalfH = 0.5f * in.H + curved.margin;
        std::vector<RoomEmitter> cem;
        Check(BuildRoomEmitters(curved, curvedIn.cyl, in.W, in.H, cHalfW, cHalfH, layout, cem), "curved emitters build");
        std::vector<unsigned char> glowing((size_t)glowW * glowH * 4, 0);
        for (size_t i = 0; i < glowing.size(); i += 4) { glowing[i] = 200; glowing[i + 3] = 200; }
        RoomEmitRadiance(layout, black.data(), sw, sh, sw * 4, glowing.data(), glowW * 4, true, 1.0f, table, cem);
        const RoomShading cshade = MakeRoomShading(curved, 50, 0, in.W * in.H);
        int pairs = 0, smooth = 0;
        float worst = 1e9f;
        for (int i = 0; i < kRoomLightmap; i++)
            for (int j = 0; j + 1 < kRoomLightmap; j++)
            {
                float a[3], b[3], na[3], nb[3];
                RoomFacePoint(curved, kFaceFloor, ((float)i + 0.5f) / kRoomLightmap, ((float)j + 0.5f) / kRoomLightmap, a, na);
                RoomFacePoint(curved, kFaceFloor, ((float)i + 0.5f) / kRoomLightmap, ((float)j + 1.5f) / kRoomLightmap, b, nb);
                if (!(a[2] < FrontDepth(curved, a[0])) || !(b[2] > FrontDepth(curved, b[0]))) continue;   // j behind, j+1 inside
                float La[3], Lb[3];
                RoomTexel(curved, cshade, cem, kFaceFloor, i, j, La);
                RoomTexel(curved, cshade, cem, kFaceFloor, i, j + 1, Lb);
                pairs++;
                if (Lb[0] > 0 && La[0] >= 0.5f * Lb[0]) smooth++;
                if (Lb[0] > 0) worst = std::min(worst, La[0] / Lb[0]);
            }
        if (smooth != pairs) std::printf("curved room seam: %d of %d floor columns smooth, worst ratio %.3f\n", smooth, pairs, worst);
        Check(pairs >= kRoomLightmap / 2 && smooth == pairs, "where the floor meets a curved front, the texel behind it is lit like its neighbour inside");

        // Energy, curved: all the screen's light lands on the room. Floor and ceiling
        // texels behind the front are outside the room and are left out.
        std::vector<RoomEmitter> clit = cem;
        RoomEmitRadiance(layout, white.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 1.0f, table, clit);
        RoomShading cNoBounce = cshade;
        cNoBounce.rhoBar = 0;
        double received = 0, emitted = 0;
        for (int k = 0; k < layout.gridX * layout.gridY; k++) emitted += kRoomPi * clit[k].c[0][3];
        for (int f = 0; f < kRoomFaces; f++)
        {
            const bool strip = f == kFaceFloor || f == kFaceCeiling;
            const double texelArea = (strip ? fullArea : RoomArea(curved, f)) / (double)(kRoomLightmap * kRoomLightmap);
            for (int j = 0; j < kRoomLightmap; j++)
                for (int i = 0; i < kRoomLightmap; i++)
                {
                    float p[3], nn[3], L[3];
                    RoomFacePoint(curved, f, ((float)i + 0.5f) / kRoomLightmap, ((float)j + 0.5f) / kRoomLightmap, p, nn);
                    if (strip && p[2] < FrontDepth(curved, p[0])) continue;
                    RoomTexel(curved, cNoBounce, clit, f, i, j, L);
                    const float rho = f == kFaceFloor ? cNoBounce.rhoFloor : (f == kFaceCeiling ? cNoBounce.rhoCeiling : cNoBounce.rhoWall);
                    received += (double)L[0] * kRoomPi / rho * texelArea;
                }
        }
        if (std::fabs(received / emitted - 1.0) >= 0.03) std::printf("curved room energy: received / emitted = %.4f\n", received / emitted);
        Check(std::fabs(received / emitted - 1.0) < 0.03, "energy, curved: all the screen's light lands on the room (within 3%)");
    }

    // ---- the room light (v11): its panel, its emitter, its light and its look
    {
        const size_t lamp = (size_t)layout.lampIndex();
        const float eps = 1e-5f;
        // C1: placement. The default panel; clearance from the walls and the front, with the
        // viewer 3 m to the side and in the small close curved room; the last emitter.
        Check(room.lightValid && std::fabs(room.lightX0 + 1.2f) < eps && std::fabs(room.lightX1 - 1.2f) < eps &&
              std::fabs(room.lightZ0 - 2.5f) < eps && std::fabs(room.lightZ1 - 4.1f) < eps, "C1: the default panel spans x -1.2..1.2 and z 2.5..4.1");
        const RoomEmitter& lampE = em[lamp];
        bool flush = true;
        for (int k = 0; k < 4; k++) flush = flush && lampE.c[k][1] == room.yC;
        Check(layout.lights == kRoomLights && lamp + 1 == em.size() && flush && lampE.n[0] == 0 && lampE.n[1] == -1.0f && lampE.n[2] == 0 &&
              lampE.n[3] == 1.0f && std::fabs(lampE.c[0][3] - 3.84f) < 1e-4f,
            "C1: the room light is the last emitter, flush in the ceiling, facing down, active, 3.84 m2");
        auto clear = [](const Room& r)
        {
            bool ok = r.lightValid && r.lightX0 >= -r.X + kRoomLightInset - 1e-4f && r.lightX1 <= r.X - kRoomLightInset + 1e-4f &&
                      r.lightZ1 <= r.zB - kRoomLightInset + 1e-4f && r.lightX1 - r.lightX0 >= kRoomLightMinSide && r.lightZ1 - r.lightZ0 >= kRoomLightMinSide;
            for (int i = 0; i <= 64 && ok; i++)
            {
                const float x = r.lightX0 + (r.lightX1 - r.lightX0) * (float)i / 64.0f;
                ok = FrontDepth(r, x) + kRoomLightInset <= r.lightZ0 + 1e-4f;
            }
            return ok;
        };
        Check(clear(room) && clear(curved) && clear(wide) && std::fabs(0.5f * (wide.lightX0 + wide.lightX1) - std::fmin(3.0f, wide.X - kRoomLightInset - 1.2f)) < eps,
            "C1: the panel stays 0.3 m clear of the walls and the front, and follows the viewer 3 m to the side as far as that allows");
        std::printf("room light: the small close curved room's panel is %s (x %.2f..%.2f, z %.2f..%.2f; front at most %.2f, back %.2f)\n",
                    closeRoom.lightValid ? "kept" : "inactive", (double)closeRoom.lightX0, (double)closeRoom.lightX1, (double)closeRoom.lightZ0,
                    (double)closeRoom.lightZ1, (double)closeRoom.zSide, (double)closeRoom.zB);
        std::fflush(stdout);     // Check aborts on a failure, and abort does not flush
        Check(clear(closeRoom) || (!closeRoom.lightValid && closeRoom.lightX0 == 0 && closeRoom.lightX1 == 0 && closeRoom.lightZ0 == 0 && closeRoom.lightZ1 == 0),
            "C1: the small close curved room keeps the panel's clearance, or has no panel");
        Room noPanel = room;
        noPanel.lightValid = false;
        noPanel.lightX0 = noPanel.lightX1 = noPanel.lightZ0 = noPanel.lightZ1 = 0;
        std::vector<RoomEmitter> noPanelEm;
        Check(BuildRoomEmitters(noPanel, in.cyl, in.W, in.H, glowHalfW, glowHalfH, layout, noPanelEm) && noPanelEm.size() == em.size() && noPanelEm[lamp].n[3] == 0,
            "C1: a room with no space for the panel keeps the room light's emitter, inactive");

        // C2: the golden value. The floor under the panel's middle, against the closed form.
        const float under[3] = { 0.5f * (room.lightX0 + room.lightX1), room.yF, 0.5f * (room.lightZ0 + room.lightZ1) }, upN[3] = { 0, 1, 0 };
        const double golden = ParallelG(1.2, 0.8, (double)room.yC - room.yF);
        Check(std::fabs(RoomLambertQuad(under, upN, lampE.c) - golden) < 1e-4 && std::fabs(ParallelG(1.2, 0.8, 4.66) - 0.1663) < 1e-4,
            "C2: the floor under the panel's middle matches the closed form ParallelG(1.2, 0.8, yC - yF) (0.1663 at 4.66 m)");

        // C4: level and colour.
        RoomLook half, full, quarter, tenth, noColour, off, daylight;
        half.light = 50; full.light = 100; quarter.light = 25; tenth.light = 10; noColour.light = 50; noColour.lightRgb = 0; off.light = 0;
        daylight.light = 100; daylight.lightRgb = 0xFFF9FD;
        const float A = in.W * in.H;
        const RoomShading s50 = MakeRoomShading(room, 50, 0, A, half), s100 = MakeRoomShading(room, 50, 0, A, full);
        const RoomShading s25 = MakeRoomShading(room, 50, 0, A, quarter), s10 = MakeRoomShading(room, 50, 0, A, tenth);
        bool quarterOfFull = s50.lightOn && s100.lightOn;
        for (int ch = 0; ch < 3; ch++) quarterOfFull = quarterOfFull && s50.lightL[ch] == 0.25f * s100.lightL[ch] && s100.lightL[ch] == kRoomLightMax * s100.lightSeen[ch];
        Check(quarterOfFull, "C4: the room light at 50% emits exactly a quarter of 100%, and 100% emits kRoomLightMax x its colour");
        Check(s100.lightSeen[0] == 1.0f && std::fabs(s100.lightSeen[1] - 0.456f) < 1e-3f && std::fabs(s100.lightSeen[2] - 0.147f) < 1e-3f,
            "C4: #FFB46B normalises to (1, 0.456, 0.147)");
        bool saturates = s25.lightOn && s10.lightOn;
        for (int ch = 0; ch < 3; ch++)
            saturates = saturates && s25.lightSeen[ch] == s100.lightSeen[ch] && s50.lightSeen[ch] == s100.lightSeen[ch] &&
                        std::fabs(s10.lightSeen[ch] - 0.2f * s100.lightSeen[ch]) < 1e-6f;
        Check(saturates, "C4: the panel's seen light keeps its hue and saturates at its colour (full at 25%, a fifth at 10%)");
        RoomView cview;
        cview.W = in.W; cview.H = in.H; cview.glowOn = true; cview.glowHalfW = glowHalfW; cview.glowHalfH = glowHalfH;
        const RoomConstants rcOn = MakeRoomConstants(room, s50, layout, cview, 1920, 1080, 1.0f);
        const RoomConstants rcBlack = MakeRoomConstants(room, MakeRoomShading(room, 50, 0, A, noColour), layout, cview, 1920, 1080, 1.0f);
        const RoomConstants rcOff = MakeRoomConstants(room, MakeRoomShading(room, 50, 0, A, off), layout, cview, 1920, 1080, 1.0f);
        const RoomConstants rcNoPanel = MakeRoomConstants(noPanel, MakeRoomShading(noPanel, 50, 0, A, half), layout, cview, 1920, 1080, 1.0f);
        Check((rcOn.flags & kRoomFlagLight) != 0 && (rcBlack.flags & kRoomFlagLight) == 0 && (rcOff.flags & kRoomFlagLight) == 0 &&
              (rcNoPanel.flags & kRoomFlagLight) == 0 && rcBlack.lightL[0] == 0 && rcBlack.lightSeen[0] == 0 && rcNoPanel.lightL[3] == 0 &&
              rcOn.lightL[0] == s50.lightL[0] && rcOn.lightL[2] == s50.lightL[2] && rcOn.lightSeen[1] == s50.lightSeen[1] && rcOn.lightL[3] == 1.0f,
            "C4: flag 64 needs a level, a colour that is not black and a panel; rows 14-15 carry the emitted and seen light");
        Check(RoomLookOn(rcOn) && !RoomLookOn(rcBlack) && !RoomLookOn(rcOff) && !RoomLookOn(rcNoPanel),
            "the eye pass takes its look variant only while the room light is on");

        // A1: the room light at 0 is +0 at the end of the same sum. Every lightmap texel of the
        // flat and 100% curved default rooms (a white picture, the glow on, a grey world, the
        // bounce) is bit for bit what it is with the room light's emitter inactive, and with no
        // such emitter at all (v10).
        std::vector<unsigned char> glowing((size_t)glowW * glowH * 4, 0);
        for (size_t i = 0; i < glowing.size(); i += 4) { glowing[i] = 200; glowing[i + 1] = 90; glowing[i + 3] = 200; }
        const RoomShading greyFlat = MakeRoomShading(room, 50, 0x404040, A);
        const RoomShading greyCurved = MakeRoomShading(curved, 50, 0x404040, A);
        std::vector<RoomEmitter> curvedEm;
        Check(BuildRoomEmitters(curved, curvedIn.cyl, in.W, in.H, 0.5f * in.W + curved.margin, 0.5f * in.H + curved.margin, layout, curvedEm),
            "A1: the curved room's emitters build");
        long texels = 0, same = 0;
        for (int k = 0; k < 2; k++)
        {
            const Room& r = k ? curved : room;
            const RoomShading& shd = k ? greyCurved : greyFlat;
            std::vector<RoomEmitter> lampDark = k ? curvedEm : em;
            Check(RoomEmitRadiance(layout, white.data(), sw, sh, sw * 4, glowing.data(), glowW * 4, true, 1.0f, table, lampDark),
                "A1: emit");
            std::vector<RoomEmitter> inactive = lampDark, v10 = lampDark;
            inactive[lamp].n[3] = 0;
            v10.pop_back();
            for (int f = 0; f < kRoomFaces; f++)
                for (int j = 0; j < kRoomLightmap; j++)
                    for (int i = 0; i < kRoomLightmap; i++)
                    {
                        float a[3], b[3], c3[3];
                        RoomTexel(r, shd, lampDark, f, i, j, a);
                        RoomTexel(r, shd, inactive, f, i, j, b);
                        RoomTexel(r, shd, v10, f, i, j, c3);
                        texels++;
                        if (std::memcmp(a, b, sizeof(a)) == 0 && std::memcmp(a, c3, sizeof(a)) == 0) same++;
                    }
        }
        Check(texels == 2L * kRoomFaces * kRoomLightmap * kRoomLightmap && same == texels,
            "A1: with the room light at 0 every lightmap texel is bit for bit v10's, flat and curved");

        // A2: the bounce with the room light off, and on (Glass and Reflections 0), is v10's
        // formula bit for bit: the panel is part of the ceiling.
        for (int k = 0; k < 2; k++)
        {
            const Room& r = k ? curved : room;
            float total = 0, weighted = 0;
            const float rhoWall = kRoomMaxAlbedo * 0.5f, rhoFloor = kRoomFloorAlbedo * rhoWall;
            for (int f = 0; f < kRoomFaces; f++)
            {
                const float a = RoomArea(r, f);
                const float rho = f == kFaceFloor ? rhoFloor : rhoWall;
                total += a;
                weighted += rho * (f == kFaceFront ? std::fmax(a - A, 0.0f) : a);
            }
            const float rhoBar = weighted / total, invArea = 1.0f / total;
            const float bounce = rhoBar * invArea / (1.0f - rhoBar);
            const RoomShading lookOff = MakeRoomShading(r, 50, 0, A), lookOn = MakeRoomShading(r, 50, 0, A, half);
            const float gotOff[3] = { lookOff.rhoBar, lookOff.invArea, RoomBounceScale(lookOff) }, gotOn[3] = { lookOn.rhoBar, lookOn.invArea, RoomBounceScale(lookOn) };
            const float want[3] = { rhoBar, invArea, bounce };
            Check(std::memcmp(gotOff, want, sizeof(want)) == 0 && std::memcmp(gotOn, want, sizeof(want)) == 0,
                k ? "A2: the curved room's bounce is v10's formula bit for bit, the room light off and on" : "A2: the bounce is v10's formula bit for bit, the room light off and on");
            Check(lookOn.kappaBar > 0 && std::fabs(lookOn.kappaBar - (r.lightX1 - r.lightX0) * (r.lightZ1 - r.lightZ0) / RoomArea(r, kFaceCeiling)) < 1e-6f,
                "the panel's share of the ceiling, for the bounce once the ceiling can be glass");
        }

        // C3: energy. The room light alone (a black picture, the glow off, a black world, no
        // bounce): everything it emits lands on the faces other than the ceiling (within 3%),
        // flat and curved, and no ceiling texel gets any.
        for (int k = 0; k < 2; k++)
        {
            const Room& r = k ? curved : room;
            RoomShading shd = MakeRoomShading(r, 50, 0, A, full);
            shd.rhoBar = 0;
            std::vector<RoomEmitter> lampOnly = k ? curvedEm : em;
            Check(RoomEmitRadiance(layout, black.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 1.0f, table, lampOnly, shd.lightL),
                "C3: emit the room light alone");
            const double fullArea = 2.0 * r.X * (r.zB + r.g);
            double received = 0;
            long ceilingLit = 0;
            for (int f = 0; f < kRoomFaces; f++)
            {
                const bool strip = f == kFaceFloor || f == kFaceCeiling;
                const double texelArea = (strip ? fullArea : RoomArea(r, f)) / (double)(kRoomLightmap * kRoomLightmap);
                const float rho = f == kFaceFloor ? shd.rhoFloor : (f == kFaceCeiling ? shd.rhoCeiling : shd.rhoWall);
                for (int j = 0; j < kRoomLightmap; j++)
                    for (int i = 0; i < kRoomLightmap; i++)
                    {
                        float p[3], nn[3], L[3];
                        RoomFacePoint(r, f, ((float)i + 0.5f) / kRoomLightmap, ((float)j + 0.5f) / kRoomLightmap, p, nn);
                        if (strip && p[2] < FrontDepth(r, p[0])) continue;
                        RoomTexel(r, shd, lampOnly, f, i, j, L);
                        if (f == kFaceCeiling) { ceilingLit += L[0] != 0 || L[1] != 0 || L[2] != 0; continue; }
                        received += (double)L[0] * kRoomPi / rho * texelArea;
                    }
            }
            const double emitted = kRoomPi * lampOnly[lamp].c[0][3] * shd.lightL[0];
            std::printf("room light energy (%s): received / emitted = %.4f\n", k ? "curved" : "flat", received / emitted);
            std::fflush(stdout);
            Check(std::fabs(received / emitted - 1.0) < 0.03 && ceilingLit == 0,
                k ? "C3: energy, curved: all the room light lands on the room below the ceiling (within 3%), none on the ceiling"
                  : "C3: energy: all the room light lands on the room below the ceiling (within 3%), none on the ceiling");
            // C4 again: the warm white lights the floor under its panel redder than blue, as
            // strongly as the closed form says (the texel's centre is within half a texel of
            // the panel's middle; Le = 20 x its colour at 100%).
            const float ux = 0.5f * (r.lightX0 + r.lightX1), uz = 0.5f * (r.lightZ0 + r.lightZ1);
            const int fi = (int)((ux + r.X) / (2.0f * r.X) * kRoomLightmap), fj = (int)((uz + r.g) / (r.zB + r.g) * kRoomLightmap);
            const double goldenR = ParallelG(0.5 * (r.lightX1 - r.lightX0), 0.5 * (r.lightZ1 - r.lightZ0), (double)r.yC - r.yF);
            float floorL[3];
            RoomTexel(r, shd, lampOnly, kFaceFloor, fi, fj, floorL);
            const double direct = shd.rhoFloor / kRoomPi * goldenR * shd.lightL[0];
            Check(floorL[0] > floorL[1] && floorL[1] > floorL[2] && floorL[0] > 0.97 * direct && floorL[0] <= 1.0001 * direct,
                k ? "C4: a warm light makes the floor under it redder than blue, as bright as the closed form says (curved)"
                  : "C4: a warm light makes the floor under it redder than blue, as bright as the closed form says");
        }
        {
            const RoomShading shd = MakeRoomShading(room, 50, 0, A, daylight);
            std::vector<RoomEmitter> day = em;
            RoomEmitRadiance(layout, black.data(), sw, sh, sw * 4, glowTex.data(), glowW * 4, false, 1.0f, table, day, shd.lightL);
            float floorL[3];
            const int fi = (int)((under[0] + room.X) / (2.0f * room.X) * kRoomLightmap), fj = (int)((under[2] + room.g) / (room.zB + room.g) * kRoomLightmap);
            RoomTexel(room, shd, day, kFaceFloor, fi, fj, floorL);
            Check(floorL[2] > 0.9f * floorL[0], "C4: daylight (6500 K) lights the floor nearly white");
        }

        // The panel's coverage: a box-filtered bar, exactly 1 inside and 0 outside with a tiny
        // footprint, soft across its edge over about one footprint, and the mean for a huge one.
        Check(RoomBar(0.3f, 0.0f, 2.4f, 1e-4f) == 1.0f && RoomBar(1.5f, 0.0f, 2.4f, 1e-4f) == 0.0f && std::fabs(RoomBar(1.2f, 0.0f, 2.4f, 0.1f) - 0.5f) < 1e-5f &&
              std::fabs(RoomBar(0.0f, 0.0f, 2.4f, 100.0f) - 0.024f) < 0.01f * 0.024f, "the panel's edges: a bar box-filtered over the footprint");
        {
            float worstStep = 0, prev = RoomBar(0.9f, 0.0f, 2.4f, 0.2f);
            bool monotonic = true;
            for (int i = 1; i <= 600; i++)
            {
                const float s = 0.9f + 0.001f * (float)i, b = RoomBar(s, 0.0f, 2.4f, 0.2f);
                worstStep = std::max(worstStep, std::fabs(b - prev));
                monotonic = monotonic && b <= prev + 1e-6f;          // flat to rounding inside and outside
                prev = b;
            }
            Check(monotonic && worstStep <= 2.0f * 0.001f / 0.2f + 1e-5f, "the bar falls smoothly across its edge: neighbours differ by at most 2 delta / f");
        }
        Check(RoomPanelCoverage(rcOn, 0.0f, 3.3f, 0.05f, 0.05f) == 1.0f && RoomPanelCoverage(rcOn, 2.0f, 3.3f, 0.05f, 0.05f) == 0.0f &&
              std::fabs(RoomPanelCoverage(rcOn, 1.2f, 3.3f, 0.05f, 0.05f) - 0.5f) < 1e-4f && RoomPanelCoverage(rcNoPanel, 0.0f, 3.3f, 0.05f, 0.05f) == 0.0f,
            "the panel covers its middle, not beyond it, half of its edge, and nothing without a panel");

        // The footprint: where a pixel's neighbours meet the ceiling, from the ray differentials
        // (against a central difference of the hits themselves).
        {
            CurveConstants fc;
            fc.ew = 64; fc.eh = 48;
            CurveEye& v = fc.eye[0];
            v.origin[0] = in.eye[0]; v.origin[1] = in.eye[1]; v.origin[2] = in.eye[2];
            YawPitchRows(20.0f, 70.0f, v);
            v.tanL = -0.6f; v.tanR = 0.6f; v.tanU = 0.45f; v.tanD = -0.45f;
            float Dx[3], Dy[3];
            Check(RoomRayDiff(fc, 0, Dx, Dy), "ray differentials");
            float worst = 0;
            for (int py = 4; py < 48; py += 10)
                for (int px = 4; px < 64; px += 10)
                {
                    float o[3], d[3], Px[3], Py[3];
                    CurveRay(fc, 0, (float)px + 0.5f, (float)py + 0.5f, o, d);
                    if (!(d[1] > 0)) continue;
                    const float t = (room.yC - o[1]) / d[1], n[3] = { 0, -1, 0 };
                    RoomPlaneFootprint(t, d, n, Dx, Dy, Px, Py);
                    auto hitAt = [&](float qx, float qy, float p[3])
                    {
                        float oo[3], dd[3];
                        CurveRay(fc, 0, qx, qy, oo, dd);
                        const float tt = (room.yC - oo[1]) / dd[1];
                        RoomAt(oo, dd, tt, p);
                    };
                    const float h = 0.05f;
                    float a[3], b[3], c3[3], d3[3];
                    hitAt((float)px + 0.5f + h, (float)py + 0.5f, a); hitAt((float)px + 0.5f - h, (float)py + 0.5f, b);
                    hitAt((float)px + 0.5f, (float)py + 0.5f + h, c3); hitAt((float)px + 0.5f, (float)py + 0.5f - h, d3);
                    for (int k = 0; k < 3; k += 2)
                    {
                        const float fx = (a[k] - b[k]) / (2.0f * h), fy = (c3[k] - d3[k]) / (2.0f * h);
                        worst = std::max(worst, std::max(std::fabs(fx - Px[k]) / (std::fabs(Px[k]) + 1e-3f), std::fabs(fy - Py[k]) / (std::fabs(Py[k]) + 1e-3f)));
                    }
                }
            Check(worst < 2e-2f, "a pixel's footprint on the ceiling is how far its hit moves per pixel");
        }

        // The eye pass: straight up from the viewer, over a flat grey lightmap. The pixel over
        // the panel's middle shows the lightmap plus the panel's own light; one well beyond it
        // only the lightmap; across the panel's edge it fades over about a pixel; and with the
        // light off the ceiling is the lightmap alone.
        {
            RoomLightmap grey05;
            grey05.texels.assign((size_t)kRoomFaces * kRoomLightmap * kRoomLightmap * 4, 0.05f);
            CurveConstants uc;
            uc.ew = 64; uc.eh = 64;
            CurveEye& v = uc.eye[0];
            v.origin[0] = in.eye[0]; v.origin[1] = in.eye[1]; v.origin[2] = 3.3f;
            YawPitchRows(0.0f, 90.0f, v);
            v.tanL = -0.8f; v.tanR = 0.8f; v.tanU = 0.8f; v.tanD = -0.8f;
            uc.eye[1] = uc.eye[0];
            RoomView uview = cview;
            uview.flatLayer = true; uview.dither = false;
            const RoomConstants on = MakeRoomConstants(room, s50, layout, uview, 1920, 1080, 1.0f);
            const RoomConstants offRc = MakeRoomConstants(room, MakeRoomShading(room, 50, 0, A), layout, uview, 1920, 1080, 1.0f);
            unsigned char dummy[4] = { 0, 0, 0, 255 };
            const RgbaImage noPicture{ dummy, 1, 1, 4 };
            RoomEyeInputs lit3, dark3;
            lit3.rc = &on; lit3.picture = &noPicture; lit3.light = &grey05;
            dark3 = lit3;
            dark3.rc = &offRc;
            float mid[3], far3[3], midOff[3];
            const bool okMid = RoomPixel(uc, in.cyl, room, uview, 0, 32, 32, lit3, mid) && RoomPixel(uc, in.cyl, room, uview, 0, 32, 32, dark3, midOff);
            const bool okFar = RoomPixel(uc, in.cyl, room, uview, 0, 1, 1, lit3, far3);
            bool midRight = okMid && okFar;
            for (int ch = 0; ch < 3; ch++)
                midRight = midRight && std::fabs(mid[ch] - LinearToSrgb(0.05f + s50.lightSeen[ch])) < 1e-5f &&
                           std::fabs(midOff[ch] - LinearToSrgb(0.05f)) < 1e-6f && std::fabs(far3[ch] - LinearToSrgb(0.05f)) < 1e-6f;
            Check(midRight, "the eye pass: the ceiling over the panel shows the lightmap plus the panel's light, beyond it the lightmap alone");
            // Across the panel's right edge (x = 1.2, 2.86 m up): the pixels' red, from inside
            // to outside, falls monotonically, with at least one in between.
            float prev = 2.0f;
            bool falls = true;
            int between = 0;
            for (int px = 32; px < 64; px++)
            {
                float rgb[3];
                if (!RoomPixel(uc, in.cyl, room, uview, 0, px, 32, lit3, rgb)) { falls = false; break; }
                const float linear = SrgbToLinear(rgb[1]) - 0.05f;
                falls = falls && linear <= prev + 1e-6f;
                if (linear > 0.01f * s50.lightSeen[1] && linear < 0.99f * s50.lightSeen[1]) between++;
                prev = linear;
            }
            Check(falls && between >= 1 && between <= 3, "the panel's edge is soft over about a pixel, not stepped");
        }
    }

    // ---- the finish (v11): Glass, frames, tiles and what lies beyond the glass
    {
        const float A = in.W * in.H;
        RoomView fview;
        fview.W = in.W; fview.H = in.H; fview.glowOn = true; fview.glowHalfW = glowHalfW; fview.glowHalfH = glowHalfH;

        // D2: the frames. Whole bays: 3 of 1.507 m on the default room's side walls and 6 of
        // 1.558 m on its back wall; the crossbar 2.4 m above the floor, none in a 2.5 m room.
        Check(std::fabs(room.pitchSide - 1.507f) < 1e-3f && std::fabs(3.0f * room.pitchSide - (room.zB - room.zSide)) < 1e-4f &&
              std::fabs(room.pitchBack - 1.558f) < 1e-3f && std::fabs(6.0f * room.pitchBack - 2.0f * room.X) < 1e-4f,
            "D2: the default room has 3 bays of 1.507 m on its side walls and 6 of 1.558 m on its back wall");
        Check(room.transomY == room.yF + kRoomTransom, "D2: the default room's crossbar is 2.4 m above its floor");
        RoomInputs lowIn;
        lowIn.W = 1.0f; lowIn.H = 0.5625f; lowIn.eye[2] = 2.0f;
        Room low;
        Check(BuildRoom(lowIn, low) && std::fabs(low.yC - low.yF - kRoomMinHeight) < 1e-4f && low.transomY < -1e8f,
            "D2: a 2.5 m high room has no crossbar");
        RoomLook glass60;
        glass60.glass = 60;
        const RoomShading g60 = MakeRoomShading(room, 40, 0x2A3441, A, glass60);
        const RoomConstants rcg = MakeRoomConstants(room, g60, layout, fview, 1920, 1080, 1.0f);
        Check(g60.finish && (rcg.flags & kRoomFlagFinish) != 0 && rcg.glass == 0.6f && rcg.reflect == 0 && rcg.fbar == 0 && RoomLookOn(rcg) &&
              rcg.pitchSide == room.pitchSide && rcg.pitchBack == room.pitchBack && rcg.transomY == room.transomY,
            "Glass 60: flag 16, row 11 the glass (Reflections 0), row 12 the frames; the look eye pass");
        {
            const float fine = 1e-4f;
            bool corners = true;
            for (int k = 0; k <= 3; k++)
            {
                const float upright[3] = { room.X, 0.0f, room.zSide + (float)k * room.pitchSide };
                corners = corners && RoomFrameCoverage(rcg, kFaceRight, upright, fine, fine) == 1.0f;
            }
            const float leftCorner[3] = { -room.X, 0.0f, room.zB }, backCorner0[3] = { -room.X, 0.0f, room.zB }, backCorner1[3] = { room.X, 0.0f, room.zB };
            const float pane[3] = { room.X, 0.0f, room.zSide + 0.5f * room.pitchSide }, transom[3] = { room.X, room.transomY, room.zSide + 0.5f * room.pitchSide };
            const float floorBar[3] = { room.X, room.yF + 0.01f, room.zSide + 0.5f * room.pitchSide };
            const float beam[3] = { -room.X + 2.0f * room.pitchBack, room.yC, room.zSide + 0.5f * room.pitchSide };
            const float ceilPane[3] = { -room.X + 1.5f * room.pitchBack, room.yC, room.zSide + 0.5f * room.pitchSide };
            Check(corners && RoomFrameCoverage(rcg, kFaceLeft, leftCorner, fine, fine) == 1.0f && RoomFrameCoverage(rcg, kFaceBack, backCorner0, fine, fine) == 1.0f &&
                  RoomFrameCoverage(rcg, kFaceBack, backCorner1, fine, fine) == 1.0f && RoomFrameCoverage(rcg, kFaceRight, pane, fine, fine) == 0.0f &&
                  RoomFrameCoverage(rcg, kFaceRight, transom, fine, fine) > 0.99f && RoomFrameCoverage(rcg, kFaceRight, floorBar, fine, fine) > 0.99f &&
                  RoomFrameCoverage(rcg, kFaceCeiling, beam, fine, fine) == 1.0f && RoomFrameCoverage(rcg, kFaceCeiling, ceilPane, fine, fine) == 0.0f,
                "D2: uprights in both corners and every bay, the crossbar and the floor's bar on the walls, beams on the ceiling, clear panes between");
        }

        // D1: Pulse and Bar.
        {
            bool exact = RoomPulse(3.0f, 1.0f, 0.03f, 1e-4f) == 1.0f && RoomPulse(3.5f, 1.0f, 0.03f, 1e-4f) == 0.0f &&
                         RoomPulse(-2.005f, 1.0f, 0.03f, 1e-4f) == 1.0f && RoomPulse(-2.4f, 1.0f, 0.03f, 1e-4f) == 0.0f &&
                         RoomPulse(4.52f, 1.507f, 0.08f, 1e-4f) == 1.0f && RoomBar(0.01f, 0.0f, 0.08f, 1e-4f) > 0.99f && RoomBar(0.2f, 0.0f, 0.08f, 1e-4f) == 0.0f;
            Check(exact, "D1: a 1e-4 footprint gives exactly 1 in a bar and exactly 0 in a gap (Bar: 1 to float rounding)");
            bool mean = true;
            for (float s0 : { 0.0f, 0.37f, -5.2f, 13.1f })
                mean = mean && std::fabs(RoomPulse(s0, 1.0f, 0.03f, 173.3f) - 0.03f) < 0.01f * 0.03f &&
                       std::fabs(RoomPulse(s0, 1.507f, 0.08f, 251.0f) - 0.08f / 1.507f) < 0.01f * 0.08f / 1.507f;
            Check(mean, "D1: a large footprint (over 100 periods) gives w/P within 1%");
            bool periodMean = true;
            for (float f : { 1e-4f, 0.01f, 0.1f, 0.37f, 1.0f, 2.5f })
            {
                const int steps = 20000;
                double sum = 0;
                for (int i = 0; i < steps; i++) sum += RoomPulse(0.3f + ((float)i + 0.5f) * 1.507f / (float)steps, 1.507f, 0.08f, f);
                periodMean = periodMean && std::fabs(sum / steps - 0.08 / 1.507) < 1e-4;
            }
            Check(periodMean, "D1: the mean over one period is w/P within 1e-4 for any footprint");
            float worstStep = 0, prev = RoomPulse(-0.5f, 1.0f, 0.03f, 0.2f);
            for (int i = 1; i <= 2000; i++)
            {
                const float v = RoomPulse(-0.5f + 0.001f * (float)i, 1.0f, 0.03f, 0.2f);
                worstStep = std::max(worstStep, std::fabs(v - prev));
                prev = v;
            }
            Check(worstStep <= 2.0f * 0.001f / 0.2f + 1e-5f, "D1: neighbouring values differ by at most 2 delta / f");
        }

        // D3: the tiles.
        {
            const int n = 1000;
            double sumTau = 0, sumG = 0;
            const float tone = 1.0f + kRoomTileVar * ((float)RoomHash(2, 5) / 65535.0f - 0.5f) * (1.0f - 2.0f * 1e-4f);
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++)
                {
                    const float p[3] = { 2.0f + ((float)i + 0.5f) / n, room.yF, 5.0f + ((float)j + 0.5f) / n };
                    float g = 0;
                    sumTau += RoomTileFactor(p, 1e-4f, 1e-4f, &g);
                    sumG += g;
                }
            const double gBar = 1.0 - (1.0 - kRoomGroutW) * (1.0 - kRoomGroutW);
            Check(std::fabs(sumTau / ((double)n * n) - (1.0 - kRoomGrout * gBar) * tone) < 1e-3 && std::fabs(sumG / ((double)n * n) - gBar) < 1e-3,
                "D3: the fine-sampled mean of tau over a tile is (1 - 0.35 gBar) x its tone");
            bool plain = true;
            for (float f : { 0.5f, 0.8f, 3.0f })
            {
                const float p[3] = { 2.37f, room.yF, -0.61f };
                float g = 0;
                const float tau = RoomTileFactor(p, f, f, &g);
                plain = plain && tau == 1.0f - kRoomGrout * g;
            }
            Check(plain, "D3: a footprint of 0.5 m or more gives a tone of exactly 1");
            Check(RoomHash(0, 0) == 30847u && RoomHash(-1, 3) == 11783u && RoomHash(1023, -1024) == 10337u, "D3: the tiles' hash has its pinned values");
            const float onLine[3] = { 0.0f, room.yF, 1.5f }, onTile[3] = { 0.5f, room.yF, 1.5f };
            float gl = 0, gt = 0;
            RoomTileFactor(onLine, 1e-4f, 1e-4f, &gl);
            RoomTileFactor(onTile, 1e-4f, 1e-4f, &gt);
            Check(gl == 1.0f && gt == 0.0f, "D3: a grout line runs along x = 0, from the screen's middle towards the viewer");
        }

        // D4: Fresnel. C6: its mean, against a double-precision midpoint rule.
        {
            bool fresnel = true;
            float prev = 2.0f;
            for (int i = 0; i <= 100; i++)
            {
                const float c = (float)i / 100.0f;
                fresnel = fresnel && RoomFresnel(0.0f, c) == 0.0f;
                const float f = RoomFresnel(0.7f, c);
                fresnel = fresnel && f <= prev;
                prev = f;
            }
            fresnel = fresnel && std::fabs(RoomFresnel(0.7f, 1.0f) - 0.6f * 0.7f) < 1e-7f && std::fabs(RoomFresnel(0.7f, 0.0f) - 0.7f) < 1e-7f;
            Check(fresnel, "D4: Fresnel is 0 at r = 0, 0.6 r face on, r at grazing, and falls with the cosine");
            bool mean = true;
            for (double r : { 0.1, 0.5, 1.0 })
            {
                const int steps = 200000;
                double sum = 0;
                for (int i = 0; i < steps; i++)
                {
                    const double mu = ((double)i + 0.5) / steps, q = 1.0 - mu;
                    sum += r * (kRoomGlassF0 + (1.0 - kRoomGlassF0) * q * q * q * q * q) * mu;
                }
                mean = mean && std::fabs(2.0 * sum / steps - (double)RoomFresnelMean((float)r)) < 1e-6;
            }
            Check(mean, "C6: the coat's mean reflectance is 2 x the integral of F mu, which proves the /21");
        }

        // C5: the bounce. rhoBar falls as the glass clears; every a_f stays at most 1; with the
        // finish off a_f is the plain albedo (A2 checks rhoBar bit for bit).
        {
            float prev = 2.0f;
            bool falls = true;
            for (int gp : { 0, 25, 50, 100 })
            {
                RoomLook lk;
                lk.glass = gp;
                const RoomShading gs = MakeRoomShading(room, 50, 0, A, lk);
                falls = falls && gs.rhoBar < prev && gs.finish == (gp > 0);
                prev = gs.rhoBar;
            }
            Check(falls, "C5: the bounce's mean albedo falls as the glass clears (0, 25, 50, 100)");
            bool bounded = true, plainOff = true;
            for (int k = 0; k < 2; k++)
            {
                const Room& r = k ? curved : room;
                for (int gp = 0; gp <= 100; gp += 10)
                {
                    RoomLook lk;
                    lk.glass = gp;
                    const RoomShading gs = MakeRoomShading(r, 100, 0, A, lk);
                    for (int f = 0; f < kRoomFaces; f++)
                    {
                        const float plain = f == kFaceFloor ? gs.rhoFloor : (f == kFaceCeiling ? gs.rhoCeiling : gs.rhoWall);
                        const float a = gs.finish ? RoomFinishAlbedo(r, gs, f, plain) : plain;
                        bounded = bounded && a >= 0 && a <= 1.0f;
                        if (!gs.finish) plainOff = plainOff && a == plain;
                    }
                }
            }
            Check(bounded && plainOff, "C5: every face's albedo stays within 0..1 at Room 100 for Glass 0..100, and with the finish off it is the plain albedo");
            // The frames' mean cover against the coverage the eye pass draws, over a grid of
            // cells each filtered over its own size (a box filter integrates exactly).
            const float h = room.yC - room.yF, side = room.zB - room.zSide, across = 2.0f * room.X;
            double sumWall = 0, sumCeil = 0;
            const int n = 600;
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++)
                {
                    const float pw[3] = { room.X, room.yF + ((float)j + 0.5f) * h / n, room.zSide + ((float)i + 0.5f) * side / n };
                    const float pc[3] = { -room.X + ((float)i + 0.5f) * across / n, room.yC, room.zSide + ((float)j + 0.5f) * side / n };
                    sumWall += RoomFrameCoverage(rcg, kFaceRight, pw, side / n, h / n);
                    sumCeil += RoomFrameCoverage(rcg, kFaceCeiling, pc, across / n, side / n);
                }
            Check(std::fabs(sumWall / ((double)n * n) - RoomFrameFraction(room, kFaceRight)) < 1e-4 &&
                  std::fabs(sumCeil / ((double)n * n) - RoomFrameFraction(room, kFaceCeiling)) < 1e-4,
                "C5: the frames' mean cover in the bounce is what the eye pass draws");
            RoomLook g100;
            g100.glass = 100;
            const RoomShading s100 = MakeRoomShading(room, 50, 0, A, g100);
            const float pane = RoomFinishAlbedo(room, s100, kFaceRight, s100.rhoWall), phiBar = RoomFrameFraction(room, kFaceRight);
            Check(std::fabs(pane - phiBar * s100.rhoWall) < 1e-6f, "C5: clear glass keeps only its frames' share of a wall's light");
        }

        // F: beyond the glass.
        {
            RoomLook lk;
            lk.glass = 60;
            const RoomConstants dark0 = MakeRoomConstants(room, MakeRoomShading(room, 40, 0, A, lk), layout, fview, 1920, 1080, 1.0f);
            const float o[3] = { 0.0f, 0.0f, 3.0f }, tiny[3] = { 1e-6f, 0, 0 }, tinyY[3] = { 0, 1e-6f, 0 };
            bool dark = true;
            for (int i = 0; i < 64; i++)
            {
                const float d[3] = { std::sin(0.3f * i), std::cos(0.7f * i), std::cos(0.3f * i) };
                float env[3];
                int kind = 0;
                dark = dark && RoomEnvironment(dark0, o, d, tiny, tinyY, env, &kind) && env[0] == 0 && env[1] == 0 && env[2] == 0 && kind >= 1;
            }
            Check(dark, "F: a black world gives nothing beyond the glass");
            const float hc = kRoomEnvHorizon * rcg.world[2];
            const float above[3] = { 0.0f, 1e-4f, 1.0f }, below[3] = { 0.0f, -1e-4f, 1.0f };
            float eu[3], ed[3];
            int ku = 0, kd = 0;
            RoomEnvironment(rcg, o, above, tiny, tinyY, eu, &ku);
            RoomEnvironment(rcg, o, below, tiny, tinyY, ed, &kd);
            Check(ku == 1 && std::fabs(eu[2] - ed[2]) < 0.01f * hc, "F: just above and just below the horizon differ by less than 1% of its colour");
            const float far5[3] = { 0.0f, room.yF - o[1], 5000.0f };
            float e5[3];
            int k5 = 0;
            RoomEnvironment(rcg, o, far5, tiny, tinyY, e5, &k5);
            Check(k5 == 3 && std::fabs(e5[2] - hc) < 0.01f * hc, "F: the ground 5 km away has faded into the horizon's colour");
            Check(std::fabs(kRoomEnvLineMean - (1.0f - (1.0f - kRoomEnvLineW) * (1.0f - kRoomEnvLineW))) < 1e-6f &&
                  std::fabs(1.0f - (1.0f - RoomPulse(0.3f, 1.0f, kRoomEnvLineW, 10.0f)) * (1.0f - RoomPulse(7.1f, 1.0f, kRoomEnvLineW, 10.0f)) - kRoomEnvLineMean) < 1e-4f,
                "F: the ground grid's mean cover is 0.0591, what a far footprint gives");
            // The grid's lines lie where the floor's grout does: on x = k and z = k.
            auto ground = [&](float x, float z, float out[3])
            {
                const float d[3] = { x - o[0], room.yF - o[1], z - o[2] };
                int kind = 0;
                return RoomEnvironment(rcg, o, d, tiny, tinyY, out, &kind) && kind == 3;
            };
            float onX[3], onZ[3], off[3];
            const bool hits = ground(-7.0f, 9.5f, onX) && ground(-7.5f, 9.0f, onZ) && ground(-7.5f, 9.5f, off);
            const float lineOn[3] = { -7.0f, room.yF, 9.5f }, lineOnZ[3] = { -7.5f, room.yF, 9.0f }, lineOff[3] = { -7.5f, room.yF, 9.5f };
            float g1 = 0, g2 = 0, g3 = 0;
            RoomTileFactor(lineOn, 1e-4f, 1e-4f, &g1);
            RoomTileFactor(lineOnZ, 1e-4f, 1e-4f, &g2);
            RoomTileFactor(lineOff, 1e-4f, 1e-4f, &g3);
            Check(hits && onX[2] > 1.2f * off[2] && onZ[2] > 1.2f * off[2] && g1 == 1.0f && g2 == 1.0f && g3 == 0.0f,
                "F: the ground grid's lines are on x = k and z = k, like the floor's tiles");
        }

        // The finish on a primary sample (RoomSurface): an upright shows the wall's own light,
        // a pane mixes it with what lies beyond the glass, the floor is tiled, and the
        // ceiling's panel is an opaque fitting; with Glass 0 the walls are the lightmap's.
        {
            const float o[3] = { 0.0f, 0.0f, 3.0f };
            float Dx[3] = { 1e-5f, 0, 0 }, Dy[3] = { 0, -1e-5f, 0 };
            const float Ld[3] = { 0.2f, 0.1f, 0.05f };
            auto at = [&](const RoomConstants& rc, int face, float x, float y, float z, float L[3], RoomSurfaceInfo* info)
            {
                const float d[3] = { x - o[0], y - o[1], z - o[2] };
                L[0] = Ld[0]; L[1] = Ld[1]; L[2] = Ld[2];
                return RoomSurface(rc, face, o, d, Dx, Dy, L, info);
            };
            float Lu[3], Lp[3], Lf[3], Lc[3];
            RoomSurfaceInfo iu, ip, ifl, ic;
            const bool ran = at(rcg, kFaceRight, room.X, 0.0f, room.zSide + room.pitchSide, Lu, &iu) &&
                             at(rcg, kFaceRight, room.X, 0.0f, room.zSide + 1.5f * room.pitchSide, Lp, &ip) &&
                             at(rcg, kFaceFloor, 0.5f, room.yF, 1.5f, Lf, &ifl) &&
                             at(rcg, kFaceCeiling, 0.5f * (room.lightX0 + room.lightX1), room.yC, 0.5f * (room.lightZ0 + room.lightZ1), Lc, &ic);
            const float dp[3] = { room.X - o[0], -o[1], room.zSide + 1.5f * room.pitchSide - o[2] };
            float env[3];
            RoomEnvironment(rcg, o, dp, Dx, Dy, env, nullptr);
            const float tone = 1.0f + kRoomTileVar * ((float)RoomHash(0, 1) / 65535.0f - 0.5f) * (1.0f - 2.0f * kRoomFootMin);
            bool right = ran && iu.phi == 1.0f && ip.phi == 0.0f && ip.env == 1 && ifl.grout == 0.0f && ic.kappa > 0.99f;
            for (int ch = 0; ch < 3; ch++)
                right = right && Lu[ch] == Ld[ch] && std::fabs(Lp[ch] - (0.4f * Ld[ch] + 0.6f * env[ch])) < 1e-6f &&
                        std::fabs(Lf[ch] - tone * Ld[ch]) < 1e-5f && std::fabs(Lc[ch] - (Ld[ch] + rcg.lightSeen[ch])) < 1e-2f * Ld[ch];
            Check(right, "the finish: an upright shows the wall, a pane 40% wall and 60% sky, the floor its tile, the ceiling's panel the lightmap (unlit)");
            RoomConstants clear0 = rcg;
            clear0.glass = 0;
            bool same = true;
            for (int i = 0; i < 200 && same; i++)
            {
                const float z = room.zSide + 0.023f * (float)i, y = room.yF + 0.021f * (float)i;
                float L[3];
                same = at(clear0, kFaceRight, room.X, y, z, L, nullptr);
                for (int ch = 0; ch < 3; ch++) same = same && std::fabs(L[ch] - Ld[ch]) <= 1e-6f * Ld[ch];
            }
            Check(same, "the finish with Glass 0: frames and panes alike are the lightmap's light");
        }
    }

    // ---- reflections (v11): the mirror picture (G), the reflected ray (E) and the bounce (C5)
    {
        const float A = in.W * in.H;

        // G: the mirror picture's boxes, sizes and sampling.
        {
            const int sizes[3][2] = { { 1920, 1080 }, { 3840, 2160 }, { 686, 392 } };
            bool once = true;
            for (const auto& sz : sizes)
            {
                int w = 0, h = 0;
                Check(RoomMirrorSize(sz[0], sz[1], &w, &h), "G: a mirror picture size");
                std::vector<unsigned char> hits((size_t)sz[0] * sz[1], 0);
                for (int j = 0; j < h; j++)
                    for (int i = 0; i < w; i++)
                    {
                        int x0, x1, y0, y1;
                        RoomGridBox(i, j, w, h, sz[0], sz[1], &x0, &x1, &y0, &y1);
                        for (int y = y0; y < y1; y++)
                            for (int x = x0; x < x1; x++) hits[(size_t)y * sz[0] + x]++;
                    }
                for (unsigned char n : hits) once = once && n == 1;
            }
            Check(once && RoomStride(3840) == 2, "G: the mirror picture's boxes cover every source pixel exactly once at 1920x1080, 3840x2160 (stride 2) and 686x392");
            int w = 0, h = 0, w9 = 0, h9 = 0, w4 = 0, h4 = 0, wt = 0, ht = 0;
            Check(RoomMirrorSize(1920, 1080, &w, &h) && w == 128 && h == 72 && RoomMirrorSize(1080, 1920, &w9, &h9) && w9 == 128 && h9 == 228 &&
                  RoomMirrorSize(1600, 1200, &w4, &h4) && w4 == 128 && h4 == 96 && RoomMirrorSize(686, 392, &wt, &ht) && ht == 73 &&
                  RoomMirrorSize(4000, 10, &wt, &ht) && ht == kRoomMirrorMinH && RoomMirrorSize(10, 4000, &wt, &ht) && ht == kRoomMirrorMaxH &&
                  !RoomMirrorSize(0, 1080, &wt, &ht),
                "G: the mirror picture is 128 x 72 for 16:9, 128 x 228 for 9:16, 128 x 96 for 4:3 (73 rows for the self-test's 686x392), within 8..256 rows");

            // Red left of x = 302, blue right of it (a column of boxes straddles it): exact per-texel means of whole-pixel boxes.
            const int pw = 686, ph = 392, split = 302;
            std::vector<unsigned char> pic((size_t)pw * ph * 4);
            for (int y = 0; y < ph; y++)
                for (int x = 0; x < pw; x++)
                {
                    unsigned char* q = &pic[((size_t)y * pw + x) * 4];
                    q[0] = x < split ? 255 : 0; q[1] = 0; q[2] = x < split ? 0 : 255; q[3] = 255;
                }
            RoomMirror m;
            Check(RoomMirrorPicture(pic.data(), pw, ph, pw * 4, table, m) && m.w == 128 && m.h == 73 && m.texels.size() == (size_t)128 * 73 * 4,
                "G: the self-test source's mirror picture");
            bool means = true, straddled = false;
            for (int j = 0; j < m.h; j++)
                for (int i = 0; i < m.w; i++)
                {
                    int x0, x1, y0, y1;
                    RoomGridBox(i, j, m.w, m.h, pw, ph, &x0, &x1, &y0, &y1);
                    const double red = (double)std::max(0, std::min(x1, split) - x0) / (double)(x1 - x0);
                    straddled = straddled || (red > 0 && red < 1);
                    const float* t = &m.texels[((size_t)j * m.w + i) * 4];
                    means = means && std::fabs(t[0] - red * table[255]) <= 1e-6 && t[1] == 0.0f && std::fabs(t[2] - (1.0 - red) * table[255]) <= 1e-6 &&
                            t[3] == 1.0f;
                }
            Check(means && straddled, "G: red on the left and blue on the right give each texel its box's exact mean, the straddling column too");
            bool centres = true;
            for (int j = 0; j < m.h; j += 7)
                for (int i = 0; i < m.w; i += 5)
                {
                    float s3[3];
                    centres = centres && m.Sample(((float)i + 0.5f) / (float)m.w, ((float)j + 0.5f) / (float)m.h, s3);
                    for (int ch = 0; ch < 3; ch++) centres = centres && s3[ch] == m.texels[((size_t)j * m.w + i) * 4 + ch];
                }
            RoomMirror empty;
            float s3[3];
            Check(centres && !empty.Sample(0.5f, 0.5f, s3), "G: RoomMirror::Sample at a texel's centre returns the texel");
        }

        // C5: the bounce rises with Reflections (the coat reflects what the glass would pass
        // or the wall absorb); every face's albedo stays within 0..1 for Glass and
        // Reflections 0..100 at Room 100.
        {
            float prev = -1.0f;
            bool rises = true;
            for (int rp : { 0, 25, 50, 100 })
            {
                RoomLook lk;
                lk.reflect = rp;
                const RoomShading rs = MakeRoomShading(room, 50, 0, A, lk);
                rises = rises && rs.rhoBar > prev && rs.finish == (rp > 0) && rs.reflect == (float)rp / 100.0f;
                prev = rs.rhoBar;
            }
            Check(rises, "C5: the bounce's mean albedo rises with Reflections (0, 25, 50, 100)");
            bool bounded = true;
            for (int k = 0; k < 2; k++)
                for (int gp = 0; gp <= 100; gp += 10)
                    for (int rp = 0; rp <= 100; rp += 10)
                    {
                        RoomLook lk;
                        lk.glass = gp; lk.reflect = rp;
                        const Room& r = k ? curved : room;
                        const RoomShading rs = MakeRoomShading(r, 100, 0, A, lk);
                        for (int f = 0; f < kRoomFaces; f++)
                        {
                            const float plain = f == kFaceFloor ? rs.rhoFloor : (f == kFaceCeiling ? rs.rhoCeiling : rs.rhoWall);
                            const float a = rs.finish ? RoomFinishAlbedo(r, rs, f, plain) : plain;
                            bounded = bounded && a >= 0 && a <= 1.0f;
                        }
                    }
            RoomLook r100;
            r100.reflect = 100;
            const RoomShading plain100 = MakeRoomShading(room, 100, 0, A), refl100 = MakeRoomShading(room, 100, 0, A, r100);
            std::printf("room reflections: bounce albedo at Room 100 %.3f, with Reflections 100 %.3f\n", (double)plain100.rhoBar, (double)refl100.rhoBar);
            Check(bounded && refl100.rhoBar > plain100.rhoBar && refl100.rhoBar < 0.7f,
                "C5: every face's albedo stays within 0..1 for Glass and Reflections 0..100 at Room 100; Reflections 100 raise the bounce modestly");
        }

        // The constants: flag 32 and the mirror picture's size with Reflections on, and the
        // look eye pass; none of it with Reflections 0.
        RoomView fview;
        fview.flatLayer = true; fview.W = in.W; fview.H = in.H; fview.glowOn = false; fview.glowHalfW = glowHalfW; fview.glowHalfH = glowHalfH;
        {
            RoomLook r40;
            r40.reflect = 40;
            const RoomConstants rc = MakeRoomConstants(room, MakeRoomShading(room, 40, 0x2A3441, A, r40), layout, fview, 1920, 1080, 1.0f);
            const RoomConstants noSource = MakeRoomConstants(room, MakeRoomShading(room, 40, 0x2A3441, A, r40), layout, fview, 0, 0, 1.0f);
            Check((rc.flags & (kRoomFlagFinish | kRoomFlagReflect)) == (kRoomFlagFinish | kRoomFlagReflect) && rc.mirrorW == 128 && rc.mirrorH == 72 &&
                  rc.reflect == 0.4f && rc.fbar == RoomFresnelMean(0.4f) && RoomLookOn(rc) && (noSource.flags & kRoomFlagReflect) == 0 && noSource.mirrorH == 0,
                "Reflections 40: flags 16 and 32, the coat in row 11, a 128 x 72 mirror picture in row 16 (none without a source)");
        }

        // E: the reflected ray. Each room (flat, 100% curved) with Reflections on; the
        // mirror picture a ramp, (u, v) at each texel's centre, so that bilinear sampling
        // returns the uv it was sampled at.
        RoomMirror ramp;
        ramp.w = 128; ramp.h = 72;
        ramp.texels.resize((size_t)ramp.w * ramp.h * 4);
        for (int j = 0; j < ramp.h; j++)
            for (int i = 0; i < ramp.w; i++)
            {
                float* t = &ramp.texels[((size_t)j * ramp.w + i) * 4];
                t[0] = ((float)i + 0.5f) / (float)ramp.w; t[1] = ((float)j + 0.5f) / (float)ramp.h; t[2] = 0.25f; t[3] = 1.0f;
            }
        auto constantLight = [](RoomLightmap& lm, const float perFace[kRoomFaces])
        {
            lm.texels.resize((size_t)kRoomFaces * kRoomLightmap * kRoomLightmap * 4);
            for (int f = 0; f < kRoomFaces; f++)
                for (int k = 0; k < kRoomLightmap * kRoomLightmap; k++)
                {
                    float* t = &lm.texels[((size_t)f * kRoomLightmap * kRoomLightmap + k) * 4];
                    t[0] = t[1] = t[2] = perFace[f]; t[3] = 1.0f;
                }
        };
        const int faces[5] = { kFaceLeft, kFaceRight, kFaceFloor, kFaceCeiling, kFaceBack };
        for (int curvedCase = 0; curvedCase < 2; curvedCase++)
        {
            const Room& r = curvedCase ? curved : room;
            const Cylinder cyl = curvedCase ? curvedIn.cyl : Cylinder();
            RoomView view = fview;
            view.flatLayer = !curvedCase; view.cyl = cyl;
            CurveConstants c;
            c.radius = cyl.radius; c.halfWrap = cyl.halfWrap; c.halfWidth = cyl.halfWidth; c.halfHeight = cyl.halfHeight;
            RoomLook lk;
            lk.reflect = 100;
            const RoomConstants rc = MakeRoomConstants(r, MakeRoomShading(r, 40, 0x2A3441, A, lk), layout, view, 1920, 1080, 1.0f);
            RoomLightmap dark;
            const float zero[kRoomFaces] = { 0, 0, 0, 0, 0, 0 };
            constantLight(dark, zero);
            RoomEyeInputs inputs;
            inputs.rc = &rc; inputs.light = &dark; inputs.mirror = &ramp; inputs.room = &r;
            const char* which = curvedCase ? "curved" : "flat";
            // A screen point (u, v) of the picture, in the room's frame.
            auto screenPoint = [&](float u, float v, float q[3])
            {
                if (!curvedCase) { q[0] = (u - 0.5f) * in.W; q[1] = (0.5f - v) * in.H; q[2] = 0; return; }
                const float phi = (u - 0.5f) * 2.0f * cyl.halfWidth / cyl.radius;
                q[0] = cyl.radius * std::sin(phi); q[1] = (0.5f - v) * 2.0f * cyl.halfHeight; q[2] = cyl.radius * (1.0f - std::cos(phi));
            };
            // E1: the image method. The eye aims at a screen point's mirror image in a face's
            // plane; where its ray leaves the room through that face, the reflection sees that
            // screen point. Eyes further back and to the side reach the curved room's side
            // walls, which begin where its wings end.
            const float eyes[6][3] = { { 0.0f, 0.0f, 3.0f }, { -r.X + 1.0f, 0.3f, r.zB - 0.4f }, { r.X - 1.0f, 0.3f, r.zB - 0.4f }, { 0.0f, -0.5f, r.zB - 0.4f },
                                       { -r.X + 0.5f, 0.3f, r.zB - 0.2f }, { r.X - 0.5f, 0.3f, r.zB - 0.2f } };
            int tested = 0;
            bool centre = true, corner = true;
            float worstUv = 0, cornerKappa = -1;
            for (int face : faces)
            {
                float sgn = 0;
                const int axis = RoomFaceAxis(face, &sgn);
                Check(sgn == (face == kFaceLeft || face == kFaceFloor ? 1.0f : -1.0f), "a face's normal points into the room");
                const float plane = face == kFaceLeft ? -r.X : (face == kFaceRight ? r.X : (face == kFaceFloor ? r.yF : (face == kFaceCeiling ? r.yC : r.zB)));
                for (const auto& eye : eyes)
                {
                    float q[3], qc[3];
                    screenPoint(0.5f, 0.5f, q);
                    screenPoint(0.0f, 0.0f, qc);
                    q[axis] = 2.0f * plane - q[axis];
                    qc[axis] = 2.0f * plane - qc[axis];
                    const float d[3] = { q[0] - eye[0], q[1] - eye[1], q[2] - eye[2] }, dc[3] = { qc[0] - eye[0], qc[1] - eye[1], qc[2] - eye[2] };
                    RoomHit exitH, exitC;
                    if (!RoomInside(r, eye) || !RoomExit(r, eye, d, exitH) || exitH.face != face || !RoomExit(r, eye, dc, exitC) || exitC.face != face) continue;
                    const float Dx[3] = { 1e-4f, 0, 0 }, Dy[3] = { 0, 1e-4f, 0 }, own[3] = { 9, 9, 9 };
                    float p[3], pc[3], out[3], outc[3], ks = -1, ksc = -1;
                    RoomAt(eye, d, exitH.t, p);
                    RoomAt(eye, dc, exitC.t, pc);
                    const bool ran = RoomReflection(c, inputs, face, p, d, exitH.t, Dx, Dy, own, out, &ks) &&
                                     RoomReflection(c, inputs, face, pc, dc, exitC.t, Dx, Dy, own, outc, &ksc);
                    worstUv = std::max(worstUv, std::max(std::fabs(out[0] - 0.5f), std::fabs(out[1] - 0.5f)));
                    centre = centre && ran && ks == 1.0f && std::fabs(out[0] - 0.5f) <= 1e-3f && std::fabs(out[1] - 0.5f) <= 1e-3f;
                    // The corner: the reflected ray's own screen exitH, and its soft edge half on.
                    float o2[3], d2[3] = { dc[0], dc[1], dc[2] };
                    d2[axis] = -d2[axis];
                    RoomAt(pc, d2, kRoomNudge / std::sqrt(d2[0] * d2[0] + d2[1] * d2[1] + d2[2] * d2[2]), o2);
                    float su = -1, sv = -1, st = 0, se = 0;
                    float rcp2[3];
                    RoomRayRcp(d2, rcp2);
                    const bool onScreen = RoomScreenWideHit(c, rc, o2, d2, rcp2, kRoomReflFootMax, &su, &sv, &st, &se);
                    corner = corner && onScreen && std::fabs(su) <= 2e-3f && std::fabs(sv) <= 2e-3f && std::fabs(ksc - 0.5f) < 0.1f;
                    cornerKappa = ksc;
                    tested++;
                    break;
                }
            }
            std::printf("room reflections, E1 (%s): %d of 5 faces by the image method, worst centre uv error %.2e, corner kappa_s %.3f\n", which, tested,
                        (double)worstUv, (double)cornerKappa);
            std::fflush(stdout);
            Check(tested == 5 && centre, "E1: aimed at the screen centre's mirror image in each face, the reflection sees the screen's centre in full");
            Check(corner, "E1: aimed at its top-left corner's image, the reflection meets the screen at uv (0, 0), its soft edge half on");

            // The widened screen test's box keeps every point of the widened outline: rays from
            // near the screen's axis aimed at points up to 0.9 x widen beyond the outline (and
            // inside it) all hit, with e the signed distance to the outline.
            if (curvedCase)
            {
                uint32_t seed = 4242u;
                auto rnd = [&seed]() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; };
                const float w = kRoomReflFootMax;
                int hits = 0;
                float worstE = 0;
                for (int k = 0; k < 20000; k++)
                {
                    const float phi = (2.0f * rnd() - 1.0f) * (cyl.halfWrap + 0.9f * w / cyl.radius), y = (2.0f * rnd() - 1.0f) * (cyl.halfHeight + 0.9f * w);
                    const float q[3] = { cyl.radius * std::sin(phi), y, cyl.radius * (1.0f - std::cos(phi)) };
                    const float o[3] = { 0.6f * rnd() - 0.3f, 2.0f * rnd() - 1.0f, cyl.radius + 0.5f * rnd() - 0.25f };
                    const float d[3] = { q[0] - o[0], q[1] - o[1], q[2] - o[2] };
                    float rcp[3], su, sv, st, se;
                    RoomRayRcp(d, rcp);
                    if (!RoomScreenWideHit(c, rc, o, d, rcp, w, &su, &sv, &st, &se)) continue;
                    hits++;
                    const float want = std::fmin(cyl.radius * (cyl.halfWrap - std::fabs(phi)), cyl.halfHeight - std::fabs(y));
                    worstE = std::max(worstE, std::fabs(se - want));
                }
                std::printf("room reflections, the widened screen test: %d of 20000 rays hit, worst e %.2e m\n", hits, (double)worstE);
                std::fflush(stdout);
                Check(hits == 20000 && worstE < 1e-4f, "the widened screen test's box keeps the whole widened outline, and e is the distance to the outline");
            }

            // E2: the soft edge, across the image of the screen's left edge in the floor.
            {
                const float eye[3] = { 0.0f, 0.0f, 3.0f };
                const float Dx[3] = { 0.01f, 0, 0 }, Dy[3] = { 0, 0.01f, 0 }, own[3] = { 0, 0, 0 };
                float edge[3];
                screenPoint(0.0f, 0.5f, edge);
                const float fw = 0.02f;             // (|Dx| + |Dy|)(t + t_s): the ray to the image has t + t_s = 1
                bool monotonic = true, ends = true;
                float prevK = -1, at05 = 0, at95 = 0;
                for (int k = -40; k <= 40; k++)
                {
                    // Along the screen from outside its left edge to inside, by the arc on a curved screen.
                    const float s = (float)k * 0.001f;
                    float q[3];
                    if (!curvedCase) { q[0] = edge[0] + s; q[1] = edge[1]; q[2] = 0; }
                    else screenPoint((s + cyl.radius * -cyl.halfWrap) / (2.0f * cyl.halfWidth) + 0.5f, 0.5f, q);
                    q[1] = 2.0f * r.yF - q[1];
                    const float d[3] = { q[0] - eye[0], q[1] - eye[1], q[2] - eye[2] };
                    RoomHit exitH;
                    float p[3], out[3], ks = -1;
                    if (!RoomExit(r, eye, d, exitH) || exitH.face != kFaceFloor) { ends = false; break; }
                    RoomAt(eye, d, exitH.t, p);
                    if (!RoomReflection(c, inputs, kFaceFloor, p, d, exitH.t, Dx, Dy, own, out, &ks)) { ends = false; break; }
                    monotonic = monotonic && ks >= prevK;
                    if (k == -40) ends = ends && ks == 0.0f;
                    if (k == 40) ends = ends && ks == 1.0f;
                    if (prevK < 0.05f && ks >= 0.05f) at05 = s;
                    if (prevK < 0.95f && ks >= 0.95f) at95 = s;
                    prevK = ks;
                }
                std::printf("room reflections, E2 (%s): the soft edge rises from 5%% to 95%% over %.4f m (the footprint %.4f m)\n", which,
                            (double)(at95 - at05), (double)fw);
                std::fflush(stdout);
                Check(monotonic && ends && at95 - at05 > 0.6f * fw && at95 - at05 < 1.2f * fw,
                    "E2: the reflected screen's edge rises monotonically from 0 to 1 over about one footprint");
            }
        }

        // E3: the flat layer's floor reflection under the screen shows the mirror picture, not
        // the darkM footprint: with it at 0.7 the floor sample is Ff x 0.7 brighter than with it darkM.
        {
            RoomView view = fview;
            CurveConstants c;
            RoomLook lk;
            lk.reflect = 40;
            const RoomConstants rc = MakeRoomConstants(room, MakeRoomShading(room, 40, 0x2A3441, A, lk), layout, view, 1920, 1080, 1.0f);
            RoomLightmap lm;
            const float per[kRoomFaces] = { 0.05f, 0.05f, 0.05f, 0.05f, 0.05f, 0.05f };
            constantLight(lm, per);
            RoomMirror grey = ramp, darkM = ramp;
            for (size_t i = 0; i < grey.texels.size(); i++) { grey.texels[i] = 0.7f; darkM.texels[i] = 0.0f; }
            RoomEyeInputs inGrey, inBlack;
            inGrey.rc = inBlack.rc = &rc; inGrey.light = inBlack.light = &lm; inGrey.room = inBlack.room = &room;
            inGrey.mirror = &grey; inBlack.mirror = &darkM;
            const float eye[3] = { 0.0f, 0.0f, 3.0f }, q[3] = { 0.3f, 2.0f * room.yF - 0.2f, 0.0f };
            const float d[3] = { q[0] - eye[0], q[1] - eye[1], q[2] - eye[2] };
            const float Dx[3] = { 1e-4f, 0, 0 }, Dy[3] = { 0, 1e-4f, 0 };
            float Lg[3] = { 0.05f, 0.05f, 0.05f }, Lb[3] = { 0.05f, 0.05f, 0.05f };
            RoomSurfaceInfo ig, ib;
            const bool ran = RoomSurface(rc, kFaceFloor, eye, d, Dx, Dy, Lg, &ig, &c, &inGrey) && RoomSurface(rc, kFaceFloor, eye, d, Dx, Dy, Lb, &ib, &c, &inBlack);
            const float cosn = std::fabs(d[1]) / std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            const float ff = kRoomFloorGloss * RoomFresnel(0.4f, cosn);
            Check(ran && ig.grout == 0.0f && ig.kappaS == 1.0f && std::fabs(ig.fresnel - ff) < 1e-6f && std::fabs((Lg[0] - Lb[0]) - ff * 0.7f) < 1e-6f &&
                  RoomSurface(rc, kFaceFloor, eye, d, Dx, Dy, Lg, nullptr) == false,
                "E3: the flat layer's floor under the screen reflects the mirror picture (Ff x M), not the darkM footprint; flag 32 needs the reflection's inputs");
        }

        // E4: symmetry. A mirrored mirror picture: a left-wall sample equals the mirrored
        // right-wall sample (Glass 60 as well, so that the ground beyond takes part).
        {
            RoomView view = fview;
            CurveConstants c;
            RoomLook lk;
            lk.reflect = 70; lk.glass = 60;
            const RoomConstants rc = MakeRoomConstants(room, MakeRoomShading(room, 40, 0x2A3441, A, lk), layout, view, 1920, 1080, 1.0f);
            RoomLightmap lm;
            const float per[kRoomFaces] = { 0.08f, 0.03f, 0.03f, 0.05f, 0.02f, 0.04f };
            constantLight(lm, per);
            RoomMirror mA = ramp, mB = ramp;
            uint32_t seed = 12345;
            auto rnd = [&seed]() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; };
            // A smooth picture, lopsided left to right (float rounding of 1 - u moves a sample by
            // ~1e-5 texels, which a noisy picture would turn into more than 1e-5 of difference).
            for (int j = 0; j < mA.h; j++)
                for (int i = 0; i < mA.w; i++)
                    for (int ch = 0; ch < 3; ch++)
                    {
                        const float v = 0.4f + 0.25f * std::sin(0.11f * (float)i + (float)ch) * std::cos(0.07f * (float)j) + 0.3f * (float)i / (float)mA.w;
                        mA.texels[((size_t)j * mA.w + i) * 4 + ch] = v;
                        mB.texels[((size_t)j * mA.w + (mA.w - 1 - i)) * 4 + ch] = v;
                    }
            RoomEyeInputs inA, inB;
            inA.rc = inB.rc = &rc; inA.light = inB.light = &lm; inA.room = inB.room = &room; inA.mirror = &mA; inB.mirror = &mB;
            const float eye[3] = { 0.0f, 0.0f, 3.0f };
            const float Dx[3] = { 2e-3f, 0, 0 }, Dy[3] = { 0, 2e-3f, 0 }, Dxm[3] = { -2e-3f, 0, 0 };
            int samples = 0, screenSeen = 0;
            float worst = 0;
            for (int k = 0; k < 2000; k++)
            {
                // Towards the left wall, most of them near the screen's mirror image there (d.z about -0.3).
                const float d[3] = { -1.0f, 0.6f * rnd() - 0.3f, 0.5f * rnd() - 0.6f }, dm[3] = { 1.0f, d[1], d[2] };
                RoomHit exitH;
                if (!RoomExit(room, eye, d, exitH) || exitH.face != kFaceLeft) continue;
                float La[3], Lb[3];
                lm.Sample(kFaceLeft, exitH.u, exitH.v, La);
                lm.Sample(kFaceRight, exitH.u, exitH.v, Lb);     // the side walls share their chart: u along z, v down
                RoomSurfaceInfo ia;
                if (!RoomSurface(rc, kFaceLeft, eye, d, Dx, Dy, La, &ia, &c, &inA) || !RoomSurface(rc, kFaceRight, eye, dm, Dxm, Dy, Lb, nullptr, &c, &inB))
                { worst = 1; break; }
                for (int ch = 0; ch < 3; ch++) worst = std::max(worst, std::fabs(La[ch] - Lb[ch]) / std::max(std::fabs(La[ch]), 1e-3f));
                samples++;
                screenSeen += ia.kappaS > 0;
            }
            std::printf("room reflections, E4: %d wall samples, %d seeing the screen, worst left/right difference %.2e relative\n", samples, screenSeen, (double)worst);
            std::fflush(stdout);
            Check(samples > 1000 && screenSeen > 300 && worst < 1e-5f, "E4: a left-wall sample equals the mirrored right-wall sample, with a mirrored picture");
        }

        // E5: the furnace. Glass 0, the room light 0 and its panel taken out, the glow off. Every
        // texel set so that its coated diffuse light is L0 (L0 / (1 - fbar) on the walls and the
        // ceiling, L0 / (1 - fbar / 2) on the floor, L0 on the front), and the mirror picture L0:
        // a pane (no frame) must show L0, a floor sample off the grout Ff L0 + (1 - Ff) tau L0.
        for (int curvedCase = 0; curvedCase < 2; curvedCase++)
            for (int rp : { 30, 100 })
            {
                const Room& r = curvedCase ? curved : room;
                const Cylinder cyl = curvedCase ? curvedIn.cyl : Cylinder();
                RoomView view = fview;
                view.flatLayer = !curvedCase; view.cyl = cyl;
                CurveConstants c;
                c.radius = cyl.radius; c.halfWrap = cyl.halfWrap; c.halfWidth = cyl.halfWidth; c.halfHeight = cyl.halfHeight;
                RoomLook lk;
                lk.reflect = rp;
                RoomConstants rc = MakeRoomConstants(r, MakeRoomShading(r, 40, 0x2A3441, A, lk), layout, view, 1920, 1080, 1.0f);
                rc.lightX0 = rc.lightX1 = rc.lightZ0 = rc.lightZ1 = 0;
                const float L0 = 0.1f, fbar = rc.fbar;
                const float per[kRoomFaces] = { L0, L0 / (1.0f - fbar), L0 / (1.0f - fbar), L0 / (1.0f - kRoomFloorGloss * fbar), L0 / (1.0f - fbar), L0 / (1.0f - fbar) };
                RoomLightmap lm;
                constantLight(lm, per);
                RoomMirror flat = ramp;
                for (size_t i = 0; i < flat.texels.size(); i++) flat.texels[i] = L0;
                RoomEyeInputs inputs;
                inputs.rc = &rc; inputs.light = &lm; inputs.mirror = &flat; inputs.room = &r;
                const float eye[3] = { 0.0f, 0.05f, 3.0f };
                const float Dx[3] = { 1e-3f, 0, 0 }, Dy[3] = { 0, -1e-3f, 0 };
                uint32_t seed = 777u + (uint32_t)rp;
                auto rnd = [&seed]() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; };
                int panes = 0, floors = 0, screen = 0;
                float worst = 0;
                bool ran = true;
                for (int k = 0; k < 10000; k++)
                {
                    const float d[3] = { 2.0f * rnd() - 1.0f, 2.0f * rnd() - 1.0f, 2.0f * rnd() - 1.0f };
                    RoomHit exitH;
                    if (!RoomExit(r, eye, d, exitH) || exitH.face == kFaceFront) continue;
                    float L[3];
                    lm.Sample(exitH.face, exitH.u, exitH.v, L);
                    RoomSurfaceInfo info;
                    if (!RoomSurface(rc, exitH.face, eye, d, Dx, Dy, L, &info, &c, &inputs)) { ran = false; break; }
                    screen += info.kappaS > 0;
                    if (exitH.face == kFaceFloor)
                    {
                        if (info.grout != 0.0f) continue;
                        float p[3], Px[3], Py[3];
                        const float n[3] = { 0, 1, 0 };
                        const float t = (r.yF - eye[1]) / d[1];
                        RoomAt(eye, d, t, p);
                        RoomPlaneFootprint(t, d, n, Dx, Dy, Px, Py);
                        float g = 0;
                        const float tau = RoomTileFactor(p, RoomFootprintAxis(Px, Py, 0), RoomFootprintAxis(Px, Py, 2), &g);
                        const float want = info.fresnel * L0 + (1.0f - info.fresnel) * tau * L0;
                        worst = std::max(worst, std::fabs(L[0] - want) / want);
                        floors++;
                    }
                    else
                    {
                        if (info.phi != 0.0f || info.kappa != 0.0f) continue;
                        worst = std::max(worst, std::fabs(L[0] - L0) / L0);
                        panes++;
                    }
                }
                std::printf("room reflections, E5 furnace (%s, Reflections %d): %d panes and %d floor samples (%d seeing the screen), worst %.2e relative\n",
                            curvedCase ? "curved" : "flat", rp, panes, floors, screen, (double)worst);
                std::fflush(stdout);
                Check(ran && panes > 1000 && floors > 500 && screen > 100 && worst < 1e-5f,
                    "E5: the furnace - with every surface's coated light L0, a pane shows L0 and the floor Ff L0 + (1 - Ff) tau L0");
            }
    }

    // The full constant buffer preserves v10's rows and zero-initializes the later
    // environment, seating, room life and floating-panel fields when they are off.
    {
        RoomView view;
        view.W = in.W; view.H = in.H; view.glowOn = true; view.glowHalfW = glowHalfW; view.glowHalfH = glowHalfH;
        const RoomConstants rc = MakeRoomConstants(room, shade, layout, view, 1920, 1080, 0.5f);
        const unsigned char* bytes = (const unsigned char*)&rc;
        bool rest = true;
        for (size_t i = offsetof(RoomConstants, glass); i < offsetof(RoomConstants, pitchSide); i++) rest = rest && bytes[i] == 0;
        rest = rest && rc.rpad4 == 0;
        for (size_t i = offsetof(RoomConstants, mirrorW); i < offsetof(RoomConstants, invH); i++) rest = rest && bytes[i] == 0;
        for (size_t i = offsetof(RoomConstants, rpad6); i < offsetof(RoomConstants, tint); i++) rest = rest && bytes[i] == 0;
        // Rows 21-31, the environments: the room's faces white, its bounce on every channel, the rest zero.
        for (int f = 0; f < kRoomFaces; f++) rest = rest && rc.tint[f][0] == 1 && rc.tint[f][1] == 1 && rc.tint[f][2] == 1 && rc.tint[f][3] == 0;
        for (int ch = 0; ch < 3; ch++) rest = rest && rc.bounceRgb[ch] == rc.bounceScale;
        rest = rest && rc.bounceRgb[3] == 0;
        for (size_t i = offsetof(RoomConstants, sconcePitch); i < sizeof(RoomConstants); i++) rest = rest && bytes[i] == 0;
        Check(sizeof(RoomConstants) == 3072 && offsetof(RoomConstants, glass) == 176 && rest,
            "RoomConstants is 3072 bytes; the disabled room, theatre, room life and panel fields and padding are zero");
        Check(rc.pitchSide == room.pitchSide && rc.pitchBack == room.pitchBack && rc.transomY == room.transomY && !RoomLookOn(rc),
            "row 12 carries the frames' bays and crossbar; with the controls at 0 flags 16 and 64 are clear (the plain eye pass)");
        Check(rc.X == room.X && rc.zSide == room.zSide && rc.glowBlock == (uint32_t)layout.block && rc.emitters == (uint32_t)layout.count() &&
              rc.srcW == 1920 && rc.alpha == 0.5f && rc.flags == (kRoomFlagGlow | kRoomFlagDither), "rows 0-10 carry what they carried in v10");
        Check(rc.lightX0 == room.lightX0 && rc.lightX1 == room.lightX1 && rc.lightZ0 == room.lightZ0 && rc.lightZ1 == room.lightZ1 &&
              rc.lightL[0] == 0 && rc.lightL[1] == 0 && rc.lightL[2] == 0 && rc.lightL[3] == 1.0f && rc.lightSeen[0] == 0 && rc.lightSeen[3] == 0,
            "rows 13-15 with the room light off: its panel, no light, and w = the panel fits");
        Check(rc.invH == 1.0f / (room.yC - room.yF) && rc.inv2X == 1.0f / (2.0f * room.X) && rc.invSide == 1.0f / (room.zB - room.zSide) &&
              rc.invFloorZ == 1.0f / (room.zB + room.g) && rc.inv2sMax == 1.0f / (2.0f * room.sMax) && rc.invGlowW == 1.0f / (2.0f * glowHalfW) &&
              rc.invGlowH == 1.0f / (2.0f * glowHalfH) && rc.tanA == 0 && rc.wingS == 0 && rc.scrTanWrap == 0 && rc.scrBoxX == 0 && rc.scrBoxZ == 0,
            "a flat room's rows 17-20: its reciprocals, no wings and no screen box");
        RoomView curvedView = view;
        curvedView.cyl = curvedIn.cyl;
        const RoomConstants crc = MakeRoomConstants(curved, shade, layout, curvedView, 1920, 1080, 0.5f);
        const Cylinder& cy = curvedIn.cyl;
        Check(crc.tanA == curved.sinA / curved.cosA && crc.wingS == curved.R / (curved.Rg * curved.cosA) && crc.invSide == 1.0f / (curved.zB - curved.zSide) &&
              std::fabs(crc.scrTanWrap - std::tan(cy.halfWrap)) < 1e-6f && std::fabs(crc.scrBoxX - (cy.radius * std::sin(cy.halfWrap) + 1e-3f)) < 1e-5f &&
              crc.scrBoxY == cy.halfHeight + 1e-3f && std::fabs(crc.scrBoxZ - (cy.radius * (1.0f - std::cos(cy.halfWrap)) + 1e-3f)) < 1e-5f,
            "a curved room's rows 17-20: the wings' slope and rate, tan(halfWrap), and the screen's box padded by 1 mm");
        Check(FrontDepth(curved, 0.9f * curved.X) == curved.za + (0.9f * curved.X - curved.xa) * (curved.sinA / curved.cosA),
            "FrontDepth with the stored tanA is what it was when it divided");
    }

    // ---- the HLSL's copy of the constants it shares with this header
    {
        const std::string defs = RoomHlslDefines();
        auto value = [&defs](const char* name)
        {
            const std::string key = std::string("#define ") + name + " ";
            const size_t at = defs.find(key);
            if (at == std::string::npos) return std::string();
            const size_t end = defs.find('\n', at);
            return defs.substr(at + key.size(), end == std::string::npos ? std::string::npos : end - at - key.size());
        };
        const std::string pi = value("ROOM_PI"), inside = value("ROOM_INSIDE_FRONT");
        Check(!pi.empty() && std::strtof(pi.c_str(), nullptr) == kRoomPi && std::strtof(inside.c_str(), nullptr) == kRoomInsideFront,
            "the HLSL's floats read back as exactly the C++ values");
        Check(value("ROOM_LIGHTMAP") == "64" && value("ROOM_FACES") == "6" && value("ROOM_FACE_FRONT") == "0" && value("ROOM_FACE_FLOOR") == "3" &&
              value("ROOM_FACE_BACK") == "5" && value("ROOM_EMITTER_FLOAT4S") == "6" && value("ROOM_GROUP_THREADS") == "256" &&
              value("ROOM_FLAG_CURVED") == "1u" && value("ROOM_FLAG_DITHER") == "8u" && value("ROOM_FLAG_LIGHT") == "64u" &&
              value("ROOM_KIND_FOOTPRINT") == "7" && value("ROOM_KIND_OUTSIDE") == "8", "the HLSL's whole-number constants");
        Check(std::strtof(value("ROOM_FOOT_MIN").c_str(), nullptr) == kRoomFootMin && std::strtof(value("ROOM_FOOT_MAX").c_str(), nullptr) == kRoomFootMax,
            "the HLSL's footprint clamps are room.h's");
        const std::string bayer = value("ROOM_BAYER");
        int parsed = 0, matching = 0;
        for (size_t at = bayer.find_first_of("0123456789"); at != std::string::npos; at = bayer.find_first_of("0123456789", at))
        {
            char* end = nullptr;
            const long v = std::strtol(bayer.c_str() + at, &end, 10);
            if (parsed < 64 && v == kRoomBayer[parsed]) matching++;
            parsed++;
            at = (size_t)(end - bayer.c_str());
        }
        Check(parsed == 64 && matching == 64 && bayer.front() == '{' && bayer.back() == '}', "the HLSL's dither matrix is room.h's");
        Check(RoomHlslFloat(64.0f) == "64.0" && RoomHlslFloat(0.5f) == "0.5", "a whole-number float stays a float literal");
        bool roundTrip = true;
        const float awkward[] = { 1.0f / 3.0f, 0.1f, 1e-7f, 20.0f, 3.0e38f, -2.5e-3f, 1.45f, 0.0591f };
        for (float v : awkward) roundTrip = roundTrip && std::strtof(RoomHlslFloat(v).c_str(), nullptr) == v;
        Check(roundTrip, "%.9g reads back as the same float");
    }

    // ---- Stage 1: the eye pass's classification - RoomExit, RoomExitOnFace and RoomScreenHit
    {
        uint32_t seed = 20260921;
        auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777215.0f * 2.0f - 1.0f; };
        auto interior = [&](const Room& r, float p[3])
        {
            for (int k = 0; k < 1000; k++)
            {
                p[0] = rnd() * r.X; p[1] = r.yF + (0.5f + 0.5f * rnd()) * (r.yC - r.yF); p[2] = -r.g + (0.5f + 0.5f * rnd()) * (r.zB + r.g);
                if (RoomInside(r, p)) return true;
            }
            return false;
        };
        RoomInputs in60 = in;
        Check(BuildCylinder(in.W, in.H, 3.0f, 0.6f, in60.cyl), "60% cylinder");
        Room curved60;
        Check(BuildRoom(in60, curved60) && curved60.curved, "the 60% curved room builds");
        struct ExitRoom { const Room* r; const float* eye; const char* what; };
        const ExitRoom exitRooms[] = { { &room, in.eye, "flat" }, { &curved60, in.eye, "60%" }, { &curved, in.eye, "100%" },
                                       { &closeRoom, smallIn.eye, "shortened arc" } };

        // B1: RoomExit (planes first; t straight from the arc's root; reciprocals), 20,000 rays
        // from the eye and 20,000 from points inside, in each room: every ray leaves the room, at
        // the point RoomFacePoint puts at the hit's u and v on its face, with u and v in [0, 1]
        // and, on the front, s as FrontS gives it at the point's x. (This compared RoomExit with
        // the kept v10 copy until that was removed.) B2 on the same rays: the exit's own surface
        // alone (RoomExitOnFace) gives the very same hit, and no other surface claims it (bar a
        // tie at a seam, where the points agree) - so the exit is the nearest surface's.
        long rays = 0, missing = 0, offFace = 0, outsideUv = 0, badS = 0, frontExits = 0;
        long onFaceSame = 0, onFaceDiffer = 0, onFaceRefused = 0, otherClaims = 0, otherWrong = 0;
        float worstPoint = 0, worstS = 0;
        for (const ExitRoom& k : exitRooms)
            for (int i = 0; i < 40000; i++)
            {
                float o[3] = { k.eye[0], k.eye[1], k.eye[2] };
                if (i >= 20000 && !interior(*k.r, o)) { missing++; continue; }
                const float d[3] = { rnd(), rnd(), rnd() };
                RoomHit a;
                const bool ea = RoomExit(*k.r, o, d, a);
                rays++;
                if (!ea) { missing++; continue; }
                const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                const float q[3] = { o[0] + a.t * d[0], o[1] + a.t * d[1], o[2] + a.t * d[2] };
                float fp[3], fn[3];
                if (!RoomFacePoint(*k.r, a.face, a.u, a.v, fp, fn)) offFace++;
                else
                {
                    const float err = std::max(std::max(std::fabs(fp[0] - q[0]), std::fabs(fp[1] - q[1])),
                                               std::max(std::fabs(fp[2] - q[2]), std::fabs(a.y - q[1])));
                    worstPoint = std::max(worstPoint, err);
                    if (err > 1e-5f) offFace++;
                }
                if (a.u < -1e-4f || a.u > 1.0f + 1e-4f || a.v < -1e-4f || a.v > 1.0f + 1e-4f) outsideUv++;
                if (a.face == kFaceFront)
                {
                    frontExits++;
                    const float ds = std::fabs(a.s - FrontS(*k.r, q[0]));
                    worstS = std::max(worstS, ds);
                    if (ds > 1e-5f) badS++;
                }
                float rcp[3];
                RoomRayRcp(d, rcp);
                RoomHit c;
                if (!RoomExitOnFace(*k.r, a.part, o, d, rcp, c)) onFaceRefused++;
                else if (c.face == a.face && c.part == a.part && c.t == a.t && c.u == a.u && c.v == a.v && c.s == a.s && c.y == a.y) onFaceSame++;
                else onFaceDiffer++;
                for (int part = 0; part <= kRoomPartWingR; part++)
                {
                    RoomHit w;
                    if (part == a.part || !RoomExitOnFace(*k.r, part, o, d, rcp, w)) continue;
                    otherClaims++;
                    if (std::fabs(w.t - a.t) > std::max(1e-4f * a.t, 1e-6f / len)) otherWrong++;
                }
            }
        std::printf("room stage 1, B1/B2: %ld rays in 4 rooms; worst exit %.2e m from its face's point at its u/v, worst front s %.2e m "
                    "(%ld front exits); own surface alone: %ld the same hit, %ld refused, %ld different; other surfaces claimed %ld (%ld wrongly)\n",
                    rays, (double)worstPoint, (double)worstS, frontExits, onFaceSame, onFaceRefused, onFaceDiffer, otherClaims, otherWrong);
        std::fflush(stdout);     // Check aborts on a failure, and abort does not flush
        Check(missing == 0 && rays == 4 * 40000, "B1: every ray, from the eye or inside, leaves the room");
        Check(offFace == 0 && outsideUv == 0 && badS == 0 && frontExits > rays / 20,
            "B1: every exit is RoomFacePoint's point at its u and v (within 1e-5 m), u and v in [0, 1], a front exit's s FrontS's "
            "(within 1e-5 m) (flat, 60%, 100%, shortened arc)");
        Check(onFaceDiffer == 0 && onFaceRefused * 2000 <= rays && otherWrong == 0 && otherClaims * 2000 <= rays,
            "B2: the exit's surface alone gives the identical hit, and no other surface claims the exit (bar 0.05% ties)");

        // B2 at the seams: rays aimed 1 mm and 1 cm either side of every edge of the room (and of
        // each arc/wing join) leave through the surface they are aimed at, at the u and v where
        // RoomFacePoint puts the point aimed at; that surface alone gives the identical hit, and
        // the neighbouring surface refuses them.
        long seamRays = 0, seamRight = 0;
        float worstSeamPoint = 0;
        int seamReported = 0;
        for (const ExitRoom& k : exitRooms)
        {
            const Room& r = *k.r;
            float origins[4][3] = { { k.eye[0], k.eye[1], k.eye[2] } };
            bool placed = true;
            for (int n = 1; n < 4; n++) placed = interior(r, origins[n]) && placed;
            Check(placed, "points inside the room for the seam rays");
            auto frontPart = [&r](float x) { return !r.curved || std::fabs(x) <= r.xa ? (int)kFaceFront : (x < 0 ? kRoomPartWingL : kRoomPartWingR); };
            struct Target { float p[3]; int part, neighbour; };
            std::vector<Target> targets;
            const float deltas[2] = { 1e-3f, 1e-2f }, across[6] = { -0.97f, -0.6f, 0.0f, 0.35f, 0.8f, 0.97f };
            for (float dl : deltas)
                for (int f = 0; f < 6; f++)
                {
                    const float frac = ((float)f + 0.5f) / 6.0f;
                    const float z = r.zSide + frac * (r.zB - r.zSide), y = r.yF + frac * (r.yC - r.yF), x = across[f] * r.X;
                    for (float side = -1; side <= 1; side += 2)
                    {
                        const int wall = side < 0 ? kFaceLeft : kFaceRight;
                        const float wx = side * r.X, in1 = side * (r.X - dl);
                        targets.push_back({ { wx, r.yF + dl, z }, wall, kFaceFloor });                   // wall / floor
                        targets.push_back({ { in1, r.yF, z }, kFaceFloor, wall });
                        targets.push_back({ { wx, r.yC - dl, z }, wall, kFaceCeiling });                 // wall / ceiling
                        targets.push_back({ { in1, r.yC, z }, kFaceCeiling, wall });
                        targets.push_back({ { wx, y, r.zB - dl }, wall, kFaceBack });                    // wall / back
                        targets.push_back({ { in1, y, r.zB }, kFaceBack, wall });
                        targets.push_back({ { wx, y, r.zSide + dl }, wall, frontPart(in1) });            // wall / front
                        targets.push_back({ { in1, y, FrontDepth(r, in1) }, frontPart(in1), wall });
                        if (r.curved && r.xa - dl > 0 && r.xa + dl < r.X)                               // arc / wing
                        {
                            const float xArc = side * (r.xa - dl), xWing = side * (r.xa + dl);
                            const int wing = side < 0 ? kRoomPartWingL : kRoomPartWingR;
                            targets.push_back({ { xArc, y, FrontDepth(r, xArc) }, kFaceFront, wing });
                            targets.push_back({ { xWing, y, FrontDepth(r, xWing) }, wing, kFaceFront });
                        }
                    }
                    targets.push_back({ { x, r.yF, FrontDepth(r, x) + dl }, kFaceFloor, frontPart(x) });  // floor / front
                    targets.push_back({ { x, r.yF + dl, FrontDepth(r, x) }, frontPart(x), kFaceFloor });
                    targets.push_back({ { x, r.yC, FrontDepth(r, x) + dl }, kFaceCeiling, frontPart(x) }); // ceiling / front
                    targets.push_back({ { x, r.yC - dl, FrontDepth(r, x) }, frontPart(x), kFaceCeiling });
                    targets.push_back({ { x, r.yF, r.zB - dl }, kFaceFloor, kFaceBack });                // floor / back
                    targets.push_back({ { x, r.yF + dl, r.zB }, kFaceBack, kFaceFloor });
                    targets.push_back({ { x, r.yC, r.zB - dl }, kFaceCeiling, kFaceBack });              // ceiling / back
                    targets.push_back({ { x, r.yC - dl, r.zB }, kFaceBack, kFaceCeiling });
                }
            for (const float* o : origins)
                for (const Target& tg : targets)
                {
                    const float d[3] = { tg.p[0] - o[0], tg.p[1] - o[1], tg.p[2] - o[2] };
                    float rcp[3];
                    RoomRayRcp(d, rcp);
                    RoomHit h, own, other;
                    const bool exits = RoomExit(r, o, d, h);
                    const bool onOwn = RoomExitOnFace(r, tg.part, o, d, rcp, own);
                    const bool onOther = RoomExitOnFace(r, tg.neighbour, o, d, rcp, other);
                    float fp[3] = { 0, 0, 0 }, fn[3];
                    const bool placedAt = exits && RoomFacePoint(r, h.face, h.u, h.v, fp, fn);
                    const float pointOff = std::max(std::fabs(fp[0] - tg.p[0]), std::max(std::fabs(fp[1] - tg.p[1]), std::fabs(fp[2] - tg.p[2])));
                    if (placedAt) worstSeamPoint = std::max(worstSeamPoint, pointOff);
                    const bool right = exits && h.part == tg.part && std::fabs(h.t - 1.0f) < 1e-4f && onOwn && own.part == h.part &&
                                       own.t == h.t && own.u == h.u && own.v == h.v && own.s == h.s && own.y == h.y && !onOther &&
                                       placedAt && pointOff <= 1e-5f;
                    seamRays++;
                    if (right) { seamRight++; continue; }
                    if (seamReported++ < 8)
                        std::printf("seam ray (%s room) to (%.4f, %.4f, %.4f) on part %d: exit %d part %d t %.6f u %.6f v %.6f (%.2e m from the point); "
                                    "own %d; neighbour %d claims %d\n", k.what, (double)tg.p[0], (double)tg.p[1], (double)tg.p[2], tg.part, (int)exits,
                                    h.part, (double)h.t, (double)h.u, (double)h.v, (double)pointOff, (int)onOwn, tg.neighbour, (int)onOther);
                }
        }
        std::printf("room stage 1, B2 seams: %ld of %ld rays either side of every seam right (worst %.2e m from the point aimed at)\n",
                    seamRight, seamRays, (double)worstSeamPoint);
        std::fflush(stdout);     // Check aborts on a failure, and abort does not flush
        Check(seamRays > 2000 && seamRight == seamRays,
            "B2: rays 1 mm and 1 cm either side of every seam (arc/wing, wall/floor, floor/front, ceiling/back, ...) leave where aimed, "
            "at the u and v of the point aimed at (within 1e-5 m), that surface alone agrees and its neighbour refuses them");

        // B3: RoomScreenHit (the box, the tan test, atan2 only on a hit) against CylinderHit, 20,000
        // rays at curves of 1-100%: many aimed at the screen's surface out to a quarter past its
        // outline, the rest anywhere; from points in front of it, some beside its edges.
        const float curves[4] = { 0.01f, 0.1f, 0.6f, 1.0f };
        long screenRays = 0, bothHit = 0, outlineTies = 0, screenWrong = 0, screenBadUv = 0;
        float worstScreenUv = 0;
        for (float curve : curves)
        {
            Cylinder cyl;
            Check(BuildCylinder(in.W, in.H, 3.0f, curve, cyl) && cyl.curved, "a cylinder for the screen test");
            const RoomScreenBox box = RoomScreenBounds(cyl);
            for (int i = 0; i < 5000; i++)
            {
                const float o[3] = { 3.5f * rnd(), rnd(), 3.0f + 1.5f * rnd() };
                float d[3];
                if (i % 2 == 0)
                {
                    const float phi = 1.25f * cyl.halfWrap * rnd(), y = 1.25f * cyl.halfHeight * rnd();
                    d[0] = cyl.radius * std::sin(phi) - o[0]; d[1] = y - o[1]; d[2] = cyl.radius * (1.0f - std::cos(phi)) - o[2];
                }
                else
                {
                    d[0] = rnd(); d[1] = rnd(); d[2] = rnd() - 0.5f;
                }
                float rcp[3];
                RoomRayRcp(d, rcp);
                float ua = 0, va = 0, ub = 0, vb = 0;
                const bool a = CylinderHit(cyl, o, d, &ua, &va), b = RoomScreenHit(cyl, box, o, d, rcp, &ub, &vb);
                screenRays++;
                if (a && b)
                {
                    bothHit++;
                    const float du = std::max(std::fabs(ua - ub), std::fabs(va - vb));
                    worstScreenUv = std::max(worstScreenUv, du);
                    if (du > 1e-5f) screenBadUv++;
                }
                else if (a != b)
                {
                    // Allowed only on the outline: how far the ray's crossing of the whole
                    // cylinder lies from the screen's edge.
                    float phi = 0, y = 0, edge = 1e9f;
                    if (ArcHit(cyl.radius, cyl.radius, 3.1f, 1e30f, o, d, &phi, &y))
                        edge = std::fmin(std::fabs(cyl.radius * (std::fabs(phi) - cyl.halfWrap)), std::fabs(std::fabs(y) - cyl.halfHeight));
                    if (edge < 1e-5f) outlineTies++;
                    else
                    {
                        screenWrong++;
                        if (screenWrong <= 4)
                            std::printf("screen test at %.0f%%: CylinderHit %d, RoomScreenHit %d, %.3e m from the outline (o %.3f %.3f %.3f, d %.4f %.4f %.4f)\n",
                                        (double)curve * 100.0, (int)a, (int)b, (double)edge, (double)o[0], (double)o[1], (double)o[2],
                                        (double)d[0], (double)d[1], (double)d[2]);
                    }
                }
            }
        }
        std::printf("room stage 1, B3: %ld rays, %ld hit both, %ld differ on the outline, %ld elsewhere; worst uv %.2e\n",
                    screenRays, bothHit, outlineTies, screenWrong, (double)worstScreenUv);
        std::fflush(stdout);     // Check aborts on a failure, and abort does not flush
        Check(screenRays == 20000 && bothHit > screenRays / 5 && screenWrong == 0 && outlineTies * 2000 <= screenRays && screenBadUv == 0,
            "B3: RoomScreenHit is CylinderHit - the same hit or miss bar 0.05% within 1e-5 m of the outline, uv within 1e-5 (curves 1-100%)");
    }

    // ---- dither, half floats, heading
    {
        double sum = 0;
        bool differ = false;
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++)
            {
                sum += RoomDither(0, x, y);
                if (RoomDither(0, x, y) != RoomDither(1, x, y)) differ = true;
                Check(std::fabs(RoomDither(0, x, y)) < 0.5f / 255.0f, "the dither stays within half a step");
            }
        Check(std::fabs(sum) < 1e-6 && differ, "the dither averages to zero and differs between the eyes");
    }
    Check(RoomHalfToFloat(0x3C00) == 1.0f && RoomHalfToFloat(0x3800) == 0.5f && RoomHalfToFloat(0) == 0.0f &&
          std::fabs(RoomHalfToFloat(0x0001) - 5.96046448e-8f) < 1e-12f && RoomHalfToFloat(0xC000) == -2.0f, "half floats");
    {
        const float yaw = 0.7f;
        const XrQuaternionf pure{ 0, std::sin(0.5f * yaw), 0, std::cos(0.5f * yaw) };
        const XrQuaternionf keep = YawOnly(pure);
        Check(std::fabs(keep.y - pure.y) < 1e-5f && std::fabs(keep.w - pure.w) < 1e-5f, "a level heading is kept");
        // Pitch down 30 degrees after the yaw: q = yaw * pitch.
        const float pitch = -0.52f;
        const float sy = std::sin(0.5f * yaw), cy = std::cos(0.5f * yaw), sp = std::sin(0.5f * pitch), cp = std::cos(0.5f * pitch);
        const XrQuaternionf tilted{ cy * sp, sy * cp, -sy * sp, cy * cp };
        const XrQuaternionf level = YawOnly(tilted);
        Check(std::fabs(level.x) < 1e-6f && std::fabs(level.z) < 1e-6f && std::fabs(level.y - sy) < 1e-4f && std::fabs(level.w - cy) < 1e-4f,
            "pitch is removed, the heading kept");
        const XrQuaternionf straightDown{ -std::sin(0.785398f), 0, 0, std::cos(0.785398f) };
        const XrQuaternionf fromUp = YawOnly(straightDown);
        Check(std::fabs(fromUp.y) < 1e-5f && std::fabs(std::fabs(fromUp.w) - 1.0f) < 1e-5f, "looking straight down keeps the heading the head's top points at");
    }
}

// The environments (room.h kRoomEnv*, XENV.md): the room unchanged, the others' colours,
// bounce and controls, the open air's larger room, the lounge's rug and lights, and the
// eye pass's patterns (folds, sconces, stars, the night sky's field and horizon) on the CPU.
// SelfTestRoom compares the GPU with these functions.
static void TestRoomEnvironments()
{
    RoomInputs in;
    in.W = 5.7f; in.H = 5.7f * 9.0f / 16.0f; in.eye[1] = 0.05f; in.eye[2] = 3.0f;
    Room room;
    Check(BuildRoom(in, room) && room.env == kRoomEnvRoom, "env: the room builds as the room");
    const int glowW = 256, glowH = 178;
    const RoomEmitterLayout layout = RoomLayout(in.W, in.H, glowW, glowH);
    std::vector<RoomEmitter> em;
    const float glowHalfW = 0.5f * in.W + room.margin, glowHalfH = 0.5f * in.H + room.margin;
    Check(BuildRoomEmitters(room, in.cyl, in.W, in.H, glowHalfW, glowHalfH, layout, em), "env: emitters build");
    RoomView view;
    view.W = in.W; view.H = in.H; view.glowOn = true; view.glowHalfW = glowHalfW; view.glowHalfH = glowHalfH;
    const float A = in.W * in.H;

    // ---- the room is what it was: colours 1, no night, the bounce rhoBar's on every channel
    RoomLook roomLook;
    roomLook.glass = 40; roomLook.reflect = 30; roomLook.light = 50;
    const RoomShading sRoom = MakeRoomShading(room, 40, 0x2A3441, A, roomLook);
    bool unchanged = sRoom.env == kRoomEnvRoom && sRoom.finish && sRoom.glass == 0.4f && sRoom.reflect == 0.3f;
    for (int f = 0; f < kRoomFaces; f++)
        for (int ch = 0; ch < 3; ch++) unchanged = unchanged && sRoom.tint[f][ch] == 1.0f;
    for (int ch = 0; ch < 3; ch++)
        unchanged = unchanged && sRoom.ambient[ch] == 0.0f && sRoom.rhoBarRgb[ch] == sRoom.rhoBar && sRoom.bounceRgb[ch] == RoomBounceScale(sRoom);
    Check(unchanged, "env: the room keeps its finish, white faces, no night and the bounce of before on every channel");
    {
        // Its lightmap texel is the formula of before to the bit.
        for (int ch = 0; ch < 3; ch++) em[0].L[ch] = 0.3f + 0.1f * (float)ch;
        bool same = true;
        for (int f = 0; f < kRoomFaces; f++)
        {
            float got[3], p[3], n[3];
            Check(RoomTexel(room, sRoom, em, f, 21, 37, got), "env: a texel");
            RoomLightPoint(room, f, 21, 37, p, n);
            float E[3] = { 0, 0, 0 }, flux[3] = { 0, 0, 0 };
            for (const RoomEmitter& e : em)
            {
                if (e.n[3] == 0) continue;
                const float G = RoomFormFactor(p, n, e), a = kRoomPi * e.c[0][3];
                for (int ch = 0; ch < 3; ch++) { E[ch] += e.L[ch] * G; flux[ch] += e.L[ch] * a; }
            }
            const float rho = f == kFaceFloor ? sRoom.rhoFloor : (f == kFaceCeiling ? sRoom.rhoCeiling : sRoom.rhoWall);
            const float shade = f == kFaceFloor ? kRoomShadeFloor : (f == kFaceCeiling ? kRoomShadeCeiling : 1.0f);
            const float b = RoomBounceScale(sRoom);
            for (int ch = 0; ch < 3; ch++) same = same && got[ch] == (rho / kRoomPi) * (E[ch] + flux[ch] * b) + shade * sRoom.world[ch];
        }
        Check(same, "env: the room's lightmap texels are the formula of before, bit for bit");
        for (int ch = 0; ch < 3; ch++) em[0].L[ch] = 0;
    }
    const RoomConstants rcRoom = MakeRoomConstants(room, MakeRoomShading(room, 40, 0, A, RoomLook()), layout, view, 1920, 1080, 1.0f);
    Check(rcRoom.env == 0 && !RoomLookOn(rcRoom) && rcRoom.sconcePitch == 0 && rcRoom.tint[kFaceFloor][1] == 1.0f && rcRoom.ambient[2] == 0,
        "env: the room's constants keep the plain eye pass, with no lights on its walls");

    // ---- the cinema: its colours, Glass and Reflections resting, the room light on, sconces in every bay
    RoomLook cinemaLook = roomLook;
    cinemaLook.env = kRoomEnvCinema;
    const RoomShading sCinema = MakeRoomShading(room, 40, 0, A, cinemaLook);
    Check(sCinema.env == kRoomEnvCinema && !sCinema.finish && sCinema.glass == 0 && sCinema.reflect == 0 && sCinema.fbar == 0 && sCinema.lightOn,
        "env: the cinema rests Glass and Reflections and keeps the room light");
    Check(sCinema.tint[kFaceLeft][0] == kRoomEnvTint[kRoomEnvCinema][kFaceLeft][0] && sCinema.tint[kFaceCeiling][2] == kRoomEnvTint[kRoomEnvCinema][kFaceCeiling][2],
        "env: the cinema's faces take its colours");
    Check(sCinema.rhoBarRgb[0] > sCinema.rhoBarRgb[1] && sCinema.rhoBarRgb[0] < sCinema.rhoBar && sCinema.bounceRgb[0] > sCinema.bounceRgb[1] && sCinema.bounceRgb[1] > 0,
        "env: the cinema's bounce is redder than it is green or blue, and darker than the white room's");
    const RoomConstants rcCinema = MakeRoomConstants(room, sCinema, layout, view, 1920, 1080, 1.0f);
    Check(rcCinema.env == (uint32_t)kRoomEnvCinema && RoomLookOn(rcCinema) && (rcCinema.flags & (kRoomFlagFinish | kRoomFlagReflect)) == 0 &&
          (rcCinema.flags & kRoomFlagLight) != 0, "env: the cinema needs the look eye pass, without the finish or the reflections");
    Check(rcCinema.sconcePitch == room.pitchSide && std::fabs(rcCinema.sconceZ0 - (room.zSide + 0.5f * room.pitchSide)) < 1e-6f &&
          rcCinema.sconceY > room.yF && rcCinema.sconceY < room.yC && rcCinema.haloGain > 0, "env: a sconce in the middle of every bay of the side walls");
    {
        RoomLook dark = cinemaLook;
        dark.light = 0;
        const RoomConstants rcDark = MakeRoomConstants(room, MakeRoomShading(room, 40, 0, A, dark), layout, view, 1920, 1080, 1.0f);
        Check(rcDark.env == (uint32_t)kRoomEnvCinema && RoomLookOn(rcDark) && (rcDark.flags & kRoomFlagLight) == 0,
              "env: the cinema needs the look eye pass with every control at 0");
    }

    // ---- the open air: a larger room, nothing but the field reflects, no bounce, no room light, the night
    RoomInputs openIn = in;
    openIn.env = kRoomEnvOpenAir;
    Room open;
    Check(BuildRoom(openIn, open) && open.env == kRoomEnvOpenAir && open.X >= kRoomOpenHalfWidth && open.zB >= openIn.eye[2] + kRoomOpenBehind &&
          open.yC - open.yF >= kRoomOpenHeight && RoomInside(open, openIn.eye), "env: the open air's room is larger and holds the viewer");
    {
        RoomInputs curvedOpen = openIn;
        Check(BuildCylinder(in.W, in.H, 3.0f, 1.0f, curvedOpen.cyl) && curvedOpen.cyl.curved, "env: a fully curved screen");
        Room co;
        Check(BuildRoom(curvedOpen, co) && co.curved && RoomInside(co, curvedOpen.eye), "env: the open air builds round a fully curved screen too");
    }
    RoomLook openLook = roomLook;
    openLook.env = kRoomEnvOpenAir;
    const RoomShading sOpen = MakeRoomShading(open, 40, 0, A, openLook);
    bool night = sOpen.env == kRoomEnvOpenAir && !sOpen.finish && !sOpen.lightOn && sOpen.lightL[0] == 0;
    for (int ch = 0; ch < 3; ch++)
        night = night && sOpen.bounceRgb[ch] == 0 && sOpen.ambient[ch] == kRoomNight[ch] && sOpen.tint[kFaceLeft][ch] == 0 && sOpen.tint[kFaceFront][ch] == 0 &&
                sOpen.tint[kFaceFloor][ch] > 0;
    Check(night, "env: the open air has no walls, no bounce and no room light, and the night over its field");
    {
        std::vector<RoomEmitter> oem;
        Check(BuildRoomEmitters(open, openIn.cyl, in.W, in.H, glowHalfW, glowHalfH, layout, oem), "env: the open air's emitters build");
        float wall[3], field[3];
        Check(RoomTexel(open, sOpen, oem, kFaceLeft, 30, 30, wall) && RoomTexel(open, sOpen, oem, kFaceFloor, 30, 30, field), "env: open-air texels");
        bool fieldOk = true;
        for (int ch = 0; ch < 3; ch++)
            fieldOk = fieldOk && wall[ch] == 0 && std::fabs(field[ch] - sOpen.tint[kFaceFloor][ch] * kRoomShadeFloor * kRoomNight[ch]) < 1e-9f;
        Check(fieldOk, "env: with a black screen the open air's walls are black and its field shows only the night's house light");
    }
    Check(MakeRoomConstants(open, sOpen, layout, view, 1920, 1080, 1.0f).sconcePitch == 0, "env: no lights on walls the open air has not");

    // ---- the lounge: its rug in front of the viewer, two lamps a side wall
    RoomInputs loungeIn = in;
    loungeIn.env = kRoomEnvLounge;
    Room lounge;
    Check(BuildRoom(loungeIn, lounge) && lounge.env == kRoomEnvLounge, "env: the lounge builds");
    Check(lounge.rugX1 - lounge.rugX0 == kRoomRugW && lounge.rugX0 < loungeIn.eye[0] && lounge.rugX1 > loungeIn.eye[0] &&
          lounge.rugZ0 >= FrontDepth(lounge, lounge.rugX0) + kRoomRugClear - 1e-5f && lounge.rugZ1 <= lounge.zB - kRoomRugClear + 1e-5f &&
          lounge.rugZ0 < loungeIn.eye[2] && lounge.rugZ1 > loungeIn.eye[2], "env: the lounge's rug lies under and in front of the viewer, clear of the walls");
    {
        RoomInputs curvedLounge = loungeIn;
        Check(BuildCylinder(in.W, in.H, 3.0f, 1.0f, curvedLounge.cyl), "env: a curved screen for the lounge");
        Room cl;
        Check(BuildRoom(curvedLounge, cl) && cl.curved && cl.rugZ1 - cl.rugZ0 > 2.5f &&
              cl.rugZ0 >= std::fmax(FrontDepth(cl, cl.rugX0), FrontDepth(cl, cl.rugX1)) + kRoomRugClear - 1e-5f,
              "env: behind a curved screen the rug keeps clear of the front behind it, not of its far ends");
    }
    RoomLook loungeLook = roomLook;
    loungeLook.env = kRoomEnvLounge;
    const RoomShading sLounge = MakeRoomShading(lounge, 40, 0, A, loungeLook);
    const RoomConstants rcLounge = MakeRoomConstants(lounge, sLounge, layout, view, 1920, 1080, 1.0f);
    Check(rcLounge.env == (uint32_t)kRoomEnvLounge && std::fabs(rcLounge.sconcePitch - 0.5f * (lounge.zB - lounge.zSide)) < 1e-6f &&
          rcLounge.rugX0 == lounge.rugX0 && rcLounge.rugZ1 == lounge.rugZ1 && sLounge.lightOn, "env: the lounge's two lamps a wall, its rug and its room light");
    RoomLook unknown;
    unknown.env = kRoomEnvCount;
    Check(MakeRoomShading(lounge, 40, 0, A, unknown).env == kRoomEnvRoom, "env: an unknown environment is the room");
    unknown.env = -1;
    Check(MakeRoomShading(lounge, 40, 0, A, unknown).env == kRoomEnvRoom, "env: a negative environment is the room");

    // ---- folds: the box-filtered cosine
    {
        bool folds = std::fabs(RoomFolds(0.07f, 0.3f, 0) - std::cos(2.0f * kRoomPi * 0.07f / 0.3f)) < 1e-5f && std::fabs(RoomFolds(0.1f, 0.3f, 0.3f)) < 1e-5f &&
                     RoomFolds(0.1f, 0.3f, 0.31f) == 0 && RoomFolds(0.1f, 0.3f, 1.0f) == 0;
        float mean = 0, worst = 0;
        const int n = 3000;
        for (int i = 0; i < n; i++)
        {
            const float s = 0.3f * ((float)i + 0.5f) / (float)n, v = RoomFolds(s, 0.3f, 0.1f);
            mean += v / (float)n;
            worst = std::max(worst, std::fabs(v));
        }
        // The filter's gain at f = P/3: sinc(pi / 3).
        const float gain = std::sin(kRoomPi / 3) / (kRoomPi / 3);
        folds = folds && std::fabs(mean) < 1e-3f && std::fabs(worst - gain) < 2e-3f;
        // Against a brute-force box filter.
        const float s = 1.234f, f = 0.07f;
        float box = 0;
        for (int i = 0; i < 4000; i++) box += std::cos(2.0f * kRoomPi * (s - 0.5f * f + f * ((float)i + 0.5f) / 4000.0f) / 0.3f) / 4000.0f;
        // 100.2 m is 334 whole periods: the same fold there.
        folds = folds && std::fabs(box - RoomFolds(s, 0.3f, f)) < 1e-4f && std::fabs(RoomFolds(100.2f + s, 0.3f, f) - RoomFolds(s, 0.3f, f)) < 2e-3f;
        Check(folds, "env: folds are the box-filtered cosine (mean 0, gain sinc, 0 from a whole period), also far from the origin");
    }

    // ---- sconces: a body at each light, its fan of light round it
    {
        float halo = 0;
        const float zc = rcCinema.sconceZ0 + rcCinema.sconcePitch;
        const float body = RoomSconce(rcCinema, zc, rcCinema.sconceY, 0.01f, 0.01f, &halo);
        float hl = 0, hr = 0, hUp = 0, hDown = 0;
        RoomSconce(rcCinema, zc - 0.2f, rcCinema.sconceY + 0.5f, 1e-4f, 1e-4f, &hl);
        RoomSconce(rcCinema, zc + 0.2f, rcCinema.sconceY + 0.5f, 1e-4f, 1e-4f, &hr);
        RoomSconce(rcCinema, zc, rcCinema.sconceY + 0.3f, 1e-4f, 1e-4f, &hUp);
        RoomSconce(rcCinema, zc, rcCinema.sconceY - 0.3f, 1e-4f, 1e-4f, &hDown);
        float between = 1;
        const float gap = RoomSconce(rcCinema, zc + 0.5f * rcCinema.sconcePitch, rcCinema.sconceY, 1e-4f, 1e-4f, &between);
        Check(std::fabs(body - 1.0f) < 1e-4f && std::fabs(halo - 1.0f) < 1e-5f && std::fabs(hl - hr) < 1e-4f && hUp > hDown && gap < 1e-6f && between < 0.01f,
              "env: a sconce's body at its light, its fan symmetric and rising more than it falls, nothing between two lights");
        float none = 1;
        Check(RoomSconce(rcRoom, zc, rcCinema.sconceY, 0.01f, 0.01f, &none) == 0 && none == 0, "env: walls with no lights have none");
    }

    // ---- stars: kept within their cells, and their light kept as a pixel grows
    {
        // Find a star near the zenith (face +y), climb to its peak, and measure its light at two pixel sizes.
        float c[3] = { 0, 0, 0 };
        bool found = false;
        for (int j = 0; j < 200 && !found; j++)
            for (int i = 0; i < 200 && !found; i++)
            {
                float n[3] = { -0.5f + (float)i / 200.0f, 1.0f, -0.5f + (float)j / 200.0f };
                const float l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                for (float& x : n) x /= l;
                float rgb[3];
                if (RoomStars(n, 1e-6f, rgb) > 1e-3f) { c[0] = n[0]; c[1] = n[1]; c[2] = n[2]; found = true; }
            }
        Check(found, "env: there are stars overhead");
        for (int it = 0; it < 4000; it++)
        {
            float rgb[3], bestI = RoomStars(c, 1e-6f, rgb), bestC[3] = { c[0], c[1], c[2] };
            for (int k = 0; k < 4; k++)
            {
                float t[3] = { c[0] + (k == 0 ? 1e-5f : (k == 1 ? -1e-5f : 0.0f)), c[1], c[2] + (k == 2 ? 1e-5f : (k == 3 ? -1e-5f : 0.0f)) };
                const float l = std::sqrt(t[0] * t[0] + t[1] * t[1] + t[2] * t[2]);
                for (float& x : t) x /= l;
                const float I = RoomStars(t, 1e-6f, rgb);
                if (I > bestI) { bestI = I; bestC[0] = t[0]; bestC[1] = t[1]; bestC[2] = t[2]; }
            }
            if (bestC[0] == c[0] && bestC[2] == c[2]) break;
            c[0] = bestC[0]; c[1] = bestC[1]; c[2] = bestC[2];
        }
        auto flux = [&](float pa)
        {
            double sum = 0;
            const int n = 400;
            const float span = 0.04f, step = span / (float)n;
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++)
                {
                    float t[3] = { c[0] - 0.5f * span + step * ((float)i + 0.5f), c[1], c[2] - 0.5f * span + step * ((float)j + 0.5f) };
                    const float l = std::sqrt(t[0] * t[0] + t[1] * t[1] + t[2] * t[2]);
                    for (float& x : t) x /= l;
                    float rgb[3];
                    sum += (double)RoomStars(t, pa, rgb) * step * step;
                }
            return sum;
        };
        const double sharp = flux(1e-6f), wide = flux(3.0f * kRoomStarCore);
        Check(sharp > 0 && std::fabs(wide / sharp - 1.0) < 0.03, "env: a star's light is the same whether a pixel is finer or coarser than it");
        float rgb[3];
        Check(RoomStars(c, 1.0f, rgb) > 0 && RoomStars(c, 1.0f, rgb) < RoomStars(c, 1e-6f, rgb) && rgb[0] > 0 && rgb[2] > 0,
              "env: a star seen through a huge pixel stays in its cell, dimmer");
    }

    // ---- the night sky: the horizon meets the field, the field meets the floor's lightmap
    {
        RoomLightmap light;
        light.texels.assign((size_t)kRoomFaces * kRoomLightmap * kRoomLightmap * 4, 0.0f);
        for (int j = 0; j < kRoomLightmap; j++)
            for (int i = 0; i < kRoomLightmap; i++)
                for (int ch = 0; ch < 3; ch++)
                    light.texels[(((size_t)kFaceFloor * kRoomLightmap + j) * kRoomLightmap + i) * 4 + ch] = 0.01f + 0.002f * (float)(i + j) + 0.001f * (float)ch;
        const RoomConstants rc = MakeRoomConstants(open, sOpen, layout, view, 1920, 1080, 1.0f);
        const float o[3] = { 0, 0.05f, 3.0f }, Dx[3] = { 1e-3f, 0, 0 }, Dy[3] = { 0, 1e-3f, 0 };
        float above[3], below[3];
        const float up[3] = { 0, 1e-4f, -1.0f }, down[3] = { 0, -2e-4f, -1.0f };
        int kindUp = 0, kindDown = 0;
        Check(RoomNightSky(rc, light, o, up, Dx, Dy, above, &kindUp, nullptr) && RoomNightSky(rc, light, o, down, Dx, Dy, below, &kindDown, nullptr) &&
              kindUp == kRoomPartHills && kindDown == kRoomPartField, "env: hills just above the horizon ahead, the field just below");
        Check(std::fabs(above[0] - below[0]) < 2e-4f && std::fabs(above[2] - below[2]) < 2e-4f, "env: the far field fades into the hills' colour at the horizon");
        // A ray onto the field inside the floor: the lightmap's floor there, under the fog.
        const float d[3] = { 0.3f, -1.0f, -0.4f };
        float out[3], Lf[3];
        Check(RoomNightSky(rc, light, o, d, Dx, Dy, out, nullptr, nullptr), "env: the field");
        const float tg = (rc.yF - o[1]) / d[1];
        const float q[3] = { o[0] + tg * d[0], rc.yF, o[2] + tg * d[2] };
        Check(light.Sample(kFaceFloor, (q[0] + rc.X) * rc.inv2X, (q[2] + rc.g) * rc.invFloorZ, Lf), "env: the lightmap there");
        const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), fog = 1.0f - std::exp(-tg * len / kRoomHillFog);
        bool onFloor = true;
        for (int ch = 0; ch < 3; ch++)
        {
            const float G = kRoomShadeFloor * rc.tint[kFaceFloor][ch] * (rc.world[ch] + rc.ambient[ch]), Hc = kRoomHills[ch] + 0.5f * G;
            onFloor = onFloor && std::fabs(out[ch] - (Lf[ch] + (Hc - Lf[ch]) * fog)) < 1e-6f;
        }
        Check(onFloor, "env: inside the room the field is the floor's lightmap");
        // Either side of the floor's edge (the side wall's foot), the field is continuous.
        auto fieldAt = [&](float x, float out3[3])
        {
            const float dir[3] = { x - o[0], rc.yF - o[1], 2.0f - o[2] };
            return RoomNightSky(rc, light, o, dir, Dx, Dy, out3, nullptr, nullptr);
        };
        float inside[3], outside[3], beyond[3];
        Check(fieldAt(rc.X - 1e-4f, inside) && fieldAt(rc.X + 1e-4f, outside) && fieldAt(rc.X + 3.0f * kRoomFieldFall, beyond), "env: the field round the floor's edge");
        Check(std::fabs(inside[0] - outside[0]) < 1e-4f && std::fabs(inside[2] - outside[2]) < 1e-4f, "env: no seam where the floor's lightmap ends");
        Check(beyond[0] < outside[0], "env: past the floor the screen's light on the field falls off");
    }

    // ---- the surfaces: the room untouched, the cinema's masking, the lounge's rug and the open air's sky
    {
        const float o[3] = { 0, 0.05f, 3.0f }, Dx[3] = { 1e-3f, 0, 0 }, Dy[3] = { 0, 1e-3f, 0 };
        float L[3] = { 0.2f, 0.1f, 0.05f };
        const float d[3] = { 0, 0, -1 };
        Check(RoomEnvSurface(rcRoom, kFaceLeft, 0.5f, 0.5f, o, d, Dx, Dy, L, nullptr, nullptr) && L[0] == 0.2f && L[2] == 0.05f, "env: the room's surfaces are not touched");
        // The cinema's front just beside the screen: the masking.
        const float x = 0.5f * in.W + 0.5f * kRoomMaskW;
        const float u = (x + rcCinema.sMax) * rcCinema.inv2sMax, v = rcCinema.yC * rcCinema.invH;
        const float dm[3] = { x - o[0], 0.0f - o[1], -rcCinema.g - o[2] };
        RoomSurfaceInfo info;
        float Lm[3] = { 0.2f, 0.1f, 0.05f };
        Check(RoomEnvSurface(rcCinema, kFaceFront, u, v, o, dm, Dx, Dy, Lm, &info, nullptr) && info.envPart == kRoomPartMask &&
              std::fabs(Lm[0] - 0.2f * kRoomMaskLevel) < 2e-5f, "env: the cinema's masking beside the screen");
        // The lounge's floor in the middle of the rug: the rug's field colour over the oak's.
        const float rx = 0.5f * (rcLounge.rugX0 + rcLounge.rugX1), rz = 0.5f * (rcLounge.rugZ0 + rcLounge.rugZ1);
        const float dr[3] = { rx - o[0], rcLounge.yF - o[1], rz - o[2] };
        float Lr[3] = { 0.2f, 0.1f, 0.05f };
        Check(RoomEnvSurface(rcLounge, kFaceFloor, 0.5f, 0.5f, o, dr, Dx, Dy, Lr, &info, nullptr) && info.envPart == kRoomPartRug &&
              std::fabs(Lr[0] - 0.2f * kRoomRugField[0] / rcLounge.tint[kFaceFloor][0]) < 1e-6f &&
              std::fabs(Lr[2] - 0.05f * kRoomRugField[2] / rcLounge.tint[kFaceFloor][2]) < 1e-6f, "env: the lounge's rug");
        float Ls[3] = { 0.2f, 0.1f, 0.05f };
        const RoomConstants rcOpen = MakeRoomConstants(open, sOpen, layout, view, 1920, 1080, 1.0f);
        const float sky[3] = { 0.1f, 0.8f, -0.2f };
        Check(!RoomEnvSurface(rcOpen, kFaceCeiling, 0.5f, 0.5f, o, sky, Dx, Dy, Ls, &info, nullptr), "env: the open air needs the lightmap for its field");
        RoomLightmap blank;
        blank.texels.assign((size_t)kRoomFaces * kRoomLightmap * kRoomLightmap * 4, 0.0f);
        Check(RoomEnvSurface(rcOpen, kFaceCeiling, 0.5f, 0.5f, o, sky, Dx, Dy, Ls, &info, &blank) && (info.envPart == kRoomPartSky || info.envPart == kRoomPartHills) &&
              Ls[2] > Ls[0], "env: the open air's ceiling is a blue night sky");
    }
}

// The theatre (room.h kRoomEnvTheatre, XENV.md "Cinema with seats"): the seat's layout and
// distance, the stands round the viewer, rays through them, their light, the constants and
// the coarse patches. SelfTestRoom compares the GPU with these functions.
// RoomStandsTrace with the ray's reciprocal worked out, as the classification has it.
static bool TraceStands(const RoomStands& s, const float o[3], const float d[3], float tMax, RoomStandsHit& h)
{
    // (A zero component's reciprocal is never used: the tracer checks the sign of d first.)
    float rcp[3];
    for (int k = 0; k < 3; k++) rcp[k] = d[k] != 0 ? 1.0f / d[k] : std::numeric_limits<float>::infinity();
    return RoomStandsTrace(s, o, d, rcp, tMax, h);
}

static void TestRoomThemes()
{
    RoomInputs lightingInput; lightingInput.W=5.7f; lightingInput.H=3.20625f; lightingInput.eye[2]=3.2f; lightingInput.env=kRoomEnvDungeon;
    Room lightingRoom; Check(BuildRoom(lightingInput,lightingRoom),"decorative-light test room builds");
    RoomEmitterLayout lightingLayout; RoomView lightingView; lightingView.W=lightingInput.W; lightingView.H=lightingInput.H;
    auto gainAt=[&](int roomLevel,int lightLevel) {
        RoomLook look; look.env=kRoomEnvDungeon; look.light=lightLevel;
        auto shading=MakeRoomShading(lightingRoom,roomLevel,0,lightingInput.W*lightingInput.H,look);
        return RoomDecorationGain(MakeRoomConstants(lightingRoom,shading,lightingLayout,lightingView,1920,1080,1));
    };
    Check(gainAt(40,0)==0 && gainAt(0,100)==0 && std::fabs(gainAt(40,50)-4*gainAt(40,25))<1e-6f && gainAt(80,50)>gainAt(20,50),
        "decorative lights turn off and follow both Room and unsaturated Room light levels");
    for(int env : {kRoomEnvDungeon,kRoomEnvHell,kRoomEnvCyberpunk,kRoomEnvStarship})
    {
        float dark[3]{},low[3]{},high[3]{};
        auto sample=[&](float gain,float* c) {
            if(env<kRoomEnvCyberpunk) ThemeSurface(env,env==kRoomEnvHell ? kFaceFloor:kFaceLeft,env==kRoomEnvHell ? 1.8f:1.0f,env==kRoomEnvHell ? 0.0f:1.86f,0,.005f,.005f,gain,c[0],c[1],c[2]);
            else FutureSurface(env,kFaceLeft,env==kRoomEnvCyberpunk ? 0.0f:.84f,env==kRoomEnvCyberpunk ? 1.9f:.91f,0,.005f,.005f,1,.1f,.5f,gain,c[0],c[1],c[2]);
        };
        sample(0,dark); sample(.01f,low); sample(.25f,high);
        std::fprintf(stderr,"theme dimming %d: dark %.8f, low %.8f, high %.8f\n",env,dark[0]+dark[1]+dark[2],low[0]+low[1]+low[2],high[0]+high[1]+high[2]);
        Check(dark[0]==0 && dark[1]==0 && dark[2]==0 && high[0]+high[1]+high[2]>low[0]+low[1]+low[2],
            "theme fittings have no fixed brightness floor and respond to dimming");
    }
    for (int environment : { kRoomEnvDungeon, kRoomEnvHell })
    {
        RoomInputs input; input.W=5.7f; input.H=3.20625f; input.eye[2]=3.2f; input.env=environment;
        Room room; Check(BuildRoom(input,room) && room.env==environment,"themed room preserves its environment and builds room bounds");
        RoomLook look; look.env=environment; look.glass=100; look.reflect=100; look.light=35;
        const auto shading=MakeRoomShading(room,40,0,input.W*input.H,look);
        Check(shading.env==environment && !shading.finish && shading.glass==0 && shading.reflect==0 && shading.lightOn,
            "themed rooms have their own materials and retain adjustable lighting");
        int details[7]{};
        bool finite=true;
        for (int face=0;face<6;face++) for (int y=0;y<64;y++) for (int x=0;x<96;x++)
        {
            float r=.1f,g=.09f,b=.08f;
            const float across=-4.8f+.1f*float(x), along=(face==3 || face==4 ? 0.0f:room.yF)+.07f*float(y);
            const int detail=ThemeSurface(environment,face,across,along,room.yF,.006f,.006f,1,r,g,b);
            finite=finite && std::isfinite(r) && std::isfinite(g) && std::isfinite(b) && r>=0 && g>=0 && b>=0;
            if (detail>=1 && detail<=6) ++details[detail];
        }
        Check(finite && details[1]>0 && details[2]>0,"theme materials remain finite and draw masonry and arches across all faces");
        Check(environment==kRoomEnvDungeon ? details[3]>0 && details[4]>0 : details[5]>0 && details[6]>0,
            "dungeon draws iron and flames; hell draws lava and inscriptions");
        for (float footprint : {.001f,.1f,2.0f})
        {
            float r=0,g=0,b=0;
            ThemeSurface(environment,kFaceFloor,0,2.8f,room.yF,footprint,footprint,0,r,g,b);
            Check(std::isfinite(r) && std::isfinite(g) && std::isfinite(b),"theme detail remains finite at the seal centre and large footprints");
        }
    }
}

// The luxury theatre (room_luxury.h; its hall is tested by room_luxury_test): its three rows,
// and the room that holds it, for each seat, flat and curved, small screens and large.
static void TestRoomLuxury()
{
    const float distances[3] = { 4.6f, 6.5f, 8.4f };
    for (int seat = 0; seat < 3; seat++)
    {
        RoomTheatre own, theatre, same;
        Check(RoomTheatreSeat(kRoomEnvLuxury, seat, own) && std::fabs(own.distance - distances[seat]) < 1e-5f && own.rows == kRoomLuxuryRows && own.viewerRow == seat,
            "luxury: the rows are 4.6, 6.5 and 8.4 m from the screen");
        Check(RoomTheatreSeat(kRoomEnvTheatre, seat, theatre) && RoomTheatreSeat(seat, same) && theatre.distance == same.distance && theatre.rows == same.rows,
            "luxury: the other theatres keep their rows");
        for (int curved = 0; curved < 2; curved++) for (float width : { 2.0f, 3.8f, 5.7f, 9.0f })
        {
            RoomInputs in; in.W = width; in.H = width * 0.5625f; in.eye[2] = own.distance; in.env = kRoomEnvLuxury; in.seat = seat;
            if (curved) Check(BuildCylinder(in.W, in.H, own.distance, 1.0f, in.cyl), "luxury: test cylinder");
            Room room;
            Check(BuildRoom(in, room) && room.env == kRoomEnvLuxury && room.X >= kRoomLuxuryHalfWidth - 1e-4f && room.X > 0.5f * width && room.zB > own.distance &&
                  room.yC > in.H * 0.5f && room.yF < -0.5f * in.H, "luxury: the room holds the screen and every row");
        }
    }
}

static void TestRoomTheatre()
{
    for (int environment : {kRoomEnvCyberpunk,kRoomEnvStarship})
    {
        RoomInputs input; input.W=5.7f; input.H=3.20625f; input.eye[2]=7.5f; input.env=environment;
        Room room; Check(BuildRoom(input,room) && RoomHasSeats(environment) && room.standsRows>0 && MakeRoomStands(room).rows==room.standsRows,
            "future cinemas build actual tiered seats");
        bool finite=true; int details[5]{};
        for(int face=0;face<6;face++) for(int y=0;y<70;y++) for(int x=0;x<80;x++)
        {
            float r=.1f,g=.1f,b=.1f;
            int part=FutureSurface(environment,face,-4.0f+float(x)*.1f,float(y)*.06f,0,.005f,.005f,1,.1f,.5f,1,r,g,b);
            finite=finite && std::isfinite(r) && std::isfinite(g) && std::isfinite(b) && r>=0 && g>=0 && b>=0;
            if(part>0 && part<5) ++details[part];
        }
        Check(finite && details[1]>0 && details[2]>0 && (environment==kRoomEnvCyberpunk ? details[3]>0 : details[4]>0),
            "future cinema materials draw finite panels, neon, city displays or space viewports");
    }
    float r1=0,g1=0,b1=0,r2=0,g2=0,b2=0;
    FutureSurface(kRoomEnvStarship,kFaceLeft,0,1.95f,0,.005f,.005f,1,.1f,.5f,1,r1,g1,b1);
    FutureSurface(kRoomEnvStarship,kFaceLeft,.1f,1.95f,0,.005f,.005f,1,.1f,.5f,1,r2,g2,b2);
    Check(r1==r2 && g1==g2 && b1==b2,"space beyond the viewport follows ray direction rather than the surface point");
    // ---- the layout: rows a metre apart from 0.8 to 2 screen widths, the seat's distance
    {
        RoomTheatre front, middle, rear, tiny, big, odd;
        Check(RoomTheatreLayout(5.7f, kRoomSeatFront, front) && RoomTheatreLayout(5.7f, kRoomSeatMiddle, middle) && RoomTheatreLayout(5.7f, kRoomSeatRear, rear),
              "theatre: the default screen's layouts");
        Check(front.rows == 8 && middle.rows == 8 && std::fabs(front.pitch - 6.84f / 7.0f) < 1e-5f && std::fabs(front.front - 4.56f) < 1e-5f,
              "theatre: 5.7 m wide: 8 rows 0.977 m apart, the first 4.56 m from the screen");
        Check(front.viewerRow == 0 && std::fabs(front.distance - 4.56f) < 1e-5f && rear.viewerRow == 7 && std::fabs(rear.distance - 11.4f) < 1e-4f &&
              middle.viewerRow == 3 && middle.distance > 1.2f * 5.7f && middle.distance < 1.4f * 5.7f,
              "theatre: front 0.8, rear 2 and middle about 1.3 screen widths away");
        Check(RoomTheatreLayout(1.0f, kRoomSeatMiddle, tiny) && tiny.rows == kRoomRowsMin && tiny.front == kRoomFrontRowMin && tiny.pitch >= kRoomRowPitchMin - 1e-5f &&
              tiny.viewerRow >= 1 && tiny.viewerRow <= tiny.rows - 2, "theatre: a tiny screen keeps four rows at least, no closer than 2 m, a seat between");
        Check(RoomTheatreLayout(10.0f, kRoomSeatRear, big) && big.rows == 13 && std::fabs(big.distance - 20.0f) < 1e-4f, "theatre: a 10 m screen has 13 rows to 20 m");
        Check(RoomTheatreLayout(5.7f, 9, odd) && odd.viewerRow == middle.viewerRow && !RoomTheatreLayout(0.0f, kRoomSeatFront, odd),
              "theatre: an unknown seat is the middle; no screen, no layout");
        RoomTheatre hall;
        Check(RoomTheatreSeat(kRoomSeatRear, hall) && hall.rows == rear.rows && hall.distance == rear.distance && kRoomHallWidth == 5.7f,
              "theatre: the hall's seats are the layout for the default 5.7 m screen");
    }

    // ---- the stands round the middle seat
    RoomTheatre seat;
    Check(RoomTheatreSeat(kRoomSeatMiddle, seat), "theatre: the middle seat");
    {
        // The carpet: its mean over a tile (sampled finely) is the floor's tint, so the
        // lightmap's light is the pattern's; seen from afar (a footprint of many tiles) it
        // filters to the same mean; the lattice's crossing is gold, a cell's heart gold, its
        // diamond teal and the rest burgundy.
        double mean[3] = { 0, 0, 0 };
        const int n = 300;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
            {
                float c[3];
                RoomCarpet(((float)i + 0.5f) * kRoomCarpetTile / n, ((float)j + 0.5f) * kRoomCarpetTile / n, 1e-4f, 1e-4f, c);
                for (int ch = 0; ch < 3; ch++) mean[ch] += c[ch] / ((double)n * n);
            }
        const float* tint = kRoomEnvTint[kRoomEnvTheatre][kFaceFloor];
        float afar[3], gold[3], heart[3], diamond[3], base[3];
        RoomCarpet(0.123f, 0.456f, 7.0f, 7.0f, afar);
        RoomCarpet(0.0f, 0.0f, 1e-4f, 1e-4f, gold);
        RoomCarpet(0.5f * kRoomCarpetTile, 0.0f, 1e-4f, 1e-4f, heart);
        RoomCarpet(0.5f * kRoomCarpetTile + 0.03f, 0.0f, 1e-4f, 1e-4f, diamond);
        RoomCarpet(0.25f * kRoomCarpetTile, 0.0f, 1e-4f, 1e-4f, base);
        bool ok = true;
        for (int ch = 0; ch < 3; ch++)
            ok = ok && std::fabs(mean[ch] - tint[ch]) < 0.01f * tint[ch] + 0.002f && std::fabs(afar[ch] - tint[ch]) < 0.03f * tint[ch] + 0.003f &&
                 std::fabs(gold[ch] - kRoomCarpetGold[ch]) < 1e-4f && std::fabs(heart[ch] - kRoomCarpetGold[ch]) < 1e-4f &&
                 std::fabs(diamond[ch] - kRoomCarpetTeal[ch]) < 1e-4f && std::fabs(base[ch] - kRoomCarpetBase[ch]) < 1e-4f;
        if (!ok)
            fprintf(stderr, "carpet mean %.4f %.4f %.4f, afar %.4f %.4f %.4f\n", mean[0], mean[1], mean[2], afar[0], afar[1], afar[2]);
        Check(ok, "theatre: the carpet's mean is the floor's tint, from afar too; gold lattice and hearts, teal diamonds, burgundy");
    }
    RoomInputs in;
    in.W = 5.7f; in.H = 5.7f * 9.0f / 16.0f; in.eye[1] = 0.05f; in.eye[2] = seat.distance; in.env = kRoomEnvTheatre; in.seat = kRoomSeatMiddle;
    Room room;
    Check(BuildRoom(in, room) && room.env == kRoomEnvTheatre && room.standsRows == seat.rows && room.viewerRow == seat.viewerRow && RoomInside(room, in.eye),
          "theatre: the room builds round the viewer");
    const float viewerTread = room.standsT0 + (float)room.viewerRow * room.standsRiser;
    Check(std::fabs(room.standsZ0 + (float)room.viewerRow * room.standsPitch - in.eye[2]) < 1e-5f && std::fabs(in.eye[1] - viewerTread - kRoomSeatedEye) < 1e-5f,
          "theatre: the viewer's row runs through the head, its tread a seated eye height below it");
    const float rearTread = room.standsT0 + (float)(room.standsRows - 1) * room.standsRiser;
    Check(room.yF <= room.standsT0 - kRoomStageDrop + 1e-5f && room.yF <= -0.5f * in.H - kRoomFloorBelowScreen + 1e-5f && room.yC >= rearTread + kRoomHeadroom - 1e-5f &&
          room.zB >= room.standsZ0 + ((float)room.standsRows - 0.5f) * room.standsPitch + kRoomRearWalk - 1e-4f && room.X >= kRoomStandsWidth * in.W + kRoomAisle - 1e-5f,
          "theatre: the floor in front, the ceiling, the back wall and the side walls make room for the stands");
    Check(room.seatX0 == in.eye[0] && room.seatBlock + 0.5f * kRoomSeatPitch + kRoomAisle <= room.X + 1e-5f, "theatre: the seats line up on the viewer, an aisle each side");
    {
        // The hall does not follow the screen: a 2 m and a 10 m screen get the same rows; the
        // narrow one the hall's own walls (an aisle beyond seats 0.6 x 5.7 m each side), the
        // wide one wider walls round the same rows.
        RoomInputs narrowIn = in, wideIn = in;
        narrowIn.W = 2.0f; narrowIn.H = 2.0f * 9.0f / 16.0f;
        wideIn.W = 10.0f; wideIn.H = 10.0f * 9.0f / 16.0f;
        Room rs, rl;
        Check(BuildRoom(narrowIn, rs) && BuildRoom(wideIn, rl) && rs.standsRows == room.standsRows && rl.standsRows == room.standsRows &&
              rs.standsPitch == room.standsPitch && rl.standsPitch == room.standsPitch && rs.viewerRow == room.viewerRow && rl.viewerRow == room.viewerRow &&
              rs.standsZ0 == room.standsZ0 && std::fabs(rs.X - (kRoomStandsWidth * kRoomHallWidth + kRoomAisle)) < 1e-5f && rl.X > room.X,
              "theatre: the screen's width leaves the hall's rows alone (and its walls, unless wider than 5.7 m)");
    }
    const RoomStands stands = MakeRoomStands(room);
    {
        // Straight down from the eye: the viewer's own seat's cushion.
        const float down[3] = { 0, -1, 0 };
        RoomStandsHit h;
        Check(TraceStands(stands, in.eye, down, 3.0e38f, h) && h.part == kRoomStandCushion && h.normal == 2 &&
              std::fabs(h.t - (kRoomSeatedEye - kRoomCushion[2])) < 1e-4f && h.object == room.standsRows + room.viewerRow * room.seatCols - room.seatJMin,
              "theatre: straight down, the viewer's own seat's cushion");
        Check(h.cell == room.viewerRow, "theatre: a hit says its row");
        // Leaning back and down into the own seat's bounding box: its armrest is still there.
        const float lean[3] = { in.eye[0] + 0.5f * kRoomSeatPitch, viewerTread + 0.85f, in.eye[2] + 0.1f };
        Check(TraceStands(stands, lean, down, 3.0e38f, h) && h.part == kRoomStandArmTop && std::fabs(h.t - (0.85f - kRoomArm[2])) < 1e-4f,
              "theatre: from inside the own seat's bounding box, its armrest below");
        // Down just in front of the own row's seats (behind the row in front's backs): its tread.
        const float gap[3] = { in.eye[0] + kRoomSeatPitch - 0.5f * kRoomSeatPitch + 0.02f, in.eye[1], in.eye[2] - 0.3f };
        Check(TraceStands(stands, gap, down, 3.0e38f, h) && h.part == kRoomStandTread && std::fabs(h.t - kRoomSeatedEye) < 1e-4f,
              "theatre: down in front of the seats, the tread");
        // Down onto the next seat: its cushion's top.
        const float o[3] = { in.eye[0] + kRoomSeatPitch, in.eye[1], in.eye[2] + 0.05f };
        Check(TraceStands(stands, o, down, 3.0e38f, h) && h.part == kRoomStandCushion && h.normal == 2 &&
              std::fabs(h.t - (kRoomSeatedEye - kRoomCushion[2])) < 1e-4f, "theatre: down onto the next seat, its cushion");
        // Between the next two seats: an armrest.
        const float oa[3] = { in.eye[0] + 0.5f * kRoomSeatPitch, in.eye[1], in.eye[2] };
        Check(TraceStands(stands, oa, down, 3.0e38f, h) && h.part == kRoomStandArmTop && h.normal == 2 && std::fabs(h.t - (kRoomSeatedEye - kRoomArm[2])) < 1e-4f,
              "theatre: down between two seats, the top of the armrest's round top");
        // The next seat's back: down onto the crown of its round top, and 5 cm off it, lower on the curve.
        const float zBack = in.eye[2] + 0.5f * (kRoomBack[3] + kRoomBack[4]);
        const float ob[3] = { in.eye[0] + kRoomSeatPitch, in.eye[1], zBack }, ob5[3] = { in.eye[0] + kRoomSeatPitch, in.eye[1], zBack + 0.05f };
        const float crownY = viewerTread + kRoomBack[2] - kRoomBackR + std::sqrt(kRoomBackR * kRoomBackR - 0.05f * 0.05f);
        Check(TraceStands(stands, ob, down, 3.0e38f, h) && h.part == kRoomStandBackTop && h.normal == 2 && std::fabs(h.t - (kRoomSeatedEye - kRoomBack[2])) < 1e-4f &&
              TraceStands(stands, ob5, down, 3.0e38f, h) && h.part == kRoomStandBackTop && std::fabs(in.eye[1] - h.t - crownY) < 1e-4f,
              "theatre: down onto a seat back's round top, on its crown and lower 5 cm off it");
        // Just under the crown, from behind the row into the gap between two backs: the back's
        // flat end (its half disc), where the line through the gap meets it. (From behind: a ray
        // starting between the seats would start inside their bounding boxes, as an eye never does.)
        const float oe[3] = { in.eye[0] + 1.5f * kRoomSeatPitch, viewerTread + kRoomBack[2] - 0.03f, zBack + 0.5f }, west[3] = { -0.05f, 0, -0.5f };
        Check(TraceStands(stands, oe, west, 3.0e38f, h) && h.part == kRoomStandBack && h.normal == 0 && std::fabs(h.t - 1.0f) < 1e-4f,
              "theatre: under the crown into the gap between two backs, the back's flat end");
        // Down past a back's square corner, outside the curve: the cushion behind it is not there, the tread is.
        const float oc[3] = { in.eye[0] + kRoomSeatPitch + kRoomBack[0] - 0.001f, in.eye[1], in.eye[2] + kRoomBack[4] - 0.001f };
        RoomSeatCap cap;
        Check(RoomSeatCapOf(in.eye[0] + kRoomSeatPitch, viewerTread, in.eye[2], 1, cap) && TraceStands(stands, oc, down, 3.0e38f, h) &&
              h.part == kRoomStandBackTop && in.eye[1] - h.t < viewerTread + kRoomBack[2] - 0.04f,
              "theatre: down by a back's corner, the curve lower than the square corner was");
        // Backwards at seat height: under the next row's cushion and back, to the riser of the row after.
        const float low[3] = { in.eye[0], viewerTread + 0.45f, in.eye[2] + 0.5f }, back[3] = { 0, 0, 1 };
        Check(TraceStands(stands, low, back, 3.0e38f, h) && h.part == kRoomStandRiser && h.normal == 5 &&
              std::fabs(low[2] + h.t - (room.standsZ0 + ((float)room.viewerRow + 1.5f) * room.standsPitch)) < 1e-4f,
              "theatre: looking back at seat height, under the next row's seat to the riser of the row after");
        // At the screen: its middle and its bottom edge are seen over the rows in front.
        const float toMiddle[3] = { -in.eye[0], -in.eye[1], -in.eye[2] }, toBottom[3] = { -in.eye[0], -0.5f * in.H - in.eye[1], -in.eye[2] };
        Check(!TraceStands(stands, in.eye, toMiddle, 1.0f, h) && !TraceStands(stands, in.eye, toBottom, 1.0f, h),
              "theatre: from the middle seat the whole screen is seen over the rows in front");
        // Looking forward and down: the backs of the seats in front - grazing, a round top; steeper, a back.
        const float ahead[3] = { 0, -0.5f, -1.0f }, steeper[3] = { 0, -0.7f, -1.0f };
        Check(TraceStands(stands, in.eye, ahead, 3.0e38f, h) && h.part == kRoomStandBackTop && h.normal == 2 &&
              TraceStands(stands, in.eye, steeper, 3.0e38f, h) && h.part == kRoomStandBack && h.normal == 4,
              "theatre: ahead and down, over the seats in front onto a round top, steeper onto a seat's back");
    }

    // ---- the coarse patches and the constants
    RoomEmitterLayout layout = RoomLayout(in.W, in.H, 256, 178);
    std::vector<RoomEmitter> em;
    Check(!BuildRoomEmitters(room, in.cyl, in.W, in.H, 0.5f * in.W + room.margin, 0.5f * in.H + room.margin, layout, em), "theatre: its emitters need the coarse patches");
    layout.coarse = kRoomCoarse;
    Check(BuildRoomEmitters(room, in.cyl, in.W, in.H, 0.5f * in.W + room.margin, 0.5f * in.H + room.margin, layout, em) && (int)em.size() == layout.total() &&
          layout.total() == layout.count() + kRoomCoarse, "theatre: the coarse patches after the room's emitters");
    {
        float area = 0, coarseArea = 0;
        for (int k = 0; k < layout.gridX * layout.gridY; k++) area += em[(size_t)k].c[0][3];
        for (int k = 0; k < kRoomCoarse; k++) coarseArea += em[(size_t)layout.count() + k].c[0][3];
        Check(std::fabs(coarseArea - area) < 1e-3f * area && std::fabs(coarseArea - in.W * in.H) < 1e-3f * in.W * in.H, "theatre: the coarse patches cover the screen once");
        // Their radiance: the exact mean of their picture's pixels, as the screen's patches.
        const int sw = 64, sh = 36;
        std::vector<unsigned char> pic((size_t)sw * sh * 4, 0);
        for (int y = 0; y < sh; y++)
            for (int x = 0; x < sw; x++) pic[((size_t)y * sw + x) * 4 + 0] = x < sw / 2 ? 255 : 0;
        std::vector<unsigned char> glow((size_t)256 * 178 * 4, 0);
        float table[256];
        RoomDecodeTable(table);
        Check(RoomEmitRadiance(layout, pic.data(), sw, sh, sw * 4, glow.data(), 256 * 4, false, 1.0f, table, em), "theatre: emit");
        static_assert(kRoomCoarse == 1, "the test below expects one coarse patch, the whole picture");
        const RoomEmitter& whole = em[(size_t)layout.count()];
        Check(std::fabs(whole.L[0] - 0.5f) < 1e-6f && whole.L[1] == 0 && whole.L[2] == 0, "theatre: the coarse patch is the mean of the whole picture");
        // The lightmap leaves them out: its texel is the same with them dark.
        RoomLook look;
        look.env = kRoomEnvTheatre; look.light = 30;
        const RoomShading sh2 = MakeRoomShading(room, 40, 0, in.W * in.H, look);
        std::vector<RoomEmitter> dark = em;
        for (int k = 0; k < kRoomCoarse; k++) dark[(size_t)layout.count() + k].L[0] = 0;
        float a[3], b[3];
        Check(RoomTexel(room, sh2, em, kFaceFloor, 30, 40, a) && RoomTexel(room, sh2, dark, kFaceFloor, 30, 40, b) && a[0] == b[0],
              "theatre: the lightmap leaves the coarse patches out (they light only the stands)");
        RoomView view;
        view.W = in.W; view.H = in.H; view.glowOn = false; view.glowHalfW = 0.5f * in.W + room.margin; view.glowHalfH = 0.5f * in.H + room.margin;
        const RoomConstants rc = MakeRoomConstants(room, sh2, layout, view, sw, sh, 1.0f);
        Check(rc.env == (uint32_t)kRoomEnvTheatre && RoomLookOn(rc) && rc.standsRows == (uint32_t)room.standsRows && rc.viewerRow == (uint32_t)room.viewerRow &&
              rc.coarseFirst == (uint32_t)layout.count() && rc.coarseCount == (uint32_t)kRoomCoarse && rc.standsZEnd == room.zB && rc.emitters == (uint32_t)layout.count() &&
              rc.sconcePitch == room.pitchSide && (rc.flags & kRoomFlagLight) != 0, "theatre: the constants carry the stands, the coarse patches and the cinema's sconces");
        const RoomStands fromConstants = MakeRoomStands(rc);
        Check(fromConstants.rows == stands.rows && fromConstants.z0 == stands.z0 && fromConstants.t0 == stands.t0 && fromConstants.zEnd == stands.zEnd &&
              fromConstants.x0 == stands.x0 && fromConstants.block == stands.block, "theatre: the stands from the constants are the room's");

        // ---- the stands' light: the screen lights what faces it, not what faces away
        for (int k = 0; k < kRoomCoarse; k++) for (int ch = 0; ch < 3; ch++) em[(size_t)layout.count() + k].L[ch] = 1.0f;
        const RoomEmitter* coarse = em.data() + layout.count();
        const RoomEmitter* lamp = em.data() + (layout.count() - 1);
        const float Dx[3] = { 1e-3f, 0, 0 }, Dy[3] = { 0, 1e-3f, 0 };
        const float zc = room.standsZ0 + (float)(room.viewerRow - 1) * room.standsPitch;
        const float o[3] = { in.eye[0] + kRoomSeatPitch, 0.0f, zc + 0.36f };
        float facing[3], away[3];
        const float toScreen[3] = { 0, 0, -1 }, fromScreen[3] = { 0, 0, 1 };
        // The back of a seat in the row in front, from behind (+z face) and from in front (-z face).
        const float oBehind[3] = { o[0], viewerTread - room.standsRiser + 0.8f, zc + 0.9f }, oFront[3] = { o[0], viewerTread - room.standsRiser + 0.8f, zc - 0.1f };
        Check(RoomStandsColour(rc, coarse, lamp, kRoomStandBack, 4, oBehind, toScreen, (oBehind[2] - (zc + kRoomBack[4])), Dx, Dy, away, nullptr) &&
              RoomStandsColour(rc, coarse, lamp, kRoomStandBack, 5, oFront, fromScreen, ((zc + kRoomBack[3]) - oFront[2]), Dx, Dy, facing, nullptr),
              "theatre: a seat back's two sides");
        Check(facing[0] > 2.0f * away[0] && away[0] > 0, "theatre: a seat back's side towards the screen is lit by it; its other side only by the room light and the bounce");
        // A tread under a seat is darker than the same tread just in front of the seat.
        float under[3], open[3];
        const float dn[3] = { 0, -1, 0 };
        const float oUnder[3] = { o[0], viewerTread - room.standsRiser + 0.3f, zc + 0.05f };
        const float oOpen[3] = { o[0], viewerTread - room.standsRiser + 0.3f, zc - 0.42f };
        Check(RoomStandsColour(rc, coarse, lamp, kRoomStandTread, 2, oUnder, dn, 0.3f, Dx, Dy, under, nullptr) &&
              RoomStandsColour(rc, coarse, lamp, kRoomStandTread, 2, oOpen, dn, 0.3f, Dx, Dy, open, nullptr), "theatre: two treads");
        Check(under[0] < 0.6f * open[0], "theatre: the floor under a seat is darker");
        RoomSurfaceInfo info;
        float strip[3];
        const float oStrip[3] = { 0.5f * (room.seatBlock + 0.5f * kRoomSeatPitch + kRoomArm[0] + room.X), viewerTread + 0.3f,
                                  room.standsZ0 + ((float)room.viewerRow - 0.5f) * room.standsPitch + 0.5f * kRoomNosingW };
        Check(RoomStandsColour(rc, coarse, lamp, kRoomStandTread, 2, oStrip, dn, 0.3f, Dx, Dy, strip, &info) && info.envPart == kRoomPartStep &&
              std::fabs(strip[0] - kRoomStepL[0]*RoomDecorationGain(rc)) < 1e-3f, "theatre: aisle step lights follow the lighting controls");
        RoomConstants unlit=rc; unlit.flags&=~kRoomFlagLight;
        Check(RoomStandsColour(unlit,coarse,nullptr,kRoomStandTread,2,oStrip,dn,.3f,Dx,Dy,strip,nullptr) && std::fabs(strip[0])<1e-6f,
            "theatre: switching room light off switches aisle fittings off");
    }
}

int main(int argc, char** argv)
{
    TestForegroundRefinement();
    TestDesktopControl();
    TestDepthFusion();
    TestDepthEdges();
    TestThinParts();
    TestDepthRefine();
    TestBackLayer();
    TestFrameTiming();
    if (argc > 1)
    {
        const std::string path(argv[1]); DesktopSettings settings;
        Check(ReadDesktopSettings(std::wstring(path.begin(), path.end()), settings), "read C# emitted snapshot");
        Check(settings.width == 6.25f && settings.recenter == 4 && settings.menu == 7 && settings.menuKey == 120 && settings.foreground == 1 && settings.paired == 1 &&
            settings.version == 21 && settings.env == 0 && settings.seat == 1 && settings.layer == 0 && settings.showDepthMap == 0 && settings.roomLightColor == 0xFFB46B && settings.roomGlass == 0,
            "C# to native control contract");
    }
    TestCaptureSelection();
    TestScreenAnchor();
    TestTrackingAndSwapchains();
    TestDepthPolicy();
    TestCaptureResizePixels();
    TestClientCrop();
    TestCaptureClientRegion();
    TestCaptureDownscale();
    TestGpuChoice();
    TestScreenCurve();
    TestRoom();
    TestRoomEnvironments();
    TestRoomThemes();
    TestRoomTheatre();
    TestRoomLuxury();
    std::puts("PASS: room geometry, rays and light, room environments, curved screen geometry, ambilight constants, game/terminal capture selection, stationary screen/recenter/stereo calibration, tracking validity, swapchain failures, depth fallback/recovery, D3D11 resize pixels and bars, window client-area crop, capture downscale, depth GPU choice");
}
