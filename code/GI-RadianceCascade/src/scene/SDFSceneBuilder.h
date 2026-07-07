//
// Created by rober on 31.03.2026.
//

#ifndef GI_RADIANCECASCADE_SDFSCENEBUILDER_H
#define GI_RADIANCECASCADE_SDFSCENEBUILDER_H
#include <unordered_set>
#include "gfx/SSBO.h"

#include "obj/structs/SDFstructs.h"


namespace grc::obj
{
    class GeoSDFObject;
}

namespace grc::gfx
{
    class MaterialManager;
    class Material;
}

namespace grc::scene
{
    class SceneNode;

    class SDFSceneBuilder
    {
    public:
        void initialize();
        void registerSDFDirty(obj::GeoSDFObject* obj);
        void syncDirtyNodes();
        void unregisterNode(obj::GeoSDFObject* obj);
        gfx::SSBO<obj::SDFPrimitive>& ssbo() { return m_ssbo; }
        int primitiveCount() const { return (int)m_primitives.size(); }
        bool isInitialized() const{return m_initialized;};
        void bind() const;

    private:
        void syncToGPU();
        int resolveMaterialId(const gfx::Material* mat);


        bool m_initialized = false;
        gfx::MaterialManager* m_MM = nullptr;
        bool m_primitives_dirty = false;
        bool m_materials_dirty  = false;

        std::unordered_set<obj::GeoSDFObject*> m_dirtySDFObjects; // umbenant

        std::vector<obj::SDFPrimitive>  m_primitives;
        std::vector<obj::GeoSDFObject*> m_indexToObject;          // Rückwärts-Map
        gfx::SSBO<obj::SDFPrimitive>    m_ssbo;

        std::vector<obj::SDFMaterial>   m_materials;
        gfx::SSBO<obj::SDFMaterial>     m_materialSSBO;
        std::unordered_map<const gfx::Material*, int> m_materialCache;
    };
}

#endif //GI_RADIANCECASCADE_SDFSCENEBUILDER_H
