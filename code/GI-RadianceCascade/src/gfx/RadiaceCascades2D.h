//
// Created by rober on 06.04.2026.
//

#ifndef GI_RADIANCECASCADE_RADIACECASCADES_2D_H
#define GI_RADIANCECASCADE_RADIACECASCADES_2D_H
#include <cstdint>
#include <string>
#include "obj/Camera.h"


namespace grc::core
{
    class CoreService;
}

namespace grc::gfx
{
    class Texture;
    class Shader;

    struct alignas(16) CascadeParams
    {
        int c0_px_spacing = 1;
        int c0_ray_count = 4;
        float spacing_factor = 2.f;
        float ray_factor = 2.f;

        int c_count = 8;
        float t0 = 0;
        float px_size = 0;
        float px_diag_size = 0;

        glm::ivec2 c0_dims;
        glm::ivec2 c0_size;

        glm::vec2 w_offset;
        glm::vec2 _pad;
    };

    extern CascadeParams cascadeParams;
    extern uint32_t c_size_x;
    extern uint32_t c_size_y;


    extern  std::string cascade_atlas_name;
    extern uint32_t cascade_atlas_id;
    extern Texture* cascade_atlas;

    extern std::string cascade_merge_atlas_name;
    extern uint32_t cascade_merge_atlas_id;
    extern Texture* cascade_merge_atlas;

    extern std::string cascade_irradiance_texture_name;
    extern uint32_t cascade_irradiance_texture_id;
    extern Texture* cascade_irradiance_texture;

    extern uint32_t cascade_atlas_shader_id;
    extern Shader* cascade_atlas_shader;
    extern uint32_t cascade_merge_shader_id;
    extern Shader* cascade_merge_shader;
    extern uint32_t cascade_layout_shader_id;
    extern Shader* cascade_layout_shader;

    extern uint32_t cascadeUBO;


    extern bool debug_view;
    extern bool* filter;
    extern bool filtering;

    extern void setLayoutRendering(bool enabled);

    extern void setupRC2D(uint32_t viewportWidth, uint32_t viewportHeight);
    extern void resizeCascades2D(uint32_t viewportWidth, uint32_t viewportHeight);
    extern bool* getCascadeFilter();
    extern bool* isFiltering();

    void updateCascadeUniform2D();

    CascadeParams& getCascadeParams();

    void renderCascades2D(const obj::Camera* cam);

    glm::ivec2 getCascadeSize(int c);

    Texture* getRC2DAtlasTex();
    Texture* getRC2DAtlasMergedTex();
    Texture* getRC2DIrradianceTex();

    void DebugLog(const CascadeParams& p);


}
#endif //GI_RADIANCECASCADE_RADIACECASCADES_2D_H
