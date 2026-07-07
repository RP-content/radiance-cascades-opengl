#pragma once
#include <algorithm>

// ---------------------------------------------------------------------------
// ProfilerScaleSmoothing
//
// Dynamically adjusts ProfilersWindow::maxFrameTime so the profiler graphs
// always scale sensibly to their content.
//
// Strategy: asymmetric EMA
//   - Scale UP   uses alphaUp   (fast) so a sudden spike is visible immediately.
//   - Scale DOWN uses alphaDown (slow) so the graph doesn't collapse right after
//     a heavy frame passes.
//   A headroom multiplier keeps the tallest bar slightly below the top edge.
//   Result is clamped to [minScale, maxScale].
//
// Usage inside CoreService::RenderProfilerUI() – after LoadFrameData, before Render:
//
//   const float observed = std::max(
//       profilerWindow->cpuGraph.GetTotalTaskTime(0),   // seconds
//       profilerWindow->gpuGraph.GetTotalTaskTime(0));
//
//   profilerWindow->maxFrameTime = graphScale.Update(observed);
//   profilerWindow->Render();
// ---------------------------------------------------------------------------
class ProfilerScaleSmoothing
{
public:
    // alphaUp   : EMA weight for increases  (0..1). 0.1  ≈ reacts in ~10 frames.
    // alphaDown : EMA weight for decreases  (0..1). 0.02 ≈ shrinks over ~50 frames.
    // headroom  : scale multiplier. 1.2 → bars fill ~83 % of graph height.
    // minScale  : floor in seconds. 1/240 ≈ 4 ms.
    // maxScale  : ceiling in seconds. 1/10 = 100 ms.
    explicit ProfilerScaleSmoothing(
        float alphaUp   = 0.10f,
        float alphaDown = 0.02f,
        float headroom  = 1.20f,
        float minScale  = 1.0f / 2000.0f,
        float maxScale  = 1.0f / 10.0f)
        : alphaUp_  (alphaUp)
        , alphaDown_(alphaDown)
        , headroom_ (headroom)
        , minScale_ (minScale)
        , maxScale_ (maxScale)
        , smoothed_ (1.0f / 60.0f)   // warm-start at 60 fps scale
    {}

    // Feed the observed frame time in seconds each frame.
    // Returns the value to assign to profilerWindow->maxFrameTime.
    float Update(float observedSeconds)
    {
        if (observedSeconds > 0.0f)
        {
            const float alpha = (observedSeconds > smoothed_) ? alphaUp_ : alphaDown_;
            smoothed_ += alpha * (observedSeconds - smoothed_);
        }
        return std::clamp(smoothed_ * headroom_, minScale_, maxScale_);
    }

    // Smoothed frame time without headroom – useful for a debug display.
    float GetSmoothedSeconds() const { return smoothed_; }
    float GetSmoothedMs()      const { return smoothed_ * 1000.0f; }

private:
    float alphaUp_;
    float alphaDown_;
    float headroom_;
    float minScale_;
    float maxScale_;
    float smoothed_;
};
