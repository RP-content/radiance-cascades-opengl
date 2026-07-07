//
// StyleConfig.cpp
//

#include "StyleConfig.h"

#include <filesystem>
#include <string>

#include "Icons.h"

namespace grc::ui
{
    void StyleConfig::Apply(ImGuiIO& io)
    {
        ImGuiStyle& style = ImGui::GetStyle();
        applyLayout(style);
        applyColors(style);

        io.Fonts->AddFontFromFileTTF("res/fonts/JetBrainsMono-Regular.ttf", 18.0f);
        ImFontConfig cfg; cfg.MergeMode = true;
        cfg.PixelSnapH = true;
        cfg.GlyphMinAdvanceX = 18.0f;
        static const ImWchar icon_ranges[] = { GRC_ICON_RANGE_MIN, GRC_ICON_RANGE_MAX, 0 };
        std::string fontPath = "res/fonts/grc-icons.ttf";

        if (!std::filesystem::exists(fontPath)) {
            printf("FEHLER: Font-Datei nicht gefunden an Pfad: %s\n", std::filesystem::absolute(fontPath).string().c_str());
            // Hier kannst du den absoluten Pfad in der Konsole sehen!
        } else {
            io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 16.0f, &cfg, icon_ranges);
        }
    }

    void StyleConfig::applyLayout(ImGuiStyle& style)
    {
        // --- Fenster ---
        style.WindowPadding        = ImVec2(12.0f, 12.0f);
        style.WindowRounding       = 0.0f;
        style.WindowBorderSize     = 1.0f;
        style.WindowTitleAlign     = ImVec2(0.0f, 0.5f);
        style.ChildRounding        = 0.0f;
        style.ChildBorderSize      = 1.0f;

        // --- Widgets ---
        style.FramePadding         = ImVec2(8.0f, 5.0f);
        style.FrameRounding        = 2.0f;
        style.FrameBorderSize      = 1.0f;
        style.ItemSpacing          = ImVec2(6.0f, 4.0f);
        style.ItemInnerSpacing     = ImVec2(4.0f, 4.0f);
        style.IndentSpacing        = 14.0f;

        // --- Scrollbar ---
        style.ScrollbarSize        = 10.0f;
        style.ScrollbarRounding    = 0.0f;
        style.GrabMinSize          = 8.0f;
        style.GrabRounding         = 0.0f;

        // --- Tabs ---
        style.TabRounding          = 0.0f;
        style.TabBorderSize        = 0.0f;
        style.TabBarBorderSize     = 1.0f;

        // --- Sonstiges ---
        style.PopupRounding        = 0.0f;
        style.PopupBorderSize      = 1.0f;
        style.SeparatorTextBorderSize = 1.0f;
        style.DockingSeparatorSize = 4.0f;

    }

    void StyleConfig::applyColors(ImGuiStyle& style)
    {
        ImVec4* colors = style.Colors;

        // --- Fenster & Hintergründe ---
        colors[ImGuiCol_WindowBg]             = Palette::BgMid;
        colors[ImGuiCol_ChildBg]              = Palette::BgDark;
        colors[ImGuiCol_PopupBg]              = Palette::BgMid;
        colors[ImGuiCol_Border]               = Palette::Border;
        colors[ImGuiCol_BorderShadow]         = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

        // --- Titelleiste ---
        colors[ImGuiCol_TitleBg]              = Palette::BgHeader;
        colors[ImGuiCol_TitleBgActive]        = Palette::BgHeader;
        colors[ImGuiCol_TitleBgCollapsed]     = Palette::BgDark;

        // --- Menüleiste ---
        colors[ImGuiCol_MenuBarBg]            = Palette::BgDark;

        // --- Scrollbar ---
        colors[ImGuiCol_ScrollbarBg]          = Palette::Scrollbar;
        colors[ImGuiCol_ScrollbarGrab]        = Palette::ScrollbarGrab;
        colors[ImGuiCol_ScrollbarGrabHovered] = Palette::BgHover;
        colors[ImGuiCol_ScrollbarGrabActive]  = Palette::Accent;

        // --- Frames (Input, Combo, etc.) ---
        colors[ImGuiCol_FrameBg]              = Palette::BgLight;
        colors[ImGuiCol_FrameBgHovered]       = Palette::BgHover;
        colors[ImGuiCol_FrameBgActive]        = Palette::AccentActive;

        // --- Buttons ---
        colors[ImGuiCol_Button]               = Palette::BgLight;
        colors[ImGuiCol_ButtonHovered]        = Palette::Accent;
        colors[ImGuiCol_ButtonActive]         = Palette::AccentActive;

        // --- Header (TreeNode, Selectable, CollapsingHeader) ---
        colors[ImGuiCol_Header]               = Palette::BgActive;
        colors[ImGuiCol_HeaderHovered]        = Palette::AccentHover;
        colors[ImGuiCol_HeaderActive]         = Palette::AccentActive;

        // --- Separator ---
        colors[ImGuiCol_Separator]            = Palette::BorderLight;
        colors[ImGuiCol_SeparatorHovered]     = Palette::AccentHover;
        colors[ImGuiCol_SeparatorActive]      = Palette::Accent;

        // --- Resize-Grip ---
        colors[ImGuiCol_ResizeGrip]           = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        colors[ImGuiCol_ResizeGripHovered]    = Palette::Accent;
        colors[ImGuiCol_ResizeGripActive]     = Palette::AccentActive;

        // --- Tabs ---
        colors[ImGuiCol_Tab]                  = Palette::BgDark;
        colors[ImGuiCol_TabHovered]           = Palette::AccentHover;
        colors[ImGuiCol_TabSelected]          = Palette::BgMid;
        colors[ImGuiCol_TabSelectedOverline]  = Palette::Accent;
        colors[ImGuiCol_TabDimmed]            = Palette::BgDark;
        colors[ImGuiCol_TabDimmedSelected]    = Palette::BgMid;

        // --- Docking ---
        colors[ImGuiCol_DockingPreview]       = Palette::Accent;
        colors[ImGuiCol_DockingEmptyBg]       = Palette::BgDark;

        // --- Text ---
        colors[ImGuiCol_Text]                 = Palette::TextPrimary;
        colors[ImGuiCol_TextDisabled]         = Palette::TextDisabled;
        colors[ImGuiCol_TextSelectedBg]       = Palette::AccentActive;

        // --- Drag & Drop ---
        colors[ImGuiCol_DragDropTarget]       = Palette::Accent;

        // --- Plots ---
        colors[ImGuiCol_PlotLines]            = Palette::Accent;
        colors[ImGuiCol_PlotLinesHovered]     = Palette::AccentHover;
        colors[ImGuiCol_PlotHistogram]        = Palette::Accent;
        colors[ImGuiCol_PlotHistogramHovered] = Palette::AccentHover;

        // --- Nav ---
        colors[ImGuiCol_NavHighlight]         = Palette::Accent;
        colors[ImGuiCol_NavWindowingHighlight]= Palette::Accent;
        colors[ImGuiCol_NavWindowingDimBg]    = ImVec4(0.0f, 0.0f, 0.0f, 0.5f);
        colors[ImGuiCol_ModalWindowDimBg]     = ImVec4(0.0f, 0.0f, 0.0f, 0.5f);

        // Checkmark
        colors[ImGuiCol_CheckMark]         = Palette::Accent;

        // Slider
        colors[ImGuiCol_SliderGrab]        = Palette::Accent;
        colors[ImGuiCol_SliderGrabActive]  = Palette::AccentActive;



    }

} // namespace grc::ui
