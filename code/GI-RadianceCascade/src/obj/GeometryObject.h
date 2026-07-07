//
// Created by rober on 04.02.2026.
//

#ifndef GI_RADIANCECASCADE_GEOMETRYOBJECT_H
#define GI_RADIANCECASCADE_GEOMETRYOBJECT_H

#include <glm/fwd.hpp>
#include "SceneObject.h"
#include "gfx/objects/Mesh.h"


namespace grc::gfx
{
    class Material;
}

namespace grc::obj
{
    class GeometryObject : public SceneObject
    {
    public:
        uint32_t mesh_id;
        uint32_t material_id;

        GeometryObject() : SceneObject(SceneObjectType::Mesh), mesh_id(0), material_id(0)
        {
        }

        void cullAndSubmit(gfx::Renderer* renderer, const glm::mat4& globalTransform) override;

        void onInspectorGui() override;

    private:

    };
} // world

#endif //GI_RADIANCECASCADE_GEOMETRYOBJECT_H
