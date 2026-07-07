//
// Created by rober on 24.03.2026.
//

#ifndef GI_RADIANCECASCADE_TRANSLATIONUTIL_H
#define GI_RADIANCECASCADE_TRANSLATIONUTIL_H
#include <glm/glm.hpp>
#include "glm/ext/matrix_transform.hpp"

namespace grc::util
{
    static glm::mat4 rotateXToAxis(const glm::vec3& axis)
    {
        // 1. Die Ziel-Richtung (X-Achse des Meshes)
        glm::vec3 dir = glm::normalize(axis);

        // 2. Einen Hilfsvektor wählen, der nicht parallel zu dir ist
        // Wir nutzen die Welt-Z-Achse, außer der Pfeil zeigt selbst nach Z
        glm::vec3 upRef = (std::abs(dir.z) < 0.9f) ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);

        // 3. Orthogonale Achsen berechnen (Gram-Schmidt Prinzip)
        glm::vec3 right = glm::normalize(glm::cross(upRef, dir));
        glm::vec3 up = glm::cross(dir, right);

        // 4. Matrix direkt aus den Spaltenvektoren bauen
        // Da dein Mesh in +X modelliert ist:
        // Spalte 0 = Zielrichtung (X)
        // Spalte 1 = Stabilisiertes Oben (Y)
        // Spalte 2 = Stabilisiertes Rechts (Z)
        glm::mat4 res(1.0f);
        res[0] = glm::vec4(dir, 0.0f);
        res[1] = glm::vec4(up, 0.0f);
        res[2] = glm::vec4(right, 0.0f);

        return res;
    }
}
#endif //GI_RADIANCECASCADE_TRANSLATIONUTIL_H
