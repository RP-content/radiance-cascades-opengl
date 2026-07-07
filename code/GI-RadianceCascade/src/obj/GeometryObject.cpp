//
// GeometryObject.cpp
//

#include "GeometryObject.h"

#include "imgui/imgui.h"
#include "core/CoreService.h"
#include "gfx/managers/MeshManager.h"
#include "gfx/managers/MaterialManager.h"
#include "gfx/structs/RenderCommand.h"
#include "scene/SceneNode.h"

namespace grc::obj
{
    void GeometryObject::cullAndSubmit(gfx::Renderer* renderer, const glm::mat4& globalTransform)
    {
        if (mesh_id == 0 || material_id == 0) return;

        const uint32_t nid = ownerNode ? ownerNode->id : 0u;
        renderer->submit(gfx::RenderCommand::fromIDs(mesh_id, material_id, globalTransform, nid));
    }

    void GeometryObject::onInspectorGui()
    {
        ImGui::Text("Geometry Settings");
        ImGui::Separator();

        auto& core = core::CoreService::Instance();
        auto& meshManager = core.getMeshManager();
        auto& matManager = core.getMaterialManager();

        // ── Mesh Dropdown ────────────────────────────────────────────────────
        {
            const auto& meshNames = meshManager.getAllMeshNames();

            // Resolve current display name from live ID
            const char* currentMeshName = "(none)";
            int currentMeshIdx = -1;
            for (int i = 0; i < static_cast<int>(meshNames.size()); ++i)
            {
                if (meshManager.getMeshID(meshNames[i]) == mesh_id)
                {
                    currentMeshName = meshNames[i].c_str();
                    currentMeshIdx = i;
                    break;
                }
            }

            if (ImGui::BeginCombo("Mesh", currentMeshName))
            {
                for (int i = 0; i < static_cast<int>(meshNames.size()); ++i)
                {
                    const bool selected = (i == currentMeshIdx);
                    if (ImGui::Selectable(meshNames[i].c_str(), selected))
                        mesh_id = meshManager.getMeshID(meshNames[i]);

                    if (selected)
                        ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
        }

        // ── Material Dropdown ────────────────────────────────────────────────
        {
            const auto& matNames = matManager.getAllMaterialNames();

            const char* currentMatName = "(none)";
            int currentMatIdx = -1;
            for (int i = 0; i < static_cast<int>(matNames.size()); ++i)
            {
                if (matManager.getMaterialID(matNames[i]) == material_id)
                {
                    currentMatName = matNames[i].c_str();
                    currentMatIdx = i;
                    break;
                }
            }

            if (ImGui::BeginCombo("Material", currentMatName))
            {
                for (int i = 0; i < static_cast<int>(matNames.size()); ++i)
                {
                    const bool selected = (i == currentMatIdx);
                    if (ImGui::Selectable(matNames[i].c_str(), selected))
                        material_id = matManager.getMaterialID(matNames[i]);

                    if (selected)
                        ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
        }

        // ── Material Parameters ──────────────────────────────────────────────
        gfx::Material* mat = matManager.getMaterial(material_id);
        if (mat)
        {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
            ImGui::TextUnformatted("Material Parameters");
            ImGui::PopStyleColor();
            ImGui::Separator();

            // Vec3 uniforms
            for (auto& [name, value] : mat->getVec3Uniforms())
            {
                glm::vec3 tmp = value;
                if (ImGui::ColorEdit3(name.c_str(), &tmp.x))
                    mat->setVec3(name, tmp);
            }

            // Float uniforms
            for (auto& [name, value] : mat->getFloatUniforms())
            {
                float tmp = value;
                if (ImGui::DragFloat(name.c_str(), &tmp, 0.01f))
                    mat->setFloat(name, tmp);
            }
        }
    }
} // namespace grc::obj
