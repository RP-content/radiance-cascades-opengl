#pragma once
//
// BenchmarkRunner.h - V2
//
// Sammelt über N Frames die Pass-Zeiten aus dem FrameProfiler und berechnet
// Statistiken pro Pass.
//
// V2-Erweiterungen:
//   - Szenen-Presets (BenchmarkSceneType) für reproduzierbare Mess-Setups
//   - Sweep-Modus: automatisches Durchlaufen aller Auflösungen
//   - Pro-Lauf-Metadaten werden in jedem CSV-Export erfasst
//
// Ablauf eines Sweeps:
//   Idle --[StartSweep]--> Switching --[ein Frame Cooldown]--> Warmup -->
//   Recording --[Resultat speichern]--> (nächste Auflösung) Switching -->
//   ... --[alle durch]--> Finished
//
// Externe Abhängigkeiten:
//   - FrameProfiler             : Datenquelle
//   - scene::Scene              : Szenen-Manipulation
//   - core::CoreService         : Auflösungs-Umschaltung über RenderSettings
//
#include "BenchmarkScenes.h"
#include "FrameProfiler.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace grc::scene { class Scene; }

namespace grc::core
{

class BenchmarkRunner
{
public:
    // -----------------------------------------------------------------------
    // State machine
    // -----------------------------------------------------------------------
    enum class State
    {
        Idle,
        Switching,   // Auflösung/Szene wurde gerade gewechselt, eine Frame pausieren
        Warmup,      // Warmup-Frames laufen
        Recording,   // Aktive Aufnahme
        Finished     // Alle Läufe durch
    };

    // -----------------------------------------------------------------------
    // Eine "Step"-Definition: Auflösung × Szene
    // -----------------------------------------------------------------------
    struct SweepStep
    {
        int width;
        int height;
        BenchmarkSceneType scene;
        std::string label;  // wird für CSV-Datei verwendet
    };

    // -----------------------------------------------------------------------
    // Konfiguration
    // -----------------------------------------------------------------------
    int warmupFrames = 200;   // mit 200 ist die GPU sicher im Boost-State
    int recordFrames = 1000;
    int switchCooldownFrames = 3;  // wie viele Frames nach Auflösungswechsel pausieren

    char noteCascadeParams[128] = "ss=2 sa=2 r0=4 c_count=8 t0=px_diag";
    char noteHardware[128]      = "RX 7900 XTX / Ryzen 9950X3D";

    // -----------------------------------------------------------------------
    // Daten-Container
    // -----------------------------------------------------------------------
    struct PassSamples
    {
        std::string name;
        std::vector<double> millis;
    };

    struct Stats
    {
        size_t count = 0;
        double min=0, max=0, mean=0, median=0, p95=0, p99=0, stddev=0;
    };

    struct ResultRow
    {
        std::string name;
        Stats stats;
    };

    struct RunResult
    {
        SweepStep step;
        std::vector<ResultRow> cpu;
        std::vector<ResultRow> gpu;
        Stats frameTotalCpu;
        Stats frameTotalGpu;
    };

    // -----------------------------------------------------------------------
    // Lifecycle / Steuerung
    // -----------------------------------------------------------------------
    void StartSingle(int width, int height, BenchmarkSceneType scene);
    void StartSweep(const std::vector<SweepStep>& steps);
    void Cancel();

    // Pro Frame nach FrameEnd() aufrufen
    void Tick(const FrameProfiler& profiler);

    // ImGui-Fenster
    void DrawUI(bool* p_open);

    // Hooks, die das Hauptprogramm verbinden muss
    using ResolutionApplyFn = std::function<void(int width, int height)>;
    using SceneApplyFn      = std::function<void(BenchmarkSceneType)>;
    ResolutionApplyFn onApplyResolution;
    SceneApplyFn      onApplyScene;

    // -----------------------------------------------------------------------
    // Statistik
    // -----------------------------------------------------------------------
    static Stats Compute(const std::vector<double>& v);

    [[nodiscard]] State GetState() const { return m_state; }

private:
    State m_state = State::Idle;
    int   m_frameInState = 0;
    int   m_currentStepIdx = 0;
    std::vector<SweepStep> m_steps;

    std::vector<PassSamples> m_cpuPasses;
    std::vector<PassSamples> m_gpuPasses;
    std::vector<double>      m_frameTotalsCpu;
    std::vector<double>      m_frameTotalsGpu;

    std::vector<RunResult> m_results;

    static void AccumulateFromTasks(
        const std::vector<legit::ProfilerTask>& tasks,
        std::vector<PassSamples>& passes,
        std::vector<double>& frameTotals);

    static PassSamples& FindOrCreate(
        std::vector<PassSamples>& passes,
        const std::string& name);

    RunResult FinalizeCurrentRun() const;
    void      ResetRunBuffers();
    void      ApplyCurrentStepSettings();

    bool ExportRunCSV(const RunResult& r) const;
    bool ExportSummaryCSV() const;
};

} // namespace grc::core
