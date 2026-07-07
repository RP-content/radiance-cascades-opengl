//
// RenderData.h
//

#ifndef GI_RADIANCECASCADE_RENDERDATA_H
#define GI_RADIANCECASCADE_RENDERDATA_H

#include <cstdint>
#include <glm/common.hpp>
#include <glm/glm.hpp>

namespace grc::gfx
{
    class Mesh;
    class Material;

    struct RenderStats
    {
        int drawCalls    = 0;
        int triangles    = 0;
        int textureBinds = 0;

        void reset() { drawCalls = triangles = textureBinds = 0; }
    };

    struct CompositeParams {
        glm::vec4 channelMask = {1.,1.,1.,1.}; // 16 bytes

        float exposure = 1;       // 4 bytes
        float gamma = 2.2;          // 4 bytes
        uint32_t isID = 0;        // 4 bytes
        uint32_t isHDR = 0;       // 4 bytes

        glm::vec3 color = glm::vec3(1.,1.,1.);
        uint32_t isStaticColor = 0;

        uint32_t isOverlay = 1;   // 4 bytes
        uint32_t isAxisIndicator = 1; // 4 bytes

        alignas(8) glm::vec2 axis_offset = {}; // Erzwingt das 8-Byte Alignment für std140
    };

    // -------------------------------------------------------------------------
    // RenderLayer
    // -------------------------------------------------------------------------
    enum class RenderLayer : uint8_t
    {
        Background          = 0,
        Opaque              = 1,
        Transparent         = 2,
        UI                  = 3,
        Debug               = 4,
        EditorGizmos        = 5,   // Editor-Gizmos MIT Depth (Kamera-Anzeige etc.)
        EditorGizmosNoDepth = 6,   // Editor-Gizmos OHNE Depth (Transform-Gizmos)
    };

    // -------------------------------------------------------------------------
    // RenderPass
    // -------------------------------------------------------------------------
    enum class RenderPass
    {
        Scene,
        Lighting,
        PostProcess,
        Editor,
        Composite,
        UI,
    };

    enum class UBO_loc: uint32_t
    {
        Camera = 0,
        HoveredState = 1,
        RC_Params = 2,
        CompositeParams = 3,

    };

    enum class SSBO_loc: uint32_t
    {
        SDFScene = 2,
        SDFMaterials = 3,
    };

    // -------------------------------------------------------------------------
    // RenderKey — 64-bit Sortierschlüssel
    // Layout: [Layer 8bit][Shader 16bit][Material 16bit][Mesh 16bit][Depth 8bit]
    // -------------------------------------------------------------------------
    struct RenderKey
    {
        union
        {
            struct
            {
                uint64_t depth    : 8;
                uint64_t mesh     : 16;
                uint64_t material : 16;
                uint64_t shader   : 16;
                uint64_t layer    : 8;
            };
            uint64_t value;
        };

        RenderKey() : value(0) {}

        static RenderKey create(RenderLayer   layerType,
                                uint16_t      shaderId,
                                uint16_t      materialId,
                                uint16_t      meshId,
                                float         normalizedDepth = 0.0f)
        {
            RenderKey key;
            key.layer    = static_cast<uint8_t>(layerType);
            key.shader   = shaderId;
            key.material = materialId;
            key.mesh     = meshId;

            switch (layerType)
            {
            case RenderLayer::Opaque:
            case RenderLayer::Background:
                key.depth = static_cast<uint8_t>(
                    glm::clamp(normalizedDepth * 255.0f, 0.0f, 255.0f));
                break;

            case RenderLayer::Transparent:
                key.depth = static_cast<uint8_t>(
                    255 - glm::clamp(normalizedDepth * 255.0f, 0.0f, 255.0f));
                break;

            case RenderLayer::UI:
            case RenderLayer::Debug:
            case RenderLayer::EditorGizmos:
            case RenderLayer::EditorGizmosNoDepth:
                key.depth = 0;
                break;

            default:
                key.depth = 0;
                break;
            }

            return key;
        }

        bool operator<(const RenderKey& other) const
        {
            return value < other.value;
        }
    };

} // namespace grc::gfx

#endif // GI_RADIANCECASCADE_RENDERDATA_H
