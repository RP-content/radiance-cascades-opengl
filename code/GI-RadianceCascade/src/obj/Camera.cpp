//
// Camera.cpp
//

#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>

#include "imgui/imgui.h"

namespace grc::obj
{
    // =========================================================================
    Camera::Camera()
        : SceneObject(SceneObjectType::Camera)
    {
        updateOrthoParams();
    }

    // =========================================================================
    glm::mat4 Camera::getViewMatrix() const
    {
        if (!ownerNode) return {1.0f};
        return glm::inverse(ownerNode->getGlobalTransform());
    }

    // =========================================================================
    glm::mat4 Camera::getProjectionMatrix() const
    {
        switch (projectionMode)
        {
        case ProjectionMode::Perspective:
            return glm::perspective(glm::radians(fovDeg), aspect, nearPlane, farPlane);

        case ProjectionMode::Orthographic:
        default:
            return glm::ortho(left, right, bottom, top, nearPlane, farPlane);
        }
    }

    // =========================================================================
    void Camera::updateOrthoParams()
    {
        const float halfW = orthoWidth * 0.5f;
        const float halfH = halfW / (aspect > 0.0f ? aspect : 1.0f);
        left   = -halfW;
        right  =  halfW;
        bottom = -halfH;
        top    =  halfH;
    }

    // =========================================================================
    // getFrustumCorners
    // Gibt 8 Weltpunkte zurück: [0..3] Near, [4..7] Far (BL BR TR TL)
    // =========================================================================
    void Camera::getFrustumCorners(glm::vec3 out[8]) const
    {
        const glm::mat4 invVP = glm::inverse(getProjectionMatrix() * getViewMatrix());

        // NDC-Eckpunkte
        const glm::vec4 ndcCorners[8] = {
            {-1,-1,-1, 1}, { 1,-1,-1, 1}, { 1, 1,-1, 1}, {-1, 1,-1, 1}, // Near
            {-1,-1, 1, 1}, { 1,-1, 1, 1}, { 1, 1, 1, 1}, {-1, 1, 1, 1}, // Far
        };

        for (int i = 0; i < 8; ++i)
        {
            const glm::vec4 w = invVP * ndcCorners[i];
            out[i] = glm::vec3(w) / w.w;
        }
    }

    // =========================================================================
    void Camera::onInspectorGui()
    {
        ImGui::Text("Camera Settings");
        ImGui::Separator();

        // --- Projektionsmodus ---
        int modeIdx = static_cast<int>(projectionMode);
        if (ImGui::Combo("Projection", &modeIdx, "Orthographic\0Perspective\0"))
        {
            projectionMode = static_cast<ProjectionMode>(modeIdx);
            if (projectionMode == ProjectionMode::Orthographic)
                updateOrthoParams();
        }

        ImGui::Separator();

        if (projectionMode == ProjectionMode::Orthographic)
        {
            m_editDirty |= ImGui::DragFloat("Aspect Ratio", &aspect, 0.01f, 0.1f, 32.0f);
            m_editDirty |= ImGui::DragFloat("Ortho Width",  &orthoWidth, 0.1f, 0.1f, 1000.0f);
            if (m_editDirty)
            {
                if (aspect     <= 0.0f) aspect     = 16.0f / 9.0f;
                if (orthoWidth <= 0.0f) orthoWidth  = 10.0f;
                updateOrthoParams();
                m_editDirty = false;
            }
        }
        else
        {
            ImGui::DragFloat("FOV (deg)",    &fovDeg,  0.5f, 5.0f,  170.0f);
            ImGui::DragFloat("Aspect Ratio", &aspect,  0.01f, 0.1f, 32.0f);
        }

        ImGui::DragFloat("Near Plane", &nearPlane, 0.01f, 0.001f, 10.0f);
        ImGui::DragFloat("Far Plane",  &farPlane,  1.0f,  1.0f,   100000.0f);
    }

} // namespace grc::obj
