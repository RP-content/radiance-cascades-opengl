//
// CoreService.h
//

#ifndef GI_RADIANCECASCADE_CORESERVICE_H
#define GI_RADIANCECASCADE_CORESERVICE_H

#include "BenchmarkRunner.h"
#include "imgui/imgui.h"
#include "FrameProfiler.h"

#include "core/EditorState.h"
#include "ui/UIState.h"
#include "gfx/Renderer.h"
#include "gfx/TransformGizmos.h"
#include "gfx/managers/MaterialManager.h"
#include "gfx/managers/MeshManager.h"
#include "gfx/managers/ShaderManager.h"
#include "gfx/managers/TextureManager.h"


namespace grc::scene
{
    class Scene;
}

namespace grc::core
{
    class CoreService
    {
    public:
        static CoreService& Instance();

        ImVec4 clear_color = ImVec4(0.5f, 0.5f, 0.50f, 1.00f);
        ui::UIState uiState;
        EditorState editorState;

        FrameProfiler profiler{
            legit::Colors::clouds,
            32,
            32
        };

        void Initialize(ImGuiIO& io);
        void initializeBenchmark();
        void tick(float deltaTime);
        void handleEvents(float delta);

        void RenderCascadeSettingsWindow();
        void RenderUI(ImGuiIO& io);
        void DockingSetup(ImGuiID dockspace_id);
        void RenderViewport(ImGuiIO& io);
        void ProfilerWindow();
        void BenchmarkWindow();
        void RenderSettingsWindow();
        void EditorStateWindow();
        void Shutdown();

        scene::Scene* getScene() const { return m_scene; }
        scene::SceneNode*   getSceneRoot() const;
        gfx::Renderer* getRenderer() { return &m_renderer; }

        gfx::ShaderManager&   getShaderManager()   { return m_shaderManager; }
        gfx::MaterialManager& getMaterialManager() { return m_materialManager; }
        gfx::MeshManager&     getMeshManager()     { return m_meshManager; }
        gfx::TextureManager&  getTextureManager()  { return m_textureManager; }

        int getRenderWidth()  const { return m_renderWidth; }
        int getRenderHeight() const { return m_renderHeight; }

        CoreService(const CoreService&)            = delete;
        CoreService& operator=(const CoreService&) = delete;
        CoreService(CoreService&&)                 = delete;
        CoreService& operator=(CoreService&&)      = delete;
        BenchmarkRunner m_benchmark;
    private:
        CoreService()  = default;
        ~CoreService() = default;

        void updateScene(float deltaTime) const;
        void cullAndSubmit();
        void render();
        void CreditsWindow();

        scene::Scene* m_scene       = nullptr;
        int m_renderWidth           = 1024;
        int m_renderHeight          = 1024;

        gfx::Renderer        m_renderer;

        gfx::TransformGizmos m_transformGizmos;
        gfx::ShaderManager   m_shaderManager;
        gfx::MaterialManager m_materialManager;
        gfx::MeshManager     m_meshManager;
        gfx::TextureManager  m_textureManager;
    };

} // namespace grc::core

#endif // GI_RADIANCECASCADE_CORESERVICE_H
