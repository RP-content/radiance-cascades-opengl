//
// Renderer.h
//

#ifndef GI_RADIANCECASCADE_RENDERER_H
#define GI_RADIANCECASCADE_RENDERER_H

#include <optional>
#include <vector>

#include "RenderData.h"
#include "managers/ShaderManager.h"
#include "objects/RenderTarget.h"
#include "obj/Camera.h"
#include "structs/RenderCommand.h"

namespace grc::core
{
    class CoreService;
    struct EditorState;
}

namespace grc::gfx
{
    class Shader;
    class Mesh;

    // -------------------------------------------------------------------------
    // DebugView — wählbarer Viewport-Output
    // -------------------------------------------------------------------------
    enum class DebugView: uint32_t
    {
        Albedo,
        Normal,
        Depth,

        ObjectID,
        GizmoID,
        GizmoIDNoDepth,

        OutlineMask,
        Editor,

        SDF,
        CascadesLayout,
        CascadesAtlas,
        CascadesAtlasMerged,
        CascadesIrradiance,

        Lit,
        PostProcess,

    };

    // -------------------------------------------------------------------------
    // Renderer
    // -------------------------------------------------------------------------
    class Renderer
    {
    public:
        Renderer() = default;

        void initialize(uint32_t viewportWidth, uint32_t viewportHeight);
        void resize(uint32_t width, uint32_t height);

        void submit(const RenderCommand& command);
        void flush(obj::Camera* camera, core::EditorState& editorState);
        [[nodiscard]] uint32_t readObjectID() const;
        [[nodiscard]] uint32_t readGizmoID() const;

        [[nodiscard]] uint32_t getViewportWidth()  const { return m_viewportWidth; }
        [[nodiscard]] uint32_t getViewportHeight() const { return m_viewportHeight; }
        [[nodiscard]] uint32_t getViewTextureWidth()  const { return m_viewTextureWidth; }
        [[nodiscard]] uint32_t getViewTextureHeight() const { return m_viewTextureHeight; }
        [[nodiscard]] Texture* getViewTexture() const;
        void setView(DebugView view);
        CompositeParams& getCompositeParams()
        {
            return m_compositeParams;
        }


    private:
        struct QueueEntry
        {
            RenderKey     key;
            RenderCommand command;
        };

        // --- Passes ---
        void geometryPass();
        void lightingPass();
        void postProcessPass();
        void editorPass(const core::EditorState& editorState);
        void compositePass();

        // --- Helpers ---
        void sortCommands();
        void executeSceneCommands(RenderLayer targetLayer);                    // Layer Opaque/Background/Transparent
        void executeCommandsOverride(RenderLayer targetLayer, const Shader* override);

        void updateUBOs(obj::Camera* camera) const;
        void updateCameraUBO(const obj::Camera* camera) const;


        void renderAxisIndicator(const obj::Camera* camera);
        void renderOutlineMask(const std::vector<uint32_t>& nodeIDs);
        void drawScreenSpaceOutline(const glm::vec4& color);
        void submitCameraGizmos   (core::EditorState& editorState);

        void drawFullscreenQuad() const;
        // --- RenderTargets ---
        std::optional<RenderTarget> m_gBuffer;
        std::optional<RenderTarget> m_lightingBuffer;
        std::optional<RenderTarget> m_postProcessBuffer;
        std::optional<RenderTarget> m_editorBuffer;
        std::optional<RenderTarget> m_axisIndicatorBuffer;
        std::optional<RenderTarget> m_outlineMaskBuffer;
        uint32_t m_SDFTexture = 0;

        // --- Pass Shaders ---
        Shader* m_lightingShader          = nullptr;
        Shader* m_postProcessShader       = nullptr;
        Shader* m_editorOutlineShader     = nullptr;
        Shader* m_editorOutlineSSShader   = nullptr;
        Shader* m_editorGizmoShader       = nullptr;
        Shader* m_editorGizmoIDShader     = nullptr;  // Schlanker ID-Pass für Gizmo-Picking
        Shader* m_editorAxisShader        = nullptr;
        Shader* m_sdfDebugShader          = nullptr;
        Shader* m_editorCompositeShader   = nullptr;

        // --- State ---
        uint32_t m_viewportWidth  = 0;
        uint32_t m_viewportHeight = 0;

        const std::string m_view_texture_name = "ViewTexture";
        uint32_t m_view_texture_id = 0;
        Texture* m_view_texture = nullptr;

        CompositeParams m_compositeParams;
        DebugView m_view_output = DebugView::PostProcess;
        [[nodiscard]] Texture* getTexturePointer(DebugView view) const;
        void updateCompositeParams(DebugView view);
        uint32_t m_viewTextureWidth = 0;
        uint32_t m_viewTextureHeight = 0;


        static constexpr uint32_t kAxisIndicatorSize = 128;

        // --- GPU Resources ---
        uint32_t m_cameraUBO   = 0;
        uint32_t m_hoverStateUBO   = 0;
        uint32_t m_compositeParamsUBO = 0;

        uint32_t m_axisLineVAO = 0;
        uint32_t m_axisLineVBO = 0;

        uint32_t m_ObjectID_PBO = 0;
        uint32_t m_GizmoID_PBO = 0;

        // --- Render Queue ---
        std::vector<QueueEntry> m_renderQueue;

        // --- Cached Refs ---
        core::CoreService* m_coreService_ref = nullptr;
        Mesh*              m_fullscreenQuad  = nullptr;


        bool m_drawSDFDebug = false;

    };

} // namespace grc::gfx

#endif // GI_RADIANCECASCADE_RENDERER_H
