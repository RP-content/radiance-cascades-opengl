//
// OutlinerLayout.h
//
// Zentrale Steuervariablen für das Outliner-Fenster.
// Einbinden in SceneGraphWindow.h und ggf. per ImGui anpassbar machen.
//

#ifndef GI_RADIANCECASCADE_OUTLINERLAYOUT_H
#define GI_RADIANCECASCADE_OUTLINERLAYOUT_H
#include "imgui/imgui.h"

namespace grc::ui
{
    struct OutlinerLayout
    {
        // -------------------------------------------------------------------------
        // Spalten
        // -------------------------------------------------------------------------
        static constexpr float eyeColumnWidth  = 75.0f;   // Breite der Visibility-Spalte (Spalte 0)

        // -------------------------------------------------------------------------
        // Zeilenhöhe
        // Wird als fixe Höhe für InvisibleButton und Selectable verwendet,
        // sodass alle Elemente einer Zeile exakt gleich hoch sind.
        // -------------------------------------------------------------------------
        static constexpr float rowHeight       = 30.0f;

        // -------------------------------------------------------------------------
        // Hierarchie / Einrückung
        // -------------------------------------------------------------------------
        static constexpr float indentPerDepth  = 24.0f;   // px Einrückung pro Hierarchie-Ebene

        // -------------------------------------------------------------------------
        // Pfeil-Bereich
        // Die Breite ist IMMER gleich — ob ein Pfeil gezeichnet wird oder nicht.
        // Das verhindert das horizontale Verschieben von Icon und Name.
        // -------------------------------------------------------------------------
        static constexpr float arrowAreaWidth  = 20.0f;   // fixe Breite des Pfeil-Bereichs

        // -------------------------------------------------------------------------
        // Abstände zwischen den Elementen einer Zeile
        // -------------------------------------------------------------------------
        static constexpr float arrowIconGap    = 8.0f;    // Abstand: Pfeil-Bereich → Typ-Icon
        static constexpr float iconNameGap     = 4.0f;    // Abstand: Typ-Icon → Node-Name

        // -------------------------------------------------------------------------
        // Farbe des Pfeil-Glyphs (über DrawList gezeichnet)
        // -------------------------------------------------------------------------
        static constexpr ImU32 arrowColor      = IM_COL32(160, 160, 160, 255);
        static constexpr ImU32 arrowColorHover = IM_COL32(220, 220, 220, 255);
    };

} // namespace grc::ui

#endif // GI_RADIANCECASCADE_OUTLINERLAYOUT_H
