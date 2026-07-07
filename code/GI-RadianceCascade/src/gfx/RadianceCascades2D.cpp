//
// Created by rober on 06.04.2026.
//
#include "RadiaceCascades2D.h"
#include "RenderData.h"
#include "core/CoreService.h"
#include "objects/Shader.h"
#include "objects/Texture.h"
#include "scene/Scene.h"

namespace grc::gfx
{
    uint32_t cascadeUBO = 0;
    CascadeParams cascadeParams;
    uint32_t c_size_x = 0;
    uint32_t c_size_y = 0;


    std::string cascade_atlas_name = "RC_Atlas";
    uint32_t cascade_atlas_id = 0;
    Texture* cascade_atlas = nullptr;

    std::string cascade_merge_atlas_name = "RC_Atlas_Merge";
    uint32_t cascade_merge_atlas_id = 0;
    Texture* cascade_merge_atlas = nullptr;

    std::string cascade_irradiance_texture_name = "RC_Irradiance_Texture";
    uint32_t cascade_irradiance_texture_id = 0;
    Texture* cascade_irradiance_texture = nullptr;

    uint32_t cascade_atlas_shader_id = 0;
    Shader* cascade_atlas_shader = nullptr;
    uint32_t cascade_merge_shader_id = 0;
    Shader* cascade_merge_shader = nullptr;
    uint32_t cascade_layout_shader_id = 0;
    Shader* cascade_layout_shader = nullptr;

    bool debug_view = false;
    core::CoreService* cs;
    bool* filter = new bool[20]();
    bool filtering = false;


    void setLayoutRendering(bool enabled)
    {
        debug_view = enabled;
    }

    void setupRC2D(const uint32_t viewportWidth, const uint32_t viewportHeight)
    {
        cs = &core::CoreService::Instance();
        cascadeParams.c0_dims = glm::ivec2{
            viewportWidth / cascadeParams.c0_px_spacing,
            viewportHeight / cascadeParams.c0_px_spacing
        };

        float c0_size_log = glm::log2(
            static_cast<float>(viewportWidth) / static_cast<float>(cascadeParams.c0_px_spacing));

        //c_size_x = ceil(pow(2, ceil(c0_size_log))*2)* cascadeParams.c0_ray_count;
        //c_size_y = viewportHeight  / cascadeParams.c0_px_spacing  ;
        c_size_x = viewportWidth / cascadeParams.c0_px_spacing * cascadeParams.c0_ray_count;
        c_size_y = viewportHeight / cascadeParams.c0_px_spacing * 2;

        cascadeParams.c0_size = glm::ivec2{c_size_x, c_size_y / 2};
        core::Logger::log(core::LogLevel::Info, std::format("Setup RC2D w:{},h:{}", c_size_x, c_size_y));
        core::Logger::log(core::LogLevel::Info, std::format("c0_size_log w:{}", c0_size_log));

        cascade_atlas_id = cs->getTextureManager().createTexture(
            cascade_atlas_name,
            c_size_x,
            c_size_y,
            Texture::Format::RGBA16F
        );

        cascade_atlas = cs->getTextureManager().getTexture(cascade_atlas_id);
        cascade_atlas->setFilter(Texture::Filter::Linear, Texture::Filter::Nearest);
        cascade_atlas->setBorderColor(1, 1, 1, 1);
        cascade_atlas->setWrap(Texture::Wrap::ClampToBorder, Texture::Wrap::ClampToBorder);

        cascade_merge_atlas_id = cs->getTextureManager().createTexture(
            cascade_merge_atlas_name,
            c_size_x,
            c_size_y,
            Texture::Format::RGBA16F
        );

        cascade_merge_atlas = cs->getTextureManager().getTexture(cascade_merge_atlas_id);
        cascade_merge_atlas->setFilter(Texture::Filter::Linear, Texture::Filter::Nearest);
        cascade_merge_atlas->setBorderColor(1, 1, 1, 1);
        cascade_merge_atlas->setWrap(Texture::Wrap::ClampToBorder, Texture::Wrap::ClampToBorder);

        cascade_irradiance_texture_id = cs->getTextureManager().createTexture(
            cascade_irradiance_texture_name,
            cascadeParams.c0_dims.x,
            cascadeParams.c0_dims.y,
            Texture::Format::RGBA16F
        );

        cascade_irradiance_texture = cs->getTextureManager().getTexture(cascade_irradiance_texture_id);
        cascade_irradiance_texture->setFilter(Texture::Filter::Linear, Texture::Filter::Nearest);
        cascade_irradiance_texture->setBorderColor(1, 1, 1, 1);
        cascade_irradiance_texture->setWrap(Texture::Wrap::ClampToBorder, Texture::Wrap::ClampToBorder);


        cascade_layout_shader_id = cs->getShaderManager().createShader(
            "RC2D-Layout-Compute",
            "res/shaders/RC 2D_Layout.glsl");
        cascade_layout_shader = cs->getShaderManager().getShader(cascade_layout_shader_id);

        cascade_atlas_shader_id = cs->getShaderManager().createShader(
            "RC2D-Compute",
            "res/shaders/RC 2D.glsl");
        cascade_atlas_shader = cs->getShaderManager().getShader(cascade_atlas_shader_id);

        cascade_merge_shader_id = cs->getShaderManager().createShader(
            "RC2D-Merge-Compute",
            "res/shaders/RC2D_merge.glsl"
        );
        cascade_merge_shader = cs->getShaderManager().getShader("RC2D-Merge-Compute");

        const float left = cs->getScene()->getActiveCamera()->left;
        const float bottom = cs->getScene()->getActiveCamera()->bottom;
        const float right = cs->getScene()->getActiveCamera()->right;
        cascadeParams.px_size = (right - left) / static_cast<double>(viewportWidth);
        cascadeParams.px_diag_size = sqrt(2) * cascadeParams.px_size;
        cascadeParams.t0 = cascadeParams.px_diag_size * cascadeParams.c0_px_spacing;
        cascadeParams.w_offset = glm::vec2{left, bottom};

        glGenBuffers(1, &cascadeUBO);
        glBindBuffer(GL_UNIFORM_BUFFER, cascadeUBO);
        glBufferData(GL_UNIFORM_BUFFER, sizeof(cascadeParams), &cascadeParams, GL_STATIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER, static_cast<GLuint>(UBO_loc::RC_Params), cascadeUBO);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);

        DebugLog(cascadeParams);
    }

    void updateUniform()
    {
        glBindBuffer(GL_UNIFORM_BUFFER, cascadeUBO);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(cascadeParams), &cascadeParams);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
    }

    void resizeCascades2D(const uint32_t viewportWidth, const uint32_t viewportHeight)
    {
        cascadeParams.c0_dims = glm::ivec2{
            viewportWidth / cascadeParams.c0_px_spacing,
            viewportHeight / cascadeParams.c0_px_spacing
        };

        float c0_size_log = glm::log2(
            static_cast<float>(viewportWidth) / static_cast<float>(cascadeParams.c0_px_spacing));

        c_size_x = viewportWidth / cascadeParams.c0_px_spacing * cascadeParams.c0_ray_count;
        c_size_y = viewportHeight / cascadeParams.c0_px_spacing * 2;

        cascadeParams.c0_size = glm::ivec2{c_size_x, c_size_y / 2};
        core::Logger::log(core::LogLevel::Info, std::format("Resize RC2D w:{},h:{}", c_size_x, c_size_y));

        cascade_atlas->resize(
            c_size_x,
            c_size_y
        );
        cascade_merge_atlas->resize(
            c_size_x,
            c_size_y
        );
        cascade_irradiance_texture->resize(
            cascadeParams.c0_dims.x,
            cascadeParams.c0_dims.y);

        //ToDo: move to own function
        const float left = cs->getScene()->getActiveCamera()->left;
        const float right = cs->getScene()->getActiveCamera()->right;
        const float bottom = cs->getScene()->getActiveCamera()->bottom;
        cascadeParams.px_size = (right - left) / static_cast<double>(viewportWidth);
        cascadeParams.px_diag_size = sqrt(2) * cascadeParams.px_size;
        cascadeParams.w_offset = glm::vec2{left, bottom};
        cascadeParams.t0 = cascadeParams.px_diag_size * cascadeParams.c0_px_spacing;
        DebugLog(cascadeParams);
        updateUniform();
    }

    bool* getCascadeFilter()
    {
        return filter;
    }

    bool* isFiltering()
    {
        return &filtering;
    }

    CascadeParams& getCascadeParams()
    {
        return cascadeParams;
    }

    void renderCascades2D(const obj::Camera* cam)
    {
        updateUniform();
        if (cascade_layout_shader == nullptr || cascade_atlas_shader == nullptr || cascade_merge_shader == nullptr)
            return;
        if (debug_view)
        {
            cascade_layout_shader->use();
            constexpr glm::vec4 clearColor = {1, 1, 1, 1};
            glClearTexImage(cascade_atlas->getID(), 0,GL_RGBA16F,GL_FLOAT, &clearColor);

            cascade_atlas->bindImage(0,GL_WRITE_ONLY);
            glDispatchCompute((c_size_x + 15) / 16, (c_size_y + 15) / 16, 1);
            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
        }
        else
        {
            constexpr glm::vec4 clearColor = {1, 1, 1, 1};
            constexpr glm::vec4 clearColorEmpty= {0, 0, 0, 0};
            {
                PROFILE_GPU_SCOPE(cs->profiler, "RC-Trace");

                cascade_atlas_shader->use();
                cs->getScene()->getSDFSceneBuilder()->bind();

                glClearTexImage(cascade_atlas->getID(), 0,GL_RGBA,GL_FLOAT, &clearColor);

                cascade_atlas->bindImage(0,GL_WRITE_ONLY);

                glDispatchCompute((c_size_x + 15) / 16, (c_size_y + 15) / 16, 1);
                glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
            }
            {
                PROFILE_GPU_SCOPE(cs->profiler, "RC-Copy");
                glClearTexImage(cascade_merge_atlas->getID(), 0,GL_RGBA,GL_FLOAT, &clearColorEmpty);
                glClearTexImage(cascade_irradiance_texture->getID(), 0,GL_RGBA,GL_FLOAT, &clearColorEmpty);
                if (!filtering)
                {
                    glCopyImageSubData(
                        cascade_atlas->getID(), GL_TEXTURE_2D, 0, 0, 0, 0,
                        cascade_merge_atlas->getID(), GL_TEXTURE_2D, 0, 0, 0, 0,
                        static_cast<int>(c_size_x), static_cast<int>(c_size_y), 1
                    );
                }
                else{
                    for (int c = 0; c < cascadeParams.c_count; c++)
                    {
                        if (!filter[c]) continue;

                        glm::ivec2 size = getCascadeSize(c);
                        int data_width = size.x; // c0_size.x bleibt konstant über alle Kaskaden

                        int y_offset = 0;
                        if (c > 0)
                        {
                            float scale = static_cast<float>(1 << c); // pow(2, c)
                            y_offset = static_cast<int>(
                                static_cast<float>(cascadeParams.c0_size.y) * (2.f - 2.f / scale)
                            );
                        }
                        glCopyImageSubData(
                            cascade_atlas->getID(), GL_TEXTURE_2D, 0, 0, y_offset, 0,
                            cascade_merge_atlas->getID(), GL_TEXTURE_2D, 0, 0, y_offset, 0,
                            data_width, size.y, 1
                        );
                    }
                }
                glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
            }

            cascade_merge_shader->use();
            cascade_merge_atlas->bindImage(0,GL_READ_ONLY);
            cascade_merge_atlas->bindImage(1,GL_WRITE_ONLY);
            cascade_irradiance_texture->bindImage(2,GL_WRITE_ONLY);

            {
                PROFILE_GPU_SCOPE(cs->profiler, "RC-Merge");
                for (int i = cascadeParams.c_count - 2; i >= -1; i--)
                {
                    cascade_merge_shader->setInt("cascade", i);

                    const glm::ivec2 c_size = getCascadeSize(i);
                    glDispatchCompute((c_size.x + 15) / 16, (c_size.y + 15) / 16, 1);

                    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
                }
            }
        }
    }

    glm::ivec2 getCascadeSize(const int c)
    {
        if (c == -1)
        {
            return cascadeParams.c0_dims;
        }
        return glm::ivec2{cascadeParams.c0_size.x, cascadeParams.c0_size.y * pow(2, -1 * c)};
    }

    Texture* getRC2DAtlasTex()
    {
        return cascade_atlas;
    }

    Texture* getRC2DAtlasMergedTex()
    {
        return cascade_merge_atlas;
    }

    Texture* getRC2DIrradianceTex()
    {
        return cascade_irradiance_texture;
    }

    void DebugLog(const CascadeParams& p)
    {
        std::cout << "==== CascadeParams ====\n";

        std::cout << "c0_px_spacing : " << p.c0_px_spacing << "\n";
        std::cout << "c0_ray_count  : " << p.c0_ray_count << "\n";
        std::cout << "spacing_factor: " << p.spacing_factor << "\n";
        std::cout << "ray_factor    : " << p.ray_factor << "\n\n";

        std::cout << "c_count       : " << p.c_count << "\n";
        std::cout << "t0            : " << p.t0 << "\n";
        std::cout << "px_size       : " << p.px_size << "\n";
        std::cout << "px_diag_size  : " << p.px_diag_size << "\n\n";

        std::cout << "c0_dims       : (" << p.c0_dims.x << ", " << p.c0_dims.y << ")\n";
        std::cout << "c0_size       : (" << p.c0_size.x << ", " << p.c0_size.y << ")\n\n";

        std::cout << "w_offset      : (" << p.w_offset.x << ", " << p.w_offset.y << ")\n";

        std::cout << "========================\n";
    }
}
