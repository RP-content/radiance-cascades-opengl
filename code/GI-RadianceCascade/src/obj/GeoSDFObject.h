//
// Created by rober on 31.03.2026.
//

#ifndef GI_RADIANCECASCADE_GEOSDFOBJECT_H
#define GI_RADIANCECASCADE_GEOSDFOBJECT_H

#include <optional>

#include "GeometryObject.h"
#include "scene/SDFSceneBuilder.h"
#include "structs/SDFstructs.h"

namespace grc::scene
{
    class SDFSceneBuilder;
}

namespace grc::obj
{
    class GeoSDFObject : public GeometryObject
    {
    public:
        GeoSDFObject();
        ~GeoSDFObject() override
        {
            m_SDF_builder->unregisterNode(this);
        };

        void update(float deltaTime) override;
        void onInspectorGui() override;

        [[nodiscard]] bool isMaterialDirty()  const { return m_material_dirty; }
        [[nodiscard]] bool isPrimitiveDirty() const { return m_primitive_dirty; }

        void resetDirtyMaterial()  { m_material_dirty  = false; }
        void resetDirtyPrimitive() { m_primitive_dirty = false; }

        void setDirtyMaterial(bool dirty);
        void setDirtyPrimitive(bool dirty);

        void setColor(const glm::vec3& c)
        {
            m_color = c;
            setDirtyMaterial(true);
        }

        void setEmissive(float e)
        {
            m_emissive = e;
            setDirtyMaterial(true);
        }

        void setRoughness(float r)
        {
            m_roughness = r;
            setDirtyMaterial(true);
        }

        SDFProxy* getSDFProxy()
        {
            return m_SDFProxy.has_value() ? &m_SDFProxy.value() : nullptr;
        }

        void assignSDFProxy(SDFType type, glm::vec4 params)
        {
            if (m_SDFProxy.has_value())
                m_SDF_builder->unregisterNode(this);
            m_SDFProxy = SDFProxy{ .type = type, .params = params, .gpuIndex = -1 };
            setDirtyPrimitive(true);
        }
        SDFMaterial getSDFMaterial() const;

    private:
        gfx::Material* m_material_ref = nullptr;
        bool m_material_dirty  = true;
        bool m_primitive_dirty = true;
        scene::SDFSceneBuilder* m_SDF_builder;
        std::optional<SDFProxy> m_SDFProxy;
        glm::vec3 m_color = glm::vec3(1.0f);
        float m_roughness = 1.0f;
        float m_metallic = 1.0f;
        float m_emissive = 1.0f;
    };
}

#endif //GI_RADIANCECASCADE_GEOSDFOBJECT_H
