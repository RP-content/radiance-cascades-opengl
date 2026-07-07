//
// GizmoIDs.h
//
// Zentrale Konstanten für Gizmo-Part-IDs im GBuffer-Picking.
//
// Schema (32 bit):
//   [31..28] Kategorie    (4 bit,  0=ungültig, 1=Transform, 2=CameraDisplay)
//   [27..8]  Owner-NodeID (20 bit, max ~1M Nodes — ausreichend)
//   [ 7..0]  Part-Index   (8 bit,  uint8_t kompatibel)
//
// Hilfsfunktionen zum Kodieren/Dekodieren.
//

#ifndef GI_RADIANCECASCADE_GIZMOIDS_H
#define GI_RADIANCECASCADE_GIZMOIDS_H

#include <cstdint>

namespace grc::core
{
    // -------------------------------------------------------------------------
    // Kategorien
    // -------------------------------------------------------------------------
    inline constexpr uint32_t kGizmoCategory_None            = 0u;
    inline constexpr uint32_t kGizmoCategory_Transform       = 1u;  // Translate/Rotate/Scale
    inline constexpr uint32_t kGizmoCategory_CameraDisplay   = 2u;  // Kamera-Frustum-Anzeige

    // -------------------------------------------------------------------------
    // Transform-Gizmo Part-Indices (Layer: EditorGizmosNoDepth)
    // uint8_t — passt zu GizmoDragState::part und GizmoState::hoveredPart
    // -------------------------------------------------------------------------
    inline constexpr uint8_t kGizmoPart_None     = 0xFFu;
    inline constexpr uint8_t kGizmoPart_AxisX    = 0u;
    inline constexpr uint8_t kGizmoPart_AxisY    = 1u;
    inline constexpr uint8_t kGizmoPart_AxisZ    = 2u;
    inline constexpr uint8_t kGizmoPart_AxisXY   = 3u;
    inline constexpr uint8_t kGizmoPart_AxisXZ   = 4u;
    inline constexpr uint8_t kGizmoPart_AxisYZ   = 5u;
    inline constexpr uint8_t kGizmoPart_ViewRing = 6u;

    // -------------------------------------------------------------------------
    // CameraDisplay Part-Indices (Layer: EditorGizmos, mit Depth)
    // -------------------------------------------------------------------------
    inline constexpr uint8_t kGizmoPart_CameraFrustum = 0u;
    inline constexpr uint8_t kGizmoPart_CameraBody    = 1u;

    // -------------------------------------------------------------------------
    // Enkodierung / Dekodierung
    // -------------------------------------------------------------------------
    inline uint32_t encodeGizmoID(uint32_t category, uint32_t ownerNodeID, uint8_t part)
    {
        return ((category    & 0xFu)     << 28)
             | ((ownerNodeID & 0xFFFFFu) <<  8)
             |  (part        & 0xFFu);
    }

    inline uint32_t decodeGizmoCategory(uint32_t gizmoID)
    {
        return (gizmoID >> 28) & 0xFu;
    }

    inline uint32_t decodeGizmoOwnerNodeID(uint32_t gizmoID)
    {
        return (gizmoID >> 8) & 0xFFFFFu;
    }

    inline uint8_t decodeGizmoPart(uint32_t gizmoID)
    {
        return static_cast<uint8_t>(gizmoID & 0xFFu);
    }

    inline bool isValidGizmoID(uint32_t id)
    {
        return decodeGizmoCategory(id) != kGizmoCategory_None;
    }

} // namespace grc::core

#endif // GI_RADIANCECASCADE_GIZMOIDS_H
