//
// Created by rober on 09.02.2026.
//

#ifndef GI_RADIANCECASCADE_MATERIAL_H
#define GI_RADIANCECASCADE_MATERIAL_H
#include <memory>
#include <string>
#include <unordered_map>
#include <glm/vec3.hpp>
#include "gfx/RenderData.h"


namespace grc::gfx
{
    class Material
    {
    public:
        Material(uint32_t shader_id)
            : m_shader_id(shader_id)
        {
        }

        Material(const std::string& shader_name);

        void bind() const;
        void setName(const std::string& name) { m_Name = name; }
        void setFloat(const std::string& name, float value);
        void setVec3(const std::string& name, const glm::vec3& value);

        uint32_t getShader() const { return m_shader_id; }
        uint32_t getID() const { return m_ID; }
        std::string getName() const { return m_Name; }

        float getFloat(const std::string& name) const;
        glm::vec3 getVec3(const std::string& name) const;

        void setRenderLayer(RenderLayer layer) { m_renderLayer = layer; }
        RenderLayer getRenderLayer() const { return m_renderLayer; }
        void setID(uint32_t id);

        // Read-only access to uniforms for editor/inspector use
        const std::unordered_map<std::string, float>&     getFloatUniforms() const { return m_floatUniforms; }
        const std::unordered_map<std::string, glm::vec3>& getVec3Uniforms()  const { return m_vec3Uniforms; }

    private:
        uint32_t m_ID = 0;
        std::string m_Name;
        RenderLayer m_renderLayer = RenderLayer::Opaque;

        uint32_t m_shader_id;

        std::unordered_map<std::string, float> m_floatUniforms;
        std::unordered_map<std::string, glm::vec3> m_vec3Uniforms;

        ///contains Texture IDs
        std::unordered_map<std::string, uint32_t> m_textures;
    };
}

#endif //GI_RADIANCECASCADE_MATERIAL_H
