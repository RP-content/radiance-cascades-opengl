//
// Renderer.cpp
//

#include "Renderer.h"

#include <algorithm>
#include <iostream>

#include "objects/Mesh.h"
#include "gfx/objects/Shader.h"
#include "obj/Camera.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "RadiaceCascades2D.h"
#include "core/CoreService.h"
#include "core/EditorState.h"
#include "core/Logger.h"
#include "structs/RenderCommand.h"
#include "core/FrameProfiler.h"
#include "scene/SceneNode.h"
#include "scene/Scene.h"

namespace grc::gfx
{
    // =========================================================================
    // initialize
    // =========================================================================
    void Renderer::initialize(uint32_t viewportWidth, uint32_t viewportHeight)
    {
        core::Logger::log(core::LogLevel::Info, "Initialising Renderer");

        m_viewportWidth = viewportWidth;
        m_viewportHeight = viewportHeight;

        // --- Camera UBO ---
        glGenBuffers(1, &m_cameraUBO);
        glBindBuffer(GL_UNIFORM_BUFFER, m_cameraUBO);
        glBufferData(GL_UNIFORM_BUFFER, 3 * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER, static_cast<GLuint>(UBO_loc::Camera), m_cameraUBO);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);

        glGenBuffers(1, &m_hoverStateUBO);
        glBindBuffer(GL_UNIFORM_BUFFER, m_hoverStateUBO);
        glBufferData(GL_UNIFORM_BUFFER, 2 * sizeof(uint32_t), nullptr, GL_DYNAMIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER, static_cast<GLuint>(UBO_loc::HoveredState), m_hoverStateUBO);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);

        glGenBuffers(1, &m_compositeParamsUBO);
        glBindBuffer(GL_UNIFORM_BUFFER, m_compositeParamsUBO);
        glBufferData(GL_UNIFORM_BUFFER, sizeof(CompositeParams), nullptr, GL_DYNAMIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER, static_cast<GLuint>(UBO_loc::CompositeParams), m_compositeParamsUBO);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);

        // --- Refs ---
        m_coreService_ref = &core::CoreService::Instance();
        m_fullscreenQuad = m_coreService_ref->getMeshManager().getMesh("__FullscreenQuad");

        //PBOs für ID Lookups

        glGenBuffers(1, &m_ObjectID_PBO);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, m_ObjectID_PBO);
        glBufferData(GL_PIXEL_PACK_BUFFER, sizeof(uint32_t), nullptr, GL_STREAM_READ);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

        glGenBuffers(1, &m_GizmoID_PBO);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, m_GizmoID_PBO);
        glBufferData(GL_PIXEL_PACK_BUFFER, sizeof(uint32_t), nullptr, GL_STREAM_READ);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

        m_SDFTexture = m_coreService_ref->getTextureManager().createTexture(
            "SDFDebug", viewportWidth, viewportHeight, Texture::Format::RGBA8);

        m_view_texture_id = m_coreService_ref->getTextureManager().createTexture(
            m_view_texture_name, viewportWidth, viewportHeight, Texture::Format::RGBA8);
        m_view_texture = m_coreService_ref->getTextureManager().getTexture(m_view_texture_id);
        m_view_texture->setBorderColor(0.1f, 0.1f, 0.1f, 1.0f);
        m_view_texture->setWrap(Texture::Wrap::ClampToBorder, Texture::Wrap::ClampToBorder);
        m_view_texture->setFilter(Texture::Filter::Linear, Texture::Filter::Nearest);

        // --- RenderTargets ---
        m_gBuffer.emplace(viewportWidth, viewportHeight);
        m_lightingBuffer.emplace(viewportWidth, viewportHeight);
        m_postProcessBuffer.emplace(viewportWidth, viewportHeight);
        m_editorBuffer.emplace(viewportWidth, viewportHeight);
        m_axisIndicatorBuffer.emplace(kAxisIndicatorSize, kAxisIndicatorSize);
        m_outlineMaskBuffer.emplace(viewportWidth, viewportHeight);


        // G-Buffer: Albedo(RGBA8) + Normal(RGB16F) + ObjectID(R32UI)
        //           + GizmoDepthID(R32UI) + GizmoNoDepthID(R32UI) + Depth/Stencil
        m_gBuffer->attachColor(Texture::Format::RGBA8, 0); // Albedo
        m_gBuffer->attachColor(Texture::Format::RGB16F, 1); // Normal
        m_gBuffer->attachColor(Texture::Format::R32UI, 2); // ObjectID (Scene)
        m_gBuffer->attachColor(Texture::Format::R32UI, 3); // GizmoID mit Depth
        m_gBuffer->attachColor(Texture::Format::R32UI, 4); // GizmoID ohne Depth
        m_gBuffer->attachDepth(Texture::Format::DEPTH24_STENCIL8);

        // Lighting Buffer: HDR Color
        m_lightingBuffer->attachColor(Texture::Format::RGBA16F, 0);

        // PostProcess Buffer: tonemapped LDR
        m_postProcessBuffer->attachColor(Texture::Format::RGBA16F, 0);

        // Editor Buffer
        m_editorBuffer->attachColor(Texture::Format::RGBA8, 0);
        m_editorBuffer->attachDepth(Texture::Format::DEPTH24_STENCIL8);

        // Outline Mask Buffer — R8 Color + Depth (für Blit aus GBuffer)
        m_outlineMaskBuffer->attachColor(Texture::Format::R8, 0);
        m_outlineMaskBuffer->attachDepth(Texture::Format::DEPTH24);
        m_outlineMaskBuffer->getColorTexture(0)->setFilter(Texture::Filter::Nearest, Texture::Filter::Nearest);
        m_outlineMaskBuffer->getColorTexture(0)->setWrap(Texture::Wrap::ClampToBorder, Texture::Wrap::ClampToBorder);
        m_outlineMaskBuffer->getColorTexture(0)->setBorderColor(1.0f, 1.0f, 1.0f, 1.0f);


        // Axis Indicator Mini-FBO
        m_axisIndicatorBuffer->attachColor(Texture::Format::RGBA8, 0);
        m_axisIndicatorBuffer->attachDepth(Texture::Format::DEPTH24_STENCIL8);


        // --- Axis Line VAO (6 Vertices: 3 Linien je 2 Punkte) ---
        // Positionen in Object-Space, Shader skaliert.
        // X=Rot, Y=Grün, Z=Blau (Z-up)
        const float axisVerts[] = {
            // pos xyz         // color rgb
            0.f, 0.f, 0.f, 1.f, 0.f, 0.f, // X start
            1.f, 0.f, 0.f, 1.f, 0.f, 0.f, // X end
            0.f, 0.f, 0.f, 0.f, 1.f, 0.f, // Y start
            0.f, 1.f, 0.f, 0.f, 1.f, 0.f, // Y end
            0.f, 0.f, 0.f, 0.f, 0.f, 1.f, // Z start
            0.f, 0.f, 1.f, 0.f, 0.f, 1.f, // Z end
        };

        glGenVertexArrays(1, &m_axisLineVAO);
        glGenBuffers(1, &m_axisLineVBO);
        glBindVertexArray(m_axisLineVAO);
        glBindBuffer(GL_ARRAY_BUFFER, m_axisLineVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(axisVerts), axisVerts, GL_STATIC_DRAW);
        // attrib 0: position
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        // attrib 1: color
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                              (void*)(3 * sizeof(float)));
        glBindVertexArray(0);

        // --- Pass Shaders ---
        auto& sm = m_coreService_ref->getShaderManager();

        sm.createShader("lighting", "res/shaders/lighting.glsl");
        sm.createShader("lighting 2D Cascades", "res/shaders/lighting 2D Cascades.glsl");

        sm.createShader("postprocess", "res/shaders/postprocess.glsl");

        sm.createShader("editor_gizmo_id", "res/shaders/editor_gizmo_id.glsl");
        sm.createShader("editor_gizmo", "res/shaders/editor_gizmo.glsl");
        sm.createShader("editor_outline", "res/shaders/editor_outline.glsl");
        sm.createShader("editor_outline_ss", "res/shaders/editor_outline_ss.glsl");
        sm.createShader("editor_axis", "res/shaders/editor_axis.glsl");

        sm.createShader("sdf_debug", "res/shaders/sdf-debug.glsl");
        sm.createShader("editor_composite", "res/shaders/editor_composite.glsl");

        //m_lightingShader = sm.getShader("lighting");
        m_lightingShader = sm.getShader("lighting 2D Cascades");
        m_postProcessShader = sm.getShader("postprocess");

        m_editorGizmoIDShader = sm.getShader("editor_gizmo_id");
        m_editorGizmoShader = sm.getShader("editor_gizmo");
        m_editorOutlineShader = sm.getShader("editor_outline");
        m_editorOutlineSSShader = sm.getShader("editor_outline_ss");
        m_editorAxisShader = sm.getShader("editor_axis");

        m_sdfDebugShader = sm.getShader("sdf_debug");

        m_editorCompositeShader = sm.getShader("editor_composite");

        setupRC2D(m_viewportWidth, m_viewportHeight);
        setView(DebugView::PostProcess);
    }

    // =========================================================================
    // resize
    // =========================================================================
    void Renderer::resize(const uint32_t width, const uint32_t height)
    {
        core::Logger::log(core::LogLevel::Info, "Resizing Renderer");
        if (m_viewportWidth == width && m_viewportHeight == height) return;

        m_viewportWidth = width;
        m_viewportHeight = height;

        if (m_gBuffer) m_gBuffer->resize(width, height);
        if (m_lightingBuffer) m_lightingBuffer->resize(width, height);
        if (m_postProcessBuffer) m_postProcessBuffer->resize(width, height);
        if (m_editorBuffer) m_editorBuffer->resize(width, height);
        if (m_outlineMaskBuffer) m_outlineMaskBuffer->resize(width, height);
        if (m_SDFTexture != 0) m_coreService_ref->getTextureManager().getTexture(m_SDFTexture)->resize(width, height);
        // m_axisIndicatorBuffer hat feste Größe (kAxisIndicatorSize), kein Resize
        resizeCascades2D(m_viewportWidth, m_viewportHeight);
        setView(m_view_output);
    }

    // =========================================================================
    // submit
    // =========================================================================
    void Renderer::submit(const RenderCommand& command)
    {
        const obj::Camera* cam = m_coreService_ref->getScene()->getActiveCamera();
        if (!cam) return;

        const glm::vec3 objectPos = glm::vec3(command.transform[3]);
        const glm::vec3 cameraPos = cam->ownerNode->transform.position;
        const float depth = glm::length(cameraPos - objectPos);
        const float normalizedDepth = depth / cam->farPlane;

        const RenderKey key = RenderKey::create(
            command.material->getRenderLayer(),
            command.material->getShader(),
            command.material->getID(),
            command.mesh->getID(),
            normalizedDepth
        );

        m_renderQueue.push_back(QueueEntry{key, command});
    }

    // =========================================================================
    // flush  — Haupteinstiegspunkt
    // =========================================================================
    void Renderer::flush(obj::Camera* camera, core::EditorState& editorState)
    {
        updateUBOs(camera);

        {
            PROFILE_CPU_SCOPE(m_coreService_ref->profiler, "SortRenderkeys");
            sortCommands();
        }
        {
            PROFILE_GPU_SCOPE(m_coreService_ref->profiler, "GBuffer");
            geometryPass();
        }

        {
            //PROFILE_GPU_SCOPE(m_coreService_ref->profiler, "RCTracing");
            renderCascades2D(camera);
        }

        {
            PROFILE_GPU_SCOPE(m_coreService_ref->profiler, "Lighting");
            lightingPass();
        }

        {
            PROFILE_GPU_SCOPE(m_coreService_ref->profiler, "PostProcess");
            postProcessPass();
        }

        {
            PROFILE_GPU_SCOPE(m_coreService_ref->profiler, "PickRequestG");
            PROFILE_CPU_SCOPE(m_coreService_ref->profiler, "PickRequestC");
            // --- Picking ---
            if (editorState.pickRequested)
            {
                glBindFramebuffer(GL_READ_FRAMEBUFFER, m_gBuffer->getFBO());

                glReadBuffer(GL_COLOR_ATTACHMENT2);
                glBindBuffer(GL_PIXEL_PACK_BUFFER, m_ObjectID_PBO);
                glReadPixels(editorState.pickRequestCoord.x, editorState.pickRequestCoord.y, 1, 1, GL_RED_INTEGER,
                             GL_UNSIGNED_INT, nullptr); // offset = 0

                glReadBuffer(GL_COLOR_ATTACHMENT4);
                glBindBuffer(GL_PIXEL_PACK_BUFFER, m_GizmoID_PBO);
                glReadPixels(editorState.pickRequestCoord.x, editorState.pickRequestCoord.y, 1, 1, GL_RED_INTEGER,
                             GL_UNSIGNED_INT, nullptr); // offset = 0

                glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
                glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);

                editorState.pickRequested = false;
            }
        }

        {
            PROFILE_GPU_SCOPE(m_coreService_ref->profiler, "EditorPass");
            editorPass(editorState);
        }
        {
            PROFILE_GPU_SCOPE(m_coreService_ref->profiler, "Composite");
            compositePass();
        }

        m_renderQueue.clear();
        RenderTarget::bindDefault();
    }

    uint32_t Renderer::readObjectID() const
    {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, m_ObjectID_PBO);
        auto* ptr = static_cast<uint32_t*>(glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY));
        uint32_t id = ptr ? *ptr : core::kInvalidNodeID;
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        return id;
    }

    uint32_t Renderer::readGizmoID() const
    {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, m_GizmoID_PBO);
        auto* ptr = static_cast<uint32_t*>(glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY));
        uint32_t id = ptr ? *ptr : core::kInvalidNodeID;
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        return id;
    }


    void Renderer::updateCameraUBO(const obj::Camera* camera) const
    {
        if (!camera->ownerNode) return;

        const glm::mat4 view = camera->getViewMatrix();
        const glm::mat4 projection = camera->getProjectionMatrix();
        const glm::mat4 viewProjection = projection * view;

        glBindBuffer(GL_UNIFORM_BUFFER, m_cameraUBO);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), &viewProjection);
        glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), &view);
        glBufferSubData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), sizeof(glm::mat4), &projection);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
    }

    void Renderer::updateUBOs(obj::Camera* camera) const
    {
        updateCameraUBO(camera);

        glBindBuffer(GL_UNIFORM_BUFFER, m_hoverStateUBO);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(uint32_t), &m_coreService_ref->editorState.hoveredNodeID);
        glBufferSubData(GL_UNIFORM_BUFFER, sizeof(uint32_t), sizeof(uint32_t),
                        &m_coreService_ref->editorState.gizmo.hoveredGizmoID);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);

        glBindBuffer(GL_UNIFORM_BUFFER, m_compositeParamsUBO);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(CompositeParams), &m_compositeParams);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
    }

    // =========================================================================
    // sortCommands
    // =========================================================================
    void Renderer::sortCommands()
    {
        std::sort(m_renderQueue.begin(), m_renderQueue.end(),
                  [](const QueueEntry& a, const QueueEntry& b) { return a.key < b.key; });
    }

    /**
     *
     * @param targetLayer Layer to render
     */
    void Renderer::executeSceneCommands(RenderLayer targetLayer)
    {
        auto* shaderM = &m_coreService_ref->getShaderManager();
        Shader* currentShader = nullptr;
        const Material* currentMaterial = nullptr;
        const Mesh* currentMesh = nullptr;

        for (const auto& [key, cmd] : m_renderQueue)
        {
            const auto kLayer = static_cast<RenderLayer>(key.layer);
            if (kLayer < targetLayer)
                continue;
            if (kLayer > targetLayer)
                break;

            auto* mat_shader = shaderM->getShader(cmd.material->getShader());
            if (!mat_shader) continue;

            if (mat_shader != currentShader)
            {
                currentShader = mat_shader;
                currentShader->use();
            }
            if (cmd.material != currentMaterial)
            {
                currentMaterial = cmd.material;
                currentMaterial->bind();
            }
            if (cmd.mesh != currentMesh)
            {
                currentMesh = cmd.mesh;
                currentMesh->bindVAO();
            }

            if (kLayer == RenderLayer::EditorGizmosNoDepth || kLayer == RenderLayer::EditorGizmos)
            {
                currentShader->setUInt("u_GizmoID", cmd.gizmoID);
            }

            currentShader->setMat4("u_Model", cmd.transform);
            currentShader->setUInt("u_NodeID", cmd.nodeID);
            currentShader->setInt("u_RenderLayer", key.layer);
            glDrawElements(GL_TRIANGLES,
                           static_cast<GLsizei>(currentMesh->getIndicesCount()),
                           GL_UNSIGNED_INT, nullptr);
        }
    }

    /**
     * render a Layer with a provided Shader instead of the referenced shader
     * @param targetLayer Layer to render
     * @param override Override Shader to use
     */
    void Renderer::executeCommandsOverride(RenderLayer targetLayer, const Shader* override)
    {
        if (!override) return;
        override->use();

        const Mesh* currentMesh = nullptr;

        for (const auto& [key, cmd] : m_renderQueue)
        {
            const auto kLayer = static_cast<RenderLayer>(key.layer);
            if (kLayer < targetLayer)
                continue;
            if (kLayer > targetLayer)
                break;
            if (!cmd.mesh) continue;

            if (cmd.mesh != currentMesh)
            {
                currentMesh = cmd.mesh;
                currentMesh->bindVAO();
            }
            override->setMat4("u_Model", cmd.transform);
            override->setUInt("u_NodeID", cmd.nodeID);
            override->setUInt("u_GizmoID", cmd.gizmoID);
            override->setInt("u_RenderLayer", key.layer);


            glDrawElements(GL_TRIANGLES,
                           static_cast<GLsizei>(currentMesh->getIndicesCount()),
                           GL_UNSIGNED_INT, nullptr);
        }
    }


    // =========================================================================
    // geometryPass → GBuffer
    // =========================================================================
    void Renderer::geometryPass()
    {
        m_gBuffer->bind();

        // Alle 5 Color-Attachments aktiv
        const GLenum allBufs[] = {
            GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2,
            GL_COLOR_ATTACHMENT3, GL_COLOR_ATTACHMENT4,
        };
        glDrawBuffers(5, allBufs);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        m_gBuffer->clear(0, 0, 0, 0);

        // --- Scene-Objekte ---
        executeSceneCommands(RenderLayer::Opaque);
        executeSceneCommands(RenderLayer::Transparent);

        const GLenum gizmoBufs[] = {
            GL_NONE, // kein Albedo
            GL_NONE, // kein Normal
            GL_NONE, // kein ObjectID
            GL_COLOR_ATTACHMENT3, // GizmoDepthID
            GL_COLOR_ATTACHMENT4, // GizmoNoDepthID
        };
        glDrawBuffers(5, gizmoBufs);

        glDepthMask(GL_FALSE);
        // --- Gizmos OHNE Depth ---
        glDepthFunc(GL_ALWAYS);
        executeCommandsOverride(RenderLayer::EditorGizmosNoDepth, m_editorGizmoIDShader);

        glDepthFunc(GL_LESS);
        executeCommandsOverride(RenderLayer::EditorGizmos, m_editorGizmoIDShader);
        glDepthMask(GL_TRUE);

        // Zurücksetzen
        glDrawBuffers(5, allBufs);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
    }

    // =========================================================================
    // lightingPass → LightingBuffer
    // =========================================================================
    void Renderer::lightingPass()
    {
        m_lightingBuffer->clear(1, 1, 1, 1);

        glActiveTexture(GL_TEXTURE0);
        glActiveTexture(GL_TEXTURE1);
        m_gBuffer->getColorTexture(0)->bind(0);
        getRC2DIrradianceTex()->bind(1);
        m_lightingBuffer->getColorTexture(0)->bindImage(0,GL_WRITE_ONLY);

        m_lightingShader->dispatch((m_viewportWidth + 15) / 16, (m_viewportHeight + 15) / 16, 1,GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    }

    // =========================================================================
    // postProcessPass → PostProcessBuffer
    // =========================================================================
    void Renderer::postProcessPass()
    {
        m_postProcessBuffer->clear(0.0f, 0.0f, 0.0f, 1.0f);

        m_lightingBuffer->getColorTexture(0)->bind(0);
        m_postProcessBuffer->getColorTexture(0)->bindImage(0,GL_WRITE_ONLY);

        m_postProcessShader->dispatch((m_viewportWidth + 15) / 16, (m_viewportHeight + 15) / 16, 1,GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    }

    // =========================================================================
    // editorPass → EditorBuffer
    //
    // Outline-Methode (Stencil):
    //   Pass A — Objekt in Normalgroße rendern, schreibt Stencil=1, kein Farboutput
    //   Pass B — Objekt leicht skaliert rendern, nur wo Stencil=0 → Außenring sichtbar
    // =========================================================================
    void Renderer::editorPass(const core::EditorState& editorState)
    {
        m_editorBuffer->bind();
        m_editorBuffer->clear(0.0f, 0.0f, 0.0f, 0.0f);
        glDisable(GL_CULL_FACE);

        // --- 1. Screen-Space Outline ---
        if (!editorState.selectedNodeIDs.empty()
            && m_editorOutlineShader
            && m_editorOutlineSSShader)
        {
            renderOutlineMask(editorState.selectedNodeIDs);
            drawScreenSpaceOutline(glm::vec4(0.80f, 0.42f, 0.05f, 1.0f));
        }

        // --- 2. Gizmos ---
        if (!editorState.selectedNodeIDs.empty())
        {
            glDepthFunc(GL_LESS);
            executeSceneCommands(RenderLayer::EditorGizmos);
            glDepthFunc(GL_ALWAYS);
            executeSceneCommands(RenderLayer::EditorGizmosNoDepth);
        }

        // --- 3. Axis Indicator ---
        const obj::Camera* cam = m_coreService_ref->getScene()->getActiveCamera();
        if (cam)
            renderAxisIndicator(cam);

        if (m_drawSDFDebug)
        {
            m_sdfDebugShader->use();
            m_coreService_ref->getScene()->getSDFSceneBuilder()->bind();

            const GLuint id = m_coreService_ref->getTextureManager().getTexture(m_SDFTexture)->getID();
            constexpr GLubyte clearColor[] = {255, 255, 255, 255};
            glClearTexImage(id, 0,GL_RGBA8,GL_UNSIGNED_BYTE, clearColor);
            m_sdfDebugShader->setVec2("u_worldMin", glm::vec2(cam->left, cam->bottom));
            m_sdfDebugShader->setVec2("u_worldMax", glm::vec2(cam->right, cam->top));
            m_sdfDebugShader->setFloat("u_z", 0.0f);
            m_sdfDebugShader->setFloat("u_scale", 1.0f);
            glBindImageTexture(
                0, // unit → muss mit "binding = 0" im Shader übereinstimmen
                id,
                0, // mip level
                GL_FALSE, // layered?
                0, // layer
                GL_WRITE_ONLY,
                GL_RGBA8
            );
            glDispatchCompute((m_viewportWidth + 7) / 8, (m_viewportHeight + 7) / 8, 1);
            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
        }
    }

    // =========================================================================
    // renderOutlineMask  (komplett neu: Depth-Blit + zwei Passes)
    // =========================================================================
    void Renderer::renderOutlineMask(const std::vector<uint32_t>& nodeIDs)
    {
        // GBuffer-Depth → Mask-Depth blitten
        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_gBuffer->getFBO());
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_outlineMaskBuffer->getFBO());
        glBlitFramebuffer(
            0, 0, m_viewportWidth, m_viewportHeight,
            0, 0, m_viewportWidth, m_viewportHeight,
            GL_DEPTH_BUFFER_BIT, GL_NEAREST
        );

        m_outlineMaskBuffer->bind();
        m_outlineMaskBuffer->clear(1);

        // Nur Color clearen (Depth nicht überschreiben)
        GLfloat clearVal = 1.0f;
        glClearBufferfv(GL_COLOR, 0, &clearVal);

        m_editorOutlineShader->use();
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);

        auto drawNodes = [&]()
        {
            for (uint32_t id : nodeIDs)
            {
                const RenderCommand* cmd = nullptr;
                for (const auto& entry : m_renderQueue)
                    if (entry.command.nodeID == id)
                    {
                        cmd = &entry.command;
                        break;
                    }
                if (!cmd || !cmd->mesh) continue;

                m_editorOutlineShader->setMat4("u_Model", cmd->transform);
                cmd->mesh->bindVAO();
                glDrawElements(GL_TRIANGLES,
                               static_cast<GLsizei>(cmd->mesh->getIndicesCount()),
                               GL_UNSIGNED_INT, nullptr);
            }
        };

        // Pass 1: vorne → 0.0
        glDepthFunc(GL_LEQUAL);
        m_editorOutlineShader->setFloat("u_MaskValue", 0.0f);
        drawNodes();

        // Pass 2: verdeckt → 0.5
        glDepthFunc(GL_GREATER);
        m_editorOutlineShader->setFloat("u_MaskValue", 0.5f);
        drawNodes();

        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
        glEnable(GL_CULL_FACE);
    }

    // =========================================================================
    // drawScreenSpaceOutline  (Diff: nur noch u_Mask, kein GBuffer-Zugriff)
    // =========================================================================
    void Renderer::drawScreenSpaceOutline(const glm::vec4& color)
    {
        m_editorBuffer->bind();

        m_editorOutlineSSShader->use();
        m_editorOutlineSSShader->setInt("u_Mask", 0);
        m_editorOutlineSSShader->setVec2("u_TexelSize",
                                         glm::vec2(1.0f / static_cast<float>(m_viewportWidth),
                                                   1.0f / static_cast<float>(m_viewportHeight)));
        m_editorOutlineSSShader->setFloat("u_PixelOffset", 2.1f);
        m_editorOutlineSSShader->setVec4("u_Color", color);

        m_outlineMaskBuffer->getColorTexture(0)->bind(0);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_DEPTH_TEST);

        drawFullscreenQuad();

        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }

    // =========================================================================
    // renderAxisIndicator — Mini-Achsen-FBO
    // =========================================================================
    void Renderer::renderAxisIndicator(const obj::Camera* camera)
    {
        if (!m_editorAxisShader) return;

        m_axisIndicatorBuffer->bind();
        m_axisIndicatorBuffer->clear(0.0f, 0.0f, 0.0f, 0.0f);

        glViewport(0, 0, kAxisIndicatorSize, kAxisIndicatorSize);

        // Nur Rotation der Kamera verwenden (Translation ignorieren → immer zentriert)
        const glm::mat4 viewRotOnly = glm::mat4(glm::mat3(camera->getViewMatrix()));
        // Orthografische Projektion für das Mini-Widget
        const glm::mat4 proj = glm::ortho(-1.5f, 1.5f, -1.5f, 1.5f, -10.0f, 10.0f);

        m_editorAxisShader->use();
        m_editorAxisShader->setMat4("u_ViewRotOnly", viewRotOnly);
        m_editorAxisShader->setMat4("u_Projection", proj);

        glEnable(GL_DEPTH_TEST);
        glLineWidth(2.5f);
        glBindVertexArray(m_axisLineVAO);
        glDrawArrays(GL_LINES, 0, 6);
        glLineWidth(1.0f);
        glBindVertexArray(0);

        // Viewport wieder auf Render-Auflösung setzen
        glViewport(0, 0, m_viewportWidth, m_viewportHeight);
    }

    // =========================================================================
    // compositePass — EditorBuffer over PostProcessBuffer → FinalBuffer
    // =========================================================================
    void Renderer::compositePass()
    {
        if (m_compositeParams.isID)
        {
            getTexturePointer(m_view_output)->bind(1);
        }
        else
        {
            getTexturePointer(m_view_output)->bind(0);
        }

        m_editorBuffer->getColorTexture(0)->bind(2);
        m_axisIndicatorBuffer->getColorTexture(0)->bind(3);

        m_view_texture->bindImage(0,GL_WRITE_ONLY);

        m_editorCompositeShader->dispatch(
            (m_viewTextureWidth + 15) / 16,
            (m_viewTextureHeight + 15) / 16,
            1,
            GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    }

    // =========================================================================
    // submitCameraGizmos
    // Reicht Kamera-Frustum-Gizmos für alle Kameras AUSSER der aktiven ein.
    // Layer: EditorGizmos (MIT Depth).
    // =========================================================================
    void Renderer::submitCameraGizmos(core::EditorState& editorState)
    {
        if (!m_coreService_ref) return;

        const scene::Scene* scene = m_coreService_ref->getScene();
        if (!scene) return;

        const obj::Camera* activeCamera = scene->getActiveCamera();

        // Alle SceneNodes traversieren und Camera-Objekte finden
        scene::SceneNode* root = m_coreService_ref->getSceneRoot();
        if (!root) return;

        // Rekursiver Besucher
        std::function<void(scene::SceneNode*)> visit = [&](scene::SceneNode* node)
        {
            if (!node || !node->isVisible) return;

            if (node->object)
            {
                auto* cam = dynamic_cast<obj::Camera*>(node->object.get());
                if (cam && cam != activeCamera)
                {
                    // Frustum-Mesh aus Eck-Punkten bauen und einreichen
                    glm::vec3 corners[8];
                    cam->getFrustumCorners(corners);

                    // Frustum-Wireframe als 12 Linien (24 Indices)
                    // Near-Quad + Far-Quad + 4 Verbindungslinien
                    const std::string meshName = "__CamGizmo_" + std::to_string(node->id);
                    auto& mm = m_coreService_ref->getMeshManager();

                    // Mesh neu bauen wenn Kamera dirty ist (einfach immer neu — klein genug)
                    // Bestehend entfernen und neu anlegen
                    mm.removeMesh(meshName);

                    std::vector<glm::vec3> verts(corners, corners + 8);
                    std::vector<uint32_t> idx = {
                        // Near-Quad
                        0, 1, 1, 2, 2, 3, 3, 0,
                        // Far-Quad
                        4, 5, 5, 6, 6, 7, 7, 4,
                        // Verbindungen Near→Far
                        0, 4, 1, 5, 2, 6, 3, 7,
                    };
                    mm.createMesh(meshName, verts, idx);
                    Mesh* frustumMesh = mm.getMesh(meshName);
                    if (!frustumMesh) return;

                    const uint32_t gid = core::encodeGizmoID(
                        core::kGizmoCategory_CameraDisplay,
                        node->id,
                        core::kGizmoPart_CameraFrustum);

                    // Kein Material nötig für Gizmo-ID-Pass — nullptr Material,
                    // executeGizmoCommands nutzt eigenen Shader
                    RenderCommand cmd(frustumMesh, nullptr, glm::mat4(1.0f), node->id, gid);

                    const RenderKey key = RenderKey::create(
                        RenderLayer::EditorGizmos, 0, 0,
                        static_cast<uint16_t>(frustumMesh->getID()), 0.0f);

                    m_renderQueue.push_back(QueueEntry{key, cmd});
                }
            }

            for (auto& child : node->children)
                visit(child.get());
        };

        visit(root);
    }

    // =========================================================================
    // drawFullscreenQuad
    // =========================================================================
    void Renderer::drawFullscreenQuad() const
    {
        if (!m_fullscreenQuad)
        {
            core::Logger::log(core::LogLevel::Error, "No Fullscreen Quad");
            return;
        }
        m_fullscreenQuad->bindVAO();
        glDisable(GL_CULL_FACE);
        glDrawElements(GL_TRIANGLES,
                       static_cast<GLsizei>(m_fullscreenQuad->getIndicesCount()),
                       GL_UNSIGNED_INT, nullptr);
        glEnable(GL_CULL_FACE);
    }

    Texture* Renderer::getTexturePointer(DebugView view) const
    {
        switch (view)
        {
        case DebugView::Albedo: return m_gBuffer->getColorTexture(0);
        case DebugView::Normal: return m_gBuffer->getColorTexture(1);
        case DebugView::Depth: return m_gBuffer->getDepthTexture();

        case DebugView::ObjectID: return m_gBuffer->getColorTexture(2);
        case DebugView::GizmoID: return m_gBuffer->getColorTexture(3);
        case DebugView::GizmoIDNoDepth: return m_gBuffer->getColorTexture(4);

        case DebugView::Lit: return m_lightingBuffer->getColorTexture(0);
        case DebugView::OutlineMask: return m_outlineMaskBuffer->getColorTexture(0);
        case DebugView::Editor: return m_editorBuffer->getColorTexture(0);
        case DebugView::SDF: return m_coreService_ref->getTextureManager().getTexture(m_SDFTexture);

        case DebugView::CascadesLayout:
        case DebugView::CascadesAtlas: return getRC2DAtlasTex();
        case DebugView::CascadesAtlasMerged: return getRC2DAtlasMergedTex();
        case DebugView::CascadesIrradiance: return getRC2DIrradianceTex();

        case DebugView::PostProcess:
        default: return m_postProcessBuffer->getColorTexture(0);
        }
    }

    void Renderer::updateCompositeParams(DebugView view)
    {
        switch (view)
        {
        case DebugView::Editor:
            m_compositeParams.isID = 0;
            m_compositeParams.isHDR = 0;
            m_compositeParams.isStaticColor = 1;
            break;
        case DebugView::GizmoID:
        case DebugView::GizmoIDNoDepth:
        case DebugView::ObjectID:
            m_compositeParams.isID = 1;
            break;

        case DebugView::CascadesAtlas:
        case DebugView::CascadesAtlasMerged:
        case DebugView::CascadesIrradiance:
        case DebugView::Lit:
        case DebugView::PostProcess:
            m_compositeParams.isID = 0;
            m_compositeParams.isHDR = 1;
            m_compositeParams.isStaticColor = 0;
            break;

        default:
            m_compositeParams.isHDR = 0;
            m_compositeParams.isID = 0;
            m_compositeParams.isStaticColor = 0;
            break;
        }
    }

    // =========================================================================
    // getViewTextureID
    // =========================================================================
    Texture* Renderer::getViewTexture() const
    {
        //return getTexturePointer(m_view_output);
        return m_view_texture;
    }

    void Renderer::setView(DebugView view)
    {
        if (view == DebugView::SDF) m_drawSDFDebug = true;
        else m_drawSDFDebug = false;
        if (view == DebugView::CascadesLayout)
        {
            setLayoutRendering(true);
        }
        else { setLayoutRendering(false); }

        m_view_output = view;
        updateCompositeParams(m_view_output);

        const auto tex = getTexturePointer(m_view_output);
        const uint32_t tex_w = tex->getWidth();
        const uint32_t tex_h = tex->getHeight();

        if (tex_w != m_viewTextureWidth || tex_h != m_viewTextureHeight)
        {
            m_view_texture->resize(tex_w, tex_h);
            m_viewTextureWidth = tex_w;
            m_viewTextureHeight = tex_h;
            m_compositeParams.axis_offset = glm::vec2(
                static_cast<float>(kAxisIndicatorSize) / static_cast<float>(m_viewTextureWidth),
                static_cast<float>(kAxisIndicatorSize) / static_cast<float>(m_viewTextureHeight)
            );
        }
    }
} // namespace grc::gfx
