//
// Created by rober on 10.02.2026.
//

#ifndef GI_RADIANCECASCADE_TEXTUREMANAGER_H
#define GI_RADIANCECASCADE_TEXTUREMANAGER_H

#include <vector>
#include "core/ResourceManager.h"
#include "gfx/objects/Texture.h"


// TextureManager.h
namespace grc::gfx
{
    class TextureManager
    {
    public:
        uint32_t createTexture(const std::string& name, uint32_t width, uint32_t height, Texture::Format format)
        {
            Texture texture = Texture(width, height, format);

            return m_manager.add(name, std::move(texture));
        }

        Texture* getTexture(uint32_t id) { return m_manager.get(id); }
        Texture* getTexture(const std::string& name) { return m_manager.get(name); }
        uint32_t getTextureID(const std::string& name) { return m_manager.getID(name); }

        void removeTexture(uint32_t id) { m_manager.remove(id); }
        void removeTexture(const std::string& name) { m_manager.remove(name); }

        const std::vector<std::string>& getAllTextureNames() const
        {
            return m_manager.getAllNames();
        }

    private:
        ResourceManager<Texture> m_manager;
    };

} // namespace grc::gfx

#endif