//
// RenderCommand.cpp
//

#include "RenderCommand.h"
#include "core/CoreService.h"

namespace grc::gfx
{
    RenderCommand RenderCommand::fromIDs(uint32_t  meshID,
                                         uint32_t  materialID,
                                         const glm::mat4& transform,
                                         uint32_t  nodeID,
                                         uint32_t  gizmoID)
    {
        auto& core    = core::CoreService::Instance();
        Mesh*     mesh = core.getMeshManager().getMesh(meshID);
        Material* mat  = core.getMaterialManager().getMaterial(materialID);
        return RenderCommand(mesh, mat, transform, nodeID, gizmoID);
    }

} // namespace grc::gfx
