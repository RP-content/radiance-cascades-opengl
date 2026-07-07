//
// Icons.h
// Icon-Registry für GI-RadianceCascade.
//
// Workflow für eigene Icon-Font:
//   1. SVGs erstellen (Inkscape, Figma, etc.)
//   2. Mit IcoMoon (icomoon.io) oder Fontello zu einer .ttf zusammenpacken
//      → dort weist du jedem Icon einen Unicode-Codepoint zu (Private Use Area: U+E000–U+F8FF)
//   3. .ttf in res/fonts/ ablegen
//   4. In StyleConfig::Apply() laden:
//        ImFontConfig cfg; cfg.MergeMode = true;
//        static const ImWchar icon_ranges[] = { GRC_ICON_RANGE_MIN, GRC_ICON_RANGE_MAX, 0 };
//        io.Fonts->AddFontFromFileTTF("res/fonts/grc_icons.ttf", 13.0f, &cfg, icon_ranges);
//   5. Codepoints hier eintragen und fertig — restlicher Code bleibt unverändert.
//
// Platzhalter-Strings sind aktuell ASCII-Fallbacks bis die eigene Font steht.
//

#ifndef GI_RADIANCECASCADE_ICONS_H
#define GI_RADIANCECASCADE_ICONS_H

#include "imgui/imgui.h"
#include "StyleConfig.h" // Palette für Icon-Farben
#include "obj/SceneObject.h"

namespace grc::ui
{
    // -------------------------------------------------------------------------
    // Codepoint-Range der eigenen Icon-Font (Private Use Area)
    // Anpassen sobald du den Bereich in IcoMoon festgelegt hast.
    // -------------------------------------------------------------------------
    constexpr ImWchar GRC_ICON_RANGE_MIN = 0xE800;
    constexpr ImWchar GRC_ICON_RANGE_MAX = 0xE810;

    // -------------------------------------------------------------------------
    // Icon-Codepoints — hier trägst du die Unicode-Strings aus IcoMoon ein.
    // Aktuell ASCII-Platzhalter, die sofort funktionieren.
    // Tausche nur diese Strings aus sobald deine .ttf fertig ist — der Rest
    // des Codes muss nicht angefasst werden.
    // -------------------------------------------------------------------------
    namespace Icons
    {
        // --- SceneObject-Typen ---
        constexpr const char* Mesh = "\ue802"; // Geometry/Mesh
        constexpr const char* Camera = "\ue804"; // Camera
        constexpr const char* Light = "\ue801"; // Light
        constexpr const char* Empty = "\ue800"; // SceneNode ohne Objekt

        // --- Visibility ---
        constexpr const char* EyeOpen = "\ue805"; // Sichtbar
        constexpr const char* EyeClosed = "\ue806"; // Ausgeblendet
        constexpr const char* Play = "\ue807";
        constexpr const char* Pause = "\ue808";

        // --- Erweiterungspunkte ---
        // Neue Typen hier hinzufügen:
        // constexpr const char* ParticleSystem = "\ue020";
        // constexpr const char* Armature       = "\ue021";
        // constexpr const char* Volume         = "\ue022";
    }

    // -------------------------------------------------------------------------
    // IconInfo — fasst Icon-String und zugehörige Farbe zusammen.
    // Wird von SceneGraphWindow genutzt um pro Node das richtige Icon zu holen.
    // -------------------------------------------------------------------------
    struct IconInfo
    {
        const char* glyph; // Unicode-String / Platzhalter
        ImVec4 color; // Farbe aus Palette
    };

    // -------------------------------------------------------------------------
    // IconRegistry — statische Helfer-Methoden um das passende Icon zu einem
    // SceneObject-Typ zu bekommen.
    //
    // Erweiterung: Neue SceneObject-Typen → neuen else-if-Block hinzufügen,
    // fertig. Kein anderer Code muss geändert werden.
    // -------------------------------------------------------------------------
    class IconRegistry
    {
    public:
        IconRegistry() = delete;

        // Gibt das Icon für ein SceneObject zurück (per dynamic_cast erkannt).
        // Übergabe als roher Pointer, da SceneObject kein getType() hat.
        // Erweiterung: neuen Typ per dynamic_cast<obj::NeuerTyp*> ergänzen.
        static IconInfo getForObject(const obj::SceneObject* object)
        {
            if (!object)
                return {Icons::Empty, Palette::IconDefault};

            switch (object->type)
            {
            case obj::SceneObjectType::Camera: return {Icons::Camera, Palette::IconCamera};
            case obj::SceneObjectType::Mesh: return {Icons::Mesh, Palette::IconMesh};
            case obj::SceneObjectType::Light: return {Icons::Light, Palette::IconLight};

            // TODO: Neue Typen hier ergänzen:
            //   case obj::SceneObjectType::Armature: return { Icons::Armature, Palette::IconArmature };

            default: return {Icons::Empty, Palette::IconDefault};
            }
        }

        // Visibility-Icon — gibt das passende Auge-Icon zurück
        static IconInfo getVisibility(bool visible)
        {
            return visible
                       ? IconInfo{Icons::EyeOpen, Palette::IconVisible}
                       : IconInfo{Icons::EyeClosed, Palette::IconHidden};
        }
    };
} // namespace grc::ui

// Forward-Declarations damit Icons.h ohne vollständige Includes auskommt.
// Die .cpp-Dateien die IconRegistry::getForObject() aufrufen müssen
// Camera.h und GeometryObject.h selbst includen.
namespace grc::obj
{
    class Camera;
    class GeometryObject;
}

#endif // GI_RADIANCECASCADE_ICONS_H
