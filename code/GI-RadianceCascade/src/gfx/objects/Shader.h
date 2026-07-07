//
// Shader.h
//

#ifndef GI_RADIANCECASCADE_SHADER_H
#define GI_RADIANCECASCADE_SHADER_H

#include <string>
#include <fstream>
#include <unordered_map>
#include <unordered_set>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/vec3.hpp>

namespace grc::gfx
{
    class Shader
    {
    public:
        // Universeller Konstruktor — erkennt automatisch anhand von
        // //shader vertex / //shader fragment / //shader compute welchen Typ die Datei hat.
        explicit Shader(const std::string& filepath)
        {
            m_directory = parentDirectory(filepath);
            auto [vertexSrc, fragmentSrc, computeSrc] = parseShaderFile(filepath);

            if (!computeSrc.empty())
            {
                m_isCompute = true;
                ID = createComputeShader(computeSrc);
            }
            else
            {
                m_isCompute = false;
                ID = createShader(vertexSrc, fragmentSrc);
            }
        }

        Shader(Shader&& other) noexcept
            : ID(other.ID)
            , m_isCompute(other.m_isCompute)
            , m_directory(std::move(other.m_directory))
            , m_uniformLocationCache(std::move(other.m_uniformLocationCache))
        {
            other.ID = 0;
        }

        Shader(const Shader&)            = delete;
        Shader& operator=(const Shader&) = delete;
        Shader& operator=(Shader&&)      = delete;

        ~Shader()
        {
            if (ID != 0) glDeleteProgram(ID);
        }

        void use() const
        {
            if (ID != 0) glUseProgram(ID);
        }

        // Dispatch eines Compute Shaders.
        // barrier: GL_SHADER_IMAGE_ACCESS_BARRIER_BIT, GL_SHADER_STORAGE_BARRIER_BIT, etc.
        // 0 = kein Barrier (wenn du ihn selbst verwaltest).
        void dispatch(uint32_t x, uint32_t y = 1, uint32_t z = 1,
                      GLbitfield barrier = GL_SHADER_IMAGE_ACCESS_BARRIER_BIT) const
        {
            if (!m_isCompute)
                return; // Sicherheitsnetz: falscher Shader-Typ, kein GL-Aufruf

            use();
            glDispatchCompute(x, y, z);
            if (barrier != 0)
                glMemoryBarrier(barrier);
        }

        uint32_t getID()     const { return ID; }
        bool     isCompute() const { return m_isCompute; }

        // --- Uniform Setters ---
        void setFloat(const std::string& name, float value) const
        {
            glUniform1f(getUniformLocation(name), value);
        }

        void setInt(const std::string& name, int value) const
        {
            glUniform1i(getUniformLocation(name), value);
        }

        void setUInt(const std::string& name, uint32_t value) const
        {
            glUniform1ui(getUniformLocation(name), value);
        }

        void setVec2(const std::string& name, const glm::vec2& value) const
        {
            glUniform2f(getUniformLocation(name), value.x, value.y);
        }

        void setVec3(const std::string& name, const glm::vec3& value) const
        {
            glUniform3f(getUniformLocation(name), value.x, value.y, value.z);
        }

        void setVec4(const std::string& name, const glm::vec4& value) const
        {
            glUniform4f(getUniformLocation(name), value.x, value.y, value.z, value.w);
        }

        void setMat4(const std::string& name, const glm::mat4& value) const
        {
            glUniformMatrix4fv(getUniformLocation(name), 1, GL_FALSE, &value[0][0]);
        }

    private:
        struct ShaderProgramSource
        {
            std::string VertexSource;
            std::string FragmentSource;
            std::string ComputeSource;  // leer  → kein Compute Shader
        };

        uint32_t    ID          = 0;
        bool        m_isCompute = false;
        std::string m_directory;   // Verzeichnis der Quelldatei für #include-Auflösung
        mutable std::unordered_map<std::string, int> m_uniformLocationCache;

        static std::string  parentDirectory(const std::string& filepath);

        // defines: registrierte Makro-Namen für #ifndef / #ifdef / #define Guards
        std::string preprocessIncludes(const std::string& source,
                                       const std::string& currentDir,
                                       std::unordered_set<std::string>& includedFiles,
                                       std::unordered_set<std::string>& defines) const;

        std::string         readAndPreprocess(const std::string& filepath) const;
        int                 getUniformLocation(const std::string& name) const;
        ShaderProgramSource parseShaderFile(const std::string& path);
        unsigned int        compileShader(unsigned int type, const std::string& source);
        unsigned int        createShader(const std::string& vertexSrc, const std::string& fragmentSrc);
        unsigned int        createComputeShader(const std::string& source);
    };

} // namespace grc::gfx

#endif // GI_RADIANCECASCADE_SHADER_H
