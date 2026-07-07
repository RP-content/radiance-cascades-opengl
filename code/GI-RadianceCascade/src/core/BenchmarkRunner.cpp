//
// BenchmarkRunner.cpp - V2
//
#include "BenchmarkRunner.h"

#include "imgui/imgui.h"

#include <ctime>
#include <cstdio>

namespace grc::core
{

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------
void BenchmarkRunner::StartSingle(int width, int height, BenchmarkSceneType scene)
{
    SweepStep s;
    s.width  = width;
    s.height = height;
    s.scene  = scene;
    s.label  = std::to_string(width) + "x" + std::to_string(height) +
               "_" + BenchmarkSceneName(scene);
    StartSweep({s});
}

void BenchmarkRunner::StartSweep(const std::vector<SweepStep>& steps)
{
    if (steps.empty()) return;
    m_steps = steps;
    m_currentStepIdx = 0;
    m_results.clear();
    m_state = State::Switching;
    m_frameInState = 0;
    ResetRunBuffers();
    ApplyCurrentStepSettings();
}

void BenchmarkRunner::Cancel()
{
    m_state = State::Idle;
    m_frameInState = 0;
    m_steps.clear();
    m_currentStepIdx = 0;
    ResetRunBuffers();
}

void BenchmarkRunner::ResetRunBuffers()
{
    m_cpuPasses.clear();
    m_gpuPasses.clear();
    m_frameTotalsCpu.clear();
    m_frameTotalsGpu.clear();
}

void BenchmarkRunner::ApplyCurrentStepSettings()
{
    if (m_currentStepIdx >= static_cast<int>(m_steps.size())) return;
    const auto& step = m_steps[m_currentStepIdx];
    if (onApplyResolution) onApplyResolution(step.width, step.height);
    if (onApplyScene)      onApplyScene(step.scene);
}

// ---------------------------------------------------------------------------
// Tick
// ---------------------------------------------------------------------------
void BenchmarkRunner::Tick(const FrameProfiler& profiler)
{
    switch (m_state)
    {
        case State::Idle:
        case State::Finished:
            return;

        case State::Switching:
        {
            ++m_frameInState;
            if (m_frameInState >= switchCooldownFrames)
            {
                m_state = State::Warmup;
                m_frameInState = 0;
            }
            return;
        }

        case State::Warmup:
        {
            ++m_frameInState;
            if (m_frameInState >= warmupFrames)
            {
                m_state = State::Recording;
                m_frameInState = 0;
                m_cpuPasses.reserve(16);
                m_gpuPasses.reserve(16);
                m_frameTotalsCpu.reserve(static_cast<size_t>(recordFrames));
                m_frameTotalsGpu.reserve(static_cast<size_t>(recordFrames));
            }
            return;
        }

        case State::Recording:
        {
            AccumulateFromTasks(profiler.GetCpuTasks(), m_cpuPasses, m_frameTotalsCpu);
            AccumulateFromTasks(profiler.GetGpuTasks(), m_gpuPasses, m_frameTotalsGpu);

            ++m_frameInState;
            if (m_frameInState >= recordFrames)
            {
                // Aktuellen Lauf abschließen
                m_results.push_back(FinalizeCurrentRun());

                // Nächster Schritt im Sweep?
                ++m_currentStepIdx;
                if (m_currentStepIdx >= static_cast<int>(m_steps.size()))
                {
                    m_state = State::Finished;
                    m_frameInState = 0;
                }
                else
                {
                    m_state = State::Switching;
                    m_frameInState = 0;
                    ResetRunBuffers();
                    ApplyCurrentStepSettings();
                }
            }
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// AccumulateFromTasks
// ---------------------------------------------------------------------------
void BenchmarkRunner::AccumulateFromTasks(
    const std::vector<legit::ProfilerTask>& tasks,
    std::vector<PassSamples>& passes,
    std::vector<double>& frameTotals)
{
    std::unordered_map<std::string, double> perPassMs;
    double frameMs = 0.0;
    for (const auto& t : tasks)
    {
        const double dur = (t.endTime - t.startTime) * 1000.0;
        perPassMs[t.name] += dur;
        frameMs += dur;
    }
    for (auto& kv : perPassMs)
    {
        auto& ps = FindOrCreate(passes, kv.first);
        ps.millis.push_back(kv.second);
    }
    frameTotals.push_back(frameMs);
}

BenchmarkRunner::PassSamples& BenchmarkRunner::FindOrCreate(
    std::vector<PassSamples>& passes, const std::string& name)
{
    for (auto& p : passes)
        if (p.name == name) return p;
    passes.push_back(PassSamples{name, {}});
    passes.back().millis.reserve(1024);
    return passes.back();
}

// ---------------------------------------------------------------------------
// Statistik
// ---------------------------------------------------------------------------
BenchmarkRunner::Stats BenchmarkRunner::Compute(const std::vector<double>& v)
{
    Stats s;
    if (v.empty()) return s;
    s.count = v.size();
    std::vector<double> sorted = v;
    std::sort(sorted.begin(), sorted.end());
    s.min = sorted.front();
    s.max = sorted.back();

    double sum = 0.0;
    for (double x : sorted) sum += x;
    s.mean = sum / static_cast<double>(sorted.size());

    auto percentile = [&sorted](double p) -> double
    {
        if (sorted.empty()) return 0.0;
        const double idx = p * (static_cast<double>(sorted.size()) - 1.0);
        const size_t lo = static_cast<size_t>(std::floor(idx));
        const size_t hi = static_cast<size_t>(std::ceil(idx));
        if (lo == hi) return sorted[lo];
        const double frac = idx - static_cast<double>(lo);
        return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
    };
    s.median = percentile(0.50);
    s.p95    = percentile(0.95);
    s.p99    = percentile(0.99);

    double sqsum = 0.0;
    for (double x : sorted)
    {
        const double d = x - s.mean;
        sqsum += d * d;
    }
    s.stddev = std::sqrt(sqsum / static_cast<double>(sorted.size()));
    return s;
}

BenchmarkRunner::RunResult BenchmarkRunner::FinalizeCurrentRun() const
{
    RunResult r;
    r.step = m_steps[m_currentStepIdx];

    for (auto& p : m_cpuPasses)
        r.cpu.push_back({p.name, Compute(p.millis)});
    for (auto& p : m_gpuPasses)
        r.gpu.push_back({p.name, Compute(p.millis)});

    auto byMean = [](const ResultRow& a, const ResultRow& b)
    { return a.stats.mean > b.stats.mean; };
    std::sort(r.cpu.begin(), r.cpu.end(), byMean);
    std::sort(r.gpu.begin(), r.gpu.end(), byMean);

    r.frameTotalCpu = Compute(m_frameTotalsCpu);
    r.frameTotalGpu = Compute(m_frameTotalsGpu);
    return r;
}

// ---------------------------------------------------------------------------
// CSV-Export
// ---------------------------------------------------------------------------
bool BenchmarkRunner::ExportRunCSV(const RunResult& r) const
{
    const std::time_t now = std::time(nullptr);
    char ts[64];
    std::strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", std::localtime(&now));
    char path[256];
    std::snprintf(path, sizeof(path), "bench_%s_%s.csv",
                  r.step.label.c_str(), ts);

    std::ofstream f(path);
    if (!f.is_open()) return false;

    f << "# Benchmark Export\n";
    f << "# Resolution," << r.step.width << "x" << r.step.height << "\n";
    f << "# Scene," << BenchmarkSceneName(r.step.scene) << "\n";
    f << "# Cascade," << noteCascadeParams << "\n";
    f << "# Hardware," << noteHardware << "\n";
    f << "# Warmup frames," << warmupFrames << "\n";
    f << "# Record frames," << recordFrames << "\n";

    auto writeSection = [&f](const char* section,
                             const std::vector<ResultRow>& rows,
                             const Stats& total)
    {
        f << "\n" << section << "\n";
        f << "pass,count,min_ms,max_ms,mean_ms,median_ms,p95_ms,p99_ms,stddev_ms\n";
        for (const auto& row : rows)
        {
            const auto& s = row.stats;
            f << row.name << "," << s.count << ","
              << s.min << "," << s.max << "," << s.mean << ","
              << s.median << "," << s.p95 << "," << s.p99 << ","
              << s.stddev << "\n";
        }
        f << "FRAME_TOTAL," << total.count << ","
          << total.min << "," << total.max << "," << total.mean << ","
          << total.median << "," << total.p95 << "," << total.p99 << ","
          << total.stddev << "\n";
    };

    writeSection("# CPU", r.cpu, r.frameTotalCpu);
    writeSection("# GPU", r.gpu, r.frameTotalGpu);
    return true;
}

bool BenchmarkRunner::ExportSummaryCSV() const
{
    if (m_results.empty()) return false;

    const std::time_t now = std::time(nullptr);
    char ts[64];
    std::strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", std::localtime(&now));
    char path[256];
    std::snprintf(path, sizeof(path), "bench_summary_%s.csv", ts);

    std::ofstream f(path);
    if (!f.is_open()) return false;

    f << "# Sweep Summary\n";
    f << "# Hardware," << noteHardware << "\n";
    f << "# Cascade," << noteCascadeParams << "\n";
    f << "# Warmup frames," << warmupFrames << "\n";
    f << "# Record frames," << recordFrames << "\n";
    f << "\n";

    // Sammle alle Pass-Namen über alle Läufe -> Spalten
    std::vector<std::string> cpuNames, gpuNames;
    for (const auto& r : m_results)
    {
        for (const auto& row : r.cpu)
        {
            if (std::find(cpuNames.begin(), cpuNames.end(), row.name) == cpuNames.end())
                cpuNames.push_back(row.name);
        }
        for (const auto& row : r.gpu)
        {
            if (std::find(gpuNames.begin(), gpuNames.end(), row.name) == gpuNames.end())
                gpuNames.push_back(row.name);
        }
    }

    // Eine breite Tabelle: pro Lauf eine Zeile, alle Pässe als Spalten (median)
    f << "resolution,scene";
    for (const auto& n : gpuNames) f << ",GPU_" << n << "_median_ms";
    f << ",GPU_FRAME_TOTAL_median_ms";
    for (const auto& n : cpuNames) f << ",CPU_" << n << "_median_ms";
    f << ",CPU_FRAME_TOTAL_median_ms";
    f << "\n";

    auto findStat = [](const std::vector<ResultRow>& rows, const std::string& name) -> double
    {
        for (const auto& r : rows) if (r.name == name) return r.stats.median;
        return 0.0;
    };

    for (const auto& r : m_results)
    {
        f << r.step.width << "x" << r.step.height
          << "," << BenchmarkSceneName(r.step.scene);
        for (const auto& n : gpuNames) f << "," << findStat(r.gpu, n);
        f << "," << r.frameTotalGpu.median;
        for (const auto& n : cpuNames) f << "," << findStat(r.cpu, n);
        f << "," << r.frameTotalCpu.median;
        f << "\n";
    }
    return true;
}

// ---------------------------------------------------------------------------
// UI
// ---------------------------------------------------------------------------
namespace
{
    // Standard-Auflösungen für Sweeps (entspricht eurer Resolution-Tabelle)
    struct ResEntry { int w, h; const char* label; };
    constexpr ResEntry kResolutions[] = {
        {1280, 720,  "720p"},
        {1920, 1080, "1080p"},
        {2560, 1440, "1440p"},
        {3840, 2160, "4K"},
    };
}

void BenchmarkRunner::DrawUI(bool* p_open)
{
    if (!ImGui::Begin("Benchmark", p_open))
    {
        ImGui::End();
        return;
    }

    // ----- Status -----
    const char* stateStr = "Idle";
    switch (m_state)
    {
        case State::Idle:      stateStr = "Idle";      break;
        case State::Switching: stateStr = "Switching"; break;
        case State::Warmup:    stateStr = "Warmup";    break;
        case State::Recording: stateStr = "Recording"; break;
        case State::Finished:  stateStr = "Finished";  break;
    }
    ImGui::Text("State: %s", stateStr);

    if (m_state != State::Idle && m_state != State::Finished
        && !m_steps.empty() && m_currentStepIdx < static_cast<int>(m_steps.size()))
    {
        const auto& s = m_steps[m_currentStepIdx];
        ImGui::Text("Step %d/%zu: %dx%d / %s",
                    m_currentStepIdx + 1, m_steps.size(),
                    s.width, s.height, BenchmarkSceneName(s.scene));

        if (m_state == State::Warmup)
        {
            const float prog = static_cast<float>(m_frameInState) /
                               static_cast<float>(warmupFrames);
            char buf[64];
            std::snprintf(buf, sizeof(buf), "Warmup %d/%d", m_frameInState, warmupFrames);
            ImGui::ProgressBar(prog, ImVec2(-1, 0), buf);
        }
        else if (m_state == State::Recording)
        {
            const float prog = static_cast<float>(m_frameInState) /
                               static_cast<float>(recordFrames);
            char buf[64];
            std::snprintf(buf, sizeof(buf), "Recording %d/%d", m_frameInState, recordFrames);
            ImGui::ProgressBar(prog, ImVec2(-1, 0), buf);
        }
        else if (m_state == State::Switching)
        {
            ImGui::Text("Switching (cooldown %d/%d)...",
                        m_frameInState, switchCooldownFrames);
        }
    }

    // ----- Konfiguration -----
    ImGui::SeparatorText("Configuration");
    ImGui::BeginDisabled(m_state != State::Idle && m_state != State::Finished);
    ImGui::DragInt("Warmup Frames", &warmupFrames, 1.0f, 0, 10000);
    ImGui::DragInt("Record Frames", &recordFrames, 10.0f, 10, 100000);
    ImGui::DragInt("Switch Cooldown", &switchCooldownFrames, 1.0f, 0, 30);
    ImGui::InputText("Hardware Note", noteHardware, sizeof(noteHardware));
    ImGui::InputText("Cascade Note",  noteCascadeParams, sizeof(noteCascadeParams));
    ImGui::EndDisabled();

    // ----- Preset-Auswahl -----
    ImGui::SeparatorText("Single Run");
    static int singleResIdx   = 1;  // 1080p
    static int singleSceneIdx = 3;  // CornellLike

    ImGui::BeginDisabled(m_state != State::Idle && m_state != State::Finished);
    if (ImGui::BeginCombo("Resolution##single", kResolutions[singleResIdx].label))
    {
        for (int i = 0; i < IM_ARRAYSIZE(kResolutions); ++i)
        {
            const bool sel = (singleResIdx == i);
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%s (%dx%d)",
                          kResolutions[i].label,
                          kResolutions[i].w, kResolutions[i].h);
            if (ImGui::Selectable(buf, sel)) singleResIdx = i;
            if (sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    static const BenchmarkSceneType kScenes[] = {
        BenchmarkSceneType::Empty,
        BenchmarkSceneType::SingleLight,
        BenchmarkSceneType::SingleLightOccluder,
        BenchmarkSceneType::CornellLike,
        BenchmarkSceneType::HighOccluderCount,
        BenchmarkSceneType::HighLightCount,
    };
    if (ImGui::BeginCombo("Scene##single", BenchmarkSceneName(kScenes[singleSceneIdx])))
    {
        for (int i = 0; i < IM_ARRAYSIZE(kScenes); ++i)
        {
            const bool sel = (singleSceneIdx == i);
            if (ImGui::Selectable(BenchmarkSceneName(kScenes[i]), sel)) singleSceneIdx = i;
            if (sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    if (ImGui::Button("Run Single", ImVec2(140, 0)))
    {
        StartSingle(kResolutions[singleResIdx].w,
                    kResolutions[singleResIdx].h,
                    kScenes[singleSceneIdx]);
    }
    ImGui::EndDisabled();

    // ----- Sweep-Auswahl -----
    ImGui::SeparatorText("Sweep (mehrere Schritte)");

    // Auswahl: welche Auflösungen?
    static bool resSel[IM_ARRAYSIZE(kResolutions)] = {true, true, true, true};
    ImGui::TextUnformatted("Resolutions:");
    ImGui::SameLine();
    for (int i = 0; i < IM_ARRAYSIZE(kResolutions); ++i)
    {
        ImGui::Checkbox(kResolutions[i].label, &resSel[i]);
        if (i + 1 < IM_ARRAYSIZE(kResolutions)) ImGui::SameLine();
    }

    // Auswahl: welche Szenen?
    static bool sceneSel[IM_ARRAYSIZE(kScenes)] = {false, false, false, true, false, false};
    ImGui::TextUnformatted("Scenes:");
    for (int i = 0; i < IM_ARRAYSIZE(kScenes); ++i)
    {
        ImGui::Checkbox(BenchmarkSceneName(kScenes[i]), &sceneSel[i]);
    }

    ImGui::BeginDisabled(m_state != State::Idle && m_state != State::Finished);
    if (ImGui::Button("Run Sweep", ImVec2(140, 0)))
    {
        std::vector<SweepStep> steps;
        for (int s = 0; s < IM_ARRAYSIZE(kScenes); ++s)
        {
            if (!sceneSel[s]) continue;
            for (int r = 0; r < IM_ARRAYSIZE(kResolutions); ++r)
            {
                if (!resSel[r]) continue;
                SweepStep step;
                step.width  = kResolutions[r].w;
                step.height = kResolutions[r].h;
                step.scene  = kScenes[s];
                step.label  = std::string(kResolutions[r].label) +
                              "_" + BenchmarkSceneName(kScenes[s]);
                // Leerzeichen im Label ersetzen für Dateinamen
                for (auto& c : step.label) if (c == ' ' || c == '+' || c == '/') c = '_';
                steps.push_back(step);
            }
        }
        if (!steps.empty()) StartSweep(steps);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(jede Auflösung x jede aktivierte Szene)");
    ImGui::EndDisabled();

    // ----- Cancel-Button immer sichtbar wenn aktiv -----
    if (m_state == State::Switching || m_state == State::Warmup ||
        m_state == State::Recording)
    {
        if (ImGui::Button("Cancel", ImVec2(140, 0))) Cancel();
    }

    // ----- Ergebnisse -----
    if (!m_results.empty())
    {
        ImGui::Separator();
        ImGui::SeparatorText("Results");

        ImGui::Text("%zu run(s) recorded", m_results.size());

        if (ImGui::Button("Export Summary CSV", ImVec2(180, 0)))
        {
            if (ExportSummaryCSV())
                std::printf("[Benchmark] Summary CSV exported\n");
            else
                std::printf("[Benchmark] Summary export FAILED\n");
        }
        ImGui::SameLine();
        if (ImGui::Button("Export All Single CSVs", ImVec2(180, 0)))
        {
            int ok = 0;
            for (const auto& r : m_results) if (ExportRunCSV(r)) ++ok;
            std::printf("[Benchmark] %d/%zu CSVs exported\n", ok, m_results.size());
        }
        ImGui::SameLine();
        if (ImGui::Button("Clear", ImVec2(80, 0)))
        {
            m_results.clear();
            m_state = State::Idle;
        }

        // Pro Lauf ein Tab
        if (ImGui::BeginTabBar("##results"))
        {
            for (size_t i = 0; i < m_results.size(); ++i)
            {
                const auto& r = m_results[i];
                char tabId[128];
                std::snprintf(tabId, sizeof(tabId), "%dx%d %s##tab%zu",
                              r.step.width, r.step.height,
                              BenchmarkSceneName(r.step.scene), i);

                if (ImGui::BeginTabItem(tabId))
                {
                    auto drawTable = [](const char* title,
                                        const std::vector<ResultRow>& rows,
                                        const Stats& total)
                    {
                        ImGui::Text("%s  (%zu samples)", title, total.count);
                        ImGuiTableFlags flags = ImGuiTableFlags_Borders
                                              | ImGuiTableFlags_RowBg
                                              | ImGuiTableFlags_SizingFixedFit
                                              | ImGuiTableFlags_Resizable;
                        const std::string tableId = std::string("##t_") + title;
                        if (ImGui::BeginTable(tableId.c_str(), 8, flags))
                        {
                            ImGui::TableSetupColumn("Pass");
                            ImGui::TableSetupColumn("min");
                            ImGui::TableSetupColumn("max");
                            ImGui::TableSetupColumn("mean");
                            ImGui::TableSetupColumn("median");
                            ImGui::TableSetupColumn("p95");
                            ImGui::TableSetupColumn("p99");
                            ImGui::TableSetupColumn("stddev");
                            ImGui::TableHeadersRow();

                            auto row = [](const char* name, const Stats& s)
                            {
                                ImGui::TableNextRow();
                                ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(name);
                                ImGui::TableSetColumnIndex(1); ImGui::Text("%.3f", s.min);
                                ImGui::TableSetColumnIndex(2); ImGui::Text("%.3f", s.max);
                                ImGui::TableSetColumnIndex(3); ImGui::Text("%.3f", s.mean);
                                ImGui::TableSetColumnIndex(4); ImGui::Text("%.3f", s.median);
                                ImGui::TableSetColumnIndex(5); ImGui::Text("%.3f", s.p95);
                                ImGui::TableSetColumnIndex(6); ImGui::Text("%.3f", s.p99);
                                ImGui::TableSetColumnIndex(7); ImGui::Text("%.3f", s.stddev);
                            };

                            for (const auto& rr : rows) row(rr.name.c_str(), rr.stats);
                            ImGui::TableNextRow(0, ImGui::GetTextLineHeightWithSpacing());
                            row("TOTAL", total);
                            ImGui::EndTable();
                        }
                    };
                    drawTable("CPU (ms)", r.cpu, r.frameTotalCpu);
                    ImGui::Dummy(ImVec2(0, 6));
                    drawTable("GPU (ms)", r.gpu, r.frameTotalGpu);
                    ImGui::EndTabItem();
                }
            }
            ImGui::EndTabBar();
        }
    }

    ImGui::End();
}

} // namespace grc::core
