#pragma once

#include "legit_profiler/ProfilerTask.h"

#include <chrono>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "GL/glew.h"

struct ProfilerDebugFlags
{
    bool logCpuPassBegin = false;
    bool logCpuPassEnd = false;
    bool logGpuPassBegin = false;
    bool logGpuPassEnd = false;
    bool logFrameStart = false;
    bool logFrameEnd = false;
    bool logUiDataDump = false;
};

// ---------------------------------------------------------------------------
// FrameProfiler
//
// Threading model: single-threaded, all calls from the render thread.
//
// Triple-buffer layout
// ---------------------
//   Three Buffer slots live in a fixed array (bufferSlots[3]).
//   Three raw pointers (writePtr, pendingPtr, readPtr) rotate through them.
//   The Buffer objects themselves never move - only the pointers change.
//
//   Roles:
//     *writePtr   - accumulates the current frame  (frame N)
//     *pendingPtr - submitted last frame           (frame N-1, GPU may still run)
//     *readPtr    - submitted two frames ago       (frame N-2, GPU guaranteed done)
//
//   FrameEnd rotation (2 pointer swaps, O(1)):
//     swap(writePtr, pendingPtr)   -> old write becomes pending
//     swap(pendingPtr, readPtr)    -> old pending becomes read, old read becomes write
//
//   Why triple and not double?
//   At FrameEnd N the last GPU pass may not yet have completed. Triple-
//   buffering resolves queries that are two full frames old - the GPU always
//   has a complete frame of headroom, no stall or spin-wait needed.
//
//   GL query pools also use the same pointer-based rotation:
//     queryPools[3] are fixed arrays; writePoolPtr/readPoolPtr rotate.
//
//   The first two frames skip GPU resolve (readPtr pool not yet written).
//
// Memory strategy
// ----------------
//   cpuTasks/gpuTasks are never cleared between frames. A write-index resets
//   to 0 each FrameStart; WriteTask() overwrites existing slots in-place,
//   never touching the std::string name field after the first frame.
//   GetColor uses heterogeneous string_view lookup - zero temporary allocation.
// ---------------------------------------------------------------------------
class FrameProfiler
{
public:
    explicit FrameProfiler(
        uint32_t defaultColor = 0xFFA0A0A0u,
        size_t reserveCount = 64,
        size_t maxPassesPerFrame = 64);

    ~FrameProfiler();

    FrameProfiler(const FrameProfiler&) = delete;
    FrameProfiler& operator=(const FrameProfiler&) = delete;

    void FrameStart();
    void FrameEnd();

    struct CpuScope
    {
        CpuScope(FrameProfiler& p, const char* n) : profiler(p), name(n) { profiler.CpuBegin(n); }
        ~CpuScope() { profiler.CpuEnd(name); }
        FrameProfiler& profiler;
        const char* name;
    };

    struct GpuScope
    {
        GpuScope(FrameProfiler& p, const char* n) : profiler(p), name(n) { profiler.GpuBegin(n); }
        ~GpuScope() { profiler.GpuEnd(name); }
        FrameProfiler& profiler;
        const char* name;
    };

    // Always reads *readPtr (frame N-2) - never written while rendering.
    [[nodiscard]] const std::vector<legit::ProfilerTask>& GetCpuTasks() const { return readPtr->cpuTasks; }
    [[nodiscard]] const std::vector<legit::ProfilerTask>& GetGpuTasks() const { return readPtr->gpuTasks; }

    ProfilerDebugFlags debugFlags;
    bool paused = false;

private:
    void CpuBegin(const char* name);
    void CpuEnd(const char* name);
    void GpuBegin(const char* name);
    void GpuEnd(const char* name);

    void ResolveGpuQueries();
    uint32_t GetColor(const char* name) const;

    static void WriteTask(std::vector<legit::ProfilerTask>& vec,
                          size_t idx,
                          const char* name,
                          double startTime,
                          double endTime,
                          uint32_t color);

    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    struct CpuPendingTask
    {
        const char* name;
        TimePoint startTp;
    };

    struct GpuPendingEntry
    {
        const char* name = nullptr;
        GLuint queryBegin = 0;
        GLuint queryEnd = 0;
        bool closed = false;
    };

    struct Buffer
    {
        std::vector<legit::ProfilerTask> cpuTasks;
        std::vector<legit::ProfilerTask> gpuTasks;
        size_t cpuTaskWriteIdx = 0;
        std::vector<CpuPendingTask> cpuStack;
        std::vector<GpuPendingEntry> gpuEntries;

        void reserveAll(size_t n)
        {
            cpuTasks.reserve(n);
            gpuTasks.reserve(n);
            cpuStack.reserve(n);
            gpuEntries.reserve(n);
        }

        // Resets write-state. cpuTasks/gpuTasks are NOT cleared (recycled).
        // cpuStack/gpuEntries hold only trivially-destructible types - clear() = O(1).
        void beginFrame()
        {
            cpuTaskWriteIdx = 0;
            cpuStack.clear();
            gpuEntries.clear();
        }
    };

    // Fixed storage - these objects never move
    static constexpr int kSlots = 3;
    Buffer bufferSlots[kSlots];

    // Rotating pointers into bufferSlots - only these change each frame
    Buffer* writePtr = &bufferSlots[0]; // frame N
    Buffer* pendingPtr = &bufferSlots[1]; // frame N-1
    Buffer* readPtr = &bufferSlots[2]; // frame N-2

    // GL query pools - same rotation scheme as Buffer pointers
    std::vector<GLuint> queryPoolSlots[kSlots];
    std::vector<GLuint>* writePoolPtr = &queryPoolSlots[0]; // written this frame
    std::vector<GLuint>* pendingPoolPtr = &queryPoolSlots[1]; // 1 frame old
    std::vector<GLuint>* readPoolPtr = &queryPoolSlots[2]; // 2 frames old, safe to read

    size_t writePoolIdx = 0; // next free index in *writePoolPtr
    int warmupFrames = 2; // skip GPU resolve for first 2 frames

    TimePoint frameStartTp;

    struct StringHash
    {
        using is_transparent = void;
        size_t operator()(std::string_view sv) const noexcept { return std::hash<std::string_view>{}(sv); }
        size_t operator()(const std::string& s) const noexcept { return std::hash<std::string_view>{}(s); }
    };

    struct StringEqual
    {
        using is_transparent = void;
        bool operator()(const std::string& a, const std::string& b) const noexcept { return a == b; }
        bool operator()(std::string_view a, std::string_view b) const noexcept { return a == b; }
        bool operator()(const std::string& a, std::string_view b) const noexcept { return a == b; }
        bool operator()(std::string_view a, const std::string& b) const noexcept { return a == b; }
    };

    std::unordered_map<std::string, uint32_t, StringHash, StringEqual> passColorMap
    {

        {"GBuffer", legit::Colors::peterRiver},
        {"Lighting", legit::Colors::sunFlower},
        {"RC-Trace", legit::Colors::emerald},
        {"RC-Merge", legit::Colors::alizarin},
        {"PostProcess", legit::Colors::amethyst},
        {"EditorPass", legit::Colors::clouds},
        {"UI", legit::Colors::turqoise},
        {"Composite", legit::Colors::silver},
        {"SceneUpdate", legit::Colors::carrot},
        {"Cull", legit::Colors::nephritis},
        {"SortRenderkeys", legit::Colors::wisteria},
    };

    uint32_t defaultColor;
    size_t maxPassesPerFrame;
};

// ---------------------------------------------------------------------------
// Macros
// ---------------------------------------------------------------------------
#define PROFILE_FRAME_START(profiler)   do { if (!(profiler).paused) (profiler).FrameStart(); } while(0)
#define PROFILE_FRAME_END(profiler)     do { if (!(profiler).paused) (profiler).FrameEnd();   } while(0)

#define PROFILE_CPU_SCOPE(profiler, name) \
std::optional<FrameProfiler::CpuScope> _cpuScope_##__LINE__; \
if (!(profiler).paused) _cpuScope_##__LINE__.emplace((profiler), (name))

#define PROFILE_GPU_SCOPE(profiler, name) \
std::optional<FrameProfiler::GpuScope> _gpuScope_##__LINE__; \
if (!(profiler).paused) _gpuScope_##__LINE__.emplace((profiler), (name))
