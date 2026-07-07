//
// Shader.cpp
//

#include "Shader.h"

#include <filesystem>
#include <fstream>
#include <sstream>

#include "core/Logger.h"

namespace grc::gfx
{
    // ---------------------------------------------------------------------------
    //  Hilfsfunktionen
    // ---------------------------------------------------------------------------

    std::string Shader::parentDirectory(const std::string& filepath)
    {
        namespace fs = std::filesystem;
        std::string dir = fs::path(filepath).parent_path().string();
        return dir.empty() ? "." : dir;
    }

    // ---------------------------------------------------------------------------
    //  #include-Preprocessing  (+ #ifndef / #ifdef / #define / #endif Guards)
    // ---------------------------------------------------------------------------

    std::string Shader::preprocessIncludes(const std::string& source,
                                            const std::string& currentDir,
                                            std::unordered_set<std::string>& includedFiles,
                                            std::unordered_set<std::string>& defines) const
    {
        namespace fs = std::filesystem;

        std::istringstream stream(source);
        std::ostringstream result;
        std::string        line;

        // Stack für bedingte Kompilierung: true = dieser Block wird ausgegeben
        std::vector<bool> condStack;
        auto writing = [&]() {
            return condStack.empty() || condStack.back();
        };

        while (std::getline(stream, line))
        {
            // Führende Whitespace-Kopie für Token-Vergleiche
            std::string trimmed = line;
            trimmed.erase(0, trimmed.find_first_not_of(" \t"));

            // --- #ifndef ---
            if (trimmed.rfind("#ifndef ", 0) == 0)
            {
                std::string macro = trimmed.substr(8);
                macro.erase(macro.find_last_not_of(" \t\r") + 1);
                condStack.push_back(writing() && defines.find(macro) == defines.end());
                continue;
            }

            // --- #ifdef ---
            if (trimmed.rfind("#ifdef ", 0) == 0)
            {
                std::string macro = trimmed.substr(7);
                macro.erase(macro.find_last_not_of(" \t\r") + 1);
                condStack.push_back(writing() && defines.find(macro) != defines.end());
                continue;
            }

            // --- #endif ---
            if (trimmed.rfind("#endif", 0) == 0)
            {
                if (!condStack.empty()) condStack.pop_back();
                continue;
            }

            // --- #define (nur Flag-Defines ohne Wert, z.B. Include-Guards) ---
            if (writing() && trimmed.rfind("#define ", 0) == 0)
            {
                std::string macro = trimmed.substr(8);
                macro.erase(macro.find_last_not_of(" \t\r") + 1);
                // Nur leere Defines registrieren (keine Wert-Substitution)
                if (macro.find(' ') == std::string::npos)
                    defines.insert(macro);
                result << line << '\n';
                continue;
            }

            // Innerhalb eines inaktiven Blocks nichts ausgeben
            if (!writing()) continue;

            // --- #include ---
            const std::string token = "#include";
            auto tokenPos = line.find(token);
            if (tokenPos != std::string::npos)
            {
                auto open  = line.find('<', tokenPos + token.size());
                auto close = line.find('>', open != std::string::npos ? open : 0);

                if (open != std::string::npos && close != std::string::npos && close > open)
                {
                    std::string relPath = line.substr(open + 1, close - open - 1);
                    std::string absStr  = (fs::path(currentDir) / relPath).lexically_normal().string();

                    if (includedFiles.count(absStr))
                    {
                        result << "// #include <" << relPath << "> (already included)\n";
                        continue;
                    }
                    includedFiles.insert(absStr);

                    std::ifstream incFile(absStr);
                    if (!incFile.is_open())
                    {
                        core::Logger::log(core::LogLevel::Error,
                            "Shader #include not found: " + absStr);
                        result << line << '\n';
                        continue;
                    }

                    std::ostringstream incSrc;
                    incSrc << incFile.rdbuf();

                    std::string incDir = fs::path(absStr).parent_path().string();
                    result << "// --- begin: " << relPath << " ---\n"
                           << preprocessIncludes(incSrc.str(), incDir, includedFiles, defines)
                           << "// --- end:   " << relPath << " ---\n";
                    continue;
                }
            }

            result << line << '\n';
        }

        return result.str();
    }

    std::string Shader::readAndPreprocess(const std::string& filepath) const
    {
        std::ifstream file(filepath);
        if (!file.is_open())
        {
            core::Logger::log(core::LogLevel::Error, "Shader file not found: " + filepath);
            return {};
        }

        std::ostringstream ss;
        ss << file.rdbuf();

        std::unordered_set<std::string> includedFiles;
        std::unordered_set<std::string> defines;
        includedFiles.insert(std::filesystem::path(filepath).lexically_normal().string());

        return preprocessIncludes(ss.str(), m_directory, includedFiles, defines);
    }

    // ---------------------------------------------------------------------------
    //  Uniform-Location Cache
    // ---------------------------------------------------------------------------

    int Shader::getUniformLocation(const std::string& name) const
    {
        auto it = m_uniformLocationCache.find(name);
        if (it != m_uniformLocationCache.end())
            return it->second;

        int location = glGetUniformLocation(ID, name.c_str());
        if (location == -1)
            core::Logger::log(core::LogLevel::Warning,std::format("Shader {}, Uniform not found (or optimized away):{}",ID,name));

        m_uniformLocationCache[name] = location;
        return location;
    }

    // ---------------------------------------------------------------------------
    //  Shader-Datei parsen — erkennt //shader vertex/fragment/compute
    // ---------------------------------------------------------------------------

    Shader::ShaderProgramSource Shader::parseShaderFile(const std::string& path)
    {
        std::string fullSource = readAndPreprocess(path);
        if (fullSource.empty())
            return {"", "", ""};

        // Drei Streams für die drei möglichen Shader-Typen
        enum class ShaderType { NONE = -1, VERTEX = 0, FRAGMENT = 1, COMPUTE = 2 };

        std::istringstream stream(fullSource);
        std::string        line;
        std::stringstream  ss[3];
        ShaderType         type = ShaderType::NONE;

        while (std::getline(stream, line))
        {
            if (line.find("//shader") != std::string::npos)
            {
                if      (line.find("vertex")   != std::string::npos) type = ShaderType::VERTEX;
                else if (line.find("fragment") != std::string::npos) type = ShaderType::FRAGMENT;
                else if (line.find("compute")  != std::string::npos) type = ShaderType::COMPUTE;
            }
            else if (type != ShaderType::NONE)
            {
                ss[static_cast<int>(type)] << line << '\n';
            }
        }

        return { ss[0].str(), ss[1].str(), ss[2].str() };
    }

    // ---------------------------------------------------------------------------
    //  Shader Kompilierung
    // ---------------------------------------------------------------------------

    unsigned int Shader::compileShader(unsigned int type, const std::string& source)
    {
        if (source.empty())
        {
            core::Logger::log(core::LogLevel::Error, "Shader source is empty — skipping compile");
            return 0;
        }

        unsigned int id  = glCreateShader(type);
        const char*  src = source.c_str();
        glShaderSource(id, 1, &src, nullptr);
        glCompileShader(id);

        int result;
        glGetShaderiv(id, GL_COMPILE_STATUS, &result);
        if (result == GL_FALSE)
        {
            int length = 0;
            glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
            std::string message(length, '\0');
            glGetShaderInfoLog(id, length, &length, message.data());

            const char* typeName =
                (type == GL_VERTEX_SHADER)   ? "vertex"   :
                (type == GL_FRAGMENT_SHADER)  ? "fragment" :
                (type == GL_COMPUTE_SHADER)   ? "compute"  : "unknown";

            core::Logger::log(core::LogLevel::Error,
                std::string("Failed to compile ") + typeName + " shader("+ source + "):\n" + message);
            glDeleteShader(id);
            return 0;
        }

        return id;
    }

    // ---------------------------------------------------------------------------
    //  Program-Erstellung — Vertex + Fragment
    // ---------------------------------------------------------------------------

    unsigned int Shader::createShader(const std::string& vertexSrc, const std::string& fragmentSrc)
    {
        core::Logger::log(core::LogLevel::Info, "Creating vertex+fragment shader program");

        unsigned int vs = compileShader(GL_VERTEX_SHADER,   vertexSrc);
        unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentSrc);

        core::Logger::log(core::LogLevel::Debug, std::format("Vs: {} Fs: {}", vs, fs));

        if (vs == 0 || fs == 0)
        {
            core::Logger::log(core::LogLevel::Error,
                              "Shader compilation failed — program will be invalid");
            if (vs) glDeleteShader(vs);
            if (fs) glDeleteShader(fs);
            return 0;
        }

        unsigned int program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);

        int success;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        core::Logger::log(core::LogLevel::Debug,
                          std::format("Program: {} LinkStatus: {}", program, success));
        if (!success)
        {
            char infoLog[512];
            glGetProgramInfoLog(program, 512, nullptr, infoLog);
            core::Logger::log(core::LogLevel::Error,
                              std::string("Shader link failed:\n") + infoLog);
        }

        glDeleteShader(vs);
        glDeleteShader(fs);
        return program;
    }

    // ---------------------------------------------------------------------------
    //  Program-Erstellung — Compute
    // ---------------------------------------------------------------------------

    unsigned int Shader::createComputeShader(const std::string& source)
    {
        core::Logger::log(core::LogLevel::Info, "Creating compute shader program");

        unsigned int cs = compileShader(GL_COMPUTE_SHADER, source);
        core::Logger::log(core::LogLevel::Debug, std::format("Cs: {}", cs));

        if (cs == 0)
        {
            core::Logger::log(core::LogLevel::Error,
                              "Compute shader compilation failed — program will be invalid");
            return 0;
        }

        unsigned int program = glCreateProgram();
        glAttachShader(program, cs);
        glLinkProgram(program);

        int success;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        core::Logger::log(core::LogLevel::Debug,
                          std::format("Program: {} LinkStatus: {}", program, success));
        if (!success)
        {
            char infoLog[512];
            glGetProgramInfoLog(program, 512, nullptr, infoLog);
            core::Logger::log(core::LogLevel::Error,
                              std::string("Compute shader link failed:\n") + infoLog);
            glDeleteShader(cs);
            return 0;
        }

        glDeleteShader(cs);
        return program;
    }

} // namespace grc::gfx
