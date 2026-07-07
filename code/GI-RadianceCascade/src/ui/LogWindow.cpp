//
// Created by rober on 16.02.2026.
//

#include "LogWindow.h"
#include "core/Logger.h"

namespace grc::ui
{
    void LogWindow::render()
    {
        ImGui::Begin("Logger");

        // Header mit Controls
        ImGui::Checkbox("Auto-scroll", &m_autoScroll);
        ImGui::SameLine();
        if (ImGui::Button("Clear"))
        {
            core::Logger::clear();
        }

        ImGui::Separator();

        // Log-Tabelle
        if (ImGui::BeginTable("LogTable", 5,
            ImGuiTableFlags_Borders |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY))
        {
            // Header
            ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_WidthFixed, 70.0f);
            ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 100.0f);
            ImGui::TableSetupColumn("File", ImGuiTableColumnFlags_WidthFixed, 150.0f);
            ImGui::TableSetupColumn("Line", ImGuiTableColumnFlags_WidthFixed, 50.0f);
            ImGui::TableSetupColumn("Message", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();

            // Logs
            const auto& entries = core::Logger::getEntries();

            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(entries.size()));

            while (clipper.Step())
            {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++)
                {
                    const auto& entry = entries[i];

                    ImGui::TableNextRow();

                    // Level (colored)
                    ImGui::TableNextColumn();
                    ImGui::PushStyleColor(ImGuiCol_Text, getLevelColor(entry.level));
                    ImGui::Text("%s", core::Logger::getLevelName(entry.level));
                    ImGui::PopStyleColor();

                    // Timestamp
                    ImGui::TableNextColumn();
                    ImGui::Text("%s", entry.timestamp.c_str());

                    // File
                    ImGui::TableNextColumn();
                    ImGui::Text("%s", entry.file.c_str());

                    // Line
                    ImGui::TableNextColumn();
                    ImGui::Text("%d", entry.line);

                    // Message
                    ImGui::TableNextColumn();
                    ImGui::TextWrapped("%s", entry.message.c_str());
                }
            }

            // Auto-scroll
            if (m_autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
            {
                ImGui::SetScrollHereY(1.0f);
            }

            ImGui::EndTable();
        }

        ImGui::End();
    }

    ImVec4 LogWindow::getLevelColor(core::LogLevel level)
    {
        switch (level)
        {
            case core::LogLevel::Debug:   return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);  // White
            case core::LogLevel::Info:    return ImVec4(0.4f, 1.0f, 0.4f, 1.0f);  // Green
            case core::LogLevel::Warning: return ImVec4(1.0f, 1.0f, 0.0f, 1.0f);  // Yellow
            case core::LogLevel::Error:   return ImVec4(1.0f, 0.3f, 0.3f, 1.0f);  // Red
            default:                return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        }
    }

} // namespace grc::ui