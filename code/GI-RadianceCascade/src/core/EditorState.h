//
// EditorState.h
//
// Zentraler Editor-Zustand: Selektion, Hover, Picking-Request, Gizmo-State.
// Lebt im CoreService, wird als Ref an Renderer::flush() übergeben.
//

#ifndef GI_RADIANCECASCADE_EDITORSTATE_H
#define GI_RADIANCECASCADE_EDITORSTATE_H

#include <algorithm>
#include <cstdint>
#include <vector>

#include <glm/glm.hpp>
#include "GizmoIDs.h"
#include "imgui/imgui.h"


namespace grc::scene
{
    class SceneNode;
}

namespace grc::core
{
    inline constexpr uint32_t kInvalidNodeID = 0;

    // -------------------------------------------------------------------------
    // GizmoMode / GizmoSpace — Part-Konstanten leben in GizmoIDs.h
    // -------------------------------------------------------------------------
    enum class GizmoMode : uint8_t { Translate = 0, Rotate = 1, Scale = 2 };

    enum class GizmoSpace : uint8_t { World = 0, Local = 1 };

    struct GizmoDragState
    {
        bool active = false;
        uint8_t part = kGizmoPart_None;
        glm::vec3 startValue = {};
        glm::vec2 dragOrigin = {};
        scene::SceneNode* sceneNode = nullptr;
    };

    struct GizmoState
    {
        GizmoMode mode = GizmoMode::Translate;
        GizmoSpace space = GizmoSpace::World;


        // hoveredPart: Teil-Index des Transform-Gizmos (0=X,1=Y,2=Z,3=ViewRing)
        uint8_t hoveredPart = kGizmoPart_None;
        // hoveredGizmoID: voll kodierte Gizmo-ID aus GBuffer-Pick (0 = nichts)
        uint32_t hoveredGizmoID = 0u;

        // Aktiver Drag
        GizmoDragState drag;
    };

    // Wird von RenderViewport() nach ImGui::Image() beschrieben — rein deskriptiv.
    // handleEvents() liest es im selben Frame direkt danach.
    struct InputCache
    {
        bool isViewportHovered = false;

        ImVec2 imageMin = {0.f, 0.f}; // Bildschirmposition der Image-oberen-linken Ecke
        ImVec2 uv0 = {0.f, 0.f}; // FBO-UV an image top-left  (nach Y-Flip)
        ImVec2 uv1 = {1.f, 1.f}; // FBO-UV an image bot-right (nach Y-Flip)


        bool ctrlHeld = false;
        bool shiftHeld = false;
        bool altHeld = false;

        bool mouseMoved = false;
        ImVec2 mousePos = {0.f, 0.f}; // absolute Bildschirmposition der Maus
        ImVec2 mouseDelta = {0.f, 0.f};
        float mouseWheelDelta = 0.f;
        bool mouseLeftClicked = false;
        bool mouseRightClicked = false;
        bool mouseMiddleDown = false;
        bool mouseLeftDown = false;
        bool mouseRightDown = false;
        bool mouseMiddleDrag = false;
        bool mouseLeftDrag = false;
        bool mouseRightDrag = false;
        mutable float tX = 0.f;
        mutable float tY = 0.f;
        mutable float uvX;
        mutable float uvY;
        bool mouseDragChanged = false;
    };

    // -------------------------------------------------------------------------
    // EditorState
    // -------------------------------------------------------------------------
    struct EditorState
    {
        // --- Selektion (Mehrfachselektion via Ctrl+Click) ---
        std::vector<uint32_t> selectedNodeIDs;

        // --- Hover (wird jeden Frame vom Renderer via pick() aktualisiert) ---
        uint32_t hoveredNodeID = kInvalidNodeID;


        InputCache input;

        // --- Picking Request (von handleEvents() befüllt, von Renderer konsumiert) ---
        bool pickRequested = false;
        glm::i16vec2 pickRequestCoord = {0, 0}; // FBO-Pixelkoordinaten (0..renderWidth)


        // --- Gizmo ---
        GizmoState gizmo;

        // --- Hilfsmethoden ---

        [[nodiscard]] bool isSelected(uint32_t nodeID) const
        {
            for (const auto id : selectedNodeIDs)
                if (id == nodeID) return true;
            return false;
        }

        [[nodiscard]] bool isHovered(uint32_t nodeID) const
        {
            return nodeID != kInvalidNodeID && hoveredNodeID == nodeID;
        }

        void select(uint32_t nodeID, bool additive = false)
        {
            if (!additive)
                selectedNodeIDs.clear();
            if (nodeID != kInvalidNodeID && !isSelected(nodeID))
                selectedNodeIDs.push_back(nodeID);
        }

        void deselect(uint32_t nodeID)
        {
            auto& v = selectedNodeIDs;
            v.erase(std::remove(v.begin(), v.end(), nodeID), v.end());
        }

        void clearSelection()
        {
            selectedNodeIDs.clear();
        }

        void toggleSelect(uint32_t nodeID, bool additive = false)
        {
            if (!additive)
            {
                selectedNodeIDs.clear();
                if (nodeID != kInvalidNodeID)
                    selectedNodeIDs.push_back(nodeID);
                return;
            }
            if (isSelected(nodeID))
                deselect(nodeID);
            else
                select(nodeID, true);
        }
    };
} // namespace grc::core

#endif // GI_RADIANCECASCADE_EDITORSTATE_H
