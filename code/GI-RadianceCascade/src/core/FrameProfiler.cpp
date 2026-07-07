#include "FrameProfiler.h"

#include <cstdio>

#include "GL/glew.h"


// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------
FrameProfiler::FrameProfiler(
    uint32_t defaultColor,
    size_t   reserveCount,
    size_t   maxPassesPerFrame)
    : defaultColor(defaultColor)
    , maxPassesPerFrame(maxPassesPerFrame)
{
    for (int i = 0; i < kSlots; ++i)
        bufferSlots[i].reserveAll(reserveCount);

    const size_t poolSize = maxPassesPerFrame * 2;
    for (int i = 0; i < kSlots; ++i)
    {
        queryPoolSlots[i].resize(poolSize, 0);
        glGenQueries(static_cast<GLsizei>(poolSize), queryPoolSlots[i].data());
    }
}

FrameProfiler::~FrameProfiler()
{
    for (int i = 0; i < kSlots; ++i)
        if (!queryPoolSlots[i].empty())
            glDeleteQueries(static_cast<GLsizei>(queryPoolSlots[i].size()),
                            queryPoolSlots[i].data());
}

// ---------------------------------------------------------------------------
// FrameStart
// ---------------------------------------------------------------------------
void FrameProfiler::FrameStart()
{
    frameStartTp = Clock::now();
    writePoolIdx = 0;
    writePtr->beginFrame();

    if (debugFlags.logFrameStart)
        std::printf("[Profiler] FrameStart\n");
}

// ---------------------------------------------------------------------------
// FrameEnd
// ---------------------------------------------------------------------------
void FrameProfiler::FrameEnd()
{
    // --- 1. Unclosed scope warnings -----------------------------------------
    if (!writePtr->cpuStack.empty())
    {
        std::printf("[Profiler] WARNING: %zu unclosed CPU scope(s) at FrameEnd:\n",
                    writePtr->cpuStack.size());
        for (const auto& s : writePtr->cpuStack)
            std::printf("           '%s'\n", s.name);
    }
    {
        size_t unclosed = 0;
        for (const auto& e : writePtr->gpuEntries)
            if (!e.closed) ++unclosed;
        if (unclosed > 0)
            std::printf("[Profiler] WARNING: %zu unclosed GPU scope(s) at FrameEnd\n", unclosed);
    }

    // --- 2. Resolve GPU queries from *readPtr (frame N-2, guaranteed done) --
    if (warmupFrames > 0)
        --warmupFrames;
    else
        ResolveGpuQueries();

    // --- 3. Trim CPU tasks to actual written count --------------------------
    if (writePtr->cpuTaskWriteIdx < writePtr->cpuTasks.size())
        writePtr->cpuTasks.resize(writePtr->cpuTaskWriteIdx);

    // --- 4. Rotate Buffer pointers ------------------------------------------
    // Goal: newWrite = oldRead   (recycle the just-consumed read slot)
    //       newPending = oldWrite (this frame's data, GPU still running)
    //       newRead = oldPending  (one frame older, now ready to resolve)
    //
    // Derivation: swap(write,read) then swap(pending,read)
    //   Before:       write=N,   pending=N-1, read=N-2
    //   swap(w,r):    write=N-2, pending=N-1, read=N
    //   swap(p,r):    write=N-2, pending=N,   read=N-1   <-- correct
    std::swap(writePtr,   readPtr);
    std::swap(pendingPtr, readPtr);

    // --- 5. Rotate query pool pointers (identical swap sequence) ------------
    std::swap(writePoolPtr,   readPoolPtr);
    std::swap(pendingPoolPtr, readPoolPtr);

    // --- Optional debug summary ---------------------------------------------
    if (debugFlags.logFrameEnd)
    {
        double cpuTotal = 0.0;
        for (const auto& t : readPtr->cpuTasks)
            cpuTotal += t.endTime - t.startTime;

        double gpuTotal = 0.0;
        for (const auto& t : readPtr->gpuTasks)
            gpuTotal += t.endTime - t.startTime;

        std::printf("[Profiler] FrameEnd  |  CPU %zu tasks %.3f ms  |  GPU %zu tasks %.3f ms\n",
                    readPtr->cpuTasks.size(), cpuTotal * 1000.0,
                    readPtr->gpuTasks.size(), gpuTotal * 1000.0);
    }
}

// ---------------------------------------------------------------------------
// CpuBegin / CpuEnd
// ---------------------------------------------------------------------------
void FrameProfiler::CpuBegin(const char* name)
{
    const TimePoint tp = Clock::now();
    writePtr->cpuStack.push_back({ name, tp });

    if (debugFlags.logCpuPassBegin)
        std::printf("[Profiler] CPU begin: %s\n", name);
}

void FrameProfiler::CpuEnd(const char* name)
{
    const TimePoint endTp = Clock::now();

    auto& stack = writePtr->cpuStack;
    for (int i = static_cast<int>(stack.size()) - 1; i >= 0; --i)
    {
        if (stack[i].name != name)
            continue;

        const double startSec =
            std::chrono::duration<double>(stack[i].startTp - frameStartTp).count();
        const double endSec =
            std::chrono::duration<double>(endTp - frameStartTp).count();

        WriteTask(writePtr->cpuTasks, writePtr->cpuTaskWriteIdx,
                  name, startSec, endSec, GetColor(name));
        ++writePtr->cpuTaskWriteIdx;

        if (i != static_cast<int>(stack.size()) - 1)
            stack[i] = stack.back();
        stack.pop_back();

        if (debugFlags.logCpuPassEnd)
            std::printf("[Profiler] CPU end:   %-24s  %.3f ms\n",
                        name, (endSec - startSec) * 1000.0);
        return;
    }

    std::printf("[Profiler] WARNING: CpuEnd '%s' - no matching CpuBegin\n", name);
}

// ---------------------------------------------------------------------------
// GpuBegin / GpuEnd
// ---------------------------------------------------------------------------
void FrameProfiler::GpuBegin(const char* name)
{
    if (writePoolIdx + 2 > writePoolPtr->size())
    {
        std::printf("[Profiler] WARNING: GPU query pool exhausted, skipping '%s'\n", name);
        return;
    }

    GpuPendingEntry entry;
    entry.name       = name;
    entry.queryBegin = (*writePoolPtr)[writePoolIdx++];
    entry.queryEnd   = (*writePoolPtr)[writePoolIdx++];
    entry.closed     = false;

    glQueryCounter(entry.queryBegin, GL_TIMESTAMP);
    writePtr->gpuEntries.push_back(entry);

    if (debugFlags.logGpuPassBegin)
        std::printf("[Profiler] GPU begin: %s\n", name);
}

void FrameProfiler::GpuEnd(const char* name)
{
    auto& entries = writePtr->gpuEntries;
    for (int i = static_cast<int>(entries.size()) - 1; i >= 0; --i)
    {
        auto& e = entries[i];
        if (e.name != name) continue;
        if (e.closed)       continue;

        glQueryCounter(e.queryEnd, GL_TIMESTAMP);
        e.closed = true;

        if (debugFlags.logGpuPassEnd)
            std::printf("[Profiler] GPU end queued: %s\n", name);
        return;
    }

    std::printf("[Profiler] WARNING: GpuEnd '%s' - no open matching GpuBegin\n", name);
}

// ---------------------------------------------------------------------------
// ResolveGpuQueries
// Reads readPtr->gpuEntries (frame N-2, two full frames old = guaranteed done)
// and writes timing results into readPtr->gpuTasks via the recycling strategy.
// ---------------------------------------------------------------------------
void FrameProfiler::ResolveGpuQueries()
{
    const auto& entries = readPtr->gpuEntries;

    if (entries.empty())
    {
        readPtr->gpuTasks.resize(0);
        return;
    }

    // Find the last closed entry for the availability check
    GLuint lastEndQuery = 0;
    for (int i = static_cast<int>(entries.size()) - 1; i >= 0; --i)
    {
        if (entries[i].closed) { lastEndQuery = entries[i].queryEnd; break; }
    }

    if (lastEndQuery == 0)
    {
        readPtr->gpuTasks.resize(0);
        return;
    }

    // Non-blocking check. With triple-buffering virtually always true.
    // On failure: log the blocking pass name, keep previous frame's GPU data.
    {
        GLint available = 0;
        glGetQueryObjectiv(lastEndQuery, GL_QUERY_RESULT_AVAILABLE, &available);
        if (!available)
        {
            const char* blockingPass = nullptr;
            for (int i = static_cast<int>(entries.size()) - 1; i >= 0; --i)
                if (entries[i].closed) { blockingPass = entries[i].name; break; }

            std::printf("[Profiler] WARNING: GPU queries not yet available "
                        "(last pass: '%s') - keeping previous frame data.\n",
                        blockingPass ? blockingPass : "?");
            return;
        }
    }

    uint64_t gpuBase = 0;
    bool     baseSet = false;
    size_t   gpuIdx  = 0;

    for (const auto& e : entries)
    {
        if (!e.closed) continue;

        uint64_t tsBegin = 0, tsEnd = 0;
        glGetQueryObjectui64v(e.queryBegin, GL_QUERY_RESULT, &tsBegin);
        glGetQueryObjectui64v(e.queryEnd,   GL_QUERY_RESULT, &tsEnd);

        if (!baseSet) { gpuBase = tsBegin; baseSet = true; }

        const double startSec = static_cast<double>(tsBegin - gpuBase) * 1e-9;
        const double endSec   = static_cast<double>(tsEnd   - gpuBase) * 1e-9;

        WriteTask(readPtr->gpuTasks, gpuIdx, e.name, startSec, endSec, GetColor(e.name));
        ++gpuIdx;
    }

    if (gpuIdx < readPtr->gpuTasks.size())
        readPtr->gpuTasks.resize(gpuIdx);
}

// ---------------------------------------------------------------------------
// GetColor / WriteTask
// ---------------------------------------------------------------------------
uint32_t FrameProfiler::GetColor(const char* name) const
{
    auto it = passColorMap.find(std::string_view(name));
    return (it != passColorMap.end()) ? it->second : defaultColor;
}

/*static*/ void FrameProfiler::WriteTask(
    std::vector<legit::ProfilerTask>& vec,
    size_t      idx,
    const char* name,
    double      startTime,
    double      endTime,
    uint32_t    color)
{
    if (idx < vec.size())
    {
        auto& t     = vec[idx];
        t.startTime = startTime;
        t.endTime   = endTime;
        t.color     = color;
    }
    else
    {
        legit::ProfilerTask t;
        t.name      = name;
        t.startTime = startTime;
        t.endTime   = endTime;
        t.color     = color;
        vec.push_back(std::move(t));
    }
}
