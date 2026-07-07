#pragma once
//
// BenchmarkScenes.h
//
// Liefert reproduzierbare Mess-Szenen für die Performance-Evaluation.
// Jede Preset-Szene wird komplett zerstört und frisch aufgebaut, damit
// Messungen ohne Drift wiederholbar sind.
//
// Verwendet wird die existierende SceneNode-API (move, addChild, children)
// und der hier hinzugefügte Setter setColor/setEmissive auf GeoSDFObject.
//
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace grc::scene { class Scene; }

namespace grc::core
{

enum class BenchmarkSceneType
{
    Empty,                  // Nur Kamera, kein SDF-Objekt
    SingleLight,            // Eine Lichtquelle, kein Verdecker
    SingleLightOccluder,    // Eine Lichtquelle + eine Wand
    CornellLike,            // Zwei Lichter, mehrere Verdecker
    HighOccluderCount,      // Eine Lichtquelle + 50 zufällig verteilte Boxen
    HighLightCount,         // 32 Lichtquellen auf Kreis + Verdecker
};

const char* BenchmarkSceneName(BenchmarkSceneType s);

// Entfernt alle SDF-Knoten aus dem Szenenbaum und baut die gewählte
// Preset-Szene auf. Kamera-Knoten bleiben erhalten.
void ApplyBenchmarkScene(scene::Scene* scene, BenchmarkSceneType type);

} // namespace grc::core
