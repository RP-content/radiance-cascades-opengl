//
// Created by rober on 31.03.2026.
//

#include "GeoSDFObject.h"

#include "imgui/imgui.h"
#include "core/CoreService.h"
#include "scene/Scene.h"

namespace grc::obj {
    static uint32_t m_nextID = 1;

    GeoSDFObject::GeoSDFObject() {
        const auto core = &core::CoreService::Instance();
        m_SDF_builder = core->getScene()->getSDFSceneBuilder();

        material_id = core->getMaterialManager().createMaterial(std::format("SDFMat-{}",m_nextID),"Colored");
        m_nextID++;
        m_material_ref = core->getMaterialManager().getMaterial(material_id );
    }

    void GeoSDFObject::update(float deltaTime) {
        if (ownerNode->isDirty)
            setDirtyPrimitive(true);
    }

    void GeoSDFObject::setDirtyMaterial(bool dirty) {
        m_material_dirty = dirty;
        if (dirty) m_SDF_builder->registerSDFDirty(this);
    }

    void GeoSDFObject::setDirtyPrimitive(bool dirty) {
        m_primitive_dirty = dirty;
        if (dirty) m_SDF_builder->registerSDFDirty(this);
    }

    SDFMaterial GeoSDFObject::getSDFMaterial() const {
        return SDFMaterial{
            glm::vec4(m_color,1),
            m_roughness,
            m_metallic,
            m_emissive
        };
    }

    void GeoSDFObject::onInspectorGui() {
        // Reuse full Geometry inspector (mesh, material, material params)
        //GeometryObject::onInspectorGui();
        bool matPChanged = false;
        matPChanged |= ImGui::ColorEdit3("Color",&m_color.r);
        matPChanged |= ImGui::DragFloat("Emissive",&m_emissive,0.05f);
        //matPChanged |= ImGui::DragFloat("Roughness",&m_roughness,0.01f,0,1);
        //matPChanged |= ImGui::DragFloat("Metallic",&m_metallic,0.01f,0,1);
        if (matPChanged) {
            setDirtyMaterial(true);
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
        ImGui::TextUnformatted("SDF Primitive");
        ImGui::PopStyleColor();
        ImGui::Separator();

        // ── Type selector ────────────────────────────────────────────────────
        static const char *sdfTypeNames[] = {"Sphere", "Box"};

        // Derive current type index for the combo, defaulting to Sphere
        int currentType = m_SDFProxy.has_value()
                              ? static_cast<int>(m_SDFProxy->type)
                              : 0;

        if (ImGui::Combo("SDF Type", &currentType, sdfTypeNames, IM_ARRAYSIZE(sdfTypeNames))) {
            // Type changed – reset proxy so gpuIndex is cleared
            glm::vec4 params = m_SDFProxy.has_value() ? m_SDFProxy->params : glm::vec4(0.5f, 0.0f, 0.0f, 0.0f);
            assignSDFProxy(static_cast<SDFType>(currentType), params);
        }

        // ── Per-type parameter fields ────────────────────────────────────────
        if (m_SDFProxy.has_value()) {
            glm::vec4 params = m_SDFProxy->params;
            bool paramsChanged = false;

            switch (m_SDFProxy->type) {
                case SDFType::Sphere: {
                    // params.x = radius
                    paramsChanged |= ImGui::DragFloat("Radius##sdf", &params.x, 0.01f, 0.001f, 100.0f);
                    break;
                }
                case SDFType::Box: {
                    // params.xyz = half-extents
                    paramsChanged |= ImGui::DragFloat3("Half Extents##sdf", &params.x, 0.01f, 0.001f, 100.0f);
                    break;
                }
                case SDFType::Capsule: {
                    // params.x = radius, params.y = half-height
                    paramsChanged |= ImGui::DragFloat("Radius##sdf", &params.x, 0.01f, 0.001f, 100.0f);
                    paramsChanged |= ImGui::DragFloat("Half Height##sdf", &params.y, 0.01f, 0.001f, 100.0f);
                    break;
                }
                case SDFType::Torus: {
                    // params.x = major radius, params.y = minor radius
                    paramsChanged |= ImGui::DragFloat("Major Radius##sdf", &params.x, 0.01f, 0.001f, 100.0f);
                    paramsChanged |= ImGui::DragFloat("Minor Radius##sdf", &params.y, 0.01f, 0.001f, 100.0f);
                    break;
                }
            }

            if (paramsChanged) {
                m_SDFProxy->params = params;
                setDirtyPrimitive(true);
            }
        }

        // ── Create / status button ───────────────────────────────────────────
        ImGui::Spacing();
        if (!m_SDFProxy.has_value()) {
            if (ImGui::Button("Create SDF Proxy"))
                assignSDFProxy(static_cast<SDFType>(currentType),
                               glm::vec4(0.5f, 0.0f, 0.0f, 0.0f));
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.9f, 0.4f, 1.0f));
            ImGui::Text("GPU Index: %d", m_SDFProxy->gpuIndex);
            ImGui::PopStyleColor();
        }
    }
} // namespace grc::obj
