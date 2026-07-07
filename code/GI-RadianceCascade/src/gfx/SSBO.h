//
// Created by rober on 31.03.2026.
//

#ifndef GI_RADIANCECASCADE_SSBO_H
#define GI_RADIANCECASCADE_SSBO_H
#include <iostream>
#include <vector>
#include "GL/glew.h"

namespace grc::gfx
{
    template <typename T>
    class SSBO
    {
    public:
        void initialize()
        {
            glGenBuffers(1, &m_id);
        }

        ~SSBO()
        {
            glDeleteBuffers(1, &m_id);
        }

        bool debug = false;
        /**
        * @param data Die hochzuladenden Daten
        * @param withCount Falls true, wird die Anzahl (int) vorangestellt
        * @param usage GL_DYNAMIC_DRAW etc.
        */
        void upload(const std::vector<T>& data, bool withCount = false, GLenum usage = GL_DYNAMIC_DRAW)
        {
            m_count = data.size();
            m_hasHeader = withCount;
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_id);

            if (!withCount)
            {
                glBufferData(GL_SHADER_STORAGE_BUFFER, data.size() * sizeof(T), data.data(), usage);
            }
            else
            {
                size_t alignment = alignof(T);
                if (alignment < 4) alignment = 4;

                size_t headerSize = sizeof(int);
                size_t arrayOffset = (headerSize + alignment - 1) & ~(alignment - 1);
                size_t totalSize = arrayOffset + (data.size() * sizeof(T));

                if (debug)
                {
                    std::cout << "[SSBO Debug] --- Upload Start ---" << std::endl;
                    std::cout << "  Items:       " << m_count << " (Size per item: " << sizeof(T) << ")" << std::endl;
                    std::cout << "  Alignment:   " << alignment << " bytes" << std::endl;
                    std::cout << "  Header:      " << headerSize << " bytes (int)" << std::endl;
                    std::cout << "  ArrayOffset: " << arrayOffset << " bytes" << std::endl;
                    std::cout << "  Padding:     " << (arrayOffset - headerSize) << " bytes" << std::endl;
                    std::cout << "  Total Size:  " << totalSize << " bytes" << std::endl;

                    // Wichtiger Check für dein SDF-Layout:
                    if (arrayOffset % 16 != 0)
                    {
                        std::cout << "  [!] WARNING: ArrayOffset is NOT 16-byte aligned!" << std::endl;
                        std::cout << "      std430 might expect primitives[] to start at 16 or 32." << std::endl;
                    }
                    std::cout << "[SSBO Debug] --------------------" << std::endl;
                }

                glBufferData(GL_SHADER_STORAGE_BUFFER, totalSize, nullptr, usage);

                int count = static_cast<int>(m_count);
                glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof(int), &count);
                glBufferSubData(GL_SHADER_STORAGE_BUFFER, arrayOffset, data.size() * sizeof(T), data.data());

                m_arrayOffset = arrayOffset;
            }
        }

        void bind(GLuint binding) const
        {
            glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, m_id);
        }

        std::vector<T> download() const
        {
            std::vector<T> result(m_count);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_id);

            size_t offset = m_hasHeader ? m_arrayOffset : 0;
            glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, offset,
                               m_count * sizeof(T), result.data());
            return result;
        }

        // Nur einen Bereich allozieren ohne Upload (für Output-Buffer)
        void allocate(size_t count, GLenum usage = GL_DYNAMIC_READ)
        {
            m_count = count;
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_id);
            glBufferData(GL_SHADER_STORAGE_BUFFER,
                         count * sizeof(T), nullptr, usage);
        }

        [[nodiscard]] size_t count() const { return m_count; }

    private:
        GLuint m_id = 0;
        size_t m_count = 0;
        size_t m_arrayOffset = 0;
        bool m_hasHeader = false;
    };
}

#endif //GI_RADIANCECASCADE_SSBO_H
