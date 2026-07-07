//
// UIState.h
//

#ifndef GI_RADIANCECASCADE_UISTATE_H
#define GI_RADIANCECASCADE_UISTATE_H

#include <glm/vec2.hpp>
#include "imgui/imgui.h"
#include "gfx/Renderer.h"

namespace grc::ui
{
    struct RenderSettings
    {
        int selectedResolutionIndex = 8;
        int pendingResolutionIndex = 8;

        gfx::DebugView debugView = gfx::DebugView::PostProcess;

        bool continuousRendering = true;
        bool axisIndicator = true;
        bool editorOverlay = true;
        float exposure = 1.f;
        float gamma = 2.2f;
        bool alphaChannel = true;

        struct Resolution
        {
            int width;
            int height;
            const char* label;
        };

        static constexpr Resolution resolutions[] = {
            {64, 36, "64 x 36"},
            {320, 180, "320 x 180  (180p)"},
            {640, 360, "640 x 360  (360p)"},
            {1280, 720, "1280 x 720  (720p)"},
            {1920, 1080, "1920 x 1080 (1080p)"},
            {2560, 1440, "2560 x 1440 (1440p)"},
            {3840, 2160, "3840 x 2160 (4K)"},
            {512, 512, "512 x 512"},
            {1024, 1024, "1024 x 1024"},
        };
        static constexpr int resolutionCount = 9;

        bool enableFrameCap = false;
        int maxFps = 60;
        bool vsync = true;
    };


    struct UIState
    {
        float ViewportZoom = 1.0f;
        float viewWidth = 1.0f;
        float viewHeight = 1.0f;
        glm::vec2 ViewportOffset = glm::vec2(0.0f, 0.0f);

        bool show_demo_window = false;
        bool show_another_window = false;
        bool show_credits_window = false;
        bool show_profiler_window = false;
        bool show_render_settings_window = false;
        bool show_editor_state_window = false; // Debug: EditorState Inspector
        bool show_cascade_settings_window = true;
        bool show_benchmark_window = false;

        RenderSettings renderSettings;
        ImVec2 windowSize; // Größe des gerenderten Bildes in Bildschirmpixeln
        bool show_hello_world = false;
        bool show_log = true;
    };
} // namespace grc::ui

#endif // GI_RADIANCECASCADE_UISTATE_H
