//
// Created by rober on 31.03.2026.
//

#include "SDFSceneBuilder.h"

#include "SceneNode.h"
#include "obj/GeoSDFObject.h"
#include "core/CoreService.h"


namespace grc::scene
{
    // std430-konformer Header: 16 Bytes (= Alignment von vec4 / mat4)
    struct alignas(16) SSBOHeader {
        int  count;
        int  _pad[3];
    };

    void SDFSceneBuilder::initialize()
    {
        m_MM = &core::CoreService::Instance().getMaterialManager();
        m_ssbo.initialize();
        m_materialSSBO.initialize();
        m_initialized = true;
    }

    void SDFSceneBuilder::registerSDFDirty(obj::GeoSDFObject* obj)
    {
        m_dirtySDFObjects.insert(obj);
    }

    void SDFSceneBuilder::syncDirtyNodes()
    {
        if (m_dirtySDFObjects.empty())
        {
            syncToGPU();
            return;
        };

        for (obj::GeoSDFObject* sdf_obj : m_dirtySDFObjects)
        {
            auto* proxy = sdf_obj->getSDFProxy();
            if (!proxy) continue;

            // --- Erstregistrierung ---
            if (proxy->gpuIndex < 0)
            {
                obj::SDFPrimitive prim{};
                prim.type        = static_cast<int>(proxy->type);
                prim.params      = proxy->params;
                prim.invModel    = glm::inverse(sdf_obj->ownerNode->getGlobalTransform());
                prim.material_id = resolveMaterialId(m_MM->getMaterial(sdf_obj->material_id));
                prim.object_id   = static_cast<int>(m_primitives.size());

                proxy->gpuIndex  = static_cast<int>(m_primitives.size());
                m_primitives.push_back(prim);
                m_indexToObject.push_back(sdf_obj);
                m_materials[prim.material_id] = sdf_obj->getSDFMaterial();
                m_materials_dirty = true;

                // Flags direkt zurücksetzen – kein setDirty, kein Re-Register
                sdf_obj->resetDirtyPrimitive();
                sdf_obj->resetDirtyMaterial();
                m_primitives_dirty = true;
                continue;
            }

            // --- Update bestehender Einträge ---
            obj::SDFPrimitive& prim = m_primitives[proxy->gpuIndex];

            if (sdf_obj->isPrimitiveDirty())
            {
                prim.invModel = glm::inverse(sdf_obj->ownerNode->getGlobalTransform());
                prim.params   = proxy->params;
                sdf_obj->resetDirtyPrimitive();
                m_primitives_dirty = true;
            }

            if (sdf_obj->isMaterialDirty())
            {
                const gfx::Material* mat = m_MM->getMaterial(sdf_obj->material_id);
                prim.material_id = resolveMaterialId(mat);
                m_materials[prim.material_id] = sdf_obj->getSDFMaterial();
                sdf_obj->resetDirtyMaterial();
                m_materials_dirty = true;
            }
        }

        syncToGPU();
        m_dirtySDFObjects.clear();
    }


    void SDFSceneBuilder::unregisterNode(obj::GeoSDFObject* sdf_obj)
    {
        auto* proxy = sdf_obj->getSDFProxy();
        if (!proxy || proxy->gpuIndex < 0) return;

        int idx  = proxy->gpuIndex;
        int last = (int)m_primitives.size() - 1;

        if (idx != last)
        {
            m_primitives[idx]   = m_primitives[last];
            m_indexToObject[idx] = m_indexToObject[last];
            m_indexToObject[idx]->getSDFProxy()->gpuIndex = idx;
        }

        m_primitives.pop_back();
        m_indexToObject.pop_back();
        m_dirtySDFObjects.erase(sdf_obj); // falls noch in der Dirty-Liste
        proxy->gpuIndex    = -1;
        m_primitives_dirty = true;
    }

    void SDFSceneBuilder::syncToGPU()
    {
        if (!m_primitives_dirty && !m_materials_dirty) return;
        if (m_materials_dirty)
        {
            m_materialSSBO.upload(m_materials,true,GL_DYNAMIC_DRAW);
            m_materials_dirty = false;
        }

        if (m_primitives_dirty)
        {
            m_ssbo.upload(m_primitives,true,GL_DYNAMIC_DRAW);
            m_primitives_dirty = false;
        }
    }

    int SDFSceneBuilder::resolveMaterialId(const gfx::Material* mat)
    {
        if (!mat) return 0; // Fallback-Material

        // Material-Cache: Pointer → Index im Material-SSBO
        auto it = m_materialCache.find(mat);
        if (it != m_materialCache.end()) return it->second;

        int id = (int)m_materials.size();
        //ToDo: get based on material
        m_materials.push_back(obj::SDFMaterial{});
        m_materialCache[mat] = id;
        m_materials_dirty = true;
        return id;
    }

    void SDFSceneBuilder::bind() const
    {
        m_ssbo.bind(static_cast<GLuint>(gfx::SSBO_loc::SDFScene));
        m_materialSSBO.bind(static_cast<GLuint>(gfx::SSBO_loc::SDFMaterials));
    }
}
