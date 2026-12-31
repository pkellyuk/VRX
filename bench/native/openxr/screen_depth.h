#pragma once
#include <cmath>

// Inputs to the stereo warp, in inverse metres relative to the screen. The
// compositor supplies the screen's own disparity. Zero here stays on the screen.
struct ScreenDepth
{
    float invZNear, invZFar, farGain;
};

// convergence is the percentage of the depth map to put on the screen, or -1
// for the original distance-based calibration. A seat scales the whole scene.
// halfIpdPx is the per-eye shift at infinity on this screen, in colour pixels.
inline ScreenDepth MakeScreenDepth(float distance, bool seated, float convergence,
                                   float strength, float farGain, bool subpixel, float halfIpdPx)
{
    const float nearInv = 1.0f / (seated ? 0.4f * distance : 1.2f);
    const float farInv = 1.0f / (seated ? 4.0f * distance : 12.0f);
    const float plane = 1.0f / distance;
    ScreenDepth depth{ nearInv - plane, farInv - plane, farGain };
    if (convergence >= 0)
    {
        // Translate the range before applying either gain. Changing the gain
        // selector alone would leave the zero-disparity point where it was.
        const float span = nearInv - farInv;
        depth.invZFar = -span * (convergence / 100.0f);
        depth.invZNear = span + depth.invZFar;
    }

    // At infinity the total separation is one IPD. Limit the far slope once
    // per frame so distant details keep their ordering, even at high strength.
    const float outward = -depth.invZFar * distance * strength;
    // Whole-pixel sampling must also fit after rounding. Use the last reachable
    // pixel as its ceiling, without changing the slope again as the user drags.
    const float limit = !subpixel && halfIpdPx > 0 ? std::floor(halfIpdPx) / halfIpdPx : 1.0f;
    if (outward * depth.farGain > limit) depth.farGain = limit / outward;
    return depth;
}
