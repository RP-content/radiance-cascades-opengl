//
// BenchmarkScenes.cpp
//
#include "BenchmarkScenes.h"

#include "obj/Camera.h"
#include "obj/GeoSDFObject.h"
#include "scene/Scene.h"
#include "scene/SceneNode.h"
#include "obj/structs/SDFstructs.h"

#include <glm/glm.hpp>
#include <cmath>
#include <memory>
#include <random>
#include <string>

namespace grc::core
{

const char* BenchmarkSceneName(BenchmarkSceneType s)
{
    switch (s)
    {
        case BenchmarkSceneType::Empty:               return "Empty";
        case BenchmarkSceneType::SingleLight:         return "SingleLight";
        case BenchmarkSceneType::SingleLightOccluder: return "SingleLightOccluder";
        case BenchmarkSceneType::CornellLike:         return "CornellLike";
        case BenchmarkSceneType::HighOccluderCount:   return "HighOccluderCount";
        case BenchmarkSceneType::HighLightCount:      return "HighLightCount";
    }
    return "?";
}

// ---------------------------------------------------------------------------
// ClearSceneKeepCamera
//
// SceneNode::children ist ein public vector<unique_ptr<SceneNode>>, daher
// können wir direkt darin manipulieren. Die Kamera identifizieren wir am
// SceneObject-Typ (obj::Camera). Knoten mit anderem Objekt-Typ oder ohne
// Objekt werden entfernt.
// ---------------------------------------------------------------------------
namespace
{

bool IsCameraNode(scene::SceneNode* n)
{
    if (!n || !n->object) return false;
    return dynamic_cast<obj::Camera*>(n->object.get()) != nullptr;
}

void ClearSceneKeepCamera(scene::Scene* scene)
{
    auto* root = scene->getRoot();
    if (!root) return;

    // erase-remove-idiom: alle non-camera-Kinder rauswerfen
    auto& kids = root->children;
    kids.erase(
        std::remove_if(
            kids.begin(), kids.end(),
            [](const std::unique_ptr<scene::SceneNode>& child) {
                return !IsCameraNode(child.get());
            }),
        kids.end());
}

// ---------------------------------------------------------------------------
// AddSDF
//
// Komfort-Helfer: erzeugt eine SceneNode mit GeoSDFObject, setzt Position,
// Geometrie-Parameter und Material-Werte und hängt sie in den Szenen-Wurzel.
// ---------------------------------------------------------------------------
scene::SceneNode* AddSDF(
    scene::Scene* scene,
    const std::string& name,
    const glm::vec3& pos,
    obj::SDFType type,
    const glm::vec4& params,
    const glm::vec3& color,
    float emissive)
{
    auto node = std::make_unique<scene::SceneNode>(name);
    node->move(pos);

    auto sdf = std::make_unique<obj::GeoSDFObject>();

    // Material-Werte setzen (Setter müssen in GeoSDFObject.h ergänzt sein,
    // siehe PATCH_GeoSDFObject.txt)
    sdf->setColor(color);
    sdf->setEmissive(emissive);

    // Geometrie zuweisen (erzeugt SDFProxy intern)
    sdf->assignSDFProxy(type, params);

    node->setSceneObject(std::move(sdf));
    auto* raw = node.get();
    scene->getRoot()->addChild(std::move(node));
    return raw;
}

// ---------------------------------------------------------------------------
// Preset-Builder
//
// Alle Positionen sind so gewählt, dass sie in der typischen Standardkamera
// (links/rechts ca. ±2 Welteinheiten) sichtbar sind. Bei einer abweichenden
// Kameraeinstellung kann es nötig sein, die Werte zu skalieren.
// ---------------------------------------------------------------------------

void BuildEmpty(scene::Scene*) { /* nothing to do */ }

void BuildSingleLight(scene::Scene* scene)
{
    AddSDF(scene, "Light",
           glm::vec3(0.0f, 0.0f, 0.0f),
           obj::SDFType::Sphere,
           glm::vec4(0.2f, 0, 0, 0),
           glm::vec3(1.0f),
           5.0f);
}

void BuildSingleLightOccluder(scene::Scene* scene)
{
    AddSDF(scene, "Light",
           glm::vec3(-1.0f, 0.0f, 0.0f),
           obj::SDFType::Sphere,
           glm::vec4(0.2f, 0, 0, 0),
           glm::vec3(1.0f, 0.95f, 0.85f),
           5.0f);

    AddSDF(scene, "Wall",
           glm::vec3(0.5f, 0.0f, 0.0f),
           obj::SDFType::Box,
           glm::vec4(0.1f, 1.5f, 0.5f, 0),
           glm::vec3(0.2f),
           0.0f);
}

void BuildCornellLike(scene::Scene* scene)
{
    AddSDF(scene, "LightRed",
           glm::vec3(-1.5f, 1.0f, 0.0f),
           obj::SDFType::Sphere,
           glm::vec4(0.15f, 0, 0, 0),
           glm::vec3(1.0f, 0.2f, 0.2f),
           4.0f);

    AddSDF(scene, "LightGreen",
           glm::vec3(1.5f, -1.0f, 0.0f),
           obj::SDFType::Sphere,
           glm::vec4(0.15f, 0, 0, 0),
           glm::vec3(0.2f, 1.0f, 0.2f),
           4.0f);

    AddSDF(scene, "Wall1",
           glm::vec3(-0.5f, 0.5f, 0.0f),
           obj::SDFType::Box,
           glm::vec4(0.05f, 0.6f, 0.5f, 0),
           glm::vec3(0.2f),
           0.0f);

    AddSDF(scene, "Ball1",
           glm::vec3(0.8f, 0.6f, 0.0f),
           obj::SDFType::Sphere,
           glm::vec4(0.3f, 0, 0, 0),
           glm::vec3(0.1f),
           0.0f);

    AddSDF(scene, "Wall2",
           glm::vec3(0.0f, -0.5f, 0.0f),
           obj::SDFType::Box,
           glm::vec4(0.8f, 0.05f, 0.5f, 0),
           glm::vec3(0.2f),
           0.0f);
}

void BuildHighOccluderCount(scene::Scene* scene)
{
    AddSDF(scene, "Light",
           glm::vec3(0.0f, 0.0f, 0.0f),
           obj::SDFType::Sphere,
           glm::vec4(0.25f, 0, 0, 0),
           glm::vec3(1.0f),
           5.0f);

    // Deterministische zufällige Verteilung (fester Seed -> reproduzierbar)
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> distPos(-2.0f, 2.0f);
    std::uniform_real_distribution<float> distSize(0.05f, 0.15f);

    int placed = 0;
    int attempts = 0;
    while (placed < 50 && attempts < 500)
    {
        ++attempts;
        const glm::vec3 pos(distPos(rng), distPos(rng), 0.0f);

        // Schutzzone um die Lichtquelle: keine Verdecker innerhalb 0.4 Einheiten
        if (glm::length(glm::vec2(pos)) < 0.4f) continue;

        const float s = distSize(rng);
        AddSDF(scene, "Occ" + std::to_string(placed),
               pos,
               obj::SDFType::Box,
               glm::vec4(s, s, 0.3f, 0),
               glm::vec3(0.15f),
               0.0f);
        ++placed;
    }
}

void BuildHighLightCount(scene::Scene* scene)
{
    constexpr int N = 32;
    constexpr float ringRadius = 1.6f;

    for (int i = 0; i < N; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(N);
        const float ang = t * 6.2831853f;

        const glm::vec3 color(
            0.5f + 0.5f * std::cos(ang),
            0.5f + 0.5f * std::cos(ang + 2.0f),
            0.5f + 0.5f * std::cos(ang + 4.0f));

        AddSDF(scene, "L" + std::to_string(i),
               glm::vec3(std::cos(ang) * ringRadius,
                         std::sin(ang) * ringRadius,
                         0.0f),
               obj::SDFType::Sphere,
               glm::vec4(0.05f, 0, 0, 0),
               color,
               3.0f);
    }

    // Verdecker in der Mitte, damit Schatten/Verdeckung getestet werden
    AddSDF(scene, "Center1",
           glm::vec3(0.0f, 0.0f, 0.0f),
           obj::SDFType::Box,
           glm::vec4(0.3f, 0.3f, 0.5f, 0),
           glm::vec3(0.15f), 0.0f);

    AddSDF(scene, "Center2",
           glm::vec3(0.7f, 0.5f, 0.0f),
           obj::SDFType::Sphere,
           glm::vec4(0.2f, 0, 0, 0),
           glm::vec3(0.15f), 0.0f);
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// Public dispatcher
// ---------------------------------------------------------------------------
void ApplyBenchmarkScene(scene::Scene* scene, BenchmarkSceneType type)
{
    if (!scene) return;

    ClearSceneKeepCamera(scene);

    switch (type)
    {
        case BenchmarkSceneType::Empty:               BuildEmpty(scene);               break;
        case BenchmarkSceneType::SingleLight:         BuildSingleLight(scene);         break;
        case BenchmarkSceneType::SingleLightOccluder: BuildSingleLightOccluder(scene); break;
        case BenchmarkSceneType::CornellLike:         BuildCornellLike(scene);         break;
        case BenchmarkSceneType::HighOccluderCount:   BuildHighOccluderCount(scene);   break;
        case BenchmarkSceneType::HighLightCount:      BuildHighLightCount(scene);      break;
    }
}

} // namespace grc::core
