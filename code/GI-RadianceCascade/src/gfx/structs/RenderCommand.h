//
// RenderCommand.h
//

#ifndef GI_RADIANCECASCADE_RENDERCOMMAND_H
#define GI_RADIANCECASCADE_RENDERCOMMAND_H

#include <cstdint>
#include <glm/glm.hpp>

namespace grc::gfx
{
    class Mesh;
    class Material;

    struct RenderCommand
    {
        Mesh*     mesh      = nullptr;
        Material* material  = nullptr;
        glm::mat4 transform {1.0f};
        uint32_t  nodeID    = 0;   // SceneNode::id (Scene-Objekte)
        uint32_t  gizmoID   = 0;   // Kodierte Gizmo-Part-ID (GizmoIDs.h), 0 = kein Gizmo

        RenderCommand() = default;

        RenderCommand(Mesh* m, Material* mat, const glm::mat4& t,
                      uint32_t nid = 0, uint32_t gid = 0)
            : mesh(m), material(mat), transform(t), nodeID(nid), gizmoID(gid)
        {}

        static RenderCommand fromIDs(uint32_t meshID, uint32_t materialID,
                                     const glm::mat4& transform,
                                     uint32_t nodeID  = 0,
                                     uint32_t gizmoID = 0);
    };

} // namespace grc::gfx

#endif // GI_RADIANCECASCADE_RENDERCOMMAND_H
