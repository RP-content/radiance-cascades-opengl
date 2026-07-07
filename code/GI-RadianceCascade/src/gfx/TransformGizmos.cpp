//
// Created by rober on 24.03.2026.
//

#include "TransformGizmos.h"

#include "core/CoreService.h"
#include "util/TranslationUtil.h"


namespace grc::gfx
{
    void TransformGizmos::initialize(Renderer* renderer, core::EditorState* editor_state)
    {
        m_renderer_ref = renderer;
        m_eState_ref = editor_state;
        m_coreService = &core::CoreService::Instance();
        auto& meshM = m_coreService->getMeshManager();
        auto& matM = m_coreService->getMaterialManager();


        m_XMat = matM.createMaterial("axis_x_inter", "editor_gizmo");
        m_YMat = matM.createMaterial("axis_y_inter", "editor_gizmo");
        m_ZMat = matM.createMaterial("axis_z_inter", "editor_gizmo");
        auto mX = matM.getMaterial(m_XMat);
        mX->setVec3("u_GizmoColor", kColorX);
        mX->setFloat("u_GizmoAlpha", kAlphaBase);
        mX->setRenderLayer(RenderLayer::EditorGizmosNoDepth);
        auto mY = matM.getMaterial(m_YMat);
        mY->setVec3("u_GizmoColor", kColorY);
        mY->setFloat("u_GizmoAlpha", kAlphaBase);
        mY->setRenderLayer(RenderLayer::EditorGizmosNoDepth);
        auto mZ = matM.getMaterial(m_ZMat);
        mZ->setVec3("u_GizmoColor", kColorZ);
        mZ->setFloat("u_GizmoAlpha", kAlphaBase);
        mZ->setRenderLayer(RenderLayer::EditorGizmosNoDepth);

        m_arrow_mesh = meshM.getMeshID("__GizmoArrow");
        m_cube_arrow_mesh = meshM.getMeshID("__GizmoCubeArrow");
        m_half_circle_mesh = meshM.getMeshID("__GizmoCircle");
    }

    void TransformGizmos::submitCommands(obj::Camera* cam)
    {
        m_frame.valid = false;
        if (m_eState_ref->selectedNodeIDs.empty() || !cam) return;

        const uint32_t selID = m_eState_ref->selectedNodeIDs.front();
        scene::SceneNode* node = m_coreService->getSceneRoot()
                                     ? m_coreService->getSceneRoot()->findByID(selID)
                                     : nullptr;
        if (!node) return;

        // Pivot
        m_frame.origin = glm::vec3(node->getGlobalTransform()[3]);

        // Achsen (World oder Local)
        if (m_eState_ref->gizmo.space == core::GizmoSpace::Local)
        {
            const glm::mat4& gt = node->getGlobalTransform();
            m_frame.axes[0] = glm::normalize(glm::vec3(gt[0]));
            m_frame.axes[1] = glm::normalize(glm::vec3(gt[1]));
            m_frame.axes[2] = glm::normalize(glm::vec3(gt[2]));
        }
        else
        {
            m_frame.axes[0] = {1, 0, 0};
            m_frame.axes[1] = {0, 1, 0};
            m_frame.axes[2] = {0, 0, 1};
        }

        // Kamera-Vektoren
        const glm::mat4 invView = glm::inverse(cam->getViewMatrix());
        m_frame.camFwd = glm::normalize(-glm::vec3(invView[2])); // Blickrichtung
        const glm::vec3 camPos = cam->ownerNode
                                     ? glm::vec3(cam->ownerNode->getGlobalTransform()[3])
                                     : glm::vec3(0.f);
        m_frame.camDir = glm::normalize(m_frame.origin - camPos); // Cam→Gizmo

        if (cam->projectionMode == obj::ProjectionMode::Orthographic)
        {
            m_frame.scale = kGizmoScreenSize * cam->orthoWidth;
        }
        else
        {
            m_frame.scale = kGizmoScreenSize * 2 * glm::length(m_frame.origin - camPos) * tan(
                cam->fovDeg / 180 * glm::pi<float>() / 2);
        }

        m_frame.valid = true;

        switch (m_eState_ref->gizmo.mode)
        {
        case core::GizmoMode::Translate:
            {
                // 1. Grund-Transformationen (für alle gleich)
                const glm::mat4 T = glm::translate(glm::mat4(1.f), m_frame.origin);
                const glm::mat4 S = glm::scale(glm::mat4(1.f), glm::vec3(m_frame.scale));

                // 2. Die gemeinsame Rotation des Objekts (Basis)
                // Wir bauen die Matrix direkt aus den Achsen-Vektoren
                glm::mat4 R_base(1.0f);
                R_base[0] = glm::vec4(glm::normalize(m_frame.axes[0]), 0.0f); // Neue X-Richtung
                R_base[1] = glm::vec4(glm::normalize(m_frame.axes[1]), 0.0f); // Neue Y-Richtung
                R_base[2] = glm::vec4(glm::normalize(m_frame.axes[2]), 0.0f); // Neue Z-Richtung
                // X-Achse: Zeigt bereits nach +X, keine lokale Drehung nötig
                // Y-Achse: Wir drehen das +X Mesh lokal so, dass es auf +Y zeigt
                glm::mat4 RY = glm::rotate(glm::mat4(1.f), glm::radians(90.f), glm::vec3(0, 0, 1));
                // Z-Achse: Wir drehen das +X Mesh lokal so, dass es auf +Z zeigt
                glm::mat4 RZ = glm::rotate(glm::mat4(1.f), glm::radians(-90.f), glm::vec3(0, 1, 0));

                if (!isCulled(m_frame.axes[0], m_frame.camFwd))
                {
                    m_renderer_ref->submit(RenderCommand::fromIDs(
                        m_arrow_mesh,
                        m_XMat,
                        T * R_base * S,
                        0u,
                        core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisX)
                    ));
                }
                if (!isCulled(m_frame.axes[1], m_frame.camFwd))
                {
                    m_renderer_ref->submit(RenderCommand::fromIDs(
                        m_arrow_mesh,
                        m_YMat,
                        T * R_base * RY * S,
                        0u,
                        core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisY)
                    ));
                }
                if (!isCulled(m_frame.axes[2], m_frame.camFwd))
                {
                    m_renderer_ref->submit(RenderCommand::fromIDs(
                        m_arrow_mesh,
                        m_ZMat,
                        T * R_base * RZ * S,
                        0u,
                        core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisZ)
                    ));
                }

                break;
            }
        case core::GizmoMode::Rotate:
            {
                // 1. Grund-Transformationen (für alle gleich)
                const glm::mat4 T = glm::translate(glm::mat4(1.f), m_frame.origin);
                const glm::mat4 S = glm::scale(glm::mat4(1.f), glm::vec3(m_frame.scale));

                // 2. Die gemeinsame Rotation des Objekts (Basis)
                // Wir bauen die Matrix direkt aus den Achsen-Vektoren
                glm::mat4 R_base(1.0f);
                R_base[0] = glm::vec4(glm::normalize(m_frame.axes[0]), 0.0f); // Neue X-Richtung
                R_base[1] = glm::vec4(glm::normalize(m_frame.axes[1]), 0.0f); // Neue Y-Richtung
                R_base[2] = glm::vec4(glm::normalize(m_frame.axes[2]), 0.0f); // Neue Z-Richtung
                // X-Achse: Zeigt bereits nach +X, keine lokale Drehung nötig
                // Y-Achse: Wir drehen das +X Mesh lokal so, dass es auf +Y zeigt
                glm::mat4 RY = glm::rotate(glm::mat4(1.f), glm::radians(90.f), glm::vec3(0, 0, 1));
                // Z-Achse: Wir drehen das +X Mesh lokal so, dass es auf +Z zeigt
                glm::mat4 RZ = glm::rotate(glm::mat4(1.f), glm::radians(-90.f), glm::vec3(0, 1, 0));


                m_renderer_ref->submit(RenderCommand::fromIDs(
                    m_half_circle_mesh,
                    m_XMat,
                    T * R_base * S,
                    0u,
                    core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisX)
                ));
                m_renderer_ref->submit(RenderCommand::fromIDs(
                    m_half_circle_mesh,
                    m_YMat,
                    T * R_base * RY * S,
                    0u,
                    core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisY)
                ));
                m_renderer_ref->submit(RenderCommand::fromIDs(
                    m_half_circle_mesh,
                    m_ZMat,
                    T * R_base * RZ * S,
                    0u,
                    core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisZ)
                ));

                break;
            }
        case core::GizmoMode::Scale:
            {
                // 1. Grund-Transformationen (für alle gleich)
                const glm::mat4 T = glm::translate(glm::mat4(1.f), m_frame.origin);
                const glm::mat4 S = glm::scale(glm::mat4(1.f), glm::vec3(m_frame.scale));

                // 2. Die gemeinsame Rotation des Objekts (Basis)
                // Wir bauen die Matrix direkt aus den Achsen-Vektoren
                glm::mat4 R_base(1.0f);
                R_base[0] = glm::vec4(glm::normalize(m_frame.axes[0]), 0.0f); // Neue X-Richtung
                R_base[1] = glm::vec4(glm::normalize(m_frame.axes[1]), 0.0f); // Neue Y-Richtung
                R_base[2] = glm::vec4(glm::normalize(m_frame.axes[2]), 0.0f); // Neue Z-Richtung
                // X-Achse: Zeigt bereits nach +X, keine lokale Drehung nötig
                // Y-Achse: Wir drehen das +X Mesh lokal so, dass es auf +Y zeigt
                glm::mat4 RY = glm::rotate(glm::mat4(1.f), glm::radians(90.f), glm::vec3(0, 0, 1));
                // Z-Achse: Wir drehen das +X Mesh lokal so, dass es auf +Z zeigt
                glm::mat4 RZ = glm::rotate(glm::mat4(1.f), glm::radians(-90.f), glm::vec3(0, 1, 0));

                if (!isCulled(m_frame.axes[0], m_frame.camFwd))
                {
                    m_renderer_ref->submit(RenderCommand::fromIDs(
                        m_cube_arrow_mesh, m_XMat, T * R_base * S, 0u,
                        core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisX)
                    ));
                }

                if (!isCulled(m_frame.axes[1], m_frame.camFwd))
                {
                    m_renderer_ref->submit(RenderCommand::fromIDs(
                        m_cube_arrow_mesh, m_YMat, T * R_base * RY * S, 0u,
                        core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisY)
                    ));
                }

                if (!isCulled(m_frame.axes[2], m_frame.camFwd))
                {
                    m_renderer_ref->submit(RenderCommand::fromIDs(
                        m_cube_arrow_mesh, m_ZMat, T * R_base * RZ * S, 0u,
                        core::encodeGizmoID(core::kGizmoCategory_Transform, selID, core::kGizmoPart_AxisZ)
                    ));
                }

                break;
            }
        }
    }

    void TransformGizmos::dragStart()
    {
        auto& drag = m_eState_ref->gizmo.drag;
        drag.active = true;
        drag.part = m_eState_ref->gizmo.hoveredPart;
        drag.dragOrigin = {
            m_eState_ref->input.mousePos.x,
            m_eState_ref->input.mousePos.y
        };

        const uint32_t nid = m_eState_ref->selectedNodeIDs.front();
        scene::SceneNode* node = m_coreService->getSceneRoot()
                                     ? m_coreService->getSceneRoot()->findByID(nid)
                                     : nullptr;
        if (!node)
        {
            drag.active = false;
            return;
        }

        drag.sceneNode = node;

        switch (m_eState_ref->gizmo.mode)
        {
        case core::GizmoMode::Translate: drag.startValue = node->transform.position;
            break;
        case core::GizmoMode::Rotate: drag.startValue = node->transform.rotation;
            break;
        case core::GizmoMode::Scale: drag.startValue = node->transform.scale;
            break;
        }
    }

    void TransformGizmos::dragEnd(bool canceled)
    {
        auto& drag = m_eState_ref->gizmo.drag;

        if (canceled && drag.sceneNode)
        {
            switch (m_eState_ref->gizmo.mode)
            {
            case core::GizmoMode::Translate: drag.sceneNode->transform.position = drag.startValue;
                break;
            case core::GizmoMode::Rotate: drag.sceneNode->transform.rotation = drag.startValue;
                break;
            case core::GizmoMode::Scale: drag.sceneNode->transform.scale = drag.startValue;
                break;
            }
            drag.sceneNode->isDirty = true;
        }

        drag.active = false;
        drag.part = core::kGizmoPart_None;
        drag.sceneNode = nullptr;
    }

    void TransformGizmos::handleDragUpdate(obj::Camera* cam)
    {
        auto& drag = m_eState_ref->gizmo.drag;
        if (!drag.active || !drag.sceneNode || !cam || !m_frame.valid)
        {
            core::Logger::log(core::LogLevel::Error, "early drag update cancel");
            return;
        }

        const auto& input = m_eState_ref->input;
        if (input.mouseDelta.x == 0.f && input.mouseDelta.y == 0.f)
            return;

        const ImVec2 vpSize = m_coreService->uiState.windowSize;
        if (vpSize.x < 1.f || vpSize.y < 1.f) return;

        // Screen-Delta normalisieren; Y umkehren (Screen↓ vs NDC↑)
        const float dx = input.mouseDelta.x / vpSize.x;
        const float dy = -input.mouseDelta.y / vpSize.y;

        const glm::mat4 vp = cam->getProjectionMatrix() * cam->getViewMatrix();

        // auto logMatrix = [](const std::string& name, const glm::mat4& m) {
        //     core::Logger::log(core::LogLevel::Debug, "Matrix " + name + ":");
        //     for (int i = 0; i < 4; ++i) {
        //         // Wir geben hier die ZEILEN aus (für Lesbarkeit im Log)
        //         core::Logger::log(core::LogLevel::Debug, std::format(
        //             "[{:10.4f} {:10.4f} {:10.4f} {:10.4f}]",
        //             m[0][i], m[1][i], m[2][i], m[3][i]
        //         ));
        //     }
        // };
        //logMatrix("ViewProjection",vp);

        // Weltrichtung → normalisierter NDC-2D-Vektor
        auto projectAxis = [&](const glm::vec3& worldAxis) -> glm::vec2
        {
            const glm::vec4 c = vp * glm::vec4(worldAxis, 0.f);
            const float len = glm::length(glm::vec2(c.x, c.y));

            glm::vec2 result = (len > 1e-5f) ? (glm::vec2(c.x, c.y) / len) : glm::vec2(0.f);

            // Debugging für die Projektion
            // core::Logger::log(core::LogLevel::Debug, std::format(
            //     "projectAxis: Axis({:.2f}, {:.2f}, {:.2f}) -> NDC_Raw({:.4f}, {:.4f}), Len: {:.4f} -> ResultDir2D({:.2f}, {:.2f})",
            //     worldAxis.x, worldAxis.y, worldAxis.z, c.x, c.y, len, result.x, result.y
            // ));

            return result;
        };

        // Delta in Welt-Einheiten entlang einer Achse
        auto deltaAlong = [&](const glm::vec3& axis) -> float
        {
            const glm::vec2 sa = projectAxis(axis);

            // Wir loggen auch dx und dy, um sicherzustellen, dass die Maus-Inputs ankommen
            float dotProduct = (dx * sa.x + dy * sa.y);
            float finalDelta = dotProduct / kGizmoScreenSize;

            // core::Logger::log(core::LogLevel::Debug, std::format(
            //     "deltaAlong: sa({:.2f}, {:.2f}), MouseDelta({:.2f}, {:.2f}), Dot: {:.4f}, FinalDelta: {:.4f}",
            //     sa.x, sa.y, (float)dx, (float)dy, dotProduct, finalDelta
            // ));

            return finalDelta;
        };

        const uint8_t part = drag.part;
        const bool isAxisX = (part == core::kGizmoPart_AxisX);
        const bool isAxisY = (part == core::kGizmoPart_AxisY);
        const bool isAxisZ = (part == core::kGizmoPart_AxisZ);
        const bool isPlaneXY = (part == core::kGizmoPart_AxisXY);
        const bool isPlaneXZ = (part == core::kGizmoPart_AxisXZ);
        const bool isPlaneYZ = (part == core::kGizmoPart_AxisYZ);
        const bool isPlane = isPlaneXY || isPlaneXZ || isPlaneYZ;

        auto axes = m_frame.axes;// [0]=X [1]=Y [2]=Z

        // core::Logger::log(core::LogLevel::Debug, "--- Gizmo Drag Vars ---");
        // core::Logger::log(core::LogLevel::Debug, std::format("Input Part ID: {}", (int)part));
        //
        // // Einzel-Achsen
        // core::Logger::log(core::LogLevel::Debug, std::format("Flags -> X: {}, Y: {}, Z: {}",
        //     isAxisX ? "TRUE" : "false",
        //     isAxisY ? "TRUE" : "false",
        //     isAxisZ ? "TRUE" : "false"));
        //
        // // Ebenen
        // core::Logger::log(core::LogLevel::Debug, std::format("Planes -> XY: {}, XZ: {}, YZ: {} | IsPlane: {}",
        //     isPlaneXY ? "TRUE" : "false",
        //     isPlaneXZ ? "TRUE" : "false",
        //     isPlaneYZ ? "TRUE" : "false",
        //     isPlane   ? "TRUE" : "false"));
        //
        // // Vergleich mit den Konstanten (um Mapping-Fehler zu finden)
        // core::Logger::log(core::LogLevel::Debug, std::format("Constants -> kX: {}, kY: {}, kZ: {}",
        //     (int)core::kGizmoPart_AxisX,
        //     (int)core::kGizmoPart_AxisY,
        //     (int)core::kGizmoPart_AxisZ));
        // core::Logger::log(core::LogLevel::Debug, "-----------------------");

        scene::SceneNode* node = drag.sceneNode;

        switch (m_eState_ref->gizmo.mode)
        {
        case core::GizmoMode::Translate:
            {
                if (isPlane)
                {
                    int a0 = 0, a1 = 1;
                    if (isPlaneXZ)
                    {
                        a0 = 0;
                        a1 = 2;
                    }
                    if (isPlaneYZ)
                    {
                        a0 = 1;
                        a1 = 2;
                    }
                    const glm::vec2 sa = projectAxis(axes[a0]);
                    const glm::vec2 sb = projectAxis(axes[a1]);
                    node->transform.position +=
                        axes[a0] * ((dx * sa.x + dy * sa.y) / kGizmoScreenSize) +
                        axes[a1] * ((dx * sb.x + dy * sb.y) / kGizmoScreenSize);
                }
                else
                {
                    const int ai = isAxisX ? 0 : (isAxisY ? 1 : 2);
                    //core::Logger::log(core::LogLevel::Debug,std::to_string(deltaAlong(axes[ai])));
                    node->move(axes[ai] * deltaAlong(axes[ai]));
                }
                break;
            }
        case core::GizmoMode::Rotate:
            {
                const int ai = isAxisX ? 0 : (isAxisY ? 1 : 2);

                // 1. Die projizierte 2D-Richtung der Achse auf dem Schirm
                const glm::vec2 sa = projectAxis(axes[ai]);

                // 2. Die Tangente berechnen (90° Drehung im Screen-Space)
                // Wenn die Achse nach "oben" zeigt, zeigt die Tangente nach "links"
                const glm::vec2 tangent = glm::vec2(-sa.y, sa.x);

                // 3. Wie stark bewegt sich die Maus entlang dieser Tangente?
                // Wir nutzen hier -dy, da Screen-Y meist nach unten positiv ist
                float tangentialDelta = (dx * tangent.x + (-dy) * tangent.y);

                // 4. Rotation anwenden
                // kGizmoScreenSize dient hier als "Hebelarm"-Faktor
                node->transform.rotation[ai] += (tangentialDelta / kGizmoScreenSize) * 180.f;

                break;
            }
        case core::GizmoMode::Scale:
            {
                if (isPlane)
                {
                    int a0 = 0, a1 = 1;
                    if (isPlaneXZ)
                    {
                        a0 = 0;
                        a1 = 2;
                    }
                    if (isPlaneYZ)
                    {
                        a0 = 1;
                        a1 = 2;
                    }
                    const glm::vec2 sa = projectAxis(axes[a0]);
                    const glm::vec2 sb = projectAxis(axes[a1]);
                    node->transform.scale[a0] = glm::max(0.001f,
                                                         node->transform.scale[a0] + (dx * sa.x + dy * sa.y) /
                                                         kGizmoScreenSize);
                    node->transform.scale[a1] = glm::max(0.001f,
                                                         node->transform.scale[a1] + (dx * sb.x + dy * sb.y) /
                                                         kGizmoScreenSize);
                }
                else
                {
                    const int ai = isAxisX ? 0 : (isAxisY ? 1 : 2);
                    node->transform.scale[ai] = glm::max(0.001f,
                                                         node->transform.scale[ai] + deltaAlong(axes[ai]));
                }
                break;
            }
        }

        node->isDirty = true;
    }

    bool TransformGizmos::isCulled(const glm::vec3& axis, const glm::vec3& camFwd, float threshold)
    {
        const float len = glm::length(axis);
        if (len < 1e-6f) return true;
        return std::abs(glm::dot(axis / len, camFwd)) > threshold;
    }
} // gfx
// grc
