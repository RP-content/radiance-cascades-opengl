//
// CoreService.cpp
//

#include "CoreService.h"

#include "imgui/imgui.h"
#include "obj/GeometryObject.h"
#include "scene/Scene.h"
#include "ui/Icons.h"
#include "ui/LogWindow.h"
#include "ui/SceneGraphWindow.h"
#include "ui/StyleConfig.h"
#include <legit_profiler/ImGuiProfilerRenderer.h>

#include "ProfilerScaleSmoothing.h"
#include "gfx/RadiaceCascades2D.h"
#include "GLFW/glfw3.h"
#include "imgui/imgui_internal.h"
#include "util/Primitives.h"
#include "util/save_texture_to_disk.h"

namespace grc::core
{
    ProfilerScaleSmoothing graphScale;
    ui::SceneGraphWindow scene_graph_window;
    ImGuiUtils::ProfilersWindow m_profilerWindow{1.0f / 1000.0f};
    ui::LogWindow log_window;
    scene::Scene tempScene = scene::Scene("DemoScene");

    // =========================================================================
    CoreService& CoreService::Instance()
    {
        static CoreService instance;
        return instance;
    }

    // =========================================================================
    void CoreService::Initialize(ImGuiIO& io)
    {
        m_shaderManager.createShader("Test", "res/shaders/test.glsl");
        m_materialManager.createMaterial("Test", "Test");
        m_shaderManager.createShader("Colored", "res/shaders/colored.glsl");
        uint32_t colored_id = m_materialManager.createMaterial("Colored", "Colored");
        m_materialManager.getMaterial(colored_id)->setVec3("color", glm::vec3(1.0f, 1.0f, 1.0f));

        std::vector<glm::vec3> positions = {
            glm::vec3(-1.0f, -1.0f, 0.0f),
            glm::vec3(1.0f, -1.0f, 0.0f),
            glm::vec3(-1.0f, 1.0f, 0.0f),
            glm::vec3(1.0f, 1.0f, 0.0f),
        };
        std::vector<uint32_t> indices = {0, 1, 2};
        m_meshManager.createMesh("__Triangle", positions, indices);

        std::vector<glm::vec3> quadPos = {
            glm::vec3(-1.0f, -1.0f, 0.0f),
            glm::vec3(1.0f, -1.0f, 0.0f),
            glm::vec3(-1.0f, 1.0f, 0.0f),
            glm::vec3(1.0f, 1.0f, 0.0f)
        };
        std::vector<uint32_t> quadIdx = {0, 1, 2, 1, 3, 2};
        m_meshManager.createMesh("__FullscreenQuad", quadPos, quadIdx);

        util::setupPrimitives();

        m_scene = &tempScene;

        scene::SceneNode* sceneRoot = m_scene->getRoot();
        scene_graph_window.root = sceneRoot;

        sceneRoot->addChild(std::make_unique<scene::SceneNode>("Child1"));
        sceneRoot->addChild(std::make_unique<scene::SceneNode>("Child2"));
        sceneRoot->addChild(std::make_unique<scene::SceneNode>("Child3"));
        sceneRoot->addChild(std::make_unique<scene::SceneNode>("Child4"));

        auto triangle = std::make_unique<scene::SceneNode>("Triangle");
        auto geo = std::make_unique<obj::GeometryObject>();
        geo->mesh_id = m_meshManager.getMeshID("__Triangle");
        geo->material_id = m_materialManager.getMaterialID("Test");
        triangle->setSceneObject(std::move(geo));
        sceneRoot->addChild(std::move(triangle));

        ui::StyleConfig::Apply(io);
        m_renderer.initialize(m_renderWidth, m_renderHeight);
        m_transformGizmos.initialize(&m_renderer, &editorState);
        initializeBenchmark();
    }

    void CoreService::initializeBenchmark()
     {
         // ----- Resolution-Hook -----
         // WICHTIG: Auch Camera.aspect mitziehen, sonst stimmt das Probe-Gitter
         // nicht und Boxen werden gestaucht/gestreckt. Camera::left/right/top/
         // bottom werden in RC2D zur Berechnung des Welt-Pixel-Abstands genutzt.
         m_benchmark.onApplyResolution = [this](int w, int h)
         {
             m_renderWidth  = w;
             m_renderHeight = h;
             m_renderer.resize(w, h);

             // Aspect der aktiven Kamera nachziehen und Ortho-Bounds neu setzen
             if (auto* cam = m_scene ? m_scene->getActiveCamera() : nullptr)
             {
                 cam->aspect = static_cast<float>(w) / static_cast<float>(h);
                 cam->updateOrthoParams();   // schreibt left/right/top/bottom
             }

             // Kaskaden-Texturen + abgeleitete CascadeParams (px_size, t0,
             // w_offset) basierend auf neuen Kamera-Bounds neu aufbauen
             gfx::resizeCascades2D(w, h);

             // UI-Combobox auf gewählte Auflösung snappen (optional)
             auto& rs = uiState.renderSettings;
             for (int i = 0; i < ui::RenderSettings::resolutionCount; ++i)
             {
                 const auto& r = ui::RenderSettings::resolutions[i];
                 if (r.width == w && r.height == h)
                 {
                     rs.selectedResolutionIndex = i;
                     rs.pendingResolutionIndex  = i;
                     break;
                 }
             }
         };

         // ----- Scene-Hook -----
         // ApplyBenchmarkScene baut die Szene neu auf. Anschließend einmal
         // den Scene-Update durchlaufen lassen, damit die Transforms in
         // SceneNode::m_globalTransform landen, bevor SDFSceneBuilder sie
         // im nächsten syncDirtyNodes ausliest.
         m_benchmark.onApplyScene = [this](BenchmarkSceneType type)
         {
             ApplyBenchmarkScene(m_scene, type);
             // einmal die Hierarchie aktualisieren, sonst hat das frisch
             // erzeugte GeoSDFObject ein identity-Transform und der SDF-
             // Builder schreibt invModel = identity statt translate(pos)
             if (m_scene) m_scene->update(0.0f);
         };
     }

    // =========================================================================
    void CoreService::tick(float deltaTime)
    {
        if (uiState.renderSettings.continuousRendering)
        {
            {
                PROFILE_CPU_SCOPE(profiler, "SceneUpdate");
                updateScene(deltaTime);
            }
            {
                PROFILE_CPU_SCOPE(profiler, "Submit");
                cullAndSubmit();
                m_transformGizmos.submitCommands(m_scene->getActiveCamera());
            }
            render();
        }
    }

    void CoreService::handleEvents(float delta)
    {
        const auto& io = editorState.input;
        editorState.hoveredNodeID = m_renderer.readObjectID();
        editorState.gizmo.hoveredGizmoID = m_renderer.readGizmoID();
        editorState.gizmo.hoveredPart = decodeGizmoPart(editorState.gizmo.hoveredGizmoID);

        //Viewport zoom:
        if (io.isViewportHovered)
        {
            // Zoom & Pan — reine Kamera-Steuerung, gehört zum Viewport
            uiState.ViewportZoom += io.mouseWheelDelta * 0.1f;
            if (uiState.ViewportZoom < 0.1f) uiState.ViewportZoom = 0.1f;

            if (io.mouseMiddleDrag && io.shiftHeld)
            {
                uiState.ViewportOffset.x -= io.mouseDelta.x / uiState.windowSize.x * uiState.viewWidth;
                uiState.ViewportOffset.y += io.mouseDelta.y / uiState.windowSize.y * uiState.viewHeight;
            }
        }
        else
        {
            editorState.hoveredNodeID = kInvalidNodeID;
        }


        // Mausposition relativ zum Image → normalisiert (0..1)
        io.tX = (io.mousePos.x - io.imageMin.x) / uiState.windowSize.x;
        io.tY = (io.mousePos.y - io.imageMin.y) / uiState.windowSize.y;

        // UV im FBO-Raum (uv0/uv1 sind nach Y-Flip: uv0.y > uv1.y)
        io.uvX = io.uv0.x + io.tX * (io.uv1.x - io.uv0.x);
        io.uvY = io.uv0.y + io.tY * (io.uv1.y - io.uv0.y);

        // OpenGL: Y=0 unten → (1 - uvY) für FBO-Pixel-Y
        const float pickX = io.uvX * static_cast<float>(m_renderWidth);
        const float pickY = io.uvY * static_cast<float>(m_renderHeight);

        // --- Hover-Pick (immer wenn Maus sich bewegt) ---
        if (io.mouseMoved && io.isViewportHovered && pickX >= 0 && pickX < m_renderWidth && pickY >= 0 && pickY <
            m_renderHeight)
        {
            editorState.pickRequested = true;
            editorState.pickRequestCoord = {pickX, pickY};
        }

        if (io.mouseLeftClicked && io.isViewportHovered && editorState.gizmo.hoveredGizmoID == kInvalidNodeID)
        {
            if (editorState.hoveredNodeID != kInvalidNodeID)
            {
                editorState.toggleSelect(editorState.hoveredNodeID, io.shiftHeld);
            }
            else if (!io.shiftHeld)
            {
                editorState.clearSelection();
            }
        }
        scene_graph_window.syncDetailsNode();

        // Drag starten (auf linken Mausklick + gültige Gizmo-Hover-ID)
        if (io.mouseLeftDrag && io.mouseDragChanged
            && core::isValidGizmoID(editorState.gizmo.hoveredGizmoID)
            && !editorState.selectedNodeIDs.empty())
        {
            Logger::log(LogLevel::Debug, "Drag start");
            m_transformGizmos.dragStart();
        }

        // Drag updaten
        if (editorState.gizmo.drag.active && io.mouseMoved)
        {
            m_transformGizmos.handleDragUpdate(m_scene->getActiveCamera());
        }

        // Drag beenden
        if (editorState.gizmo.drag.active && !io.mouseLeftDrag)
        {
            Logger::log(LogLevel::Debug, "Drag end");
            m_transformGizmos.dragEnd(false);
        }
        // Drag abbrechen (Escape o.ä. — kann bei Bedarf auf KeyEscape gebunden werden)
    }


    void CoreService::updateScene(float deltaTime) const
    {
        if (m_scene) m_scene->update(deltaTime);
    }

    void CoreService::cullAndSubmit()
    {
        if (m_scene) m_scene->cullAndSubmit(&m_renderer);
    }

    void CoreService::render()
    {
        m_renderer.flush(m_scene->getActiveCamera(), editorState);
    }

    // =========================================================================
    void CoreService::RenderUI(ImGuiIO& io)
    {
        ImGuiID dockspace_id = ImGui::GetID("MainDockSpace");
        ImGui::DockSpaceOverViewport(dockspace_id, ImGui::GetMainViewport(),
                                     ImGuiDockNodeFlags_PassthruCentralNode);

        static bool first_time = true;
        if (first_time)
        {
            first_time = false;
            DockingSetup(dockspace_id);
        }

        if (ImGui::BeginMainMenuBar())
        {
            if (ImGui::BeginMenu("Settings"))
            {
                ImGui::MenuItem("Render Settings", nullptr, &uiState.show_render_settings_window);
                ImGui::MenuItem("Cascade Settings", nullptr, &uiState.show_cascade_settings_window);
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Debug"))
            {
                ImGui::MenuItem("Profiler", nullptr, &uiState.show_profiler_window);
                ImGui::MenuItem("Benchmark", nullptr, &uiState.show_benchmark_window);

                ImGui::MenuItem("Editor State", nullptr, &uiState.show_editor_state_window);
                ImGui::MenuItem("Logger", nullptr, &uiState.show_log);
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Hilfe"))
            {
                if (ImGui::MenuItem("Über dieses Projekt...", "Ctrl+H"))
                    uiState.show_credits_window = true;
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        RenderViewport(io);
        CreditsWindow();
        scene_graph_window.RenderHierarchyWindow();
        scene_graph_window.RenderDetailsWindow();
        if (uiState.show_render_settings_window) RenderSettingsWindow();
        if (uiState.show_cascade_settings_window) RenderCascadeSettingsWindow();
        if (uiState.show_profiler_window) ProfilerWindow();
        if (uiState.show_editor_state_window) EditorStateWindow();
        if (uiState.show_log) log_window.render();
        if (uiState.show_benchmark_window) BenchmarkWindow();

        if (uiState.show_demo_window)
            ImGui::ShowDemoWindow(&uiState.show_demo_window);
        if (uiState.show_hello_world)
        {
            static float f = 0.0f;
            static int counter = 0;
            ImGui::Begin("Hello, world!");
            ImGui::Text("This is some useful text.");
            ImGui::Checkbox("Demo Window", &uiState.show_demo_window);
            ImGui::Checkbox("Another Window", &uiState.show_another_window);
            ImGui::SliderFloat("float", &f, 0.0f, 1.0f);
            ImGui::ColorEdit3("clear color", (float*)&clear_color);
            if (ImGui::Button("Button")) counter++;
            ImGui::SameLine();
            ImGui::Text("counter = %d", counter);
            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)",
                        1000.0f / io.Framerate, io.Framerate);
            ImGui::End();
        }

        if (uiState.show_another_window)
        {
            ImGui::Begin("Another Window", &uiState.show_another_window);
            ImGui::Text("Hello from another window!");
            if (ImGui::Button("Close Me")) uiState.show_another_window = false;
            ImGui::End();
        }
    }

    // =========================================================================
    void CoreService::DockingSetup(ImGuiID dockspace_id)
    {
        Logger::log(LogLevel::Info, "Dock Layout Setup...");

        ImGui::DockBuilderRemoveNode(dockspace_id);
        ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace_id, ImGui::GetMainViewport()->Size);

        ImGuiID dock_id_main = dockspace_id;
        ImGuiID dock_id_left = ImGui::DockBuilderSplitNode(
            dock_id_main, ImGuiDir_Left, 0.2f, nullptr, &dock_id_main);
        ImGuiID dock_id_left_down = ImGui::DockBuilderSplitNode(
            dock_id_left, ImGuiDir_Down, 0.5f, nullptr, &dock_id_left);
        ImGuiID dock_id_bottom = ImGui::DockBuilderSplitNode(
            dock_id_main, ImGuiDir_Down, 0.3f, nullptr, &dock_id_main);

        ImGui::DockBuilderDockWindow("Viewport", dock_id_main);
        ImGui::DockBuilderDockWindow("Outliner", dock_id_left);
        ImGui::DockBuilderDockWindow("Details", dock_id_left_down);
        ImGui::DockBuilderDockWindow("Logger", dock_id_bottom);
        ImGui::DockBuilderFinish(dockspace_id);
    }

    // =========================================================================
    void CoreService::RenderViewport(ImGuiIO& io)
    {
        ImGuiWindowFlags viewport_flags =
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("Viewport", nullptr, viewport_flags);

        const gfx::Texture* tex = getRenderer()->getViewTexture();

        // --- Gizmo Toolbar ---
        {
            auto& gs = editorState.gizmo;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4, 4));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));

            // Mode-Buttons: Translate / Rotate / Scale
            const char* modeLabels[] = {"Loc", "Rot", "Scl"};
            for (int i = 0; i < 3; ++i)
            {
                const bool active = static_cast<int>(gs.mode) == i;
                if (active)
                    ImGui::PushStyleColor(ImGuiCol_Button, ui::Palette::BgActive);
                if (ImGui::Button(modeLabels[i]))
                    gs.mode = static_cast<core::GizmoMode>(i);
                if (active)
                    ImGui::PopStyleColor();
                ImGui::SameLine();
            }

            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
            ImGui::SameLine();

            // Space-Toggle: World / Local
            const char* spaceLabel = (gs.space == core::GizmoSpace::World) ? "World" : "Local";
            if (ImGui::Button(spaceLabel))
                gs.space = (gs.space == core::GizmoSpace::World)
                               ? core::GizmoSpace::Local
                               : core::GizmoSpace::World;

            ImGui::SameLine();
            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
            ImGui::SameLine();
            if (ImGui::Button("Save View Texture"))
            {
                util::saveTextureAsPNG(tex->getID(), tex->getWidth(), tex->getHeight(), "./ScreenTexture.png");
            }

            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)",1000.0f / io.Framerate, io.Framerate);
            ImGui::PopStyleVar(2);
        }

        uiState.windowSize = ImGui::GetContentRegionAvail();
        const ImVec2 windowPos = ImGui::GetCursorScreenPos();
        const float windowAspect = uiState.windowSize.x / uiState.windowSize.y;


        const float fboAspect = static_cast<float>(tex->getWidth()) /
            static_cast<float>(tex->getHeight());

        //printf("w:%i,h:%i\n",tex->getWidth(),tex->getHeight());

        uiState.viewWidth = 1.0f / uiState.ViewportZoom;
        uiState.viewHeight = 1.0f / uiState.ViewportZoom;


        if (windowAspect > fboAspect)
            uiState.viewWidth *= windowAspect / fboAspect;
        else
            uiState.viewHeight *= fboAspect / windowAspect;

        ImVec2 uv0 = {
            0.5f - uiState.viewWidth * 0.5f + uiState.ViewportOffset.x,
            0.5f - uiState.viewHeight * 0.5f + uiState.ViewportOffset.y
        };
        ImVec2 uv1 = {
            0.5f + uiState.viewWidth * 0.5f + uiState.ViewportOffset.x,
            0.5f + uiState.viewHeight * 0.5f + uiState.ViewportOffset.y
        };
        std::swap(uv0.y, uv1.y); // OpenGL Y-Flip


        ImGui::Image((ImTextureID)(intptr_t)tex->getID(), uiState.windowSize, uv0, uv1);


        auto& vi = editorState.input;

        vi.isViewportHovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        vi.mousePos = ImGui::GetMousePos();
        vi.imageMin = windowPos;
        vi.uv0 = uv0;
        vi.uv1 = uv1;
        vi.mouseMoved = (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f);
        vi.ctrlHeld = io.KeyCtrl;
        vi.shiftHeld = io.KeyShift;
        vi.altHeld = io.KeyAlt;
        vi.mouseDelta = io.MouseDelta;
        vi.mouseWheelDelta = io.MouseWheel;
        vi.mouseLeftClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        vi.mouseRightClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Right);
        vi.mouseMiddleDown = ImGui::IsMouseDown(ImGuiMouseButton_Middle);
        vi.mouseRightDown = ImGui::IsMouseDown(ImGuiMouseButton_Right);
        vi.mouseLeftDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
        if (vi.mouseDragChanged) vi.mouseDragChanged = false;
        vi.mouseMiddleDrag = ImGui::IsMouseDragging(ImGuiMouseButton_Middle);
        vi.mouseRightDrag = ImGui::IsMouseDragging(ImGuiMouseButton_Right);
        if (!vi.mouseLeftDrag && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) vi.mouseDragChanged = true;
        vi.mouseLeftDrag = ImGui::IsMouseDragging(ImGuiMouseButton_Left);

        ImGui::End();
        ImGui::PopStyleVar();
    }

    // =========================================================================
    void CoreService::CreditsWindow()
    {
        if (!uiState.show_credits_window) return;

        ImGui::Begin("Credits", &uiState.show_credits_window,
                     ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Text("Bachelor Arbeit Robert Peter: Radiance Cascades GI");
        ImGui::Separator();
        ImGui::Text("Entwickelt von: Robert Peter");
        ImGui::Text("Icons: ", ui::Icons::Mesh, " Blender Foundation (CC-BY-SA 4.0)");
        ImGui::Text("Profiler UI: Legit Profiler (MIT)");
        ImGui::End();
    }

    // =========================================================================
    void CoreService::ProfilerWindow()
    {
        if (m_profilerWindow.stopProfiling)
        {
            m_profilerWindow.Render();
            return;
        }

        const auto& cpuTasks = profiler.GetCpuTasks();
        const auto& gpuTasks = profiler.GetGpuTasks();

        if (profiler.debugFlags.logUiDataDump)
        {
            std::printf("[Profiler] CPU (%zu tasks):\n", cpuTasks.size());
            for (const auto& t : cpuTasks)
                std::printf("  %-24s  start %7.3f ms  end %7.3f ms\n",
                            t.name.c_str(), t.startTime * 1000.0, t.endTime * 1000.0);
            std::printf("[Profiler] GPU (%zu tasks):\n", gpuTasks.size());
            for (const auto& t : gpuTasks)
                std::printf("  %-24s  start %7.3f ms  end %7.3f ms\n",
                            t.name.c_str(), t.startTime * 1000.0, t.endTime * 1000.0);
        }

        m_profilerWindow.cpuGraph.LoadFrameData(cpuTasks.data(), cpuTasks.size());
        m_profilerWindow.gpuGraph.LoadFrameData(gpuTasks.data(), gpuTasks.size());
        const float observed = std::max(
            m_profilerWindow.cpuGraph.GetTotalTaskTime(0),
            m_profilerWindow.gpuGraph.GetTotalTaskTime(0));
        m_profilerWindow.maxFrameTime = graphScale.Update(observed);
        m_profilerWindow.Render();
    }

    void CoreService::BenchmarkWindow()
     {
         m_benchmark.DrawUI(&uiState.show_benchmark_window);
     }

    void CoreService::RenderCascadeSettingsWindow()
    {
        ImGui::Begin("Cascade Settings", &uiState.show_render_settings_window);
        auto& params = gfx::getCascadeParams();
        bool resize = false;
        ImGui::Text("Cascade Settings");
        ImGui::DragInt("Cascade count", &params.c_count, 1.0f, 0, 15);
        resize |= ImGui::DragInt("C0 px Spacing", &params.c0_px_spacing, 1.0f, 1, 256);
        resize |= ImGui::DragFloat("Spacing factor", &params.spacing_factor, .5f, 1, 5);

        resize |= ImGui::DragInt("C0 Ray Count", &params.c0_ray_count, 1.0f, 2, 64);
        resize |= ImGui::DragFloat("Ray factor", &params.ray_factor, 1.0f, 1, 4);

        ImGui::DragFloat("t0", &params.t0, .01f, 0, 1000);
        ImGui::Separator();
        ImGui::Checkbox("Filtering", gfx::isFiltering());

        for (int i = 0; i < params.c_count; i++)
        {
            std::string label = std::format("Cascade {}", i);
            ImGui::Checkbox(label.c_str(), &gfx::getCascadeFilter()[i]);
        }

        if (resize)
        {
            gfx::resizeCascades2D(m_renderWidth, m_renderHeight);
        }
        ImGui::End();
    }

    // =========================================================================
    void CoreService::RenderSettingsWindow()
    {
        ImGui::Begin("Render Settings", &uiState.show_render_settings_window);
        ui::RenderSettings& rs = uiState.renderSettings;

        ImGui::SeparatorText("Internal Resolution");
        ImGui::SetNextItemWidth(240.0f);
        ImGui::Combo("##resolution", &rs.pendingResolutionIndex,
                     [](void*, int i, const char** out)
                     {
                         *out = ui::RenderSettings::resolutions[i].label;
                         return true;
                     }, nullptr, ui::RenderSettings::resolutionCount);

        const bool resDirty = rs.pendingResolutionIndex != rs.selectedResolutionIndex;
        ImGui::SameLine();
        ImGui::BeginDisabled(!resDirty);
        if (ImGui::Button("Apply"))
        {
            rs.selectedResolutionIndex = rs.pendingResolutionIndex;
            const auto& r = ui::RenderSettings::resolutions[rs.selectedResolutionIndex];
            m_renderer.resize(r.width, r.height);
            m_renderWidth = r.width;
            m_renderHeight = r.height;
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!resDirty);
        if (ImGui::Button("Reset")) rs.pendingResolutionIndex = rs.selectedResolutionIndex;
        ImGui::EndDisabled();

        ImGui::SeparatorText("Debug View");
        // PostProcess wurde als neuer View hinzugefügt
        constexpr const char* debugViewNames[] = {
            "Albedo",
            "Normal",
            "Depth",
            "ObjectID",
            "GizmoID",
            "GizmoIDNoDepth",
            "OutlineMask",
            "Editor",
            "SDF",
            "CascadesLayout",
            "CascadesAtlas",
            "CascadesAtlasMerged",
            "CascadesIrradiance",
            "Lit",
            "PostProcess",
        };
        int viewIdx = static_cast<int>(rs.debugView);
        ImGui::SetNextItemWidth(240.0f);
        if (ImGui::Combo("##debugview", &viewIdx, debugViewNames, IM_ARRAYSIZE(debugViewNames)))
        {
            rs.debugView = static_cast<gfx::DebugView>(viewIdx);
            m_renderer.setView(rs.debugView);
        }
        if (rs.debugView == gfx::DebugView::Editor)
        {
            ImGui::ColorPicker3("Background", &m_renderer.getCompositeParams().color[0]);
        }
        if (ImGui::Checkbox("Editor Overlay", &rs.editorOverlay))
        {
            m_renderer.getCompositeParams().isOverlay = rs.editorOverlay;
        }
        if (ImGui::Checkbox("Axis Indicator", &rs.axisIndicator))
        {
            m_renderer.getCompositeParams().isAxisIndicator = rs.axisIndicator;
        }
        if (ImGui::DragFloat("Exposure", &rs.exposure, .05, 0))
        {
            m_renderer.getCompositeParams().exposure = rs.exposure;
        }
        if (ImGui::DragFloat("Gamma", &rs.gamma, .05, 0))
        {
            m_renderer.getCompositeParams().gamma = rs.gamma;
        }
        if (ImGui::Checkbox("Alpha Channel", &rs.alphaChannel))
        {
            m_renderer.getCompositeParams().channelMask.a = rs.alphaChannel;
        }

        ImGui::SeparatorText("Playback");
        if (rs.continuousRendering)
        {
            if (ImGui::Button(ui::Icons::Pause)) rs.continuousRendering = false;
        }
        else
        {
            if (ImGui::Button(ui::Icons::Play)) rs.continuousRendering = true;
        }

        ImGui::SeparatorText("Frame Rate");
        if (ImGui::Checkbox("VSync", &rs.vsync))
            glfwSwapInterval(rs.vsync ? 1 : 0);

        ImGui::BeginDisabled(rs.vsync);
        ImGui::Checkbox("Limit FPS", &rs.enableFrameCap);
        if (rs.enableFrameCap)
        {
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::DragInt("##maxfps", &rs.maxFps, 1.0f, 10, 960, "%d FPS");
        }
        ImGui::EndDisabled();

        ImGui::End();
    }

    // =========================================================================
    scene::SceneNode* CoreService::getSceneRoot() const
    {
        if (!m_scene) return nullptr;
        return m_scene->getRoot();
    }

    void CoreService::Shutdown()
    {
    }

    // =========================================================================
    void CoreService::EditorStateWindow()
    {
        ImGui::Begin("Editor State", &uiState.show_editor_state_window);
        //ToDo: update editor State info
        const auto& es = editorState;

        // --- Selektion ---
        ImGui::SeparatorText("Selection");
        if (es.selectedNodeIDs.empty())
        {
            ImGui::TextDisabled("none");
        }
        else
        {
            for (uint32_t id : es.selectedNodeIDs)
            {
                scene::SceneNode* node = getSceneRoot() ? getSceneRoot()->findByID(id) : nullptr;
                if (node)
                    ImGui::Text("ID %u  \"%s\"", id, node->name.c_str());
                else
                    ImGui::Text("ID %u  (node not found)", id);
            }
        }

        // --- Hover ---
        ImGui::SeparatorText("Hover");
        if (es.hoveredNodeID == kInvalidNodeID)
        {
            ImGui::TextDisabled("none");
        }
        else
        {
            scene::SceneNode* node = getSceneRoot() ? getSceneRoot()->findByID(es.hoveredNodeID) : nullptr;
            if (node)
                ImGui::Text("ID %u  \"%s\"", es.hoveredNodeID, node->name.c_str());
            else
                ImGui::Text("ID %u  (node not found)", es.hoveredNodeID);
        }

        // --- Picking Request ---
        ImGui::SeparatorText("Pick Request");
        ImGui::Text("pickRequested : %s", es.pickRequested ? "true" : "false");
        ImGui::Text("mousePos   : %4i / %4i", es.pickRequestCoord.x, es.pickRequestCoord.y);
        // --- Rohe Viewport-Eingabe (aus UIState::ViewportInputCache) ---
        ImGui::SeparatorText("Raw Viewport Input (UIState)");
        const auto& vi = editorState.input;
        ImGui::Text("isHovered  : %s", vi.isViewportHovered ? "true" : "false");
        ImGui::Text("mousePos   : %.1f / %.1f", vi.mousePos.x, vi.mousePos.y);
        ImGui::Text("mouseRelPos   : %.1f / %.1f", vi.tX, vi.tY);
        ImGui::Text("mouseUVPos   : %.1f / %.1f", vi.uvX, vi.uvY);
        ImGui::Text("imageMin   : %.1f / %.1f", vi.imageMin.x, vi.imageMin.y);
        ImGui::Text("uv0        : %.3f / %.3f", vi.uv0.x, vi.uv0.y);
        ImGui::Text("uv1        : %.3f / %.3f", vi.uv1.x, vi.uv1.y);
        ImGui::Text("mouseMoved : %s", vi.mouseMoved ? "true" : "false");
        ImGui::Text("ctrlHeld   : %s", vi.ctrlHeld ? "true" : "false");
        ImGui::Text("altHeld    : %s", vi.altHeld ? "true" : "false");
        ImGui::Text("shiftHeld  : %s", vi.shiftHeld ? "true" : "false");
        ImGui::Text("leftDrag   : %s", vi.mouseLeftDrag ? "true" : "false");
        ImGui::Text("rightDrag  : %s", vi.mouseRightDrag ? "true" : "false");
        ImGui::Text("middleDrag : %s", vi.mouseMiddleDrag ? "true" : "false");

        // --- Gizmo State ---
        ImGui::SeparatorText("Gizmo State");
        const auto& gs = es.gizmo;
        const char* modeStr[] = {"Translate", "Rotate", "Scale"};
        const char* spaceStr[] = {"World", "Local"};
        ImGui::Text("mode        : %s", modeStr[static_cast<int>(gs.mode)]);
        ImGui::Text("space       : %s", spaceStr[static_cast<int>(gs.space)]);

        // hoveredGizmoID dekodieren
        if (core::isValidGizmoID(gs.hoveredGizmoID))
        {
            const uint32_t cat = core::decodeGizmoCategory(gs.hoveredGizmoID);
            const uint32_t owner = core::decodeGizmoOwnerNodeID(gs.hoveredGizmoID);
            const uint8_t part = core::decodeGizmoPart(gs.hoveredGizmoID);
            const char* catStr = (cat == core::kGizmoCategory_Transform)
                                     ? "Transform"
                                     : "CameraDisplay";
            const char* partNames[] = {
                "AxisX", "AxisY", "AxisZ", "ViewRing",
                "PlaneXY", "PlaneXZ", "PlaneYZ"
            };
            const char* partStr = (part < 7) ? partNames[part] : "?";
            ImGui::Text("hoveredGizmoID : 0x%08X", gs.hoveredGizmoID);
            ImGui::Text("  cat=%s  owner=%u  part=%s", catStr, owner, partStr);
        }
        else
        {
            ImGui::TextDisabled("hoveredGizmoID : none");
        }
        ImGui::Text("hoveredPart : %u (%s)",
                    gs.hoveredPart,
                    gs.hoveredPart == core::kGizmoPart_None ? "None" : "active");

        // Drag State
        ImGui::SeparatorText("Gizmo Drag");
        ImGui::Text("active         : %s", gs.drag.active ? "true" : "false");
        if (gs.drag.active)
        {
            ImGui::Text("part           : %u", gs.drag.part);
            ImGui::Text("dragOrigin     : %.1f / %.1f",
                        gs.drag.dragOrigin.x, gs.drag.dragOrigin.y);
            ImGui::Text("startValue     : %.2f / %.2f / %.2f",
                        gs.drag.startValue.x, gs.drag.startValue.y, gs.drag.startValue.z);
        }

        ImGui::End();
    }
}
