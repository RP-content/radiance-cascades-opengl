//
// Created by rober on 09.02.2026.
//
#include "Material.h"

#include "core/CoreService.h"

namespace grc::gfx
{
    Material::Material(const std::string& shader_name): Material(
        core::CoreService::Instance().getShaderManager().getShaderID(shader_name))
    {
    }

    void Material::bind() const
    {
        if (m_shader_id == 0) return;

        auto shaderM = &core::CoreService::Instance().getShaderManager();

        for (const auto& [name, value] : m_floatUniforms) {
            shaderM->getShader(m_shader_id)->setFloat(name, value);
        }
        for (const auto& [name, value] : m_vec3Uniforms) {
            shaderM->getShader(m_shader_id)->setVec3(name, value);
        }

        // int textureUnit = 0;
        // for (const auto& [name, texture] : m_textures) {
        //     if (texture) {
        //         texture.bind(textureUnit);
        //         m_shader_id->setInt(name, textureUnit);
        //         ++textureUnit;
        //     }
        // }
    }

    void Material::setFloat(const std::string& name, float value)
    {
        m_floatUniforms[name] = value;
    }

    void Material::setVec3(const std::string& name, const glm::vec3& value)
    {
        m_vec3Uniforms[name] = value;
    }

    float Material::getFloat(const std::string &name) const {
        return m_floatUniforms.find(name)->second;
    }

    glm::vec3 Material::getVec3(const std::string &name) const {
        return m_vec3Uniforms.find(name)->second;
    }

    void Material::setID(uint32_t id)
    {
        m_ID = id;
    }

}
