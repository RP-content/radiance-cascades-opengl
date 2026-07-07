//
// Created by rober on 16.02.2026.
//

#ifndef GI_RADIANCECASCADE_LOGWINDOW_H
#define GI_RADIANCECASCADE_LOGWINDOW_H
#include "imgui/imgui.h"


namespace grc::core
{
    enum class LogLevel : unsigned char;
}

namespace grc::ui
{
    class LogWindow
    {
    public:
        void render();

    private:
        bool m_autoScroll = true;

        static ImVec4 getLevelColor(core::LogLevel level);
    };

} // namespace grc::ui

#endif //GI_RADIANCECASCADE_LOGWINDOW_H
