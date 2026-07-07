//
// Transform.h
//

#ifndef GI_RADIANCECASCADE_TRANSFORM_H
#define GI_RADIANCECASCADE_TRANSFORM_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace grc::scene
{
    struct Transform
    {
        glm::vec3 position = {0.0f, 0.0f, 0.0f};
        glm::vec3 rotation = {0.0f, 0.0f, 0.0f}; // Euler-Winkel in Grad, Z-up, XYZ-Order
        glm::vec3 scale    = {1.0f, 1.0f, 1.0f};

        // Lokale Matrix: T * Rx * Ry * Rz * S  (XYZ application order, Z-up)
        glm::mat4 getLocalMatrix() const
        {
            glm::mat4 m = glm::mat4(1.0f);
            m = glm::translate(m, position);
            m = glm::rotate(m, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
            m = glm::rotate(m, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
            m = glm::rotate(m, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
            m = glm::scale(m, scale);
            return m;
        }
    };
} // namespace grc::scene

#endif // GI_RADIANCECASCADE_TRANSFORM_H
