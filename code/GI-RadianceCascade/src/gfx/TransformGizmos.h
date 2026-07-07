//
// Created by rober on 24.03.2026.
//

#ifndef GI_RADIANCECASCADE_TRANSFORMGIZMOS_H
#define GI_RADIANCECASCADE_TRANSFORMGIZMOS_H
#include <glm/glm.hpp>
#include "obj/Camera.h"


namespace grc::core
{
    class CoreService;
    struct EditorState;
}

namespace grc::gfx
{
    class Renderer;

    struct GizmoFrameData
    {
        glm::vec3 origin  = {};       // Welt-Pivot des selektierten Objekts
        float     scale   = 1.f;      // Gizmo-Weltgröße (konstante Bildschirmgröße)
        glm::vec3 axes[3] = {};       // Welt-Achsen (World oder Local Space)
        glm::vec3 camFwd  = {};       // Kamera-Blickrichtung (für Culling)
        glm::vec3 camDir  = {};       // Vektor Kamera→Gizmo (für HalfTorus)
        bool      valid   = false;
    };

    class TransformGizmos
    {
    public:

        void initialize(Renderer* renderer, core::EditorState* editor_state);
        void submitCommands(obj::Camera* cam);
        void dragStart();
        void dragEnd(bool canceled = false);
        void handleDragUpdate(obj::Camera* cam);

    private:

        [[maybe_unused]] static bool isCulled(const glm::vec3& axis, const glm::vec3& camFwd, float threshold = 0.9848);


        uint32_t m_arrow_mesh = 0;
        uint32_t m_cube_arrow_mesh = 0;
        uint32_t m_half_circle_mesh = 0;
        uint32_t m_square_mesh = 0;

        uint32_t m_XMat = 0;
        uint32_t m_YMat = 0;
        uint32_t m_ZMat = 0;

        GizmoFrameData m_frame;

        Renderer* m_renderer_ref = nullptr;
        core::EditorState* m_eState_ref = nullptr;
        core::CoreService* m_coreService = nullptr;



        static constexpr float   kGizmoScreenSize  = 0.10f;

        static constexpr float kAlphaBase        = 0.85f;
        static constexpr glm::vec3 kColorX         = {1.00f, 0.18f, 0.18f};
        static constexpr glm::vec3 kColorY         = {0.18f, 1.00f, 0.18f};
        static constexpr glm::vec3 kColorZ         = {0.18f, 0.38f, 1.00f};
        static constexpr glm::vec3 kColorHighlight = {1.00f, 0.85f, 0.10f};
    };
} // grc::gfx

#endif //GI_RADIANCECASCADE_TRANSFORMGIZMOS_H
