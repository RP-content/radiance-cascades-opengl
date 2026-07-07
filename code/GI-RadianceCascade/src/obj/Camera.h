//
// Camera.h
//

#ifndef GI_RADIANCECASCADE_CAMERA_H
#define GI_RADIANCECASCADE_CAMERA_H

#include <glm/fwd.hpp>
#include <glm/matrix.hpp>
#include <glm/ext/matrix_clip_space.hpp>

#include "imgui/imgui.h"
#include "SceneObject.h"
#include "scene/SceneNode.h"

namespace grc::obj
{
    enum class ProjectionMode : uint8_t
    {
        Orthographic = 0,
        Perspective  = 1,
    };

    class Camera : public SceneObject
    {
    public:
        // --- Gemeinsam ---
        float nearPlane = 0.1f;
        float farPlane  = 100.0f;
        float aspect    = 1;

        // --- Orthografisch ---
        float orthoWidth = 10.0f;   // Halbe Breite wird intern berechnet

        // --- Perspektivisch ---
        float fovDeg = 60.0f;       // Vertikales FOV in Grad

        // --- Modus ---
        ProjectionMode projectionMode = ProjectionMode::Orthographic;

        Camera();

        glm::mat4 getViewMatrix()       const;
        glm::mat4 getProjectionMatrix() const;

        // Ortho-Hilfsmethode (setzt left/right/bottom/top aus orthoWidth + aspect)
        void updateOrthoParams();

        // Frustum-Eckpunkte in Weltkoordinaten (für Kamera-Gizmo)
        // Gibt 8 Punkte zurück: [0..3] Near-Ebene, [4..7] Far-Ebene
        // Reihenfolge: BL, BR, TR, TL
        void getFrustumCorners(glm::vec3 out[8]) const;

        void onInspectorGui() override;

        // Interner Ortho-State (read-only von außen, wird von updateOrthoParams gesetzt)
        float left   = -5.0f;
        float right  =  5.0f;
        float bottom = -2.8125f;
        float top    =  2.8125f;

    private:
        bool m_editDirty = false;
    };

} // namespace grc::obj

#endif // GI_RADIANCECASCADE_CAMERA_H
