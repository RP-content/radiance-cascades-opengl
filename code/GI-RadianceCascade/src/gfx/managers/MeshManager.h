//
// Created by rober on 10.02.2026.
//

#ifndef GI_RADIANCECASCADE_MESHMANAGER_H
#define GI_RADIANCECASCADE_MESHMANAGER_H
#include <vector>
#include "gfx/objects/Mesh.h"
#include "core/ResourceManager.h"

// MeshManager.h
namespace grc::gfx
{
    class MeshManager
    {
    public:
        uint32_t createMesh(const std::string& name, const std::vector<glm::vec3>& positions,
                            const std::vector<uint32_t>& indices)
        {
            Mesh mesh = Mesh(positions, indices);

            return m_manager.add(name, std::move(mesh));
        }

        Mesh* getMesh(uint32_t id) { return m_manager.get(id); }
        Mesh* getMesh(const std::string& name) { return m_manager.get(name); }
        uint32_t getMeshID(const std::string& name) { return m_manager.getID(name); }

        void removeMesh(uint32_t id) { m_manager.remove(id); }
        void removeMesh(const std::string& name) { m_manager.remove(name); }

        const std::vector<std::string>& getAllMeshNames() const
        {
            return m_manager.getAllNames();
        }

    private:
        ResourceManager<Mesh> m_manager;
    };
} // namespace grc::gfx

#endif //GI_RADIANCECASCADE_MESHMANAGER_H
