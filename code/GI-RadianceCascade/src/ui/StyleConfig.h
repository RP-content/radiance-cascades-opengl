//
// StyleConfig.h
// Globale Farbpalette und ImGui-Style-Setup für GI-RadianceCascade.
// Aufruf: StyleConfig::Apply() einmalig nach ImGui::CreateContext() in CoreService::Initialize()
//

#ifndef GI_RADIANCECASCADE_STYLECONFIG_H
#define GI_RADIANCECASCADE_STYLECONFIG_H

#include "imgui/imgui.h"

namespace grc::ui
{
    // -------------------------------------------------------------------------
    // Farbpalette — alle UI-Farben zentral definiert.
    // Angelehnt an Blenders dunkles Theme, aber nicht sklavisch daran gebunden.
    // Farben als statische constexpr ImVec4 für direkten Zugriff überall im Code.
    // -------------------------------------------------------------------------
    struct Palette
{
    // --- Hintergründe (Unreal-Hierarchie: dunkel → hell je nach Ebene) ---
    static constexpr ImVec4 BgDark        = { 0.090f, 0.090f, 0.090f, 1.0f }; // Tiefstes BG, Dockspace
    static constexpr ImVec4 BgMid         = { 0.130f, 0.130f, 0.130f, 1.0f }; // Fensterinhalte
    static constexpr ImVec4 BgLight       = { 0.180f, 0.180f, 0.180f, 1.0f }; // Inputs, Widgets
    static constexpr ImVec4 BgHover       = { 0.240f, 0.240f, 0.240f, 1.0f }; // Hover
    static constexpr ImVec4 BgActive      = { 0.420f, 0.220f, 0.030f, 1.0f }; // Selektion Orange

    // --- Titelleisten (deutlich heller als Inhalt — klare Abgrenzung) ---
    static constexpr ImVec4 BgHeader      = { 0.220f, 0.220f, 0.220f, 1.0f }; // Inaktives Fenster
    static constexpr ImVec4 BgHeaderActive= { 0.280f, 0.210f, 0.140f, 1.0f }; // Aktives Fenster, warmer Ton

    // --- Borders (Unreal: heller Strich oben, dunkler Schatten unten) ---
    static constexpr ImVec4 Border        = { 0.060f, 0.060f, 0.060f, 1.0f }; // Außenborder dunkel
    static constexpr ImVec4 BorderLight   = { 0.300f, 0.300f, 0.300f, 1.0f }; // Heller Trennstrich

    // --- Text ---
    static constexpr ImVec4 TextPrimary   = { 0.920f, 0.920f, 0.920f, 1.0f };
    static constexpr ImVec4 TextDisabled  = { 0.420f, 0.420f, 0.420f, 1.0f };
    static constexpr ImVec4 TextSelected  = { 1.000f, 1.000f, 1.000f, 1.0f };

    // --- Akzent Orange ---
    static constexpr ImVec4 Accent        = { 0.800f, 0.420f, 0.050f, 1.0f };
    static constexpr ImVec4 AccentHover   = { 0.920f, 0.520f, 0.100f, 1.0f };
    static constexpr ImVec4 AccentActive  = { 0.640f, 0.320f, 0.020f, 1.0f };

    // --- Icons ---
    static constexpr ImVec4 IconMesh      = { 1.000f, 0.600f, 0.100f, 1.0f };
    static constexpr ImVec4 IconCamera    = { 0.400f, 0.700f, 1.000f, 1.0f };
    static constexpr ImVec4 IconLight     = { 1.000f, 0.900f, 0.300f, 1.0f };
    static constexpr ImVec4 IconDefault   = { 0.600f, 0.600f, 0.600f, 1.0f };
    static constexpr ImVec4 IconVisible   = { 0.700f, 0.700f, 0.700f, 1.0f };
    static constexpr ImVec4 IconHidden    = { 0.300f, 0.300f, 0.300f, 1.0f };

    // --- Scrollbar ---
    static constexpr ImVec4 Scrollbar     = { 0.080f, 0.080f, 0.080f, 1.0f };
    static constexpr ImVec4 ScrollbarGrab = { 0.280f, 0.280f, 0.280f, 1.0f };
};

    // -------------------------------------------------------------------------
    // StyleConfig — setzt den globalen ImGui-Style.
    // Aufruf einmalig in CoreService::Initialize() NACH ImGui::CreateContext().
    // -------------------------------------------------------------------------
    class StyleConfig
    {
    public:
        StyleConfig() = delete; // Nur statische Methoden, keine Instanz nötig

        // Hauptaufruf: setzt Style + Farben komplett
        static void Apply(ImGuiIO& io);

    private:
        static void applyColors(ImGuiStyle& style);
        static void applyLayout(ImGuiStyle& style);
    };

} // namespace grc::ui

#endif // GI_RADIANCECASCADE_STYLECONFIG_H
