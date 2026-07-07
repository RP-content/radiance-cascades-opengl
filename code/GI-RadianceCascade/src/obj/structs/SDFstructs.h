//
// Created by rober on 31.03.2026.
//

#ifndef GI_RADIANCECASCADE_SDFSTRUCTS_H
#define GI_RADIANCECASCADE_SDFSTRUCTS_H
#include <glm/glm.hpp>
namespace grc::obj
{


    enum class SDFType : int {
        Sphere  = 0,
        Box     = 1,
        Capsule = 2,
        Torus   = 3,
    };

    struct alignas(16) SDFMaterial {
        glm::vec4 albedo = glm::vec4(1.0f);
        float     roughness = .5f;
        float     metallic = .0f;
        float     emissive = 1.0f;
        float     _pad;
    };

    struct SDFProxy {
        SDFType   type;
        glm::vec4 params;       // Formparameter (Radius, Extents, …)
        int       gpuIndex = -1;// Index im SSBO, -1 = noch nicht hochgeladen
    };

    // muss std430-Layout matchen – Padding beachten!
    struct alignas(16) SDFPrimitive {
        int       type;
        int       material_id;
        int       object_id;
        float     _pad;
        glm::vec4 params;      // Formparameter
        glm::mat4 invModel;    // Inverse Modelmatrix
    };

    struct RayInput {
        glm::vec4 origin_tmin;  // xyz=origin, w=t_min
        glm::vec4 dir_tmax;     // xyz=dir,    w=t_max
    };

    struct HitOutput {
        glm::vec4  pos_t;        // xyz=pos, w=t
        glm::vec4  normal_hit;   // xyz=normal, w=1.0 wenn hit
        glm::ivec4 ids;          // x=object_id, y=material_id
    };
}
#endif //GI_RADIANCECASCADE_SDFSTRUCTS_H
