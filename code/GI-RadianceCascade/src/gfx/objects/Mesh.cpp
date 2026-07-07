//
// Created by rober on 10.02.2026.
//

#include "Mesh.h"

#include <GL/glew.h>
#include <glm/vec3.hpp>

namespace grc::gfx
{


    void Mesh::loadToGPU()
    {
        if (isLoadedOnGPU()) return;

        // VAO erstellen
        glGenVertexArrays(1, &m_vao);
        glBindVertexArray(m_vao);

        // VBO erstellen und Daten hochladen
        glGenBuffers(1, &m_vbo);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     m_positions.size() * sizeof(glm::vec3),
                     m_positions.data(),
                     GL_STATIC_DRAW);

        // Vertex Attribute (Position: location 0)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

        // EBO erstellen und Indices hochladen
        glGenBuffers(1, &m_ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     m_indices.size() * sizeof(uint32_t),
                     m_indices.data(),
                     GL_STATIC_DRAW);

        // Unbind
        glBindVertexArray(0);

    }

    void Mesh::unloadFromGPU()
    {
        if (m_vao != 0) {
            glDeleteVertexArrays(1, &m_vao);
            m_vao = 0;
        }
        if (m_vbo != 0) {
            glDeleteBuffers(1, &m_vbo);
            m_vbo = 0;
        }
        if (m_ebo != 0) {
            glDeleteBuffers(1, &m_ebo);
            m_ebo = 0;
        }
    }

    void Mesh::bindVAO() const
    {
        glBindVertexArray(m_vao);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    }

} // namespace grc::gfx
