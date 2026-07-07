//
// SceneGraphWindow.cpp
//

#include "SceneGraphWindow.h"

#include "imgui/imgui.h"
#include "imgui_stdlib.h"
#include "OutlinerLayout.h"
#include "Icons.h"
#include "StyleConfig.h"

#include "core/CoreService.h"
#include "obj/Camera.h"
#include "obj/GeometryObject.h"
#include "obj/GeoSDFObject.h"

namespace grc::ui
{
    // Convenience — holt EditorState aus dem Singleton
    static core::EditorState& editorState()
    {
        return core::CoreService::Instance().editorState;
    }

    // =========================================================================
    // syncDetailsNode
    // =========================================================================
    void SceneGraphWindow::syncDetailsNode()
    {
        m_detailsNode = nullptr;
        const auto& sel = editorState().selectedNodeIDs;
        if (sel.empty() || !root) return;
        m_detailsNode = root->findByID(sel.back());
    }

    // =========================================================================
    // renderNodeIcon
    // =========================================================================
    void SceneGraphWindow::renderNodeIcon(scene::SceneNode* node)
    {
        const IconInfo info = IconRegistry::getForObject(node->object.get());
        ImGui::PushStyleColor(ImGuiCol_Text, info.color);
        ImGui::TextUnformatted(info.glyph);
        ImGui::PopStyleColor();
    }

    // =========================================================================
    // RenderHierarchyWindow
    // =========================================================================
    void SceneGraphWindow::RenderHierarchyWindow()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 4.0f));
        ImGui::Begin("Outliner");
        ImGui::PopStyleVar();

        ImGui::PushStyleColor(ImGuiCol_Text, Palette::TextDisabled);
        ImGui::TextUnformatted("Scene Collection");
        ImGui::PopStyleColor();
        ImGui::Separator();

        constexpr ImGuiTableFlags tableFlags =
            ImGuiTableFlags_NoBordersInBody |
            ImGuiTableFlags_NoPadOuterX     |
            ImGuiTableFlags_NoPadInnerX     |
            ImGuiTableFlags_SizingFixedFit;

        if (ImGui::BeginTable("##outliner", 2, tableFlags))
        {
            ImGui::TableSetupColumn("##eye",  ImGuiTableColumnFlags_WidthFixed,   OutlinerLayout::eyeColumnWidth);
            ImGui::TableSetupColumn("##tree", ImGuiTableColumnFlags_WidthStretch);

            if (root)
                RenderSceneGraphNode(root, 0);

            ImGui::EndTable();
        }

        // Klick ins Leere → Selektion aufheben
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && ImGui::IsWindowHovered())
            if (!ImGui::IsAnyItemHovered())
                editorState().clearSelection();

        ImGui::End();
    }

    // =========================================================================
    // RenderSceneGraphNode
    // =========================================================================
    void SceneGraphWindow::RenderSceneGraphNode(scene::SceneNode* node, int depth)
    {
        auto& es = editorState();
        const bool isSelected = es.isSelected(node->id);
        const bool isHovered  = es.isHovered(node->id);

        ImGui::TableNextRow();

        // --- Spalte 0: Visibility-Auge ---
        ImGui::TableSetColumnIndex(0);
        {
            ImGui::PushID(node);

            const IconInfo eye = node->isVisible
                ? IconInfo{ Icons::EyeOpen,  Palette::IconVisible }
                : IconInfo{ Icons::EyeClosed, Palette::IconHidden  };

            const float colW   = ImGui::GetContentRegionAvail().x;
            const float offset = (colW - ImGui::CalcTextSize(eye.glyph).x) * 0.5f;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(offset, 0.0f));

            ImGui::PushStyleColor(ImGuiCol_Text,          eye.color);
            ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Palette::BgHover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  Palette::BgActive);

            if (ImGui::SmallButton(eye.glyph))
                node->isVisible = !node->isVisible;

            ImGui::PopStyleColor(4);
            ImGui::PopID();
        }

        // --- Spalte 1: [indent] [arrowArea] [icon] [name] ---
        ImGui::TableSetColumnIndex(1);
        ImGui::PushID(node);

        const float columnStartX = ImGui::GetCursorPosX();
        ImGui::SetCursorPosX(columnStartX + depth * OutlinerLayout::indentPerDepth);

        // Pfeil-Bereich
        {
            const float  rowH        = OutlinerLayout::rowHeight > 0.0f
                                       ? OutlinerLayout::rowHeight : ImGui::GetFrameHeight();
            const ImVec2 arrowBtnSize(OutlinerLayout::arrowAreaWidth, rowH);
            const ImVec2 btnMin      = ImGui::GetCursorScreenPos();

            ImGui::InvisibleButton("##arrow", arrowBtnSize);

            if (!node->children.empty())
            {
                const bool hovered = ImGui::IsItemHovered();
                if (ImGui::IsItemClicked())
                    node->isUiOpen = !node->isUiOpen;

                const char*  arrow = node->isUiOpen ? "v" : ">";
                const ImVec2 tSize = ImGui::CalcTextSize(arrow);
                const ImVec2 tPos  = ImVec2(
                    btnMin.x + (OutlinerLayout::arrowAreaWidth - tSize.x) * 0.5f,
                    btnMin.y + (OutlinerLayout::rowHeight      - tSize.y) * 0.5f
                );
                const ImU32 col = hovered
                    ? OutlinerLayout::arrowColorHover
                    : OutlinerLayout::arrowColor;
                ImGui::GetWindowDrawList()->AddText(tPos, col, arrow);
            }
        }

        // Typ-Icon
        ImGui::SameLine(0.0f, OutlinerLayout::arrowIconGap);
        renderNodeIcon(node);

        // Name als Selectable
        ImGui::SameLine(0.0f, OutlinerLayout::iconNameGap);
        {
            if (!node->isVisible)
                ImGui::PushStyleColor(ImGuiCol_Text, Palette::TextDisabled);

            if (isHovered && !isSelected)
                ImGui::PushStyleColor(ImGuiCol_Header, Palette::AccentHover);

            if (ImGui::Selectable(node->name.c_str(), isSelected,
                ImGuiSelectableFlags_SpanAllColumns,
                ImVec2(0.0f, OutlinerLayout::rowHeight)))
            {
                es.toggleSelect(node->id, ImGui::GetIO().KeyCtrl);
            }

            if (isHovered && !isSelected)
                ImGui::PopStyleColor();

            if (!node->isVisible)
                ImGui::PopStyleColor();
        }

        // Drag & Drop
        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
        {
            ImGui::SetDragDropPayload("SCENE_NODE", &node, sizeof(scene::SceneNode*));
            renderNodeIcon(node);
            ImGui::SameLine(0.0f, OutlinerLayout::iconNameGap);
            ImGui::Text("Move \"%s\"", node->name.c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENE_NODE"))
            {
                auto* dropped = *static_cast<scene::SceneNode**>(payload->Data);
                scene::SceneNode::ChangeParent(dropped, node);
            }
            ImGui::EndDragDropTarget();
        }

        ImGui::PopID();

        // Kinder
        if (node->isUiOpen && !node->children.empty())
            for (const auto& child : node->children)
                if (child) RenderSceneGraphNode(child.get(), depth + 1);
    }

    // =========================================================================
    // RenderDetailsWindow
    // =========================================================================
    void SceneGraphWindow::RenderDetailsWindow()
{
    ImGui::Begin("Details");

    if (m_detailsNode)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, Palette::TextDisabled);
        ImGui::TextUnformatted("Node Properties");
        ImGui::PopStyleColor();

        ImGui::InputText("Name", &m_detailsNode->name);
        ImGui::Separator();
        ImGui::TextUnformatted("Transform");
        bool dirty = false;
        dirty |= ImGui::DragFloat3("Position", &m_detailsNode->transform.position.x, 0.5f);
        dirty |= ImGui::DragFloat3("Rotation", &m_detailsNode->transform.rotation.x, 0.5f);
        dirty |= ImGui::DragFloat3("Scale",    &m_detailsNode->transform.scale.x,    0.05f);
        if (dirty)
            m_detailsNode->isDirty = true;
        ImGui::Separator();

        if (m_detailsNode->object)
        {
            m_detailsNode->object->onInspectorGui();

            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.5f, 0.15f, 0.15f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.7f, 0.20f, 0.20f, 1.0f));
            if (ImGui::Button("Remove Object"))
                m_detailsNode->object.reset();
            ImGui::PopStyleColor(2);
        }
        else
        {
            // ── Add Object popup ─────────────────────────────────────────────
            if (ImGui::Button("Add Object"))
                ImGui::OpenPopup("AddObjectPopup");

            if (ImGui::BeginPopup("AddObjectPopup"))
            {
                ImGui::PushStyleColor(ImGuiCol_Text, Palette::TextDisabled);
                ImGui::TextUnformatted("Choose Type");
                ImGui::PopStyleColor();
                ImGui::Separator();

                if (ImGui::MenuItem("Camera"))
                {
                    m_detailsNode->setSceneObject(std::make_unique<obj::Camera>());
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::MenuItem("Geometry"))
                {
                    m_detailsNode->setSceneObject(std::make_unique<obj::GeometryObject>());
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::MenuItem("SDF Geometry"))
                {
                    m_detailsNode->setSceneObject(std::make_unique<obj::GeoSDFObject>());
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndPopup();
            }
        }
    }
    else
    {
        ImGui::PushStyleColor(ImGuiCol_Text, Palette::TextDisabled);
        ImGui::TextUnformatted("No node selected.");
        ImGui::PopStyleColor();
    }

    ImGui::End();
}

} // namespace grc::ui
