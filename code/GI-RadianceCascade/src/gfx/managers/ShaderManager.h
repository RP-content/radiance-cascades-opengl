//
// ShaderManager.h
//

#ifndef GI_RADIANCECASCADE_SHADERMANAGER_H
#define GI_RADIANCECASCADE_SHADERMANAGER_H

#include <string>
#include <vector>
#include "core/ResourceManager.h"
#include "gfx/objects/Shader.h"

namespace grc::gfx
{
    class ShaderManager
    {
    public:
        // Lädt einen Shader aus einer Datei. Der Typ (vertex+fragment oder compute)
        // wird automatisch anhand der //shader-Direktiven in der Datei erkannt.
        uint32_t createShader(const std::string& name, const std::string& file)
        {
            return m_manager.add(name, Shader(file));
        }

        // Nimmt einen extern erstellten Shader in den Manager auf (Ownership-Transfer).
        // Ermöglicht custom Shader-Konstruktion (z.B. mit speziellen Parametern) vor
        // der Übergabe an den Manager.
        //
        // Beispiel:
        //   Shader s("res/shaders/special.glsl");
        //   // ... weitere Konfiguration ...
        //   uint32_t id = shaderManager.adopt("special", std::move(s));
        uint32_t adopt(const std::string& name, Shader&& shader)
        {
            return m_manager.add(name, std::move(shader));
        }

        Shader*  getShader(uint32_t id)            { return m_manager.get(id);       }
        Shader*  getShader(const std::string& name) { return m_manager.get(name);     }
        uint32_t getShaderID(const std::string& name) { return m_manager.getID(name); }

        void removeShader(uint32_t id)              { m_manager.remove(id);   }
        void removeShader(const std::string& name)  { m_manager.remove(name); }

        bool shaderExists(uint32_t id)              const { return m_manager.exists(id);   }
        bool shaderExists(const std::string& name)  const { return m_manager.exists(name); }

        const std::vector<std::string>& getAllShaderNames() const
        {
            return m_manager.getAllNames();
        }

    private:
        ResourceManager<Shader> m_manager;
    };

} // namespace grc::gfx

#endif // GI_RADIANCECASCADE_SHADERMANAGER_H
