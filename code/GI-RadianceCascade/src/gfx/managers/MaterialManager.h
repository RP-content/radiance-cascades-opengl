//
// Created by rober on 10.02.2026.
//

#ifndef GI_RADIANCECASCADE_MATERIALMANAGER_H
#define GI_RADIANCECASCADE_MATERIALMANAGER_H

#include <vector>
#include "core/ResourceManager.h"
#include "gfx/objects/Material.h"

// MaterialManager.h
namespace grc::gfx
{
    class MaterialManager
    {
    public:
        uint32_t createMaterial(const std::string& name, const std::string& shaderName)
        {
            Material material = Material(shaderName);

            return m_manager.add(name, std::move(material));
        }

        Material* getMaterial(uint32_t id) { return m_manager.get(id); }
        Material* getMaterial(const std::string& name) { return m_manager.get(name); }
        uint32_t getMaterialID(const std::string& name) { return m_manager.getID(name); }

        void removeMaterial(uint32_t id) { m_manager.remove(id); }
        void removeMaterial(const std::string& name) { m_manager.remove(name); }

        const std::vector<std::string>& getAllMaterialNames() const
        {
            return m_manager.getAllNames();
        }

    private:
        ResourceManager<Material> m_manager;
    };

} // namespace grc::gfx

#endif //GI_RADIANCECASCADE_MATERIALMANAGER_H