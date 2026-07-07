//
// Created by rober on 10.02.2026.
//

#ifndef GI_RADIANCECASCADE_MESH_H
#define GI_RADIANCECASCADE_MESH_H
#include <cstdint>
#include <vector>
#include <glm/vec3.hpp>


namespace grc::gfx
{
    class Mesh
    {
    public:
        Mesh(const std::vector<glm::vec3>& positions,
             const std::vector<uint32_t>& indices)
            : m_positions(positions)
              , m_indices(indices)
              , m_indicesCount(static_cast<uint32_t>(indices.size()))
        {
            loadToGPU();
        }

        Mesh(Mesh&& other) noexcept
            : m_positions(std::move(other.m_positions))
              , m_indices(std::move(other.m_indices))
              , m_indicesCount(other.m_indicesCount)
              , m_vao(other.m_vao)
              , m_vbo(other.m_vbo)
              , m_ebo(other.m_ebo)
              , m_id(other.m_id)
        {
            other.m_vao = 0;
            other.m_vbo = 0;
            other.m_ebo = 0;
        }

        ~Mesh()
        {
            if (m_vao != 0) unloadFromGPU();
        }

        void loadToGPU();
        void unloadFromGPU();

        void bindVAO() const;

        uint32_t getIndicesCount() const { return m_indicesCount; }
        bool isLoadedOnGPU() const { return m_vao != 0; }

        uint32_t getID() const { return m_id; }
        void setID(uint32_t id) { m_id = id; }

    private:
        std::vector<glm::vec3> m_positions;
        std::vector<uint32_t> m_indices;
        uint32_t m_indicesCount;

        ///Vertex Array Object
        uint32_t m_vao = 0;
        ///Vertex Buffer Object
        uint32_t m_vbo = 0;
        /// Element Array Buffer Object (index Buffer)
        uint32_t m_ebo = 0;

        uint32_t m_id = 0;
    };
}


#endif //GI_RADIANCECASCADE_MESH_H
